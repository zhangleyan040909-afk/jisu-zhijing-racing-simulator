#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sim/AcousticScene.h"
#include "Sim/Prologue.h"
#include "ShanghaiAudio.generated.h"

class UAudioComponent;
class USoundWaveProcedural;
namespace shsim { struct Drive; }

// The local driver's Tick supplies a post-physics snapshot. Nothing on the
// audio render thread retains the pawn, its track or a pointer into Drive.
UCLASS()
class SHANGHAI_API UShanghaiAudio : public UActorComponent
{
    GENERATED_BODY()
public:
    void UpdateDrive(const shsim::Drive& Drive);
    void Intro(float Seconds);
    void SetScene(bool bCab,int32 CarID,float EngineGain,float CrowdGain,float RadioGain);
    void SetRival(int32 Id,double Ahead,double Right,double RelativeSpeed,double Speed);
    static const TCHAR* Caption(int32 Cue, bool bChinese = false);
    void Reply() { bReplyRequested = true; }
    void ResetDrive(bool bCarryPower=false);
    void RadioCheck() { bCheckRequested = true; }
    void ToggleMute();
    bool IsMuted() const { return bMuted; }
    int32 CurrentCue() const;
    float VoiceLevel() const { return bMuted || Scene.voice<=0.f || CurrentCue()<0 ? 0.f : Mixer.voiceLevel; }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> Stream;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Output;
    shsim::sound::Mixer Mixer;
    shsim::sound::AcousticScene Scene;
    bool bSeated=false;
    shsim::Session Previous;
    bool bCheckRequested = true;
    bool bMuted = false;
    bool bIntro = false;
    bool bReplyRequested = false;
    shsim::Phase PreviousPhase = shsim::Phase::Off;
    void QueueSound(const shsim::Drive* Snapshot, float IntroSeconds);
    int32 ActiveCue = -1;
    double CueUntil = 0;
    double NextLockWarning = 0;

    void LoadCalls();
    void DetectCall(const shsim::Drive& Drive);
};
