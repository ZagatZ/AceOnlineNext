#include "Audio/AceAudioSubsystem.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

void UAceAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Skip audio synthesis on headless dedicated servers
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	SynthesizeAllSounds();

	WavePool.Reserve(16);
	for (int32 i = 0; i < 16; ++i)
	{
		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
		Wave->SetSampleRate(SampleRate);
		Wave->NumChannels = 1;
		Wave->SoundGroup = SOUNDGROUP_Effects;
		Wave->bLooping = false;
		Wave->Duration = 1.0f;
		WavePool.Add(Wave);
	}
}

void UAceAudioSubsystem::Deinitialize()
{
	WavePool.Empty();
	PcmCache.Empty();
	LastPlayTime.Empty();
	Super::Deinitialize();
}

void UAceAudioSubsystem::SynthesizeAllSounds()
{
	BuildLaserPcm(PcmCache.Add(EAceSfxType::StandardLaser), 1150.f, 340.f, 0.075f);
	BuildLaserPcm(PcmCache.Add(EAceSfxType::HeavyCannon),   420.f,  95.f,  0.14f);
	BuildNoiseBurstPcm(PcmCache.Add(EAceSfxType::MissileLaunch), 0.22f, 0.28f, 680.f);
	BuildBeepPcm(PcmCache.Add(EAceSfxType::LockOnBeep),     1480.f, 1980.f, 0.08f);
	BuildNoiseBurstPcm(PcmCache.Add(EAceSfxType::Explosion),     0.38f, 0.12f, 120.f);
	BuildChimePcm(PcmCache.Add(EAceSfxType::LevelUp));
	BuildBeepPcm(PcmCache.Add(EAceSfxType::MissileAlarm),   960.f,  720.f, 0.18f);
	BuildBeepPcm(PcmCache.Add(EAceSfxType::HitConfirm),     1900.f, 2200.f, 0.04f);
}

void UAceAudioSubsystem::BuildLaserPcm(TArray<uint8>& OutBytes, float StartFreq, float EndFreq, float DurationSec)
{
	const int32 NumSamples = FMath::Max(1, FMath::RoundToInt(SampleRate * DurationSec));
	OutBytes.SetNumUninitialized(NumSamples * sizeof(int16));
	int16* Samples = reinterpret_cast<int16*>(OutBytes.GetData());

	float Phase = 0.f;
	for (int32 i = 0; i < NumSamples; ++i)
	{
		const float T = static_cast<float>(i) / NumSamples;
		const float Freq = FMath::Lerp(StartFreq, EndFreq, T);
		const float Env = (1.f - T) * FMath::Min(1.f, T * 25.f);
		Phase += (2.f * PI * Freq) / SampleRate;
		const float Raw = FMath::Sin(Phase) * 0.65f + FMath::Sign(FMath::Sin(Phase * 0.5f)) * 0.2f;
		Samples[i] = static_cast<int16>(FMath::Clamp(Raw * Env * 18000.f, -32000.f, 32000.f));
	}
}

void UAceAudioSubsystem::BuildNoiseBurstPcm(TArray<uint8>& OutBytes, float DurationSec, float LowPassAlpha, float PitchDecay)
{
	const int32 NumSamples = FMath::Max(1, FMath::RoundToInt(SampleRate * DurationSec));
	OutBytes.SetNumUninitialized(NumSamples * sizeof(int16));
	int16* Samples = reinterpret_cast<int16*>(OutBytes.GetData());

	FRandomStream Rng(1337);
	float Filtered = 0.f;
	float Phase = 0.f;
	for (int32 i = 0; i < NumSamples; ++i)
	{
		const float T = static_cast<float>(i) / NumSamples;
		const float White = Rng.FRandRange(-1.f, 1.f);
		Filtered = FMath::Lerp(Filtered, White, LowPassAlpha);

		const float SubFreq = PitchDecay * (1.f - T * 0.7f);
		Phase += (2.f * PI * SubFreq) / SampleRate;
		const float Sub = FMath::Sin(Phase) * 0.45f;

		const float Env = FMath::Pow(1.f - T, 1.5f) * FMath::Min(1.f, T * 30.f);
		Samples[i] = static_cast<int16>(FMath::Clamp((Filtered + Sub) * Env * 20000.f, -32000.f, 32000.f));
	}
}

void UAceAudioSubsystem::BuildBeepPcm(TArray<uint8>& OutBytes, float FreqA, float FreqB, float DurationSec)
{
	const int32 NumSamples = FMath::Max(1, FMath::RoundToInt(SampleRate * DurationSec));
	OutBytes.SetNumUninitialized(NumSamples * sizeof(int16));
	int16* Samples = reinterpret_cast<int16*>(OutBytes.GetData());

	float Phase = 0.f;
	for (int32 i = 0; i < NumSamples; ++i)
	{
		const float T = static_cast<float>(i) / NumSamples;
		const float Freq = (T < 0.5f) ? FreqA : FreqB;
		const float Env = (1.f - T * 0.6f) * FMath::Min(1.f, T * 35.f);
		Phase += (2.f * PI * Freq) / SampleRate;
		Samples[i] = static_cast<int16>(FMath::Clamp(FMath::Sin(Phase) * Env * 15000.f, -32000.f, 32000.f));
	}
}

void UAceAudioSubsystem::BuildChimePcm(TArray<uint8>& OutBytes)
{
	const float Notes[4] = { 523.25f, 659.25f, 783.99f, 1046.50f }; // C5-E5-G5-C6
	const float DurationSec = 0.42f;
	const int32 NumSamples = FMath::RoundToInt(SampleRate * DurationSec);
	OutBytes.SetNumUninitialized(NumSamples * sizeof(int16));
	int16* Samples = reinterpret_cast<int16*>(OutBytes.GetData());

	float Phase = 0.f;
	for (int32 i = 0; i < NumSamples; ++i)
	{
		const float T = static_cast<float>(i) / NumSamples;
		const int32 NoteIdx = FMath::Clamp(static_cast<int32>(T * 4.f), 0, 3);
		Phase += (2.f * PI * Notes[NoteIdx]) / SampleRate;
		const float Env = (1.f - T * 0.7f);
		Samples[i] = static_cast<int16>(FMath::Clamp(FMath::Sin(Phase) * Env * 16000.f, -32000.f, 32000.f));
	}
}

void UAceAudioSubsystem::PlaySfx(EAceSfxType Type, float Volume, float Pitch)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || WavePool.Num() == 0)
	{
		return;
	}

	const TArray<uint8>* PcmData = PcmCache.Find(Type);
	if (!PcmData || PcmData->Num() == 0)
	{
		return;
	}

	// Throttle rapid duplicate sounds to keep massive 100+ battles clean
	const float Now = World->GetTimeSeconds();
	const float MinInterval = (Type == EAceSfxType::StandardLaser || Type == EAceSfxType::HitConfirm) ? 0.055f : 0.09f;
	if (const float* Prev = LastPlayTime.Find(Type))
	{
		if (Now - *Prev < MinInterval)
		{
			return;
		}
	}
	LastPlayTime.Add(Type, Now);

	USoundWaveProcedural* Wave = WavePool[PoolCursor % WavePool.Num()];
	PoolCursor = (PoolCursor + 1) % WavePool.Num();
	if (!IsValid(Wave))
	{
		return;
	}

	Wave->ResetAudio();
	Wave->Duration = static_cast<float>(PcmData->Num() / sizeof(int16)) / SampleRate;
	Wave->QueueAudio(PcmData->GetData(), PcmData->Num());

	UGameplayStatics::PlaySound2D(World, Wave, Volume, Pitch);
}
