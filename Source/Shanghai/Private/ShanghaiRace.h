#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Sim/Drive.h"
#include "Sim/BrakeCoach.h"
#include "Sim/VergeWake.h"
#include "Sim/MirrorCadence.h"
#include "Sim/DriverFeedback.h"
#include "Sim/RaceControl.h"
#include "ShanghaiWheel.h"
#include "ShanghaiAtlas.h"
#include "Sim/MenuPointer.h"
#include "Sim/LapTrace.h"
#include "ShanghaiRace.generated.h"

struct FShanghaiMeadow;
class UFont;
class UTexture2D;

enum class EDriveScreen : uint8 { Opening, Select, Walk, Power, Racing };

class UCameraComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UDirectionalLightComponent;
class USkyLightComponent;
class UVolumetricCloudComponent;
class UMaterialInstanceDynamic;
class UExponentialHeightFogComponent;
class UMaterialInterface;
class UProceduralMeshComponent;
class UShanghaiAudio;

// Only the outer casing and embedded debris flex. Bead, brake, rim and
// lettering remain rigid on the original rotating assembly.
struct FShanghaiCasing
{
    struct FPoint {
        FVector Point,Normal;
        double Band,Flex,Seed,CellAlpha;
        double Sleeve,Flank,InvRadius;
        int32 Cell;
        double Loss=0.;
    };
    struct FLayer {
        TArray<FPoint> Rest;
        TArray<FVector> Position,Normal;
        TArray<FVector> Baseline; // abraded, unloaded belt
        TArray<float> Deflected;
        TArray<FColor> Scars; // raw linear RGB masks, no display gamma
        bool bShown=false;
    };
    FLayer Layers[3];
    double LastAngle=-100.,LastCrush=-1.,LastDamage=-1.;
    double LastShearY=0.,LastShearX=0.,LastPatch=0.,LastRecovery=0.,LastWear=-1.;
    int32 Film=-1,LastGrain=-1,LastCure=-1,LastDebris=-1;
    float LastPattern=-1.f;
    void Build(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,int32 Id);
    double Update(UProceduralMeshComponent* Mesh,int32 Id,const shsim::WheelState& Tyre,bool bOnJack);
};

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
    void SetWeather(double Wetness,double Sky=-1.);
    void SetMorning(bool bEnabled);
    void SetDaylight(int32 Preset);
    void MeterSky(FMinimalViewInfo& View) const;
    void SetLights(int32 Count);
    void SetDetail(int32 Level);
    void SetVerge(int32 Level,const shsim::Circuit& Circuit);
    void StirVerge(double X,double Y,double Yaw,double Speed,double Now);
    void TrackMeadow(const FVector& ViewLocation,const FVector& ViewForward);
    void TrackTraffic(const shsim::Drive& Drive,const shsim::RaceControl& Race,bool bDriving);
    void ClearVergePath(){WheelWake={};}
private:
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> KeyLight;
    UPROPERTY() TObjectPtr<USkyLightComponent> Skylight;
    UPROPERTY() TObjectPtr<UVolumetricCloudComponent> Clouds;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CloudWeather;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BranchWeather;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BladeWeather;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TuftWeather;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> VenueCells;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> VergeCells;
    TSharedPtr<FShanghaiMeadow> Meadow;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> MeadowCells;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CrowdWeather;
    UPROPERTY() TObjectPtr<UTexture2D> TurfTexture;
    double TurfNext=-1.;
    bool bTurfBound=false;
    uint64 TurfSession=0;
    shsim::field::Wake WheelWake;
    bool bActiveVerge=false;
    int32 Daylight = 0;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Mist;
    bool bDawn = false;
    bool bHasVerge = false;
    int32 Moisture = INDEX_NONE,CloudLevel=INDEX_NONE;
    int32 Lit = INDEX_NONE;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Pavement;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TObjectPtr<UMaterialInterface> Spray;
};

UCLASS()
class SHANGHAI_API AShanghaiCar : public APawn
{
    GENERATED_BODY()
public:
    AShanghaiCar();
    virtual void BeginPlay() override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    const shsim::Drive& GetDrive() const { return Drive; }
    const shsim::RaceControl& GetRace() const { return Race; }
    bool HasTelemetry() const { return bTelemetry; }
    bool HasWheel() const { return WheelController.Ready(); }
    bool IsPausedDrive() const { return bHolding; }
    bool IsInGarage() const { return bGarage; }
    bool InCockpit() const { return bCockpit && !bGarage && !bPhoto; }
    bool HasMirrorView() const { return (bCockpit || CameraMode==2) && !bGarage && !bPhoto; }
    bool IsClay() const { return bClay; }
    int32 GetPractice() const { return Practice; }
    int32 GetRadioCue() const;
    bool IsRadioMuted() const;
private:
    friend class AShanghaiHUD;
    friend struct FShanghaiReplay;
    TSharedPtr<struct FShanghaiReplay> Tape;
    bool bReplaying=false;
    bool ReviewDrive(APlayerController* PC,float Dt);
    void RecordReview(double Dt);
    UPROPERTY() TObjectPtr<UShanghaiAudio> RaceAudio;
    UPROPERTY() TObjectPtr<UMaterialInterface> SmokePaint;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> StageParts;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> GroundParts;
    TSharedPtr<struct FShanghaiGroundFX> GroundFX;
    int32 LastBlanketFrame[4] = {};
    void FreezeSprays(bool bFrozen);
    void SprayReport(int32& Smoke,int32& Spark,int32& Finished,int32& Alive) const;
    void BuildStage();
    void AnimateStage(float DeltaSeconds,float BoardingSeconds);
    EDriveScreen Screen = EDriveScreen::Opening;
    bool bOpeningStage = true;
    float Intro = 0.f, WheelMenu = 0.f, Zoom = 1.f;
    shsim::DriverFeedback DriverView;
    float WheelRange=360.f, WheelLock=360.f;
    bool bFixedView=false;
    bool bSettings=false;
    bool bPhoto=false;
    int32 PhotoSite=0;
    int32 InspectWheel=INDEX_NONE;
    bool bInspectVisible=true;
    void SetInspection(int32 Index);
    double PhotoYaw=36., PhotoLift=124., PhotoZoom=1.;
    bool PhotoInput(APlayerController* PC,float Dt);
    void SetPhotoView(double Yaw,double Lift,double Magnification);
    shsim::MenuPointer MouseUI;
    int32 GuideMode=1,HudStyle=1,MapMode=1,CameraMode=2;
    int32 PedalMode=1,BrakeAssist=0,TractionAssist=0,LineWeight=1,SeatHeight=2,SeatPitch=2,ShowAdvice=1;
    int32 SuggestedGear=0;
    int32 Transmission=0,GripAssist=1,ShowHalo=0,WeatherMode=0,CoachMode=1,DisplayMode=0,FrameLimit=0;
    int32 DeviceMode=0,WheelArc=0,LockArc=1,GasChannel=1,BrakeChannel=4,PedalInvert=0,WheelDead=0;
    shsim::BrakeCoach Coach;
    int32 TyrePreview=1;
    shsim::DriverInput TestAxes{};
    bool bWheelOverride=false;
    void ConfigureWheel(bool bTest);
    void PollPreview(APlayerController* PC);
    int32 RaceLength=0,WearRate=0,GhostMode=0;
    void SetDriveCamera(int32 View);
    void BeginSettings();
    bool MenuInput(APlayerController* PC,float Dt);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GuideMesh;
    TSharedPtr<struct FShanghaiGuide> GuideState;
    void UpdateGuide();
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GhostMesh;
    shsim::LapTrace Trace;
    shsim::RaceGaps Nearby;
    void UpdateTrace();
    void BuildGhost();
    void PointerReview(APlayerController* PC);
    void LoadRecord();
    void StoreRecord();
    void ExperienceReview();
    int32 SettingRow=0,Quality=1,CockpitFov=94,Motion=1,Hands=1;
    int32 SessionLight=0, FinishWetness=INDEX_NONE;
    void ReleaseControls();
    int32 EngineLevel=10,AmbientLevel=9,RadioLevel=10;
    void Preferences(bool bSave);
    bool SettingsInput(APlayerController* PC);
    void UpdateDriverView();
    bool bShortIntro=false, bModeList=false;
    float SelectAge=0.f, SwapAge=1.f, RadioAge=0.f;
    int32 SwapTarget=INDEX_NONE;
    void RequestCar(int32 Delta);
    void AdvanceSelect(float Dt,bool bFinish);
    void ClearCineLens();
    void DirectCamera();
    void Garage(bool bReplay,bool bContinueSound=false);
    void BeginBoarding();
    void AdvanceOpening(float Dt, bool bSkip);
    void OpeningReview();
    void KeyboardReview(APlayerController* PC);
    double TapPeak=0.,HoldPeak=0.,TapTime=0.;
    int32 ReviewFrame = 0;
    bool bReviewOpening = false;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> RearCamera;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> RearFeed;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> RightMirrorCamera;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> RightMirrorFeed;
    UPROPERTY() TObjectPtr<UMaterialInterface> MirrorPaint;
    UPROPERTY() TObjectPtr<UMaterialInterface> CoachPaint;
    shsim::MirrorCadence Mirrors;
    void UpdateMirrors();
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Body;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RearFlap;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Wishbones;
    TSharedPtr<struct FShanghaiLinkage> Linkage;
    void UpdateLinkage();
    bool CheckLinkage() const;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FlapRam;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Calipers;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Rotors;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> HardwarePaint;
    double FlapPosition=0., FlapClock=0.;
    void UpdateAeroHardware();
    void HardwareClay(bool bEnabled);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SteeringWheel;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PitCrew;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Rivals;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> RivalWheels;
    int32 RivalPaint = INDEX_NONE;
    int32 RivalTyres[5]={};
    float RivalSag[20]={};
    FShanghaiWheel WheelController;
    int32 LastCrewFrame = INDEX_NONE;
    void UpdatePitCrew();
    void BuildGloves();
    void PoseForearms();
    void UpdateField();
    void RunSession(double Delta,shsim::DriverInput Demand,bool Boost,bool Wing);
    void WriteTelemetry();
    void StopRumble();
    double TelemetryNext = 0.;
    double WetTarget = 0., RainNow = 0.;
    FString TelemetryFile;
    bool bHolding = false;
    int32 PauseChoice = 0;
    bool bTelemetry = false;
    uint64 FeedbackHandle = 0;
    shsim::RaceControl Race;
    UPROPERTY() TObjectPtr<UMaterialInterface> DisplayPaint;
    UPROPERTY() TObjectPtr<UMaterialInterface> ClayPaint;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> BodyMaterials;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> RimMaterials;
    FShanghaiCasing Casings[4];
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Wheels;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Deflectors;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Forearms;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> GripHands;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> BoardingArm;
    void BuildBoardingArm();
    void PoseBoardingHand();
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TObjectPtr<AShanghaiCircuit> Raceway;

    shsim::Drive Drive;
    bool bCockpit = false;
    bool bGarage = true;
    bool bClay = false;
    double OrbitAngle = 48.;
    double OrbitHeight = 116.;
    int32 Practice = 5;
    int32 ShownCompound = INDEX_NONE;
    double BestTimes[3] = {};
    void SelectSetup(int32 NewSetup);
    void StartDrive(int32 Mode);
    void BuildCar(bool bRival=false);
    void BuildCockpit();
    void UpdateCockpit();
    void ShowClay(bool bEnabled);
    void AdjustCamera();
    void ApplyPose();
    int32 CaptureFrame = 0;
    int32 SurveyFrame = 0;
    int32 RaceFrame = 0;
    double PerfStart = 0.;
    TArray<float> FrameTimes;
    void CaptureDrive();
    void CaptureEndurance();
    double MaxRain=0.;
    uint64 PeakProcess=0;
};

UCLASS()
class SHANGHAI_API AShanghaiHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void OpeningHUD(const AShanghaiCar* Car);
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Symbol;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> MorningMark;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> SprintMark;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Dawn;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> LocationCard;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> ChassisNames;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> SideFade;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> TopFade;
    UPROPERTY(Transient) TObjectPtr<UFont> Han;
    UPROPERTY(Transient) TObjectPtr<UFont> Latin;
    UPROPERTY(Transient) TObjectPtr<UFont> Digits;
};
