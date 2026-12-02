#include "Audio/AceAudioSubsystem.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

void UAceAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	SynthesizeAllSounds();

	constexpr int32 PoolSize = 24;
	WavePool.Reserve(PoolSize);
	SlotReadyTime.Init(0.f, PoolSize);

	for (int32 i = 0; i < PoolSize; ++i)
	{
		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
		Wave->SetSampleRate(SampleRate);
		Wave->NumChannels = 1;
		Wave->SoundGroup = SOUNDGROUP_Effects;
		Wave->bLooping = false;
		Wave->bProcedural = true;
		Wave->VirtualizationMode = EVirtualizationMode::Disabled;
		Wave->Duration = 1.0f;
		WavePool.Add(Wave);
	}
}

void UAceAudioSubsystem::Deinitialize()
{
	WavePool.Empty();
	SlotReadyTime.Empty();
	PcmCache.Empty();
	LastPlayTime.Empty();
	Super::Deinitialize();
}

void UAceAudioSubsystem::PadPcmBuffer(TArray<uint8>& Bytes)
{
	// Ensure buffer is at least MinPcmBytes (8192) and aligned to PcmAlignBytes (4096)
	// so UE 5.8 AudioMixer's 2048-byte chunk reads never go out of bounds!
	int32 TargetSize = FMath::Max(Bytes.Num(), MinPcmBytes);
	const int32 Remainder = TargetSize % PcmAlignBytes;
	if (Remainder != 0)
	{
		TargetSize += (PcmAlignBytes - Remainder);
	}

	if (TargetSize > Bytes.Num())
	{
		Bytes.AddZeroed(TargetSize - Bytes.Num());
	}
}

void UAceAudioSubsystem::SynthesizeAllSounds()
{
	BuildLaserPcm(PcmCache.Add(EAceSfxType::StandardLaser), 1150.f, 340.f, 0.08f);
	BuildLaserPcm(PcmCache.Add(EAceSfxType::HeavyCannon),   420.f,  95.f,  0.14f);
	BuildNoiseBurstPcm(PcmCache.Add(EAceSfxType::MissileLaunch), 0.22f, 0.28f, 680.f);
	BuildBeepPcm(PcmCache.Add(EAceSfxType::LockOnBeep),     1480.f, 1980.f, 0.08f);
	BuildNoiseBurstPcm(PcmCache.Add(EAceSfxType::Explosion),     0.38f, 0.12f, 120.f);
	BuildChimePcm(PcmCache.Add(EAceSfxType::LevelUp));
	BuildBeepPcm(PcmCache.Add(EAceSfxType::MissileAlarm),   960.f,  720.f, 0.18f);
	BuildBeepPcm(PcmCache.Add(EAceSfxType::HitConfirm),     1900.f, 2200.f, 0.045f);

	for (TPair<EAceSfxType, TArray<uint8>>& Pair : PcmCache)
	{
		PadPcmBuffer(Pair.Value);
	}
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
	const float Notes[4] = { 523.25f, 659.25f, 783.99f, 1046.50f };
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
	if (!PcmData || PcmData->Num() < MinPcmBytes)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	const float MinInterval = (Type == EAceSfxType::StandardLaser || Type == EAceSfxType::HitConfirm) ? 0.065f : 0.11f;
	if (const float* Prev = LastPlayTime.Find(Type))
	{
		if (Now - *Prev < MinInterval)
		{
			return;
		}
	}

	// Find a pool slot that is guaranteed idle on the AudioMixer thread (never reset an active wave!)
	int32 ChosenIdx = INDEX_NONE;
	for (int32 i = 0; i < WavePool.Num(); ++i)
	{
		if (Now >= SlotReadyTime[i] && IsValid(WavePool[i]) && WavePool[i]->GetAvailableAudioByteCount() == 0)
		{
			ChosenIdx = i;
			break;
		}
	}

	if (ChosenIdx == INDEX_NONE)
	{
		return;
	}

	LastPlayTime.Add(Type, Now);

	USoundWaveProcedural* Wave = WavePool[ChosenIdx];
	const float SafePitch = FMath::Clamp(Pitch, 0.5f, 2.0f);
	const float DurationSec = static_cast<float>(PcmData->Num() / sizeof(int16)) / SampleRate;

	Wave->ResetAudio();
	Wave->Duration = DurationSec;
	Wave->QueueAudio(PcmData->GetData(), PcmData->Num());

	// Lock this slot until AudioMixer has completely finished draining it (+0.35s safety margin)
	SlotReadyTime[ChosenIdx] = Now + (DurationSec / SafePitch) + 0.35f;

	UGameplayStatics::PlaySound2D(World, Wave, Volume, SafePitch);
}
