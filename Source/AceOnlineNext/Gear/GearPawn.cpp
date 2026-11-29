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
	NetCullDistanceSquared = FMath::Square(45000.f); // 450m relevancy radius (matches radar scale)

	RootCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("RootCollision"));
	RootCollision->InitBoxExtent(FVector(120.f, 110.f, 45.f));
	RootCollision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = RootCollision;

	ChassisMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChassisMesh"));
	ChassisMesh->SetupAttachment(RootComponent);
	ChassisMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Default placeholder mesh so the Gear is immediately visible in playtests without custom assets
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
	DOREPLIFETIME(AGearPawn, bIsDead);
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

		if (UStaticMesh* LoadedMesh = GearConfig->ChassisMesh.LoadSynchronous())
		{
			ChassisMesh->SetStaticMesh(LoadedMesh);
			ChassisMesh->SetRelativeRotation(FRotator::ZeroRotator);
			ChassisMesh->SetRelativeScale3D(FVector::OneVector);
		}
	}

	if (HasAuthority())
	{
		CurrentEnergy = CombatStats.MaxEnergy;
		CurrentShield = CombatStats.MaxShield;
	}
}

void AGearPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsLocallyControlled() && !bIsDead && FlightMovement)
	{
		FlightMovement->SetFlightInput(InputPitch, InputYaw, InputRoll, InputThrottle, bInputBoost);

		// Dynamic FOV feedback during Boost
		if (FollowCamera)
		{
			const float TargetFOV = FlightMovement->IsBoosting() ? BoostFOV : DefaultFOV;
			FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 8.f));
		}
	}

	// Authoritative Shield regeneration out of combat
	if (HasAuthority() && !bIsDead)
	{
		TimeSinceLastHit += DeltaTime;
		if (TimeSinceLastHit >= CombatStats.ShieldRegenDelay && CurrentShield < CombatStats.MaxShield)
		{
			CurrentShield = FMath::Min(CombatStats.MaxShield, CurrentShield + CombatStats.ShieldRegenPerSec * DeltaTime);
		}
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
			EIC->BindAction(PitchYawAction, ETriggerEvent::Completed, this, &AGearPawn::HandlePitchYawReleased);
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
	const FVector2D Axis = Value.Get<FVector2D>();
	InputYaw = Axis.X;
	InputPitch = Axis.Y;
}

void AGearPawn::HandlePitchYawReleased(const FInputActionValue& Value)
{
	InputYaw = 0.f;
	InputPitch = 0.f;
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
