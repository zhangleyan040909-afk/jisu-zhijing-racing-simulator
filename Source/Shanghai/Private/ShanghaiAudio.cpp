#include "ShanghaiAudio.h"
#include "Sim/TreadView.h"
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
    Stream->NumChannels = 2;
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
    const FString Folder = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Radio"));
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

void UShanghaiAudio::ResetDrive(bool bCarryPower)
{
    // Retain the running engine phase and queued tail for the cut to the
    // first headset call. A skip before ignition and every replay start clean.
    if (!(bCarryPower && bIntro && !bMuted && Mixer.introTime>=34.43))
    {
        if (IsValid(Output)) Output->Stop();
        if (IsValid(Stream)) Stream->ResetAudio();
        shsim::sound::Mixer Clean;
        Clean.profile=Mixer.profile;
        Clean.voice.swap(Mixer.voice);
        Mixer = MoveTemp(Clean);
    }
    const auto EngineGain=Scene.effects,TrackGain=Scene.ambience,RadioGain=Scene.voice;
    Scene=shsim::sound::AcousticScene{};
    Scene.effects=EngineGain;
    Scene.ambience=TrackGain;
    Scene.voice=RadioGain;
    Previous = shsim::Session{};
    ActiveCue = -1;
    bCheckRequested = true;
    bIntro = bReplyRequested = false;
    PreviousPhase = shsim::Phase::Off;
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
    Mixer.voiceLevel = 0.f;
}

int32 UShanghaiAudio::CurrentCue() const
{
    return GetWorld() && GetWorld()->GetTimeSeconds() < CueUntil ? ActiveCue : -1;
}

const TCHAR* UShanghaiAudio::Caption(int32 Cue, bool bChinese)
{
    static const TCHAR* const Calls[][2] = {
        {TEXT("Radio check. Can you hear me clearly?"), TEXT("无线电测试。能听清我说话吗？")},
        {TEXT("Copy. Box this lap."), TEXT("收到，本圈进站。")},
        {TEXT("Understood. Stay out."), TEXT("明白，留在赛道上。")},
        {TEXT("Watch your pit speed."), TEXT("注意维修区限速。")},
        {TEXT("Go, go, go!"), TEXT("走，走，走！")},
        {TEXT("Personal best. Nice work."), TEXT("个人最快圈，干得漂亮。")},
        {TEXT("Lap invalid. Reset for the next one."), TEXT("本圈成绩无效。调整好节奏，准备下一圈。")},
        {TEXT("Front left lock-up. Watch the front tyres."), TEXT("左前轮抱死，注意前胎。")},
        {TEXT("On the marks. Hold the brakes."), TEXT("停车到位。踩住刹车。")},
        {TEXT("Loud and clear. Pit lane is open."), TEXT("听得很清楚。维修区已开放。")},
        {TEXT("Front right lock-up. Watch the front tyres."), TEXT("右前轮抱死，注意前胎。")},
        {TEXT("Cold tyres. Build up the pace."), TEXT("轮胎还冷，慢慢提速。")},
        {TEXT("Timing is live. Push when ready."), TEXT("计时开始，准备好就全力推进。")},
        {TEXT("We recommend a stop for mediums. Your call."), TEXT("建议进站换中性胎。由你决定。")},
        {TEXT("You're clear. Bring the new tyres in gently."), TEXT("可以并线。让新胎慢慢升温。")},
        {TEXT("Missed the box. Try again next lap."), TEXT("错过停车位了。下一圈再试。")},
        {TEXT("We still need a set of mediums."), TEXT("仍需更换一套中性胎。")},
        {TEXT("Both fronts locked. Ease off the brakes."), TEXT("两个前轮都抱死了。松一点刹车。")},
    };
    return Cue >= 0 && Cue < static_cast<int32>(UE_ARRAY_COUNT(Calls)) ? Calls[Cue][bChinese ? 1 : 0] : TEXT("");
}

void UShanghaiAudio::DetectCall(const shsim::Drive& Drive)
{
    const auto& Run = Drive.run;
    const auto Phase = Drive.prologue.phase;
    const bool Changed = Phase != PreviousPhase;
    if (Changed && Phase == shsim::Phase::Release && PreviousPhase == shsim::Phase::Radio)
        bReplyRequested = true;
    const double Now = GetWorld()->GetTimeSeconds();
    int32 Cue = -1;
    if (bCheckRequested || Run.clock < Previous.clock)
    {
        Cue = 0;
        bCheckRequested = false;
        NextLockWarning = 0;
    }
    else if (bReplyRequested && (ActiveCue != 0 || Now >= CueUntil))
    {
        // An early T accepts the input immediately, without cutting off the engineer.
        bReplyRequested = false;
        Cue = 9;
    }
    else if (Run.stops > Previous.stops) Cue = Phase == shsim::Phase::Box ? 16 : 4;
    else if (Run.missedBox && !Previous.missedBox) Cue = 15;
    else if (Run.servicing() && !Previous.servicing()) Cue = 8;
    else if (Run.speeding && !Previous.speeding) Cue = 3;
    else if (Run.requested != Previous.requested && !Run.missedBox) Cue = Run.requested ? 1 : 2;
    else if (Changed && Phase == shsim::Phase::WarmUp) Cue = 11;
    else if (Changed && Phase == shsim::Phase::Timed) Cue = 12;
    else if (Changed && Phase == shsim::Phase::Box) Cue = 13;
    else if (Changed && Phase == shsim::Phase::Complete) Cue = 14;
    else if (Run.bestLap > 0 && Run.bestLap != Previous.bestLap) Cue = 5;
    else if (!Run.valid && Previous.valid && !Run.inPit()) Cue = 6;
    else if (Now >= NextLockWarning && Now >= CueUntil && Drive.car.speed > 15 &&
             (Drive.car.wheels[0].brakeLock > .75 || Drive.car.wheels[1].brakeLock > .75))
    {
        const bool Left = Drive.car.wheels[0].brakeLock > .75;
        const bool Right = Drive.car.wheels[1].brakeLock > .75;
        Cue = Left && Right ? 17 : (Left ? 7 : 10);
        NextLockWarning = Now + 15;
    }
    PreviousPhase = Phase;
    Previous = Run;
    if (Cue >= 0)
    {
        ActiveCue = Cue;
        CueUntil = Now + FMath::Max(2.6, static_cast<double>(Mixer.voice[Cue].size()) / shsim::sound::rate + .30);
        if(!bMuted) Mixer.radio(Cue);
    }
}

void UShanghaiAudio::SetScene(bool bCab,int32 CarID,float EngineGain,float CrowdGain,float RadioGain)
{
    bSeated=bCab;
    Mixer.profile=CarID;
    Scene.effects=EngineGain*EngineGain;
    Scene.ambience=CrowdGain*CrowdGain;
    Scene.voice=RadioGain*RadioGain;
    Scene.quietField();
}
void UShanghaiAudio::SetRival(int32 Id,double Ahead,double Right,double RelativeSpeed,double Speed)
{
    Scene.rival(Id,Ahead,Right,RelativeSpeed,Speed);
}

void UShanghaiAudio::UpdateDrive(const shsim::Drive& Drive)
{
    bIntro = false;
    // Pausing UI advances world time while the procedural voice cursor is frozen.
    if(!bMuted && IsValid(Output) && Stream && Scene.voice>0.f && Mixer.cue==0 && ActiveCue==0)
        CueUntil=FMath::Max(CueUntil,double(GetWorld()->GetTimeSeconds())+.1);
    DetectCall(Drive);
    for(int32 Index=0;Index<4;++Index)
    {
        const auto& W=Drive.car.wheels[Index];
        Scene.patches[Index].failure.aim(W.failed(),W.leaking(),W.reserve,W.angularSpeed,W.load,
            W.radialDeflectionM(Index<2),W.gravelCover+W.grassCover,
            bMuted || Scene.effects<=0.f || Drive.run.servicing() || !IsValid(Output) || !Stream);
    }
    if (bMuted || !IsValid(Output) || !Stream) return;
    Mixer.profile=Drive.paint;
    Scene.venue(Drive.road.s,Drive.wetness,shsim::treadview::grind(Drive.car.skidWatts),bSeated,Drive.road.offset);
    Scene.skidFront=static_cast<float>(FMath::Clamp(.5+Drive.car.skidX*.25,0.,1.));
    Mixer.setGear(Drive.car.gear);
    Mixer.roadContact(Drive.kerbSound, Drive.looseSound);
    for(int32 WheelId=0;WheelId<4;++WheelId)
    {
        const auto& Tyre=Drive.car.wheels[WheelId];
        Scene.patches[WheelId].impacts.aim(Tyre.rollingAngle,Tyre.angularSpeed,Tyre.flatPhase,
            Tyre.flatSpot,Tyre.gravelCover+.14*Tyre.pickup,Tyre.grassCover,Tyre.load);
        Scene.wheel(WheelId,Tyre.brakeLock,Tyre.slip,Tyre.load,Tyre.scrubWatts,Tyre.utilization);
    }
    const double Duration = shsim::Session::serviceTicks / shsim::Session::hz;
    Mixer.serviceTime = Drive.run.servicing() ? static_cast<float>(Duration - Drive.run.serviceLeft) : -1.f;
    QueueSound(&Drive, 0.f);
}

void UShanghaiAudio::Intro(float Seconds)
{
    if (!bIntro)
    {
        ResetDrive();
        bIntro = true;
    }
    if (!bMuted && IsValid(Output) && Stream) QueueSound(nullptr, Seconds);
}

void UShanghaiAudio::QueueSound(const shsim::Drive* Snapshot, float IntroSeconds)
{
    // One producer on the game thread. QueueAudio copies the PCM16 bytes.
    // Fill at most 64 ms per tick, even if the audio device is unavailable.
    constexpr int32 Frames = 512;
    constexpr int32 BytesPerBlock = Frames * 2 * static_cast<int32>(sizeof(int16));
    constexpr int32 TargetBytes = BytesPerBlock * 6;
    const int32 Queued = FMath::Max(0, Stream->GetAvailableAudioByteCount());
    float Signal[2*Frames];
    int16 Pcm[2*Frames];
    for (int32 Buffered=Queued; Buffered<TargetBytes; Buffered+=BytesPerBlock)
    {
        if (Snapshot)
        {
            Scene.render(Mixer,Signal, Frames, static_cast<float>(Snapshot->car.rpm),
                         static_cast<float>(FMath::Abs(Snapshot->car.speed)), static_cast<float>(Snapshot->input.throttle),
                         static_cast<float>(Snapshot->car.slip));
        }
        else
        {
            Mixer.renderIntroStereo(Signal,Frames,IntroSeconds,Scene.effects,Scene.ambience);
        }
        for (int32 I=0; I<2*Frames; ++I) Pcm[I] = static_cast<int16>(Signal[I]*32767.f);
        Stream->QueueAudio(reinterpret_cast<const uint8*>(Pcm), BytesPerBlock);
    }
    if (!bMuted && !Output->IsPlaying()) Output->Play();
}
