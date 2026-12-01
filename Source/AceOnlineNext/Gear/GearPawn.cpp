#include "Gear/GearPawn.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Movement/GearFlightMovementComponent.h"
#include "Combat/GearWeaponComponent.h"
#include "Combat/GearEquipmentComponent.h"
#include "Combat/ExplosionPoolSubsystem.h"
#include "World/AceLandingPad.h"
#include "Save/AceSaveGame.h"
#include "Data/GearDataAsset.h"
#include "Core/AcePlayerController.h"
#include "Core/AceGameMode.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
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
	NetCullDistanceSquared = FMath::Square(60000.f);

	RootCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("RootCollision"));
	RootCollision->InitBoxExtent(FVector(135.f, 130.f, 48.f));
	RootCollision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = RootCollision;

	// Procedural multi-part fighter assembly
	ChassisMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChassisMesh"));
	ChassisMesh->SetupAttachment(RootComponent);
	ChassisMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LeftWingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftWingMesh"));
	LeftWingMesh->SetupAttachment(RootComponent);
	LeftWingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RightWingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightWingMesh"));
	RightWingMesh->SetupAttachment(RootComponent);
	RightWingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CockpitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CockpitMesh"));
	CockpitMesh->SetupAttachment(RootComponent);
	CockpitMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	TailFinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TailFinMesh"));
	TailFinMesh->SetupAttachment(RootComponent);
	TailFinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LeftThrusterMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftThrusterMesh"));
	LeftThrusterMesh->SetupAttachment(RootComponent);
	LeftThrusterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RightThrusterMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightThrusterMesh"));
	RightThrusterMesh->SetupAttachment(RootComponent);
	RightThrusterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	if (ConeMesh.Succeeded())
	{
		ChassisMesh->SetStaticMesh(ConeMesh.Object);
		ChassisMesh->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
		ChassisMesh->SetRelativeScale3D(FVector(0.85f, 0.55f, 2.4f));
	}
	if (CubeMesh.Succeeded())
	{
		LeftWingMesh->SetStaticMesh(CubeMesh.Object);
		RightWingMesh->SetStaticMesh(CubeMesh.Object);
		TailFinMesh->SetStaticMesh(CubeMesh.Object);
	}
	if (SphereMesh.Succeeded())
	{
		CockpitMesh->SetStaticMesh(SphereMesh.Object);
		CockpitMesh->SetRelativeLocation(FVector(30.f, 0.f, 24.f));
		CockpitMesh->SetRelativeScale3D(FVector(0.85f, 0.36f, 0.28f));
	}
	if (CylinderMesh.Succeeded())
	{
		LeftThrusterMesh->SetStaticMesh(CylinderMesh.Object);
		LeftThrusterMesh->SetRelativeLocation(FVector(-115.f, -34.f, -4.f));
		LeftThrusterMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		LeftThrusterMesh->SetRelativeScale3D(FVector(0.26f, 0.26f, 0.55f));

		RightThrusterMesh->SetStaticMesh(CylinderMesh.Object);
		RightThrusterMesh->SetRelativeLocation(FVector(-115.f, 34.f, -4.f));
		RightThrusterMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		RightThrusterMesh->SetRelativeScale3D(FVector(0.26f, 0.26f, 0.55f));
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 540.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 115.f);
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
	EquipmentComponent = CreateDefaultSubobject<UGearEquipmentComponent>(TEXT("EquipmentComponent"));
}

void AGearPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGearPawn, Faction);
	DOREPLIFETIME(AGearPawn, GearType);
	DOREPLIFETIME(AGearPawn, ActiveFormation);
	DOREPLIFETIME(AGearPawn, Progression);
	DOREPLIFETIME(AGearPawn, CurrentEnergy);
	DOREPLIFETIME(AGearPawn, CurrentShield);
	DOREPLIFETIME(AGearPawn, CurrentSP);
	DOREPLIFETIME(AGearPawn, bIsDead);
	DOREPLIFETIME(AGearPawn, bInSiegeMode);
	DOREPLIFETIME(AGearPawn, bFrenzyActive);
	DOREPLIFETIME(AGearPawn, bIsLanded);
}

void AGearPawn::BeginPlay()
{
	Super::BeginPlay();
	ApplyGearConfig();
	ApplyFactionLivery();
	OnEquipmentChanged();
	ApplyFormationBonuses();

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

float AGearPawn::GetEffectiveMaxEnergy() const
{
	const float ArmorBonus = EquipmentComponent ? EquipmentComponent->GetLoadout().GetArmorBonusEnergy() : 0.f;
	return CombatStats.MaxEnergy + ArmorBonus;
}

float AGearPawn::GetEffectiveMaxShield() const
{
	const float ArmorBonus = EquipmentComponent ? EquipmentComponent->GetLoadout().GetArmorBonusShield() : 0.f;
	return CombatStats.MaxShield + Progression.GetShieldBonus() + ArmorBonus;
}

void AGearPawn::SetFaction(EFactionType NewFaction)
{
	Faction = NewFaction;
	ApplyFactionLivery();
}

void AGearPawn::OnRep_Faction() { ApplyFactionLivery(); }
void AGearPawn::OnRep_Progression() { ApplyProgressionBonuses(); }
void AGearPawn::OnRep_Formation() { ApplyFormationBonuses(); }

void AGearPawn::RestoreProgression(const FAceProgressionState& SavedState)
{
	Progression = SavedState;
	ApplyProgressionBonuses();

	if (HasAuthority())
	{
		CurrentEnergy = GetEffectiveMaxEnergy();
		CurrentShield = GetEffectiveMaxShield();
		CurrentSP = GetEffectiveMaxSP();
	}
}

void AGearPawn::SavePilotProfile()
{
	// Persist only for human players on the authoritative machine
	if (!HasAuthority() || !IsPlayerControlled())
	{
		return;
	}

	if (UAceSaveGame* SaveObj = Cast<UAceSaveGame>(UGameplayStatics::CreateSaveGameObject(UAceSaveGame::StaticClass())))
	{
		SaveObj->SavedGearType = GearType;
		SaveObj->SavedProgression = Progression;
		if (EquipmentComponent)
		{
			SaveObj->SavedLoadout = EquipmentComponent->GetLoadout();
		}
		UGameplayStatics::SaveGameToSlot(SaveObj, TEXT("AceOnlineNext_PilotSlot0"), 0);
	}
}

void AGearPawn::LoadPilotProfileIfPlayer()
{
	if (!HasAuthority() || !IsPlayerControlled() || bProfileLoaded)
	{
		return;
	}
	bProfileLoaded = true;

	if (UGameplayStatics::DoesSaveGameExist(TEXT("AceOnlineNext_PilotSlot0"), 0))
	{
		if (UAceSaveGame* Loaded = Cast<UAceSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("AceOnlineNext_PilotSlot0"), 0)))
		{
			ApplyGearPreset(Loaded->SavedGearType, false);
			Progression = Loaded->SavedProgression;
			if (EquipmentComponent)
			{
				EquipmentComponent->RestoreLoadout(Loaded->SavedLoadout);
			}
			ApplyProgressionBonuses();
			OnEquipmentChanged();

			CurrentEnergy = GetEffectiveMaxEnergy();
			CurrentShield = GetEffectiveMaxShield();
			CurrentSP = GetEffectiveMaxSP();

			ClientNotifyCombatEvent(
				FString::Printf(TEXT("PILOT LOADED: Lv.%d %s (%d SPI)"), Progression.Level, *AceGearPresets::GetGearShortName(GearType), Progression.SPI),
				FLinearColor(0.35f, 1.f, 0.7f, 1.f)
			);
		}
	}
}

void AGearPawn::OnEquipmentChanged()
{
	if (WeaponComponent && EquipmentComponent)
	{
		const FAceLoadoutState& L = EquipmentComponent->GetLoadout();
		WeaponComponent->SetLoadoutBonuses(
			L.GetStandardDamageMultiplier(),
			L.GetStandardFireRateMultiplier(),
			L.GetStandardHeatMultiplier(),
			L.GetAdvancedDamageMultiplier(),
			L.GetBonusMissileSalvo(),
			L.GetLockRangeMultiplier()
		);
	}
}

bool AGearPawn::TrySpendSPI(int32 Cost)
{
	if (!HasAuthority() || Cost < 0 || Progression.SPI < Cost)
	{
		return false;
	}
	Progression.SPI -= Cost;
	return true;
}

void AGearPawn::ApplyGearConfig()
{
	if (GearConfig)
	{
		GearType = GearConfig->GearType;
		CombatStats = GearConfig->CombatStats;

		if (FlightMovement) FlightMovement->ApplyFlightParams(GearConfig->FlightParams, CombatStats.MaxBoostEnergy);
		if (WeaponComponent) WeaponComponent->ApplyCombatStats(CombatStats);

		if (UStaticMesh* LoadedMesh = GearConfig->ChassisMesh.LoadSynchronous())
		{
			ChassisMesh->SetStaticMesh(LoadedMesh);
			ChassisMesh->SetRelativeRotation(FRotator::ZeroRotator);
			ChassisMesh->SetRelativeScale3D(FVector::OneVector);
			LeftWingMesh->SetVisibility(false);
			RightWingMesh->SetVisibility(false);
			CockpitMesh->SetVisibility(false);
			TailFinMesh->SetVisibility(false);
		}

		ApplyProgressionBonuses();

		if (HasAuthority())
		{
			CurrentEnergy = GetEffectiveMaxEnergy();
			CurrentShield = GetEffectiveMaxShield();
			CurrentSP = GetEffectiveMaxSP();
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

	ApplyProgressionBonuses();
	ApplyFormationBonuses();
	OnEquipmentChanged();
	UpdateChassisSilhouette();

	if (HasAuthority() && bResetVitals)
	{
		CurrentEnergy = GetEffectiveMaxEnergy();
		CurrentShield = GetEffectiveMaxShield();
		CurrentSP = GetEffectiveMaxSP();
	}
}

void AGearPawn::ApplyProgressionBonuses()
{
	if (WeaponComponent)
	{
		WeaponComponent->SetAttackStatMultiplier(Progression.GetAttackMultiplier());
	}

	if (FlightMovement)
	{
		FlightMovement->SetStatBonuses(Progression.GetTurnRateMultiplier(), Progression.GetBoostBonus());
	}
}

void AGearPawn::ApplyFormationBonuses()
{
	if (WeaponComponent)
	{
		const float AtkMult = (ActiveFormation == EAceFormationType::Triangle) ? 1.15f : 1.0f;
		WeaponComponent->SetFormationAttackMultiplier(AtkMult);
	}

	if (FlightMovement)
	{
		const float SpdMult = (ActiveFormation == EAceFormationType::Arrow) ? 1.15f : 1.0f;
		FlightMovement->SetFormationSpeedMultiplier(SpdMult);
	}
}

void AGearPawn::OnRep_GearType()
{
	FGearFlightParams PresetFlight;
	AceGearPresets::GetPreset(GearType, PresetFlight, CombatStats);

	if (FlightMovement) FlightMovement->ApplyFlightParams(PresetFlight, CombatStats.MaxBoostEnergy);
	if (WeaponComponent) WeaponComponent->ApplyCombatStats(CombatStats);

	ApplyProgressionBonuses();
	ApplyFormationBonuses();
	OnEquipmentChanged();
	UpdateChassisSilhouette();
}

void AGearPawn::UpdateChassisSilhouette()
{
	if (!ChassisMesh || GearConfig)
	{
		return;
	}

	switch (GearType)
	{
	case EGearType::BGear:
		ChassisMesh->SetRelativeScale3D(FVector(1.25f, 0.9f, 3.3f));
		LeftWingMesh->SetRelativeLocation(FVector(-20.f, -165.f, -8.f));
		LeftWingMesh->SetRelativeRotation(FRotator(0.f, 22.f, -4.f));
		LeftWingMesh->SetRelativeScale3D(FVector(1.35f, 2.65f, 0.16f));
		RightWingMesh->SetRelativeLocation(FVector(-20.f, 165.f, -8.f));
		RightWingMesh->SetRelativeRotation(FRotator(0.f, -22.f, 4.f));
		RightWingMesh->SetRelativeScale3D(FVector(1.35f, 2.65f, 0.16f));
		TailFinMesh->SetRelativeLocation(FVector(-135.f, 0.f, 54.f));
		TailFinMesh->SetRelativeScale3D(FVector(0.95f, 0.12f, 0.95f));
		break;

	case EGearType::IGear:
		ChassisMesh->SetRelativeScale3D(FVector(0.92f, 0.66f, 4.0f));
		LeftWingMesh->SetRelativeLocation(FVector(-48.f, -135.f, -10.f));
		LeftWingMesh->SetRelativeRotation(FRotator(0.f, 38.f, -8.f));
		LeftWingMesh->SetRelativeScale3D(FVector(1.9f, 2.25f, 0.12f));
		RightWingMesh->SetRelativeLocation(FVector(-48.f, 135.f, -10.f));
		RightWingMesh->SetRelativeRotation(FRotator(0.f, -38.f, 8.f));
		RightWingMesh->SetRelativeScale3D(FVector(1.9f, 2.25f, 0.12f));
		TailFinMesh->SetRelativeLocation(FVector(-155.f, 0.f, 48.f));
		TailFinMesh->SetRelativeScale3D(FVector(1.05f, 0.10f, 0.80f));
		break;

	case EGearType::AGear:
		ChassisMesh->SetRelativeScale3D(FVector(1.75f, 1.35f, 2.6f));
		LeftWingMesh->SetRelativeLocation(FVector(14.f, -150.f, -10.f));
		LeftWingMesh->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
		LeftWingMesh->SetRelativeScale3D(FVector(2.45f, 1.0f, 0.58f));
		RightWingMesh->SetRelativeLocation(FVector(14.f, 150.f, -10.f));
		RightWingMesh->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
		RightWingMesh->SetRelativeScale3D(FVector(2.45f, 1.0f, 0.58f));
		TailFinMesh->SetRelativeLocation(FVector(-115.f, 0.f, 62.f));
		TailFinMesh->SetRelativeScale3D(FVector(0.75f, 0.50f, 0.65f));
		break;

	case EGearType::MGear:
		ChassisMesh->SetRelativeScale3D(FVector(1.15f, 0.92f, 2.95f));
		LeftWingMesh->SetRelativeLocation(FVector(14.f, -160.f, 4.f));
		LeftWingMesh->SetRelativeRotation(FRotator(0.f, -18.f, 6.f));
		LeftWingMesh->SetRelativeScale3D(FVector(1.15f, 2.5f, 0.20f));
		RightWingMesh->SetRelativeLocation(FVector(14.f, 160.f, 4.f));
		RightWingMesh->SetRelativeRotation(FRotator(0.f, 18.f, -6.f));
		RightWingMesh->SetRelativeScale3D(FVector(1.15f, 2.5f, 0.20f));
		TailFinMesh->SetRelativeLocation(FVector(-122.f, 0.f, 64.f));
		TailFinMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.65f));
		break;
	}
}

void AGearPawn::ApplyFactionLivery()
{
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMat)
	{
		return;
	}

	const FLinearColor FactionTint = AceGearPresets::GetFactionColor(Faction);
	const FLinearColor HullColor = FLinearColor::LerpUsingHSV(FLinearColor(0.22f, 0.24f, 0.28f, 1.f), FactionTint, 0.45f);
	const FLinearColor WingColor = FactionTint * 0.9f;
	const FLinearColor CanopyColor(0.08f, 0.22f, 0.35f, 1.f);

	auto TintPart = [&](UStaticMeshComponent* Comp, const FLinearColor& Color) -> UMaterialInstanceDynamic*
	{
		if (!Comp) return nullptr;
		UMaterialInstanceDynamic* MID = Comp->CreateDynamicMaterialInstance(0, BaseMat);
		if (MID) MID->SetVectorParameterValue(TEXT("Color"), Color);
		return MID;
	};

	TintPart(ChassisMesh, HullColor);
	TintPart(LeftWingMesh, WingColor);
	TintPart(RightWingMesh, WingColor);
	TintPart(TailFinMesh, FactionTint * 1.15f);
	TintPart(CockpitMesh, CanopyColor);

	LeftThrusterMID = TintPart(LeftThrusterMesh, FLinearColor(0.25f, 0.85f, 1.8f, 1.f));
	RightThrusterMID = TintPart(RightThrusterMesh, FLinearColor(0.25f, 0.85f, 1.8f, 1.f));
}

void AGearPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (WarpCooldownRemaining > 0.f)
	{
		WarpCooldownRemaining = FMath::Max(0.f, WarpCooldownRemaining - DeltaTime);
	}

	if (IsLocallyControlled() && !bIsDead && FlightMovement)
	{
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

		FlightMovement->SetLanded(bIsLanded);
		FlightMovement->SetSiegeMode(bInSiegeMode);
		FlightMovement->SetFlightInput(SteerPitch, SteerYaw, InputRoll, InputThrottle, bInputBoost);

		if (FollowCamera)
		{
			const float TargetFOV = bInSiegeMode ? SiegeFOV : (FlightMovement->IsBoosting() ? BoostFOV : DefaultFOV);
			FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 8.f));
		}

		// Zoom camera arm forward in A-Gear Siege Mode for sniper-turret view
		if (CameraBoom && !bFirstPersonCamera)
		{
			const float DesiredArm = bInSiegeMode ? 240.f : 580.f;
			CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, DesiredArm, DeltaTime, 7.f);
		}
	}

	// Engine afterburner visual glow
	if (FlightMovement && LeftThrusterMID && RightThrusterMID)
	{
		const bool bBoostVisual = FlightMovement->IsBoosting();
		const FLinearColor GlowColor = bBoostVisual
			? FLinearColor(2.8f, 0.85f, 0.15f, 1.f)
			: FLinearColor(0.2f, 0.85f, 1.8f, 1.f);
		LeftThrusterMID->SetVectorParameterValue(TEXT("Color"), GlowColor);
		RightThrusterMID->SetVectorParameterValue(TEXT("Color"), GlowColor);

		const float ThrusterLen = bBoostVisual ? 1.35f : 0.65f;
		if (LeftThrusterMesh) LeftThrusterMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, ThrusterLen));
		if (RightThrusterMesh) RightThrusterMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, ThrusterLen));
	}

	// Authoritative Shield, SP regeneration & skill timers
	if (HasAuthority() && !bIsDead)
	{
		if (SupportBuffRemaining > 0.f)
		{
			SupportBuffRemaining = FMath::Max(0.f, SupportBuffRemaining - DeltaTime);
		}

		const float MaxShield = GetEffectiveMaxShield();
		const float MaxSP = GetEffectiveMaxSP();

		TimeSinceLastHit += DeltaTime;
		if (TimeSinceLastHit >= CombatStats.ShieldRegenDelay && CurrentShield < MaxShield)
		{
			const float StarBonus = (ActiveFormation == EAceFormationType::Star) ? 1.35f : 1.0f;
			CurrentShield = FMath::Min(MaxShield, CurrentShield + CombatStats.ShieldRegenPerSec * StarBonus * DeltaTime);
		}

		if (CurrentSP < MaxSP)
		{
			const float SPRegen = CombatStats.SPRegenPerSec + FMath::Max(0, Progression.Spirit - 10) * 0.4f;
			CurrentSP = FMath::Min(MaxSP, CurrentSP + SPRegen * DeltaTime);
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

		if (bInSiegeMode)
		{
			CurrentSP = FMath::Max(0.f, CurrentSP - 12.f * DeltaTime);
			if (CurrentSP <= 1.f)
			{
				bInSiegeMode = false;
				if (FlightMovement) FlightMovement->SetSiegeMode(false);
				UpdateSkillBuffs();
			}
		}
	}
}

bool AGearPawn::IsNearFriendlyLandingPad() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector MyLoc = GetActorLocation();
	for (TActorIterator<AAceLandingPad> It(World); It; ++It)
	{
		AAceLandingPad* Pad = *It;
		if (IsValid(Pad) && Pad->GetFaction() == Faction)
		{
			if (FVector::DistSquared(MyLoc, Pad->GetActorLocation()) <= FMath::Square(Pad->GetDockRadius()))
			{
				return true;
			}
		}
	}

	return false;
}

bool AGearPawn::IsInSafeZone() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector MyLoc = GetActorLocation();
	for (TActorIterator<AAceLandingPad> It(World); It; ++It)
	{
		AAceLandingPad* Pad = *It;
		if (IsValid(Pad) && Pad->GetFaction() == Faction)
		{
			if (FVector::DistSquared(MyLoc, Pad->GetActorLocation()) <= FMath::Square(Pad->GetSafeZoneRadius()))
			{
				return true;
			}
		}
	}

	return false;
}

void AGearPawn::ExecuteWarpTo(const FVector& Destination, const FString& GateLabel)
{
	if (!HasAuthority())
	{
		return;
	}

	WarpCooldownRemaining = 4.5f;
	SetActorLocation(Destination, false, nullptr, ETeleportType::TeleportPhysics);
	ClientNotifyCombatEvent(FString::Printf(TEXT("WARP COMPLETE: %s"), *GateLabel), FLinearColor(0.7f, 0.45f, 1.f, 1.f));
}

void AGearPawn::NotifyLocalMissileWarning()
{
	if (IsLocallyControlled())
	{
		if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController()))
		{
			AcePC->TriggerMissileWarning();
		}
	}
}

void AGearPawn::ClientNotifyHitConfirm_Implementation()
{
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController()))
	{
		AcePC->TriggerHitConfirm();
	}
}

void AGearPawn::ClientSpawnFloatingDamage_Implementation(FVector_NetQuantize WorldPos, int32 DamageValue, EAceHitFlag HitFlag)
{
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController()))
	{
		AcePC->PushFloatingDamage(FVector(WorldPos), DamageValue, HitFlag);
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
		// A-Gear Siege Mode: Big Smash sniper turret (+70% fire rate, +55% damage)
		WeaponComponent->SetSkillBuffs(1.70f, 1.55f, 0.85f);
	}
	else if (bFrenzyActive)
	{
		// I-Gear Frenzy: iconic AceOnline Bawoo missile storm (0.24x missile cooldown!)
		WeaponComponent->SetSkillBuffs(1.65f, 1.25f, 0.24f);
	}
	else
	{
		WeaponComponent->SetSkillBuffs(1.0f, 1.0f, 1.0f);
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
		if (PitchYawAction)  EIC->BindAction(PitchYawAction,  ETriggerEvent::Triggered, this, &AGearPawn::HandlePitchYaw);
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
			EIC->BindAction(BoostAction, ETriggerEvent::Started,   this, &AGearPawn::HandleBoostStarted);
			EIC->BindAction(BoostAction, ETriggerEvent::Completed, this, &AGearPawn::HandleBoostEnded);
		}
		if (RollLeftAction)  EIC->BindAction(RollLeftAction,  ETriggerEvent::Started,   this, &AGearPawn::HandleBarrelRollLeft);
		if (RollRightAction) EIC->BindAction(RollRightAction, ETriggerEvent::Started,   this, &AGearPawn::HandleBarrelRollRight);
		if (FireStdAction)
		{
			EIC->BindAction(FireStdAction, ETriggerEvent::Started,   this, &AGearPawn::HandleStandardFireStarted);
			EIC->BindAction(FireStdAction, ETriggerEvent::Completed, this, &AGearPawn::HandleStandardFireEnded);
		}
		if (FireAdvAction)   EIC->BindAction(FireAdvAction,   ETriggerEvent::Started,   this, &AGearPawn::HandleAdvancedFire);

		if (AcePC)
		{
			if (AcePC->RuntimeTapLeft)            EIC->BindAction(AcePC->RuntimeTapLeft,            ETriggerEvent::Started, this, &AGearPawn::HandleTapLeft);
			if (AcePC->RuntimeTapRight)           EIC->BindAction(AcePC->RuntimeTapRight,           ETriggerEvent::Started, this, &AGearPawn::HandleTapRight);
			if (AcePC->RuntimeCycleTarget)        EIC->BindAction(AcePC->RuntimeCycleTarget,        ETriggerEvent::Started, this, &AGearPawn::HandleCycleTarget);

			if (AcePC->RuntimeSelectBGear)        EIC->BindAction(AcePC->RuntimeSelectBGear,        ETriggerEvent::Started, this, &AGearPawn::HandleSelectBGear);
			if (AcePC->RuntimeSelectIGear)        EIC->BindAction(AcePC->RuntimeSelectIGear,        ETriggerEvent::Started, this, &AGearPawn::HandleSelectIGear);
			if (AcePC->RuntimeSelectAGear)        EIC->BindAction(AcePC->RuntimeSelectAGear,        ETriggerEvent::Started, this, &AGearPawn::HandleSelectAGear);
			if (AcePC->RuntimeSelectMGear)        EIC->BindAction(AcePC->RuntimeSelectMGear,        ETriggerEvent::Started, this, &AGearPawn::HandleSelectMGear);
			if (AcePC->RuntimeSkillF1)            EIC->BindAction(AcePC->RuntimeSkillF1,            ETriggerEvent::Started, this, &AGearPawn::HandleSkillF1);
			if (AcePC->RuntimeSkillF2)            EIC->BindAction(AcePC->RuntimeSkillF2,            ETriggerEvent::Started, this, &AGearPawn::HandleSkillF2);
			if (AcePC->RuntimeSkillF3)            EIC->BindAction(AcePC->RuntimeSkillF3,            ETriggerEvent::Started, this, &AGearPawn::HandleSkillF3);
			if (AcePC->RuntimeToggleTelemetry)    EIC->BindAction(AcePC->RuntimeToggleTelemetry,    ETriggerEvent::Started, this, &AGearPawn::HandleToggleTelemetry);
			if (AcePC->RuntimeEnchantStandard)    EIC->BindAction(AcePC->RuntimeEnchantStandard,    ETriggerEvent::Started, this, &AGearPawn::HandleEnchantStandard);
			if (AcePC->RuntimeEnchantAdvanced)    EIC->BindAction(AcePC->RuntimeEnchantAdvanced,    ETriggerEvent::Started, this, &AGearPawn::HandleEnchantAdvanced);
			if (AcePC->RuntimeEnchantArmor)       EIC->BindAction(AcePC->RuntimeEnchantArmor,       ETriggerEvent::Started, this, &AGearPawn::HandleEnchantArmor);
			if (AcePC->RuntimeGambleWeapon)       EIC->BindAction(AcePC->RuntimeGambleWeapon,       ETriggerEvent::Started, this, &AGearPawn::HandleGambleWeapon);
			if (AcePC->RuntimeStressTestWave)     EIC->BindAction(AcePC->RuntimeStressTestWave,     ETriggerEvent::Started, this, &AGearPawn::HandleStressTestWave);

			if (AcePC->RuntimeToggleCamera)       EIC->BindAction(AcePC->RuntimeToggleCamera,       ETriggerEvent::Started, this, &AGearPawn::HandleToggleCamera);
			if (AcePC->RuntimeSpawnAIWave)        EIC->BindAction(AcePC->RuntimeSpawnAIWave,        ETriggerEvent::Started, this, &AGearPawn::HandleSpawnAIWave);
			if (AcePC->RuntimeToggleLanding)      EIC->BindAction(AcePC->RuntimeToggleLanding,      ETriggerEvent::Started, this, &AGearPawn::HandleToggleLanding);
			if (AcePC->RuntimeToggleStats)        EIC->BindAction(AcePC->RuntimeToggleStats,        ETriggerEvent::Started, this, &AGearPawn::HandleToggleStats);
			if (AcePC->RuntimeToggleHangar)       EIC->BindAction(AcePC->RuntimeToggleHangar,       ETriggerEvent::Started, this, &AGearPawn::HandleToggleHangar);
			if (AcePC->RuntimeStartMothershipWar) EIC->BindAction(AcePC->RuntimeStartMothershipWar, ETriggerEvent::Started, this, &AGearPawn::HandleStartMothershipWar);
			if (AcePC->RuntimeCycleFormation)     EIC->BindAction(AcePC->RuntimeCycleFormation,     ETriggerEvent::Started, this, &AGearPawn::HandleCycleFormation);
			if (AcePC->RuntimeBuySupplyBundle)    EIC->BindAction(AcePC->RuntimeBuySupplyBundle,    ETriggerEvent::Started, this, &AGearPawn::HandleBuySupplyBundle);

			if (AcePC->RuntimeUseShieldKit)       EIC->BindAction(AcePC->RuntimeUseShieldKit,       ETriggerEvent::Started, this, &AGearPawn::HandleUseShieldKit);
			if (AcePC->RuntimeUseEnergyKit)       EIC->BindAction(AcePC->RuntimeUseEnergyKit,       ETriggerEvent::Started, this, &AGearPawn::HandleUseEnergyKit);
			if (AcePC->RuntimeUseSPKit)           EIC->BindAction(AcePC->RuntimeUseSPKit,           ETriggerEvent::Started, this, &AGearPawn::HandleUseSPKit);

			if (AcePC->RuntimeStatAttack)         EIC->BindAction(AcePC->RuntimeStatAttack,         ETriggerEvent::Started, this, &AGearPawn::HandleAllocAttack);
			if (AcePC->RuntimeStatDefense)        EIC->BindAction(AcePC->RuntimeStatDefense,        ETriggerEvent::Started, this, &AGearPawn::HandleAllocDefense);
			if (AcePC->RuntimeStatFuel)           EIC->BindAction(AcePC->RuntimeStatFuel,           ETriggerEvent::Started, this, &AGearPawn::HandleAllocFuel);
			if (AcePC->RuntimeStatSpirit)         EIC->BindAction(AcePC->RuntimeStatSpirit,         ETriggerEvent::Started, this, &AGearPawn::HandleAllocSpirit);
			if (AcePC->RuntimeStatAgility)        EIC->BindAction(AcePC->RuntimeStatAgility,        ETriggerEvent::Started, this, &AGearPawn::HandleAllocAgility);
			if (AcePC->RuntimeStatShield)         EIC->BindAction(AcePC->RuntimeStatShield,         ETriggerEvent::Started, this, &AGearPawn::HandleAllocShield);
		}
	}
}

void AGearPawn::AwardCombatRewards(int32 XPAmount, int32 SPIAmount, bool bCountAsKill)
{
	if (!HasAuthority())
	{
		return;
	}

	Progression.CurrentXP += XPAmount;
	Progression.SPI += SPIAmount;
	if (bCountAsKill)
	{
		++Progression.Kills;
	}

	ClientNotifyCombatEvent(
		FString::Printf(TEXT("+%d XP  |  +%d SPI"), XPAmount, SPIAmount),
		FLinearColor(1.f, 0.88f, 0.25f, 1.f)
	);

	bool bLeveledUp = false;
	while (Progression.CurrentXP >= Progression.XPToNextLevel)
	{
		Progression.CurrentXP -= Progression.XPToNextLevel;
		++Progression.Level;
		Progression.UnspentStatPoints += 3;
		Progression.XPToNextLevel = FMath::RoundToInt(Progression.XPToNextLevel * 1.35f);
		bLeveledUp = true;
	}

	if (bLeveledUp)
	{
		CurrentEnergy = GetEffectiveMaxEnergy();
		CurrentShield = GetEffectiveMaxShield();
		CurrentSP = GetEffectiveMaxSP();

		ClientNotifyCombatEvent(
			FString::Printf(TEXT("LEVEL UP! Now Lv.%d (+3 Stat Points — press [K])"), Progression.Level),
			FLinearColor(0.3f, 1.f, 0.45f, 1.f)
		);
	}

	SavePilotProfile();
}

void AGearPawn::ReceiveSupportRepair(float ShieldAmount, float EnergyAmount, float BuffDurationSec)
{
	if (!HasAuthority() || bIsDead)
	{
		return;
	}

	CurrentShield = FMath::Min(GetEffectiveMaxShield(), CurrentShield + ShieldAmount);
	CurrentEnergy = FMath::Min(GetEffectiveMaxEnergy(), CurrentEnergy + EnergyAmount);
	SupportBuffRemaining = FMath::Max(SupportBuffRemaining, BuffDurationSec);
}

void AGearPawn::ReceiveBaseDockRepair(float ShieldAmount, float EnergyAmount, float SPAmount, float BoostAmount)
{
	if (!HasAuthority() || bIsDead)
	{
		return;
	}

	CurrentShield = FMath::Min(GetEffectiveMaxShield(), CurrentShield + ShieldAmount);
	CurrentEnergy = FMath::Min(GetEffectiveMaxEnergy(), CurrentEnergy + EnergyAmount);
	CurrentSP = FMath::Min(GetEffectiveMaxSP(), CurrentSP + SPAmount);
	if (FlightMovement && BoostAmount > 0.f)
	{
		FlightMovement->RefillBoost(BoostAmount);
	}
}

void AGearPawn::ClientNotifyCombatEvent_Implementation(const FString& Message, FLinearColor Color)
{
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController()))
	{
		AcePC->PushHudNotice(Message, Color);
	}
}

void AGearPawn::ServerSelectGearType_Implementation(EGearType NewType)
{
	if (!bIsDead)
	{
		ApplyGearPreset(NewType, true);
		SavePilotProfile();
		ClientNotifyCombatEvent(
			FString::Printf(TEXT("Switched to %s"), *AceGearPresets::GetGearShortName(NewType)),
			FLinearColor(0.4f, 0.9f, 1.f, 1.f)
		);
	}
}

void AGearPawn::ServerAllocateStat_Implementation(EAceStatType StatType)
{
	if (Progression.UnspentStatPoints <= 0)
	{
		return;
	}

	--Progression.UnspentStatPoints;
	FString StatLabel;

	switch (StatType)
	{
	case EAceStatType::Attack:  ++Progression.Attack;  StatLabel = TEXT("ATTACK");  break;
	case EAceStatType::Defense: ++Progression.Defense; StatLabel = TEXT("DEFENSE"); break;
	case EAceStatType::Fuel:    ++Progression.Fuel;    StatLabel = TEXT("FUEL");    break;
	case EAceStatType::Spirit:  ++Progression.Spirit;  StatLabel = TEXT("SPIRIT");  break;
	case EAceStatType::Agility: ++Progression.Agility; StatLabel = TEXT("AGILITY"); break;
	case EAceStatType::Shield:  ++Progression.Shield;  StatLabel = TEXT("SHIELD");  break;
	}

	ApplyProgressionBonuses();
	SavePilotProfile();
	ClientNotifyCombatEvent(
		FString::Printf(TEXT("+1 %s allocated (%d pts left)"), *StatLabel, Progression.UnspentStatPoints),
		FLinearColor(0.55f, 1.f, 0.65f, 1.f)
	);
}

void AGearPawn::ServerCycleFormation_Implementation()
{
	const uint8 NextVal = (static_cast<uint8>(ActiveFormation) + 1) % 5;
	ActiveFormation = static_cast<EAceFormationType>(NextVal);
	ApplyFormationBonuses();

	if (UWorld* World = GetWorld())
	{
		const float ShareRadiusSq = FMath::Square(18000.f);
		for (TActorIterator<AGearPawn> It(World); It; ++It)
		{
			AGearPawn* Ally = *It;
			if (IsValid(Ally) && Ally != this && !Ally->IsDead() && Ally->GetFaction() == Faction)
			{
				if (FVector::DistSquared(GetActorLocation(), Ally->GetActorLocation()) <= ShareRadiusSq)
				{
					Ally->ActiveFormation = ActiveFormation;
					Ally->ApplyFormationBonuses();
				}
			}
		}
	}

	ClientNotifyCombatEvent(
		FString::Printf(TEXT("FORMATION: %s"), *AceEquipmentHelpers::GetFormationName(ActiveFormation)),
		FLinearColor(0.45f, 0.9f, 1.f, 1.f)
	);
}

void AGearPawn::ServerEnchantSlot_Implementation(int32 SlotIndex)
{
	if (EquipmentComponent) EquipmentComponent->TryEnchantSlot(SlotIndex);
}

void AGearPawn::ServerGambleWeapon_Implementation()
{
	if (EquipmentComponent)
	{
		EquipmentComponent->TryGambleWeapon(bGambleToggleAdvanced);
		bGambleToggleAdvanced = !bGambleToggleAdvanced;
	}
}

void AGearPawn::ServerBuySupplyBundle_Implementation()
{
	if (EquipmentComponent) EquipmentComponent->TryBuySupplyBundle();
}

void AGearPawn::ServerUseRepairKit_Implementation(int32 KitType)
{
	if (EquipmentComponent) EquipmentComponent->TryUseRepairKit(KitType);
}

void AGearPawn::ServerToggleLanding_Implementation()
{
	if (bIsDead)
	{
		return;
	}

	if (bIsLanded)
	{
		bIsLanded = false;
		if (FlightMovement) FlightMovement->SetLanded(false);
		ClientNotifyCombatEvent(TEXT("TAKEOFF — Weapons & Thrusters Online!"), FLinearColor(0.35f, 0.9f, 1.f, 1.f));
	}
	else if (IsNearFriendlyLandingPad())
	{
		bIsLanded = true;
		bInSiegeMode = false;
		if (FlightMovement)
		{
			FlightMovement->SetSiegeMode(false);
			FlightMovement->SetLanded(true);
		}
		if (WeaponComponent) WeaponComponent->SetStandardFireActive(false);
		ClientNotifyCombatEvent(TEXT("LANDED ON SAFE BASE — Rapid Repairing Shield/Energy/SP..."), FLinearColor(0.3f, 1.f, 0.55f, 1.f));
	}
	else
	{
		ClientNotifyCombatEvent(TEXT("Fly near your Nation Safe Base [H] to Land!"), FLinearColor(1.f, 0.65f, 0.25f, 1.f));
	}
}

void AGearPawn::ServerUseSkill_Implementation(int32 SkillSlot)
{
	if (bIsDead || bIsLanded)
	{
		return;
	}

	if (SkillSlot == 1)
	{
		switch (AceGearPresets::GetSignatureSkill(GearType))
		{
		case EGearSkillType::AirBombing:
			if (CurrentSP >= 90.f && WeaponComponent)
			{
				CurrentSP -= 90.f;
				WeaponComponent->FireAirBombingSalvo();
				ClientNotifyCombatEvent(TEXT("AIR BOMBING CARPET LAUNCHED!"), FLinearColor(1.f, 0.45f, 0.15f, 1.f));
			}
			break;

		case EGearSkillType::Frenzy:
			if (CurrentSP >= 80.f)
			{
				CurrentSP -= 80.f;
				bFrenzyActive = true;
				FrenzyTimeRemaining = 8.0f;
				if (FlightMovement) FlightMovement->RefillBoost(75.f);
				UpdateSkillBuffs();
				ClientNotifyCombatEvent(TEXT("FRENZY ACTIVATED! Rapid Bawoo Missile Storm!"), FLinearColor(1.f, 0.35f, 0.35f, 1.f));
			}
			break;

		case EGearSkillType::SiegeMode:
			bInSiegeMode = !bInSiegeMode;
			if (FlightMovement) FlightMovement->SetSiegeMode(bInSiegeMode);
			UpdateSkillBuffs();
			ClientNotifyCombatEvent(bInSiegeMode ? TEXT("A-GEAR SIEGE MODE — Sniper Turret Zoom Engaged!") : TEXT("SIEGE MODE DISENGAGED"), FLinearColor(1.f, 0.78f, 0.2f, 1.f));
			break;

		case EGearSkillType::RepairField:
			if (CurrentSP >= 95.f && GetWorld())
			{
				CurrentSP -= 95.f;
				const float RepairRadiusSq = FMath::Square(18000.f);
				for (TActorIterator<AGearPawn> It(GetWorld()); It; ++It)
				{
					AGearPawn* Ally = *It;
					if (IsValid(Ally) && !Ally->IsDead() && Ally->GetFaction() == Faction)
					{
						if (FVector::DistSquared(GetActorLocation(), Ally->GetActorLocation()) <= RepairRadiusSq)
						{
							Ally->ReceiveSupportRepair(600.f, 400.f, 15.f);
						}
					}
				}
				ClientNotifyCombatEvent(TEXT("M-GEAR REPAIR + DEFENSE/EVADE BUFF (15s)!"), FLinearColor(0.25f, 1.f, 0.65f, 1.f));
			}
			break;

		default:
			break;
		}
	}
	else if (SkillSlot == 2)
	{
		if (CurrentSP >= 50.f && FlightMovement)
		{
			CurrentSP -= 50.f;
			FlightMovement->RefillBoost(CombatStats.MaxBoostEnergy + Progression.GetBoostBonus());
			ClientNotifyCombatEvent(TEXT("BOOST OVERDRIVE!"), FLinearColor(1.f, 0.75f, 0.2f, 1.f));
		}
	}
	else if (SkillSlot == 3)
	{
		if (CurrentSP >= 75.f)
		{
			CurrentSP -= 75.f;
			const float MaxShield = GetEffectiveMaxShield();
			CurrentShield = FMath::Min(MaxShield, CurrentShield + MaxShield * 0.4f);
			ClientNotifyCombatEvent(TEXT("EMERGENCY SHIELD RECHARGE!"), FLinearColor(0.25f, 0.75f, 1.f, 1.f));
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

void AGearPawn::ServerRequestStressTestWave_Implementation()
{
	if (AAceGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAceGameMode>() : nullptr)
	{
		GM->SpawnAISquadron(GetActorLocation(), 10);
	}
}

void AGearPawn::ServerRequestMothershipWar_Implementation()
{
	if (AAceGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAceGameMode>() : nullptr)
	{
		GM->StartMothershipWar(GetActorLocation());
	}
}

float AGearPawn::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDead || DamageAmount <= 0.f || IsInSafeZone())
	{
		return 0.f;
	}

	AGearPawn* AttackerGear = Cast<AGearPawn>(DamageCauser);
	if (AttackerGear && AttackerGear->GetFaction() != EFactionType::Neutral && AttackerGear->GetFaction() == Faction)
	{
		return 0.f;
	}

	// Iconic AceOnline Agility + Star Formation + M-Gear Buff Evasion Roll
	const float StarEvadeBonus = (ActiveFormation == EAceFormationType::Star) ? 0.10f : 0.f;
	const float MGearEvadeBonus = (SupportBuffRemaining > 0.f) ? 0.10f : 0.f;
	const float EvadeChance = FMath::Clamp(Progression.GetEvasionChance() + StarEvadeBonus + MGearEvadeBonus, 0.f, 0.60f);

	if (FMath::FRand() < EvadeChance)
	{
		ClientNotifyCombatEvent(TEXT("EVADE!"), FLinearColor(0.35f, 0.95f, 1.f, 1.f));
		if (AttackerGear)
		{
			AttackerGear->ClientSpawnFloatingDamage(GetActorLocation() + FVector(0.f, 0.f, 140.f), 0, EAceHitFlag::Evaded);
		}
		return 0.f;
	}

	// Authentic AceOnline Critical Hit Roll (16% base -> 1.75x damage!)
	const bool bIsCrit = (FMath::FRand() < 0.16f);
	const float RolledDamage = bIsCrit ? (DamageAmount * 1.75f) : DamageAmount;

	// Defense stat + Diamond Formation + M-Gear Buff mitigation
	const float DiamondDefBonus = (ActiveFormation == EAceFormationType::Diamond) ? 0.18f : 0.f;
	const float MGearDefBonus   = (SupportBuffRemaining > 0.f) ? 0.15f : 0.f;
	const float TotalMitigation = FMath::Clamp(Progression.GetDefenseMitigation() + DiamondDefBonus + MGearDefBonus, 0.f, 0.75f);
	const float MitigatedDamage = RolledDamage * (1.0f - TotalMitigation);

	TimeSinceLastHit = 0.f;
	const bool bHitShieldPrimarily = (CurrentShield > 0.f);
	float RemainingDamage = MitigatedDamage;

	if (CurrentShield > 0.f)
	{
		const float ShieldAbsorbed = FMath::Min(CurrentShield, RemainingDamage);
		CurrentShield -= ShieldAbsorbed;
		RemainingDamage -= ShieldAbsorbed;
	}

	// Floating 3D AceOnline damage popup on attacker HUD!
	if (AttackerGear)
	{
		const EAceHitFlag Flag = bIsCrit ? EAceHitFlag::Critical : (bHitShieldPrimarily ? EAceHitFlag::ShieldHit : EAceHitFlag::EnergyHit);
		AttackerGear->ClientSpawnFloatingDamage(GetActorLocation() + FVector(0.f, 0.f, 140.f), FMath::RoundToInt(MitigatedDamage), Flag);
	}

	if (RemainingDamage > 0.f)
	{
		CurrentEnergy = FMath::Max(0.f, CurrentEnergy - RemainingDamage);
		if (CurrentEnergy <= 0.f)
		{
			bIsDead = true;
			++Progression.Deaths;
			OnRep_IsDead();

			if (AAceGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAceGameMode>() : nullptr)
			{
				GM->NotifyGearDestroyed(this, EventInstigator);
			}
		}
	}

	return MitigatedDamage;
}

void AGearPawn::OnRep_IsDead()
{
	if (bIsDead)
	{
		if (UWorld* World = GetWorld())
		{
			if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
			{
				ExpPool->SpawnExplosion(GetActorLocation(), 8.5f, 0.8f, FLinearColor(3.0f, 0.65f, 0.12f, 1.f));
			}
		}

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

void AGearPawn::HandleRoll(const FInputActionValue& Value) { InputRoll = Value.Get<float>(); }
void AGearPawn::HandleThrottle(const FInputActionValue& Value) { InputThrottle = Value.Get<float>(); }
void AGearPawn::HandleBoostStarted() { bInputBoost = true; }
void AGearPawn::HandleBoostEnded() { bInputBoost = false; }
void AGearPawn::HandleBarrelRollLeft() { if (FlightMovement) FlightMovement->RequestBarrelRoll(-1); }
void AGearPawn::HandleBarrelRollRight() { if (FlightMovement) FlightMovement->RequestBarrelRoll(1); }

void AGearPawn::HandleTapLeft()
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastTapLeftTime <= 0.28f)
	{
		HandleBarrelRollLeft();
		LastTapLeftTime = -10.f;
	}
	else
	{
		LastTapLeftTime = Now;
	}
}

void AGearPawn::HandleTapRight()
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastTapRightTime <= 0.28f)
	{
		HandleBarrelRollRight();
		LastTapRightTime = -10.f;
	}
	else
	{
		LastTapRightTime = Now;
	}
}

void AGearPawn::HandleCycleTarget()
{
	if (WeaponComponent) WeaponComponent->CycleNextTarget();
}

void AGearPawn::HandleStandardFireStarted() { if (WeaponComponent) WeaponComponent->SetStandardFireActive(true); }
void AGearPawn::HandleStandardFireEnded() { if (WeaponComponent) WeaponComponent->SetStandardFireActive(false); }
void AGearPawn::HandleAdvancedFire() { if (WeaponComponent) WeaponComponent->FireAdvancedWeapon(); }

void AGearPawn::HandleSelectBGear() { ServerSelectGearType(EGearType::BGear); }
void AGearPawn::HandleSelectIGear() { ServerSelectGearType(EGearType::IGear); }
void AGearPawn::HandleSelectAGear() { ServerSelectGearType(EGearType::AGear); }
void AGearPawn::HandleSelectMGear() { ServerSelectGearType(EGearType::MGear); }
void AGearPawn::HandleSkillF1() { ServerUseSkill(1); }
void AGearPawn::HandleSkillF2() { ServerUseSkill(2); }
void AGearPawn::HandleSkillF3() { ServerUseSkill(3); }
void AGearPawn::HandleSpawnAIWave() { ServerRequestSpawnAIWave(); }
void AGearPawn::HandleStressTestWave() { ServerRequestStressTestWave(); }
void AGearPawn::HandleToggleLanding() { ServerToggleLanding(); }
void AGearPawn::HandleStartMothershipWar() { ServerRequestMothershipWar(); }
void AGearPawn::HandleCycleFormation() { ServerCycleFormation(); }

void AGearPawn::HandleEnchantStandard() { ServerEnchantSlot(0); }
void AGearPawn::HandleEnchantAdvanced() { ServerEnchantSlot(1); }
void AGearPawn::HandleEnchantArmor()    { ServerEnchantSlot(2); }
void AGearPawn::HandleGambleWeapon()    { ServerGambleWeapon(); }
void AGearPawn::HandleBuySupplyBundle() { ServerBuySupplyBundle(); }
void AGearPawn::HandleUseShieldKit()    { ServerUseRepairKit(0); }
void AGearPawn::HandleUseEnergyKit()    { ServerUseRepairKit(1); }
void AGearPawn::HandleUseSPKit()        { ServerUseRepairKit(2); }

void AGearPawn::HandleToggleStats()
{
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController())) AcePC->ToggleStatPanel();
}

void AGearPawn::HandleToggleHangar()
{
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController())) AcePC->ToggleHangarPanel();
}

void AGearPawn::HandleToggleTelemetry()
{
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetController())) AcePC->ToggleTelemetryPanel();
}

void AGearPawn::HandleAllocAttack()  { ServerAllocateStat(EAceStatType::Attack);  }
void AGearPawn::HandleAllocDefense() { ServerAllocateStat(EAceStatType::Defense); }
void AGearPawn::HandleAllocFuel()    { ServerAllocateStat(EAceStatType::Fuel);    }
void AGearPawn::HandleAllocSpirit()  { ServerAllocateStat(EAceStatType::Spirit);  }
void AGearPawn::HandleAllocAgility() { ServerAllocateStat(EAceStatType::Agility); }
void AGearPawn::HandleAllocShield()  { ServerAllocateStat(EAceStatType::Shield);  }

void AGearPawn::HandleToggleCamera()
{
	bFirstPersonCamera = !bFirstPersonCamera;
	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = bFirstPersonCamera ? 0.f : 580.f;
		CameraBoom->SocketOffset = bFirstPersonCamera ? FVector(95.f, 0.f, 25.f) : FVector(0.f, 0.f, 115.f);
	}

	auto SetPartHidden = [this](UStaticMeshComponent* Comp)
	{
		if (Comp) Comp->SetOwnerNoSee(bFirstPersonCamera);
	};
	SetPartHidden(ChassisMesh);
	SetPartHidden(LeftWingMesh);
	SetPartHidden(RightWingMesh);
	SetPartHidden(CockpitMesh);
	SetPartHidden(TailFinMesh);
	SetPartHidden(LeftThrusterMesh);
	SetPartHidden(RightThrusterMesh);
}
