#include "Combat/ProjectilePoolSubsystem.h"
#include "Engine/World.h"

void UProjectilePoolSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	Pool.Reserve(MaxPoolSize);
	for (int32 i = 0; i < InitialPoolSize; ++i)
	{
		if (AGearProjectile* Entry = CreateNewPoolEntry())
		{
			Pool.Add(Entry);
		}
	}
}

void UProjectilePoolSubsystem::Deinitialize()
{
	Pool.Empty();
	Super::Deinitialize();
}

AGearProjectile* UProjectilePoolSubsystem::CreateNewPoolEntry()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<AGearProjectile>(AGearProjectile::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
}

AGearProjectile* UProjectilePoolSubsystem::SpawnPooledProjectile(
	AActor* InstigatorActor,
	const FVector& Location,
	const FRotator& Rotation,
	EProjectileKind Kind,
	float Speed,
	float Damage,
	float MaxLifeSeconds,
	AActor* HomingTarget,
	float TurnRateDegPerSec)
{
	AGearProjectile* Selected = nullptr;

	// Scan from cursor for an inactive projectile
	const int32 Num = Pool.Num();
	for (int32 i = 0; i < Num; ++i)
	{
		const int32 Index = (RoundRobinCursor + i) % Num;
		AGearProjectile* Candidate = Pool[Index];
		if (IsValid(Candidate) && !Candidate->IsActiveInPool())
		{
			Selected = Candidate;
			RoundRobinCursor = (Index + 1) % Num;
			break;
		}
	}

	// Grow pool dynamically up to MaxPoolSize if needed
	if (!Selected && Pool.Num() < MaxPoolSize)
	{
		Selected = CreateNewPoolEntry();
		if (Selected)
		{
			Pool.Add(Selected);
		}
	}

	// Fallback: recycle oldest active entry to strictly cap memory & CPU
	if (!Selected && Pool.Num() > 0)
	{
		Selected = Pool[RoundRobinCursor % Pool.Num()];
		RoundRobinCursor = (RoundRobinCursor + 1) % Pool.Num();
		if (IsValid(Selected))
		{
			Selected->DeactivateProjectile();
		}
	}

	if (IsValid(Selected))
	{
		Selected->ActivateProjectile(
			InstigatorActor,
			Location,
			Rotation,
			Kind,
			Speed,
			Damage,
			MaxLifeSeconds,
			HomingTarget,
			TurnRateDegPerSec
		);
	}

	return Selected;
}

int32 UProjectilePoolSubsystem::GetActiveCount() const
{
	int32 Count = 0;
	for (const TObjectPtr<AGearProjectile>& Entry : Pool)
	{
		if (IsValid(Entry) && Entry->IsActiveInPool())
		{
			++Count;
		}
	}
	return Count;
}
