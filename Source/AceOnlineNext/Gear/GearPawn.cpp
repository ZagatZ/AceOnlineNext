#include "Gear/GearPawn.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Movement/GearFlightMovementComponent.h"
#include "Combat/GearWeaponComponent.h"
#include "Data/GearDataAsset.h"
#include "Core/AcePlayerController.h"
#include "Core/AceGameMode.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

AGearPawn::AGearPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	// Network optimization for 100+ player aerial zones
	bReplicates = true;
	SetReplicateMovement(false); // Handled via quantized FReplicatedFlightState in UGearFlightMovementComponent
	NetUpdateFrequency = 30.f;
	MinNetUpdateFrequency = 4.f;
	NetCullDistanceSquared = FMath::Square(50000.f); // 500m relevancy radius

	RootCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("RootCollision"));
	RootCollision->InitBoxExtent(FVector(120.f, 110.f, 45.f));
	RootCollision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = RootCollision;

	ChassisMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChassisMesh"));
	ChassisMesh->SetupAttachment(RootComponent);
	ChassisMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Default placeholder fighter mesh so Gears are immediately visible without custom assets
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (DefaultConeMesh.Succeeded())
	{
		ChassisMesh->SetStaticMesh(DefaultConeMesh.Object);
		ChassisMesh->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f)); // Point tip toward +X forward
		ChassisMesh->SetRelativeScale3D(FVector(1.4f, 0.7f, 2.2f));
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 520.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 110.f);
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 10.f;
	CameraBoom->bDoCollisionTest = false;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->FieldOfView = DefaultFOV;

	FlightMovement = CreateDefaultSubobject<UGearFlightMovementComponent>(TEXT("FlightMovement"));
	FlightMovement->UpdatedComponent = RootComponent;

	WeaponComponent = CreateDefaultSubobject<UGearWeaponComponent>(TEXT("WeaponComponent"));
}

void AGearPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGearPawn, Faction);
	DOREPLIFETIME(AGearPawn, GearType);
	DOREPLIFETIME(AGearPawn, CurrentEnergy);
	DOREPLIFETIME(AGearPawn, CurrentShield);
	DOREPLIFETIME(AGearPawn, CurrentSP);
	DOREPLIFETIME(AGearPawn, bIsDead);
	DOREPLIFETIME(AGearPawn, bInSiegeMode);
	DOREPLIFETIME(AGearPawn, bFrenzyActive);
}

void AGearPawn::BeginPlay()
{
	Super::BeginPlay();
	ApplyGearConfig();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (FlightMappingContext)
			{
				Subsystem->AddMappingContext(FlightMappingContext, 0);
			}
		}
	}
}

void AGearPawn::ApplyGearConfig()
{
	if (GearConfig)
	{
		GearType = GearConfig->GearType;
		CombatStats = GearConfig->CombatStats;

		if (FlightMovement)
		{
			FlightMovement->ApplyFlightParams(GearConfig->FlightParams, CombatStats.MaxBoostEnergy);
		}
		if (WeaponComponent)
		{
			WeaponComponent->ApplyCombatStats(CombatStats);
		}

		if (UStaticMesh* LoadedMesh = GearConfig->ChassisMesh.LoadSynchronous())
		{
			ChassisMesh->SetStaticMesh(LoadedMesh);
			ChassisMesh->SetRelativeRotation(FRotator::ZeroRotator);
			ChassisMesh->SetRelativeScale3D(FVector::OneVector);
		}

		if (HasAuthority())
		{
			CurrentEnergy = CombatStats.MaxEnergy;
			CurrentShield = CombatStats.MaxShield;
			CurrentSP = CombatStats.MaxSP;
		}
	}
	else
	{
		ApplyGearPreset(GearType, true);
	}
}

void AGearPawn::ApplyGearPreset(EGearType NewType, bool bResetVitals)
{
	GearType = NewType;
	bInSiegeMode = false;
	bFrenzyActive = false;
	FrenzyTimeRemaining = 0.f;

	FGearFlightParams PresetFlight;
	AceGearPresets::GetPreset(NewType, PresetFlight, CombatStats);

	if (FlightMovement)
	{
		FlightMovement->SetSiegeMode(false);
		FlightMovement->ApplyFlightParams(PresetFlight, CombatStats.MaxBoostEnergy);
	}

	if (WeaponComponent)
	{
		WeaponComponent->ApplyCombatStats(CombatStats);
		WeaponComponent->SetSkillBuffs(1.f, 1.f);
	}

	UpdateChassisSilhouette();

	if (HasAuthority() && bResetVitals)
	{
		CurrentEnergy = CombatStats.MaxEnergy;
		CurrentShield = CombatStats.MaxShield;
		CurrentSP = CombatStats.MaxSP;
	}
}

void AGearPawn::OnRep_GearType()
{
	FGearFlightParams PresetFlight;
	AceGearPresets::GetPreset(GearType, PresetFlight, CombatStats);

	if (FlightMovement)
	{
		FlightMovement->ApplyFlightParams(PresetFlight, CombatStats.MaxBoostEnergy);
	}
	if (WeaponComponent)
	{
		WeaponComponent->ApplyCombatStats(CombatStats);
	}

	UpdateChassisSilhouette();
}

void AGearPawn::UpdateChassisSilhouette()
{
	if (!ChassisMesh || GearConfig)
	{
		return;
	}

	// Distinct placeholder silhouettes per AceOnline Gear class until custom 3D meshes are imported
	switch (GearType)
	{
	case EGearType::BGear:
		ChassisMesh->SetRelativeScale3D(FVector(1.5f, 0.85f, 2.2f)); // Wide Bomber
		break;
	case EGearType::IGear:
		ChassisMesh->SetRelativeScale3D(FVector(1.0f, 0.55f, 2.6f)); // Sleek Interceptor
		break;
	case EGearType::AGear:
		ChassisMesh->SetRelativeScale3D(FVector(1.9f, 1.35f, 1.7f)); // Heavy Armored Tank
		break;
	case EGearType::MGear:
		ChassisMesh->SetRelativeScale3D(FVector(1.3f, 0.95f, 1.9f)); // Agile Support
		break;
	}
}

void AGearPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsLocallyControlled() && !bIsDead && FlightMovement)
	{
		// Authentic AceOnline cursor-follow virtual joystick steering
		float SteerPitch = 0.f;
		float SteerYaw = 0.f;

		if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController()))
		{
			const FVector2D Cursor = AcePC->GetVirtualCursor();
			const float Deadzone = 0.08f;
			const float Mag = Cursor.Size();

			if (Mag > Deadzone)
			{
				const float EffectiveMag = FMath::Clamp((Mag - Deadzone) / (1.f - Deadzone), 0.f, 1.f);
				const float CurvedMag = FMath::Pow(EffectiveMag, 1.35f);
				const FVector2D Dir = Cursor / Mag;
				SteerYaw = Dir.X * CurvedMag;
				SteerPitch = Dir.Y * CurvedMag;
			}
		}

		FlightMovement->SetSiegeMode(bInSiegeMode);
		FlightMovement->SetFlightInput(SteerPitch, SteerYaw, InputRoll, InputThrottle, bInputBoost);

		// Dynamic FOV feedback during Boost
		if (FollowCamera)
		{
			const float TargetFOV = FlightMovement->IsBoosting() ? BoostFOV : DefaultFOV;
			FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 8.f));
		}
	}

	// Authoritative Shield, SP regeneration & skill timers
	if (HasAuthority() && !bIsDead)
	{
		TimeSinceLastHit += DeltaTime;
		if (TimeSinceLastHit >= CombatStats.ShieldRegenDelay && CurrentShield < CombatStats.MaxShield)
		{
			CurrentShield = FMath::Min(CombatStats.MaxShield, CurrentShield + CombatStats.ShieldRegenPerSec * DeltaTime);
		}

		if (CurrentSP < CombatStats.MaxSP)
		{
			CurrentSP = FMath::Min(CombatStats.MaxSP, CurrentSP + CombatStats.SPRegenPerSec * DeltaTime);
		}

		if (bFrenzyActive)
		{
			FrenzyTimeRemaining -= DeltaTime;
			if (FrenzyTimeRemaining <= 0.f)
			{
				bFrenzyActive = false;
				UpdateSkillBuffs();
			}
		}

		// Siege Mode drains a small amount of SP continuously
		if (bInSiegeMode)
		{
			CurrentSP = FMath::Max(0.f, CurrentSP - 14.f * DeltaTime);
			if (CurrentSP <= 1.f)
			{
				bInSiegeMode = false;
				if (FlightMovement) FlightMovement->SetSiegeMode(false);
				UpdateSkillBuffs();
			}
		}
	}
}

void AGearPawn::UpdateSkillBuffs()
{
	if (!WeaponComponent)
	{
		return;
	}

	if (bInSiegeMode)
	{
		WeaponComponent->SetSkillBuffs(1.65f, 1.55f); // Massive A-Gear Siege firepower
	}
	else if (bFrenzyActive)
	{
		WeaponComponent->SetSkillBuffs(1.75f, 1.25f); // Rapid-fire I-Gear Frenzy
	}
	else
	{
		WeaponComponent->SetSkillBuffs(1.0f, 1.0f);
	}
}

void AGearPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController());
	if (AcePC)
	{
		AcePC->EnsureDefaultFlightInputs();
	}

	UInputAction* PitchYawAction = IA_PitchYaw ? IA_PitchYaw.Get() : (AcePC ? AcePC->RuntimePitchYaw.Get() : nullptr);
	UInputAction* RollAction = IA_Roll ? IA_Roll.Get() : (AcePC ? AcePC->RuntimeRoll.Get() : nullptr);
	UInputAction* ThrottleAction = IA_Throttle ? IA_Throttle.Get() : (AcePC ? AcePC->RuntimeThrottle.Get() : nullptr);
	UInputAction* BoostAction = IA_Boost ? IA_Boost.Get() : (AcePC ? AcePC->RuntimeBoost.Get() : nullptr);
	UInputAction* RollLeftAction = IA_BarrelRollLeft ? IA_BarrelRollLeft.Get() : (AcePC ? AcePC->RuntimeBarrelRollLeft.Get() : nullptr);
	UInputAction* RollRightAction = IA_BarrelRollRight ? IA_BarrelRollRight.Get() : (AcePC ? AcePC->RuntimeBarrelRollRight.Get() : nullptr);
	UInputAction* FireStdAction = IA_FireStandard ? IA_FireStandard.Get() : (AcePC ? AcePC->RuntimeFireStandard.Get() : nullptr);
	UInputAction* FireAdvAction = IA_FireAdvanced ? IA_FireAdvanced.Get() : (AcePC ? AcePC->RuntimeFireAdvanced.Get() : nullptr);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (PitchYawAction)
		{
			EIC->BindAction(PitchYawAction, ETriggerEvent::Triggered, this, &AGearPawn::HandlePitchYaw);
		}
		if (RollAction)
		{
			EIC->BindAction(RollAction, ETriggerEvent::Triggered, this, &AGearPawn::HandleRoll);
			EIC->BindAction(RollAction, ETriggerEvent::Completed, this, &AGearPawn::HandleRoll);
		}
		if (ThrottleAction)
		{
			EIC->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AGearPawn::HandleThrottle);
			EIC->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &AGearPawn::HandleThrottle);
		}
		if (BoostAction)
		{
			EIC->BindAction(BoostAction, ETriggerEvent::Started, this, &AGearPawn::HandleBoostStarted);
			EIC->BindAction(BoostAction, ETriggerEvent::Completed, this, &AGearPawn::HandleBoostEnded);
		}
		if (RollLeftAction)
		{
			EIC->BindAction(RollLeftAction, ETriggerEvent::Started, this, &AGearPawn::HandleBarrelRollLeft);
		}
		if (RollRightAction)
		{
			EIC->BindAction(RollRightAction, ETriggerEvent::Started, this, &AGearPawn::HandleBarrelRollRight);
		}
		if (FireStdAction)
		{
			EIC->BindAction(FireStdAction, ETriggerEvent::Started, this, &AGearPawn::HandleStandardFireStarted);
			EIC->BindAction(FireStdAction, ETriggerEvent::Completed, this, &AGearPawn::HandleStandardFireEnded);
		}
		if (FireAdvAction)
		{
			EIC->BindAction(FireAdvAction, ETriggerEvent::Started, this, &AGearPawn::HandleAdvancedFire);
		}

		// Runtime AceOnline class switches, SP skills, camera toggle, and AI wave spawner
		if (AcePC)
		{
			if (AcePC->RuntimeSelectBGear) EIC->BindAction(AcePC->RuntimeSelectBGear, ETriggerEvent::Started, this, &AGearPawn::HandleSelectBGear);
			if (AcePC->RuntimeSelectIGear) EIC->BindAction(AcePC->RuntimeSelectIGear, ETriggerEvent::Started, this, &AGearPawn::HandleSelectIGear);
			if (AcePC->RuntimeSelectAGear) EIC->BindAction(AcePC->RuntimeSelectAGear, ETriggerEvent::Started, this, &AGearPawn::HandleSelectAGear);
			if (AcePC->RuntimeSelectMGear) EIC->BindAction(AcePC->RuntimeSelectMGear, ETriggerEvent::Started, this, &AGearPawn::HandleSelectMGear);
			if (AcePC->RuntimeSkillF1) EIC->BindAction(AcePC->RuntimeSkillF1, ETriggerEvent::Started, this, &AGearPawn::HandleSkillF1);
			if (AcePC->RuntimeSkillF2) EIC->BindAction(AcePC->RuntimeSkillF2, ETriggerEvent::Started, this, &AGearPawn::HandleSkillF2);
			if (AcePC->RuntimeSkillF3) EIC->BindAction(AcePC->RuntimeSkillF3, ETriggerEvent::Started, this, &AGearPawn::HandleSkillF3);
			if (AcePC->RuntimeToggleCamera) EIC->BindAction(AcePC->RuntimeToggleCamera, ETriggerEvent::Started, this, &AGearPawn::HandleToggleCamera);
			if (AcePC->RuntimeSpawnAIWave) EIC->BindAction(AcePC->RuntimeSpawnAIWave, ETriggerEvent::Started, this, &AGearPawn::HandleSpawnAIWave);
		}
	}
}

void AGearPawn::ReceiveSupportRepair(float ShieldAmount, float EnergyAmount)
{
	if (!HasAuthority() || bIsDead)
	{
		return;
	}

	CurrentShield = FMath::Min(CombatStats.MaxShield, CurrentShield + ShieldAmount);
	CurrentEnergy = FMath::Min(CombatStats.MaxEnergy, CurrentEnergy + EnergyAmount);
}

void AGearPawn::ServerSelectGearType_Implementation(EGearType NewType)
{
	if (!bIsDead)
	{
		ApplyGearPreset(NewType, true);
	}
}

void AGearPawn::ServerUseSkill_Implementation(int32 SkillSlot)
{
	if (bIsDead)
	{
		return;
	}

	if (SkillSlot == 1)
	{
		// F1: Class Signature Skill
		switch (AceGearPresets::GetSignatureSkill(GearType))
		{
		case EGearSkillType::AirBombing:
			if (CurrentSP >= 90.f && WeaponComponent)
			{
				CurrentSP -= 90.f;
				WeaponComponent->FireAirBombingSalvo();
			}
			break;

		case EGearSkillType::Frenzy:
			if (CurrentSP >= 80.f)
			{
				CurrentSP -= 80.f;
				bFrenzyActive = true;
				FrenzyTimeRemaining = 7.0f;
				if (FlightMovement) FlightMovement->RefillBoost(60.f);
				UpdateSkillBuffs();
			}
			break;

		case EGearSkillType::SiegeMode:
			bInSiegeMode = !bInSiegeMode;
			if (FlightMovement) FlightMovement->SetSiegeMode(bInSiegeMode);
			UpdateSkillBuffs();
			break;

		case EGearSkillType::RepairField:
			if (CurrentSP >= 95.f && GetWorld())
			{
				CurrentSP -= 95.f;
				const float RepairRadiusSq = FMath::Square(15000.f);
				for (TActorIterator<AGearPawn> It(GetWorld()); It; ++It)
				{
					AGearPawn* Ally = *It;
					if (IsValid(Ally) && !Ally->IsDead() && Ally->GetFaction() == Faction)
					{
						if (FVector::DistSquared(GetActorLocation(), Ally->GetActorLocation()) <= RepairRadiusSq)
						{
							Ally->ReceiveSupportRepair(550.f, 350.f);
						}
					}
				}
			}
			break;

		default:
			break;
		}
	}
	else if (SkillSlot == 2)
	{
		// F2: Boost Overdrive (50 SP -> full boost)
		if (CurrentSP >= 50.f && FlightMovement)
		{
			CurrentSP -= 50.f;
			FlightMovement->RefillBoost(CombatStats.MaxBoostEnergy);
		}
	}
	else if (SkillSlot == 3)
	{
		// F3: Emergency Shield Recharge (75 SP -> +40% shield)
		if (CurrentSP >= 75.f)
		{
			CurrentSP -= 75.f;
			CurrentShield = FMath::Min(CombatStats.MaxShield, CurrentShield + CombatStats.MaxShield * 0.4f);
		}
	}
}

void AGearPawn::ServerRequestSpawnAIWave_Implementation()
{
	if (AAceGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAceGameMode>() : nullptr)
	{
		GM->SpawnAISquadron(GetActorLocation(), 3);
	}
}

float AGearPawn::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	TimeSinceLastHit = 0.f;
	float RemainingDamage = DamageAmount;

	// Shield absorbs damage first (AceOnline combat model)
	if (CurrentShield > 0.f)
	{
		const float ShieldAbsorbed = FMath::Min(CurrentShield, RemainingDamage);
		CurrentShield -= ShieldAbsorbed;
		RemainingDamage -= ShieldAbsorbed;
	}

	if (RemainingDamage > 0.f)
	{
		CurrentEnergy = FMath::Max(0.f, CurrentEnergy - RemainingDamage);
		if (CurrentEnergy <= 0.f)
		{
			bIsDead = true;
			OnRep_IsDead();

			if (AAceGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAceGameMode>() : nullptr)
			{
				GM->NotifyGearDestroyed(this, EventInstigator);
			}
		}
	}

	return DamageAmount;
}

void AGearPawn::OnRep_IsDead()
{
	if (bIsDead)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		if (WeaponComponent)
		{
			WeaponComponent->SetStandardFireActive(false);
		}
	}
}

void AGearPawn::HandlePitchYaw(const FInputActionValue& Value)
{
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController()))
	{
		AcePC->AccumulateVirtualCursor(Value.Get<FVector2D>());
	}
}

void AGearPawn::HandleRoll(const FInputActionValue& Value)
{
	InputRoll = Value.Get<float>();
}

void AGearPawn::HandleThrottle(const FInputActionValue& Value)
{
	InputThrottle = Value.Get<float>();
}

void AGearPawn::HandleBoostStarted() { bInputBoost = true; }
void AGearPawn::HandleBoostEnded() { bInputBoost = false; }

void AGearPawn::HandleBarrelRollLeft()
{
	if (FlightMovement) FlightMovement->RequestBarrelRoll(-1);
}

void AGearPawn::HandleBarrelRollRight()
{
	if (FlightMovement) FlightMovement->RequestBarrelRoll(1);
}

void AGearPawn::HandleStandardFireStarted()
{
	if (WeaponComponent) WeaponComponent->SetStandardFireActive(true);
}

void AGearPawn::HandleStandardFireEnded()
{
	if (WeaponComponent) WeaponComponent->SetStandardFireActive(false);
}

void AGearPawn::HandleAdvancedFire()
{
	if (WeaponComponent) WeaponComponent->FireAdvancedWeapon();
}

void AGearPawn::HandleSelectBGear() { ServerSelectGearType(EGearType::BGear); }
void AGearPawn::HandleSelectIGear() { ServerSelectGearType(EGearType::IGear); }
void AGearPawn::HandleSelectAGear() { ServerSelectGearType(EGearType::AGear); }
void AGearPawn::HandleSelectMGear() { ServerSelectGearType(EGearType::MGear); }
void AGearPawn::HandleSkillF1() { ServerUseSkill(1); }
void AGearPawn::HandleSkillF2() { ServerUseSkill(2); }
void AGearPawn::HandleSkillF3() { ServerUseSkill(3); }
void AGearPawn::HandleSpawnAIWave() { ServerRequestSpawnAIWave(); }

void AGearPawn::HandleToggleCamera()
{
	bFirstPersonCamera = !bFirstPersonCamera;
	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = bFirstPersonCamera ? 0.f : 520.f;
		CameraBoom->SocketOffset = bFirstPersonCamera ? FVector(90.f, 0.f, 25.f) : FVector(0.f, 0.f, 110.f);
	}
	if (ChassisMesh)
	{
		ChassisMesh->SetOwnerNoSee(bFirstPersonCamera);
	}
}
