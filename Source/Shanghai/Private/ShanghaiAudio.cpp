#include "ShanghaiAudio.h"
#include "Audio.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sim/Drive.h"
#include "Sound/SoundWaveProcedural.h"

void UShanghaiAudio::BeginPlay()
{
    Super::BeginPlay();
    if (GetWorld()->GetNetMode() == NM_DedicatedServer) return;

    Stream = NewObject<USoundWaveProcedural>(this);
    Stream->NumChannels = 1;
    Stream->SetSampleRate(shsim::sound::rate, false);
    Stream->Duration = INDEFINITELY_LOOPING_DURATION;
    Stream->bLooping = false; // The FIFO supplies continuous PCM.
    Output = UGameplayStatics::CreateSound2D(this, Stream, 1.f, 1.f, 0.f, nullptr, false, false);
    if (Output) LoadCalls();
}

void UShanghaiAudio::LoadCalls()
{
    // Optional local files from Tools/Radio.ps1. A missing or incompatible
    // clip still plays the synthesized transmit and release tones.
    const FString Folder = FPaths::Combine(FPaths::ProjectDir(), TEXT("Builds"), TEXT("radio"));
    for (int32 Index=0; Index<static_cast<int32>(Mixer.voice.size()); ++Index)
    {
        const FString File = FPaths::Combine(Folder, FString::Printf(TEXT("%d.wav"), Index));
        const int64 Size = IFileManager::Get().FileSize(*File);
        if (Size < 44 || Size > 3*1024*1024) continue;
        TArray<uint8> Bytes;
        FWaveModInfo Info;
        if (!FFileHelper::LoadFileToArray(Bytes, *File) ||
            !Info.ReadWaveInfo(Bytes.GetData(), Bytes.Num(), nullptr, false, nullptr)) continue;
        if (!Info.pFormatTag || *Info.pFormatTag != 1 || !Info.pBitsPerSample || *Info.pBitsPerSample != 16 ||
            !Info.pChannels || *Info.pChannels != 1 || !Info.pSamplesPerSec || !Info.SampleDataStart ||
            Info.SampleDataSize > static_cast<uint32>(Bytes.Num())) continue;
        Mixer.setPcmVoice(Index, Info.SampleDataStart, Info.SampleDataSize, *Info.pSamplesPerSec);
    }
}

void UShanghaiAudio::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (IsValid(Output))
    {
        Output->Stop();
        Output->DestroyComponent();
    }
    Output = nullptr;
    Stream = nullptr;
    Super::EndPlay(EndPlayReason);
}

void UShanghaiAudio::ResetDrive()
{
    if (IsValid(Output)) Output->Stop();
    if (IsValid(Stream)) Stream->ResetAudio();
    shsim::sound::Mixer Clean;
    Clean.voice.swap(Mixer.voice);
    Mixer = MoveTemp(Clean);
    Previous = shsim::Session{};
    ActiveCue = -1;
    bCheckRequested = true;
    NextLockWarning = CueUntil = 0;
}

void UShanghaiAudio::ToggleMute()
{
    bMuted = !bMuted;
    if (IsValid(Output))
    {
        if (bMuted) Output->Stop();
        Output->SetVolumeMultiplier(bMuted ? 0.f : 1.f);
    }
    if (IsValid(Stream)) Stream->ResetAudio();
    Mixer.cue = -1;
}

int32 UShanghaiAudio::CurrentCue() const
{
    return GetWorld() && GetWorld()->GetTimeSeconds() < CueUntil ? ActiveCue : -1;
}

void UShanghaiAudio::DetectCall(const shsim::Drive& Drive)
{
    const auto& Run = Drive.run;
    const double Now = GetWorld()->GetTimeSeconds();
    int32 Cue = -1;
    if (bCheckRequested || Run.clock < Previous.clock)
    {
        Cue = 0;
        bCheckRequested = false;
        NextLockWarning = 0;
    }
    else if (Run.stops > Previous.stops) Cue = 4;
    else if (Run.servicing() && !Previous.servicing()) Cue = 8;
    else if (Run.speeding && !Previous.speeding) Cue = 3;
    else if (Run.requested != Previous.requested && !Run.missedBox) Cue = Run.requested ? 1 : 2;
    else if (Run.bestLap > 0 && Run.bestLap != Previous.bestLap) Cue = 5;
    else if (!Run.valid && Previous.valid && !Run.inPit()) Cue = 6;
    else if (Now >= NextLockWarning && Now >= CueUntil && Drive.car.speed > 15 &&
             (Drive.car.wheels[0].brakeLock > .75 || Drive.car.wheels[1].brakeLock > .75))
    {
        Cue = 7;
        NextLockWarning = Now + 15;
    }
    Previous = Run;
    if (Cue >= 0)
    {
        ActiveCue = Cue;
        CueUntil = Now + FMath::Max(2.6, static_cast<double>(Mixer.voice[Cue].size()) / shsim::sound::rate + .30);
        Mixer.radio(Cue);
    }
}

void UShanghaiAudio::UpdateDrive(const shsim::Drive& Drive)
{
    DetectCall(Drive);
    if (bMuted || !IsValid(Output) || !Stream) return;
    Mixer.setGear(Drive.car.gear);
    Mixer.roadContact(Drive.kerbSound, Drive.looseSound);

    // One producer on the game thread. QueueAudio copies the PCM16 bytes.
    // Fill at most 64 ms per tick, even if the audio device is unavailable.
    constexpr int32 Frames = 512;
    constexpr int32 BytesPerBlock = Frames * static_cast<int32>(sizeof(int16));
    constexpr int32 TargetBytes = BytesPerBlock * 6;
    const int32 Queued = FMath::Max(0, Stream->GetAvailableAudioByteCount());
    float Signal[Frames];
    int16 Pcm[Frames];
    for (int32 Buffered=Queued; Buffered<TargetBytes; Buffered+=BytesPerBlock)
    {
        Mixer.render(Signal, Frames, static_cast<float>(Drive.car.rpm),
                     static_cast<float>(Drive.car.speed), static_cast<float>(Drive.input.throttle),
                     static_cast<float>(Drive.car.slip));
        for (int32 I=0; I<Frames; ++I) Pcm[I] = static_cast<int16>(Signal[I]*32767.f);
        Stream->QueueAudio(reinterpret_cast<const uint8*>(Pcm), BytesPerBlock);
    }
    if (!bMuted && !Output->IsPlaying()) Output->Play();
}
