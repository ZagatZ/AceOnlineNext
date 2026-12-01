#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AceAudioSubsystem.generated.h"

class USoundWaveProcedural;

UENUM(BlueprintType)
enum class EAceSfxType : uint8
{
	StandardLaser = 0,
	HeavyCannon   = 1,
	MissileLaunch = 2,
	LockOnBeep    = 3,
	Explosion     = 4,
	LevelUp       = 5,
	MissileAlarm  = 6,
	HitConfirm    = 7
};

/**
 * Zero-asset procedural audio synthesizer for AceOnlineNext.
 * Pre-generates crisp sci-fi PCM sound effects in memory at world start
 * and plays them via a small round-robin pool of USoundWaveProcedural instances.
 */
UCLASS()
class ACEONLINENEXT_API UAceAudioSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Play a synthesized AceOnline SFX with built-in per-type spam throttling. */
	void PlaySfx(EAceSfxType Type, float Volume = 0.45f, float Pitch = 1.0f);

private:
	void SynthesizeAllSounds();
	void BuildLaserPcm(TArray<uint8>& OutBytes, float StartFreq, float EndFreq, float DurationSec);
	void BuildNoiseBurstPcm(TArray<uint8>& OutBytes, float DurationSec, float LowPassAlpha, float PitchDecay);
	void BuildBeepPcm(TArray<uint8>& OutBytes, float FreqA, float FreqB, float DurationSec);
	void BuildChimePcm(TArray<uint8>& OutBytes);

	static constexpr int32 SampleRate = 22050;

	TMap<EAceSfxType, TArray<uint8>> PcmCache;
	TMap<EAceSfxType, float> LastPlayTime;

	UPROPERTY()
	TArray<TObjectPtr<USoundWaveProcedural>> WavePool;

	int32 PoolCursor = 0;
};
