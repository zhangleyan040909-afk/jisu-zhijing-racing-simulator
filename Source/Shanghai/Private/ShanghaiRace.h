#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Sim/Drive.h"
#include "ShanghaiInput.h"
#include "ShanghaiRace.generated.h"

class UFont;
class UTexture2D;
enum class EDriveScreen : uint8 { Opening, Home, Select, Walk, Power, Racing, Pause, Options, Record, Quit };

class UCameraComponent;
class UMaterialInterface;
class UProceduralMeshComponent;
class UShanghaiAudio;

UCLASS()
class SHANGHAI_API AShanghaiGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShanghaiGameMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};

UCLASS()
class SHANGHAI_API AShanghaiCircuit : public AActor
{
    GENERATED_BODY()
public:
    AShanghaiCircuit();
    void BuildRoad(const shsim::Circuit& Circuit);
private:
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Pavement;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
};

UCLASS()
class SHANGHAI_API AShanghaiCar : public APawn
{
    GENERATED_BODY()
public:
    AShanghaiCar();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    const shsim::Drive& GetDrive() const { return Drive; }
    bool IsInGarage() const { return bGarage; }
    bool InCockpit() const { return bCockpit && !bGarage; }
    bool IsClay() const { return bClay; }
    int32 GetPractice() const { return Practice; }
    int32 GetRadioCue() const;
    bool IsRadioMuted() const;
private:
    UPROPERTY() TObjectPtr<UShanghaiAudio> RaceAudio;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Body;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SteeringWheel;
    UPROPERTY() TObjectPtr<UMaterialInterface> DisplayPaint;
    UPROPERTY() TObjectPtr<UMaterialInterface> ClayPaint;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> BodyMaterials;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> RimMaterials;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Wheels;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TObjectPtr<AShanghaiCircuit> Raceway;

    friend class AShanghaiHUD;
    UPROPERTY() TObjectPtr<UMaterialInterface> CoachPaint;
    UPROPERTY() TObjectPtr<UMaterialInterface> SmokePaint;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> StageParts;
    double StageTime=0.;
    float ServiceAfterglow=0.f;
    int32 StageSeed=0;
    void BuildStage();
    void AnimateStage(float DeltaSeconds, float BoardingSeconds);
    shsim::Drive Drive;
    UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> RearCamera;
    UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> RearFeed;
    UPROPERTY() TObjectPtr<UMaterialInterface> MirrorPaint;
    double MirrorLast=-1.;
    void UpdateMirrors();
    FShanghaiInput RaceInput;
    EDriveScreen Screen = EDriveScreen::Opening;
    EDriveScreen PreviousScreen = EDriveScreen::Home;
    int32 MenuIndex = 0, OptionIndex = 0, PauseIndex = 0, QuitIndex = 0;
    int32 RaceTyre = 0;
    float Intro = 0.f, WheelMenu = 0.f, Motion = 0.f, Zoom = 1.f;
    float HUDClock = 0.f, LastSavedTime = 0.f;
    bool bIntroSeen=false, bChinese=true, bShake=true, bMap=true, bFeedback=true;
    bool bFirstDrive = true, bFinished = false, bAutoCheck = false, bTrailer = false;
    int32 ReviewFrame=0, Quality=2, FrameLimit=1;
    double TotalDistance=0., Laps=0., Stops=0.;
    void SaveProgress();
    void ReadProgress();
    void OpenGarage(bool bStory);
    void DirectCamera();
    void UpdateScreen(APlayerController* PC,float DeltaSeconds);
    void ChangeSetting(int32 Direction);
    void ResumeDrive();
    void Review(float DeltaSeconds);
    bool bBench=false;
    void BenchInput(FShanghaiKeys& Keys,float DeltaSeconds);
    bool bCockpit = false;
    bool bGarage = true;
    bool bClay = false;
    double OrbitAngle = 48.;
    double OrbitHeight = 116.;
    int32 Practice = 0;
    int32 ShownCompound = INDEX_NONE;
    double BestTimes[3] = {};
    void SelectSetup(int32 NewSetup);
    void StartDrive(int32 Mode);
    void BuildCar();
    void BuildCockpit();
    void UpdateCockpit();
    void ShowClay(bool bEnabled);
    void AdjustCamera();
    void ApplyPose();
#if WITH_EDITOR
    int32 CaptureFrame = 0;
    int32 SurveyFrame = 0;
    void CaptureDrive();
#endif
};

UCLASS()
class SHANGHAI_API AShanghaiHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Symbol;
    UPROPERTY(Transient) TObjectPtr<UFont> Han;
    UPROPERTY(Transient) TObjectPtr<UFont> Latin;
};
