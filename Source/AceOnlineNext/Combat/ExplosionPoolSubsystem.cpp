#include "Combat/ExplosionPoolSubsystem.h"
#include "Combat/PooledExplosionActor.h"
#include "Engine/World.h"

void UExplosionPoolSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	Pool.Reserve(MaxPoolSize);
	for (int32 i = 0; i < InitialPoolSize; ++i)
	{
		if (APooledExplosionActor* Entry = CreateEntry())
		{
			Pool.Add(Entry);
		}
	}
}

void UExplosionPoolSubsystem::Deinitialize()
{
	Pool.Empty();
	Super::Deinitialize();
}

APooledExplosionActor* UExplosionPoolSubsystem::CreateEntry()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<APooledExplosionActor>(APooledExplosionActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
}

void UExplosionPoolSubsystem::SpawnExplosion(const FVector& Location, float MaxScale, float Duration, const FLinearColor& Color)
{
	APooledExplosionActor* Selected = nullptr;
	const int32 Num = Pool.Num();

	for (int32 i = 0; i < Num; ++i)
	{
		const int32 Idx = (Cursor + i) % Num;
		if (IsValid(Pool[Idx]) && !Pool[Idx]->IsActiveInPool())
		{
			Selected = Pool[Idx];
			Cursor = (Idx + 1) % Num;
			break;
		}
	}

	if (!Selected && Pool.Num() < MaxPoolSize)
	{
		Selected = CreateEntry();
		if (Selected)
		{
			Pool.Add(Selected);
		}
	}

	if (!Selected && Pool.Num() > 0)
	{
		Selected = Pool[Cursor % Pool.Num()];
		Cursor = (Cursor + 1) % Pool.Num();
		if (IsValid(Selected))
		{
			Selected->DeactivateExplosion();
		}
	}

	if (IsValid(Selected))
	{
		Selected->ActivateExplosion(Location, MaxScale, Duration, Color);
	}
}

int32 UExplosionPoolSubsystem::GetActiveCount() const
{
	int32 Count = 0;
	for (const TObjectPtr<APooledExplosionActor>& Entry : Pool)
	{
		if (IsValid(Entry) && Entry->IsActiveInPool())
		{
			++Count;
		}
	}
	return Count;
}
