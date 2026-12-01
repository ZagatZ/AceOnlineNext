#include "Movement/GearFlightMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

UGearFlightMovementComponent::UGearFlightMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UGearFlightMovementComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentSpeed = FMath::Max(FlightParams.MinSpeed, FlightParams.MaxNormalSpeed * 0.45f);
	BoostEnergy = MaxBoostEnergy;
}

void UGearFlightMovementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UGearFlightMovementComponent, ServerFlightState, COND_None);
}

void UGearFlightMovementComponent::ApplyFlightParams(const FGearFlightParams& InParams, float InMaxBoostEnergy)
{
	FlightParams = InParams;
	BaseMaxBoostEnergy = FMath::Max(1.f, InMaxBoostEnergy);
	MaxBoostEnergy = FMath::Max(BaseMaxBoostEnergy, MaxBoostEnergy);
	BoostEnergy = FMath::Clamp(BoostEnergy, 0.f, MaxBoostEnergy);
	CurrentSpeed = FMath::Clamp(CurrentSpeed, FlightParams.bCanReverseFlight ? -FlightParams.MinSpeed : FlightParams.MinSpeed, FlightParams.BoostSpeed);
}

void UGearFlightMovementComponent::SetStatBonuses(float InTurnRateMultiplier, float InExtraMaxBoost)
{
	StatTurnMultiplier = FMath::Clamp(InTurnRateMultiplier, 0.5f, 2.5f);
	MaxBoostEnergy = BaseMaxBoostEnergy + FMath::Max(0.f, InExtraMaxBoost);
	BoostEnergy = FMath::Clamp(BoostEnergy, 0.f, MaxBoostEnergy);
}

void UGearFlightMovementComponent::SetFlightInput(float Pitch, float Yaw, float Roll, float Throttle, bool bBoost)
{
	PendingPitch = FMath::Clamp(Pitch, -1.f, 1.f);
	PendingYaw = FMath::Clamp(Yaw, -1.f, 1.f);
	PendingRoll = FMath::Clamp(Roll, -1.f, 1.f);
	PendingThrottle = FMath::Clamp(Throttle, -1.f, 1.f);
	bPendingBoost = bBoost;
}

void UGearFlightMovementComponent::RequestBarrelRoll(int32 Direction)
{
	if (Direction < 0)
	{
		bPendingRollLeft = true;
	}
	else if (Direction > 0)
	{
		bPendingRollRight = true;
	}
}

void UGearFlightMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!PawnOwner || !UpdatedComponent || ShouldSkipUpdate(DeltaTime))
	{
		return;
	}

	const ENetRole LocalRole = PawnOwner->GetLocalRole();

	if (LocalRole == ROLE_AutonomousProxy)
	{
		// Build input frame for this tick
		FGearFlightInput InputFrame;
		InputFrame.Pitch = PendingPitch;
		InputFrame.Yaw = PendingYaw;
		InputFrame.Roll = PendingRoll;
		InputFrame.Throttle = PendingThrottle;
		InputFrame.bBoost = bPendingBoost;
		InputFrame.bBarrelRollLeft = bPendingRollLeft;
		InputFrame.bBarrelRollRight = bPendingRollRight;
		InputFrame.bSiegeMode = bPendingSiegeMode;
		InputFrame.bLanded = bPendingLanded;
		InputFrame.DeltaTime = FMath::Clamp(DeltaTime, 0.001f, 0.1f);
		InputFrame.SequenceNumber = NextSequenceNumber++;

		bPendingRollLeft = false;
		bPendingRollRight = false;

		// Predict locally for zero-latency feel
		SimulateStep(InputFrame);

		// Store for reconciliation (cap buffer to avoid unbounded growth)
		if (UnacknowledgedInputs.Num() > 64)
		{
			UnacknowledgedInputs.RemoveAt(0);
		}
		UnacknowledgedInputs.Add(InputFrame);

		// Send unreliable input packet to server
		ServerSendFlightInput(InputFrame);
	}
	else if (LocalRole == ROLE_Authority && (PawnOwner->IsLocallyControlled() || !PawnOwner->IsPlayerControlled()))
	{
		// Listen-server host, standalone PIE, OR server-side AI Gear
		FGearFlightInput InputFrame;
		InputFrame.Pitch = PendingPitch;
		InputFrame.Yaw = PendingYaw;
		InputFrame.Roll = PendingRoll;
		InputFrame.Throttle = PendingThrottle;
		InputFrame.bBoost = bPendingBoost;
		InputFrame.bBarrelRollLeft = bPendingRollLeft;
		InputFrame.bBarrelRollRight = bPendingRollRight;
		InputFrame.bSiegeMode = bPendingSiegeMode;
		InputFrame.bLanded = bPendingLanded;
		InputFrame.DeltaTime = FMath::Clamp(DeltaTime, 0.001f, 0.1f);
		InputFrame.SequenceNumber = NextSequenceNumber++;

		bPendingRollLeft = false;
		bPendingRollRight = false;

		SimulateStep(InputFrame);

		ServerFlightState.Location = UpdatedComponent->GetComponentLocation();
		ServerFlightState.Velocity = Velocity;
		ServerFlightState.Rotation = UpdatedComponent->GetComponentRotation();
		ServerFlightState.bIsBoosting = bIsBoosting;
		ServerFlightState.bIsRolling = bIsRolling;
		ServerFlightState.bInSiegeMode = bInSiegeMode;
		ServerFlightState.bIsLanded = bIsLanded;
		ServerFlightState.SequenceNumber = InputFrame.SequenceNumber;
	}
	else if (LocalRole == ROLE_SimulatedProxy)
	{
		InterpolateSimulatedProxy(DeltaTime);
	}
}

void UGearFlightMovementComponent::ServerSendFlightInput_Implementation(const FGearFlightInput& Input)
{
	if (!PawnOwner || !UpdatedComponent)
	{
		return;
	}

	// Sanitize client input on server
	FGearFlightInput Sanitized = Input;
	Sanitized.Pitch = FMath::Clamp(Input.Pitch, -1.f, 1.f);
	Sanitized.Yaw = FMath::Clamp(Input.Yaw, -1.f, 1.f);
	Sanitized.Roll = FMath::Clamp(Input.Roll, -1.f, 1.f);
	Sanitized.Throttle = FMath::Clamp(Input.Throttle, -1.f, 1.f);
	Sanitized.DeltaTime = FMath::Clamp(Input.DeltaTime, 0.001f, 0.1f);

	SimulateStep(Sanitized);

	ServerFlightState.Location = UpdatedComponent->GetComponentLocation();
	ServerFlightState.Velocity = Velocity;
	ServerFlightState.Rotation = UpdatedComponent->GetComponentRotation();
	ServerFlightState.bIsBoosting = bIsBoosting;
	ServerFlightState.bIsRolling = bIsRolling;
	ServerFlightState.bInSiegeMode = bInSiegeMode;
	ServerFlightState.bIsLanded = bIsLanded;
	ServerFlightState.SequenceNumber = Sanitized.SequenceNumber;
}

void UGearFlightMovementComponent::SimulateStep(const FGearFlightInput& Input)
{
	const float Dt = Input.DeltaTime;
	bIsLanded = Input.bLanded;
	bInSiegeMode = !bIsLanded && Input.bSiegeMode && FlightParams.bCanHover;

	if (bIsLanded)
	{
		// Docked on Nation Landing Pad: parked level with zero thrust & rapid boost recovery
		bIsBoosting = false;
		bIsRolling = false;
		CurrentSpeed = 0.f;
		Velocity = FVector::ZeroVector;
		BoostEnergy = FMath::Min(MaxBoostEnergy, BoostEnergy + FlightParams.BoostRegenRate * 3.f * Dt);

		FRotator LevelRot = UpdatedComponent->GetComponentRotation();
		LevelRot.Pitch = FMath::FInterpTo(LevelRot.Pitch, 0.f, Dt, 6.f);
		LevelRot.Roll = FMath::FInterpTo(LevelRot.Roll, 0.f, Dt, 6.f);
		FHitResult Hit;
		SafeMoveUpdatedComponent(FVector::ZeroVector, LevelRot.Quaternion(), true, Hit);
		return;
	}

	// Initialize stable AceOnline yaw/pitch from current actor facing once
	if (!bAnglesInitialized && UpdatedComponent)
	{
		const FRotator InitRot = UpdatedComponent->GetComponentRotation();
		FlightYaw = InitRot.Yaw;
		FlightPitch = FMath::Clamp(InitRot.Pitch, -78.f, 78.f);
		VisualBankRoll = 0.f;
		bAnglesInitialized = true;
	}

	// Cooldowns & evasive barrel roll handling
	if (RollCooldownRemaining > 0.f)
	{
		RollCooldownRemaining = FMath::Max(0.f, RollCooldownRemaining - Dt);
	}

	if (!bInSiegeMode && !bIsRolling && RollCooldownRemaining <= 0.f)
	{
		if (Input.bBarrelRollLeft)
		{
			bIsRolling = true;
			ActiveRollDirection = -1;
			RollTimeRemaining = 0.42f;
			BarrelRollSpinDeg = 0.f;
			RollCooldownRemaining = FlightParams.BarrelRollCooldown;
		}
		else if (Input.bBarrelRollRight)
		{
			bIsRolling = true;
			ActiveRollDirection = 1;
			RollTimeRemaining = 0.42f;
			BarrelRollSpinDeg = 0.f;
			RollCooldownRemaining = FlightParams.BarrelRollCooldown;
		}
	}

	if (bIsRolling)
	{
		RollTimeRemaining -= Dt;
		BarrelRollSpinDeg += ActiveRollDirection * (360.f / 0.42f) * Dt;
		if (RollTimeRemaining <= 0.f)
		{
			bIsRolling = false;
			ActiveRollDirection = 0;
			BarrelRollSpinDeg = 0.f;
		}
	}

	// Boost energy management
	bIsBoosting = !bInSiegeMode && Input.bBoost && BoostEnergy > 1.f;
	if (bIsBoosting)
	{
		BoostEnergy = FMath::Max(0.f, BoostEnergy - FlightParams.BoostDrainRate * Dt);
	}
	else
	{
		BoostEnergy = FMath::Min(MaxBoostEnergy, BoostEnergy + FlightParams.BoostRegenRate * Dt);
	}

	// Authentic AceOnline Horizon-Stabilized Arcade Flight:
	// - Mouse X / A&D steer yaw smoothly while banking wings naturally
	// - Mouse Y pitches nose cleanly between -78 and +78 deg (never disorienting inverted flip)
	// - Wings automatically level back to horizon when flying straight!
	const float TurnBoost = (bInSiegeMode ? 1.45f : 1.0f) * StatTurnMultiplier;
	const float CombinedYawInput = FMath::Clamp(Input.Yaw + Input.Roll * 0.55f, -1.25f, 1.25f);

	FlightYaw = FRotator::NormalizeAxis(FlightYaw + CombinedYawInput * FlightParams.YawRate * TurnBoost * Dt);
	FlightPitch = FMath::Clamp(FlightPitch + Input.Pitch * FlightParams.PitchRate * TurnBoost * Dt, -78.f, 78.f);

	const float DesiredBank = bInSiegeMode ? 0.f : FMath::Clamp(CombinedYawInput * 48.f + Input.Roll * 28.f, -68.f, 68.f);
	VisualBankRoll = FMath::FInterpTo(VisualBankRoll, DesiredBank, Dt, 7.5f);

	const float FinalRoll = bIsRolling ? FRotator::NormalizeAxis(VisualBankRoll + BarrelRollSpinDeg) : VisualBankRoll;
	const FRotator NewRot(FlightPitch, FlightYaw, FinalRoll);
	const FQuat NewQuat = NewRot.Quaternion();

	if (bInSiegeMode)
	{
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, 0.f, Dt, FlightParams.Deceleration * 2.5f);
		Velocity = FVector::ZeroVector;
		FHitResult Hit;
		SafeMoveUpdatedComponent(FVector::ZeroVector, NewQuat, true, Hit);
		return;
	}

	// Linear speed & throttle
	const float MinAllowedSpeed = FlightParams.bCanReverseFlight ? -FlightParams.MinSpeed : (FlightParams.bCanHover ? 0.f : FlightParams.MinSpeed);
	const float EffectiveNormalMax = FlightParams.MaxNormalSpeed * FormationSpeedMult;
	const float EffectiveBoostSpeed = FlightParams.BoostSpeed * FormationSpeedMult;
	const float MaxAllowedSpeed = bIsBoosting ? EffectiveBoostSpeed : EffectiveNormalMax;

	if (bIsBoosting)
	{
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, EffectiveBoostSpeed, Dt, FlightParams.Acceleration * 2.1f);
	}
	else if (Input.Throttle > 0.05f)
	{
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, MaxAllowedSpeed, Dt, FlightParams.Acceleration * Input.Throttle);
	}
	else if (Input.Throttle < -0.05f)
	{
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, MinAllowedSpeed, Dt, FlightParams.Deceleration * FMath::Abs(Input.Throttle));
	}
	else if (CurrentSpeed > EffectiveNormalMax)
	{
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, EffectiveNormalMax, Dt, FlightParams.Deceleration);
	}
	else if (!FlightParams.bCanHover && CurrentSpeed < FlightParams.MinSpeed)
	{
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, FlightParams.MinSpeed, Dt, FlightParams.Acceleration);
	}

	// Forward movement follows nose direction (Yaw + Pitch without roll drift), plus crisp lateral barrel roll dodge
	const FRotator HeadingOnly(FlightPitch, FlightYaw, 0.f);
	const FVector ForwardDir = HeadingOnly.Vector();
	const FVector RightDir = FRotationMatrix(HeadingOnly).GetScaledAxis(EAxis::Y);
	FVector DesiredVelocity = ForwardDir * CurrentSpeed;

	if (bIsRolling)
	{
		DesiredVelocity += RightDir * (ActiveRollDirection * FlightParams.BarrelRollImpulse * 1.2f);
	}

	Velocity = DesiredVelocity;

	// Move with sweep for terrain/obstacle collision
	FHitResult Hit;
	SafeMoveUpdatedComponent(Velocity * Dt, NewQuat, true, Hit);

	if (Hit.IsValidBlockingHit())
	{
		SlideAlongSurface(Velocity * Dt, 1.f - Hit.Time, Hit.Normal, Hit);
		CurrentSpeed *= 0.65f;
	}
}

void UGearFlightMovementComponent::OnRep_ServerFlightState()
{
	if (!PawnOwner || !UpdatedComponent)
	{
		return;
	}

	if (PawnOwner->GetLocalRole() == ROLE_AutonomousProxy)
	{
		UnacknowledgedInputs.RemoveAll([this](const FGearFlightInput& Item)
		{
			return Item.SequenceNumber <= ServerFlightState.SequenceNumber;
		});

		const float PositionError = FVector::Dist(UpdatedComponent->GetComponentLocation(), ServerFlightState.Location);
		if (PositionError > CorrectionErrorThreshold)
		{
			UpdatedComponent->SetWorldLocationAndRotation(ServerFlightState.Location, ServerFlightState.Rotation);
			FlightYaw = ServerFlightState.Rotation.Yaw;
			FlightPitch = FMath::Clamp(ServerFlightState.Rotation.Pitch, -78.f, 78.f);
			VisualBankRoll = ServerFlightState.Rotation.Roll;
			Velocity = ServerFlightState.Velocity;

			for (const FGearFlightInput& PendingInput : UnacknowledgedInputs)
			{
				SimulateStep(PendingInput);
			}
		}
	}
	else if (PawnOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		bIsBoosting = ServerFlightState.bIsBoosting;
		bIsRolling = ServerFlightState.bIsRolling;
		bInSiegeMode = ServerFlightState.bInSiegeMode;
		bIsLanded = ServerFlightState.bIsLanded;
		Velocity = ServerFlightState.Velocity;
	}
}

void UGearFlightMovementComponent::InterpolateSimulatedProxy(float DeltaTime)
{
	// Extrapolate slightly with server velocity, then smoothly blend to avoid stutter
	const FVector TargetLoc = FVector(ServerFlightState.Location) + FVector(ServerFlightState.Velocity) * (DeltaTime * 0.5f);
	const FVector NewLoc = FMath::VInterpTo(UpdatedComponent->GetComponentLocation(), TargetLoc, DeltaTime, ProxyLocationInterpSpeed);
	const FQuat NewRot = FMath::QInterpTo(UpdatedComponent->GetComponentQuat(), ServerFlightState.Rotation.Quaternion(), DeltaTime, ProxyRotationInterpSpeed);

	UpdatedComponent->SetWorldLocationAndRotation(NewLoc, NewRot);
}
