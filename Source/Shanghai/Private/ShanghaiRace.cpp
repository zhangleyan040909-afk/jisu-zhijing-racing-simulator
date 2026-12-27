#include "ShanghaiRace.h"
#include "ShanghaiAudio.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "InputKeyEventArgs.h"
#include "HAL/PlatformTime.h"
#include "Sim/Controls.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AShanghaiGameMode::AShanghaiGameMode()
{
    DefaultPawnClass = AShanghaiCar::StaticClass();
    HUDClass = AShanghaiHUD::StaticClass();
}

AActor* AShanghaiGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    if (AActor* Existing = Super::ChoosePlayerStart_Implementation(Player)) return Existing;
    // Entry is an empty engine map, so supply a start before spawning the pawn.
    return GetWorld()->SpawnActor<APlayerStart>();
}

AShanghaiCircuit::AShanghaiCircuit()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    Pavement = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Circuit"));
    Pavement->SetupAttachment(RootComponent);
    Pavement->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Game/Finishes/M_Surface.M_Surface"));
    Paint = Material.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Leaves(TEXT("/Game/Finishes/M_Spray.M_Spray"));
    Spray = Leaves.Object;

    auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    KeyLight = Sun;
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-39, -37, 0));
    Sun->SetAtmosphereSunLight(true);
    // Low-frequency direct shadow under the same clouds as the sky capture.
    // Extent is in km. Keep the shadow footprint around the whole circuit.
    Sun->bCastCloudShadows=true;
    Sun->CloudShadowExtent=6.f;
    Sun->CloudShadowStrength=.79f;
    Sun->CloudShadowOnSurfaceStrength=.74f;
    Sun->CloudShadowOnAtmosphereStrength=.38f;
    Sun->CloudShadowMapResolutionScale=.65f;
    Sun->CloudShadowRaySampleCountScale=.52f;
    Sun->SetLightSourceAngle(1.14f);
    Sun->SetDynamicShadowDistanceMovableLight(24500.f);
    Sun->SetDynamicShadowCascades(4);
    Sun->SetCascadeDistributionExponent(3.6f);
    Sun->SetCascadeTransitionFraction(.13f);
    Sun->SetShadowBias(.34f);
    Sun->SetShadowSlopeBias(.43f);
    Sun->ContactShadowLength=.063f;
    Sun->SetIntensity(8.0f);
    auto* Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
    Atmosphere->SetupAttachment(RootComponent);
    auto* Clouds=CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("HighClouds"));
    Clouds->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Vapour(
        TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"));
    if (Vapour.Succeeded()) Clouds->SetMaterial(Vapour.Object);
    Clouds->SetLayerBottomAltitude(1.7f);
    Clouds->SetLayerHeight(3.1f);
    Clouds->SetViewSampleCountScale(.69f);
    Clouds->SetReflectionViewSampleCountScale(.37f);
    Clouds->SetShadowViewSampleCountScale(.36f);
    auto* Fill = CreateDefaultSubobject<USkyLightComponent>(TEXT("Ambient"));
    Skylight=Fill;
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(1.13f);
    Fill->SetLowerHemisphereColor(FLinearColor(.038f,.041f,.044f));
    Fill->SetRealTimeCaptureEnabled(true);
    Fill->bCloudAmbientOcclusion=true;
    Fill->CloudAmbientOcclusionStrength=.52f;
    Fill->CloudAmbientOcclusionExtent=6.f;
    Fill->CloudAmbientOcclusionMapResolutionScale=.57f;
    Fill->CloudAmbientOcclusionApertureScale=.84f;
    Mist=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("CircuitHaze"));
    Mist->SetupAttachment(RootComponent);
    Mist->SetMobility(EComponentMobility::Movable);
    Mist->SetStartDistance(3600.f);
    Mist->SetFogMaxOpacity(.76f);
    Mist->SetFogDensity(.007f);
}

void AShanghaiCircuit::SetDetail(int32 Level)
{
    KeyLight->SetDynamicShadowCascades(Level==0?3:4);
    KeyLight->SetDynamicShadowDistanceMovableLight(Level==0?12500.f:Level==1?21200.f:28700.f);
}
void AShanghaiCircuit::SetMorning(bool bEnabled)
{
    if(bDawn==bEnabled) return;
    bDawn=bEnabled;
    // Opening scenes have a fixed dawn direction. A race can have its own time.
    SetDaylight(Daylight);
}

void AShanghaiCircuit::SetDaylight(int32 Preset)
{
    Daylight=FMath::Clamp(Preset,0,2);
    const FRotator Direction[]={FRotator(-36.,-41.,0.),FRotator(-22.,62.,0.),FRotator(-13.,-122.,0.)};
    KeyLight->SetRelativeRotation(bDawn?FRotator(-18,57,0):Direction[Daylight]);
    Mist->SetStartDistance(bDawn?2250.f:4150.f);
    Mist->SetFogMaxOpacity(bDawn?.68f:.76f);
    const double Wetness=FMath::Max(0,Moisture)*.01;
    Moisture=INDEX_NONE;
    SetWeather(Wetness);
}

void AShanghaiCircuit::SetWeather(double Wetness)
{
    const int32 Level=FMath::RoundToInt(Wetness*100.);
    if (Moisture==Level) return;
    Moisture=Level;
    const float Amount=Level*.01f;
    const int32 Hour=bDawn?1:Daylight;
    const FLinearColor Tints[]={{1.f,.936f,.838f},{1.f,.76f,.53f},{1.f,.548f,.29f}};
    const float Flux[]={5.86f,7.52f,7.42f};
    const float Haze[]={.0082f,.0122f,.0164f};
    // Pull the haze toward the camera as spray builds. Distant silhouettes
    // diffuse in rain while the braking boards keep their local contrast.
    Mist->SetStartDistance((bDawn?2250.f:4800.f)*(1.f-.74f*Amount));
    Mist->SetFogMaxOpacity((bDawn?.68f:.73f)+.155f*Amount);
    // Warm low direct sun, cool soft sky and neutral distant air. Preserve
    // the regular time-of-day presets when leaving the prologue.
    const auto SunTint=bDawn?FLinearColor(1.f,.692f,.401f):Tints[Hour];
    const auto SkyTint=bDawn?FLinearColor(.772f,.861f,1.f):FLinearColor(.893f,.937f,1.f);
    const auto Air=bDawn?FLinearColor(.363f,.407f,.496f):
        Hour==2?FLinearColor(.44f,.28f,.18f):FLinearColor(.384f,.456f,.546f);
    KeyLight->SetLightColor(FMath::Lerp(SunTint,FLinearColor(.78f,.845f,1.f),Amount));
    KeyLight->SetIntensity((bDawn?8.16f:Flux[Hour])*(1.f-.88f*Amount));
    // Soften shadows and lift the ambient lobe as overcast replaces direct sun.
    const float Penumbra[]={.79f,1.12f,1.32f};
    KeyLight->SetLightSourceAngle((bDawn?1.55f:Penumbra[Hour])+Amount*5.15f);
    Skylight->SetLowerHemisphereColor(FMath::Lerp(
        FLinearColor(.083f,.089f,.071f),FLinearColor(.049f,.053f,.061f),Amount));
    Skylight->SetIntensity((bDawn?1.42f:Hour==2?1.76f:1.41f)+.77f*Amount);
    Skylight->SetLightColor(FMath::Lerp(SkyTint,FLinearColor(.68f,.742f,.84f),Amount));
    Mist->SetFogDensity((bDawn?.0175f:Haze[Hour])+.037f*Amount+.012f*Amount*Amount);
    Mist->SetFogInscatteringColor(FMath::Lerp(Air,FLinearColor(.36f,.432f,.506f),Amount));
    for (int32 Index : {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,19,28,30,35,38,39,40})
        if (auto* Layer=Cast<UMaterialInstanceDynamic>(Pavement->GetMaterial(Index)))
            Layer->SetScalarParameterValue(TEXT("RainAmount"),Amount);
}

AShanghaiCar::AShanghaiCar()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("VehicleOrigin")));
    Body = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Monocoque"));
    Body->SetupAttachment(RootComponent);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RearFlap=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("DragReductionFlap"));
    RearFlap->SetupAttachment(RootComponent);
    RearFlap->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FlapRam=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("FlapPushrod"));
    FlapRam->SetupAttachment(RootComponent);
    FlapRam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SteeringWheel = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SteeringWheel"));
    SteeringWheel->SetupAttachment(RootComponent);
    SteeringWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PitCrew=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("PitCrew"));
    PitCrew->SetupAttachment(RootComponent);
    PitCrew->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PitCrew->SetVisibility(false);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> DisplayAsset(
        TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
    DisplayPaint = DisplayAsset.Object;
    for (int32 Index = 0; Index < 4; ++Index)
    {
        auto* Wheel = CreateDefaultSubobject<UProceduralMeshComponent>(
            FName(*FString::Printf(TEXT("Wheel%d"), Index)));
        Wheel->SetupAttachment(RootComponent);
        Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wheels.Add(Wheel);
        auto* Caliper=CreateDefaultSubobject<UProceduralMeshComponent>(
            FName(*FString::Printf(TEXT("Caliper%d"),Index)));
        Caliper->SetupAttachment(RootComponent);
        Caliper->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Calipers.Add(Caliper);
        auto* Rotor=CreateDefaultSubobject<UProceduralMeshComponent>(
            FName(*FString::Printf(TEXT("Rotor%d"),Index)));
        Rotor->SetupAttachment(Caliper);
        Rotor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Rotors.Add(Rotor);
        if(Index<2)
        {
            auto* Guard=CreateDefaultSubobject<UProceduralMeshComponent>(
                FName(*FString::Printf(TEXT("Deflector%d"), Index)));
            Guard->SetupAttachment(RootComponent);
            Guard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Deflectors.Add(Guard);
            auto* Sleeve=CreateDefaultSubobject<UProceduralMeshComponent>(
                FName(*FString::Printf(TEXT("Forearm%d"), Index)));
            Sleeve->SetupAttachment(RootComponent);
            Sleeve->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Sleeve->SetVisibility(false);
            Forearms.Add(Sleeve);
            auto* Hand=CreateDefaultSubobject<UProceduralMeshComponent>(
                FName(*FString::Printf(TEXT("Glove%d"),Index)));
            Hand->SetupAttachment(SteeringWheel);
            Hand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Hand->SetVisibility(false);
            GripHands.Add(Hand);
        }
    }
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Game/Finishes/M_Surface.M_Surface"));
    Paint = Material.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lacquer(TEXT("/Game/Finishes/M_Coachwork.M_Coachwork"));
    CoachPaint=Lacquer.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SmokeAsset(TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
    SmokePaint=SmokeAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mirror(TEXT("/Game/Finishes/M_RearView.M_RearView"));
    MirrorPaint=Mirror.Object;
    RearCamera=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("RearCamera"));
    RightMirrorCamera=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("RightMirror"));
    auto MirrorLens=[this](USceneCaptureComponent2D* Lens,double Side) {
        Lens->SetupAttachment(RootComponent);
        Lens->SetRelativeLocationAndRotation(FVector(18.,56.9*Side,72.7),FRotator(-3.7,180.-Side*20.,0.));
        Lens->FOVAngle=63.f;
        Lens->bCaptureEveryFrame=false;
        Lens->bCaptureOnMovement=false;
        Lens->bAlwaysPersistRenderingState=true;
        Lens->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
        Lens->ShowFlags.SetDynamicShadows(false);
        Lens->ShowFlags.SetMotionBlur(false);
        Lens->ShowFlags.SetCloud(false);
        Lens->MaxViewDistanceOverride=20800.f;
    };
    MirrorLens(RearCamera,-1.);
    MirrorLens(RightMirrorCamera,1.);
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("DriverView"));
    Camera->SetupAttachment(RootComponent);
    Camera->bUsePawnControlRotation = false;
    Camera->SetAutoActivate(true);
    Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->PostProcessSettings.AutoExposureBias = .1f;
    Camera->PostProcessSettings.bOverride_AmbientOcclusionIntensity=true;
    Camera->PostProcessSettings.AmbientOcclusionIntensity=1.08f;
    Camera->PostProcessSettings.bOverride_AmbientOcclusionRadius=true;
    Camera->PostProcessSettings.AmbientOcclusionRadius=57.f;
    auto& PP=Camera->PostProcessSettings;
    PP.bOverride_AutoExposureSpeedUp=PP.bOverride_AutoExposureSpeedDown=true;
    PP.AutoExposureSpeedUp=5.5f;
    PP.AutoExposureSpeedDown=3.4f;
    PP.bOverride_LocalExposureHighlightContrastScale=PP.bOverride_LocalExposureShadowContrastScale=true;
    PP.LocalExposureHighlightContrastScale=.66f;
    PP.LocalExposureShadowContrastScale=.81f;
    PP.bOverride_ColorGainShadows=PP.bOverride_ColorGainHighlights=true;
    PP.ColorGainShadows=FVector4(.951,.986,1.012,1.);
    PP.ColorGainHighlights=FVector4(1.,.987,.958,1.);
    PP.bOverride_ColorSaturation=true;
    PP.ColorSaturation=FVector4(.993,.983,.99,.877);
    PP.bOverride_BloomIntensity=PP.bOverride_VignetteIntensity=true;
    PP.bOverride_ScreenSpaceReflectionIntensity=PP.bOverride_ScreenSpaceReflectionQuality=true;
    PP.ScreenSpaceReflectionIntensity=92.f;
    PP.ScreenSpaceReflectionQuality=76.f;
    PP.bOverride_ColorContrast=true;
    PP.ColorContrast=FVector4(1.,1.,1.,1.028);
    PP.bOverride_FilmShoulder=true;
    PP.FilmShoulder=.293f;
    PP.BloomIntensity=.157f;
    PP.VignetteIntensity=.17f;
    RaceAudio = CreateDefaultSubobject<UShanghaiAudio>(TEXT("RaceAudio"));
}

void AShanghaiCar::BeginPlay()
{
    Super::BeginPlay();
    Drive.reset();
    Raceway = GetWorld()->SpawnActor<AShanghaiCircuit>();
    if (ensure(Raceway)) Raceway->BuildRoad(Drive.track);
    auto InitLens=[this](USceneCaptureComponent2D* Lens) {
        auto* Feed=NewObject<UTextureRenderTarget2D>(this);
        Feed->RenderTargetFormat=ETextureRenderTargetFormat::RTF_RGBA16f;
        Feed->InitAutoFormat(448,160);
        Lens->TextureTarget=Feed;
        Lens->HideActorComponents(this);
        return Feed;
    };
    RearFeed=InitLens(RearCamera);
    RightMirrorFeed=InitLens(RightMirrorCamera);
    BuildCar();
    BuildCockpit();
    BuildGloves();
    Preferences(false);
    FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&AShanghaiCar::ReleaseControls);
    if(FParse::Param(FCommandLine::Get(),TEXT("Wheel")))
    {
        int32 Gas=2, Brake=5;
        FParse::Value(FCommandLine::Get(),TEXT("GasAxis="),Gas);
        FParse::Value(FCommandLine::Get(),TEXT("BrakeAxis="),Brake);
        FParse::Value(FCommandLine::Get(),TEXT("WheelRange="),WheelRange);
        FParse::Value(FCommandLine::Get(),TEXT("WheelLock="),WheelLock);
        WheelController.Open(FParse::Param(FCommandLine::Get(),TEXT("WheelFFB")),Gas,Brake);
    }
    auto* Clay = UMaterialInstanceDynamic::Create(Paint, Body);
    Clay->SetVectorParameterValue(TEXT("Color"), FLinearColor(.76f,.77f,.79f));
    ClayPaint = Clay;
    bReviewOpening=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiOpeningReview"));
    if (FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCapture"))) {
        BuildStage();
        Screen=EDriveScreen::Select;
        bOpeningStage=false;
        Practice=0;
        AdjustCamera();
        ApplyPose();
    }
    else {
        BuildStage();
        Garage(!FParse::Param(FCommandLine::Get(),TEXT("SkipIntro")));
        bool bSeen=false;
        GConfig->GetBool(TEXT("Shanghai.Driver"),TEXT("FirstLightSeen"),bSeen,GGameUserSettingsIni);
        bShortIntro=!bReviewOpening && !FParse::Param(FCommandLine::Get(),TEXT("FullIntro")) &&
            (bSeen || FParse::Param(FCommandLine::Get(),TEXT("ShortIntro")));
    }
}

void AShanghaiCar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    WheelController.Close();
    StopRumble();
    if (EndPlayReason == EEndPlayReason::Destroyed && IsValid(Raceway)) Raceway->Destroy();
    Super::EndPlay(EndPlayReason);
}

void AShanghaiCar::ShowClay(bool bEnabled)
{
    if (bClay == bEnabled) return;
    bClay = bEnabled;
    if (bClay)
    {
        BodyMaterials.Reset();
        for (int32 Index = 0; Index < Body->GetNumSections(); ++Index)
        {
            BodyMaterials.Add(Body->GetMaterial(Index));
            Body->SetMaterial(Index, ClayPaint);
        }
        RimMaterials.Reset();
        for (const auto& Wheel : Wheels)
        {
            RimMaterials.Add(Wheel->GetMaterial(1));
            Wheel->SetMaterial(1,ClayPaint);
            Wheel->SetMeshSectionVisible(3,false);
        }
    }
    else
    {
        for (int32 Index = 0; Index < BodyMaterials.Num(); ++Index)
            Body->SetMaterial(Index, BodyMaterials[Index]);
        for (int32 Index = 0; Index < RimMaterials.Num(); ++Index)
        {
            Wheels[Index]->SetMaterial(1,RimMaterials[Index]);
            Wheels[Index]->SetMeshSectionVisible(3,true);
        }
        RimMaterials.Reset();
        BodyMaterials.Reset();
    }
    for(const auto& Guard:Deflectors) Guard->SetMaterial(0,Body->GetMaterial(1));
    HardwareClay(bEnabled);
    AdjustCamera();
}

void AShanghaiCar::AdjustCamera()
{
    const bool bDriver=!bGarage && Hands && !bClay;
    for(const auto& Hand:GripHands) Hand->SetVisibility(bDriver);
    for(const auto& Sleeve:Forearms) Sleeve->SetVisibility(bDriver);
    if(bDriver) PoseForearms();
    Body->SetMeshSectionVisible(8,InCockpit());
    Body->SetMeshSectionVisible(32,InCockpit());
    // In the driver's view the lens is inside the head and halo geometry.
    for (int32 Section=5; Section<=7; ++Section)
        Body->SetMeshSectionVisible(Section,!InCockpit() && ((!bGarage && !bClay) || Section==7));
    for (int32 Section : {13,14})
        Body->SetMeshSectionVisible(Section,!InCockpit() && !bGarage && !bClay);
    if (bGarage)
    {
        const double Angle = FMath::DegreesToRadians(OrbitAngle);
        // Keep the whole wheelbase inside the free space to the right of the menu at broadside.
        const double Radius = Zoom*(648. + 137.*FMath::Square(FMath::Sin(Angle)));
        const FVector Position(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),FMath::Max(OrbitHeight,92.*FMath::SmoothStep(390.,516.,-Radius*FMath::Sin(Angle))));
        FRotator Aim = (FVector(0.,0.,40.)-Position).Rotation();
        // Centre the projected silhouette, including the larger overhang of the nose.
        // Merely offsetting the pivot lets the front wing drift under the menu.
        Aim.Yaw -= 8.;
        const double Target = .325*FMath::Tan(FMath::DegreesToRadians(28.5));
        for (int32 Pass=0; Pass<3; ++Pass)
        {
            double Left=10., Right=-10.;
            for (double Side : {-1.,1.})
                for (const FVector& Corner : {FVector(276.,100.*Side,14.),FVector(212.,100.*Side,45.),
                        FVector(-193.,100.*Side,40.),FVector(-232.,58.*Side,101.),FVector(-232.,58.*Side,9.)})
                {
                    const FVector Eye = Aim.UnrotateVector(Corner-Position);
                    Left = FMath::Min(Left,Eye.Y/Eye.X);
                    Right = FMath::Max(Right,Eye.Y/Eye.X);
                }
            Aim.Yaw += .9*FMath::RadiansToDegrees(FMath::Atan((Left+Right)*.5-Target));
        }
        Camera->SetRelativeLocation(Position);
        Camera->SetRelativeRotation(Aim);
        Camera->SetFieldOfView(57.f);
        return;
    }
    Camera->SetRelativeLocation(bCockpit ? FVector(-51,0,98.5) : FVector(-734,0,266));
    Camera->SetRelativeRotation(FRotator(bCockpit ? -7.0 : -12.0, 0, 0));
    Camera->SetFieldOfView(bCockpit ? static_cast<float>(CockpitFov) : 78.f);
}

int32 AShanghaiCar::GetRadioCue() const { return RaceAudio->CurrentCue(); }
bool AShanghaiCar::IsRadioMuted() const { return RaceAudio->IsMuted(); }

void AShanghaiCar::SelectSetup(int32 NewSetup)
{
    const bool bChanged = Drive.paint != NewSetup;
    Drive.reset(0,NewSetup);
    if(bOpeningStage && bGarage) { Drive.run.compound=0; Drive.place(5350.,24.); }
    Drive.run.bestLap = BestTimes[NewSetup];
    if (bChanged)
    {
        const bool bRestoreClay = bClay;
        ShowClay(false);
        BuildCar();
        BuildGloves();
        ShownCompound = INDEX_NONE;
        ShowClay(bRestoreClay);
    }
    ApplyPose();
    AdjustCamera();
}

void AShanghaiCar::StartDrive(int32 Mode)
{
    bPhoto=false;
    WheelController.Suspend();
    ShowClay(false);
    bGarage = false;
    bOpeningStage=false;
    RadioAge=0.f;
    ClearCineLens();
    Screen=EDriveScreen::Racing;
    Practice = Mode;
    DriverView={};
    WheelMenu=0.f;
    Raceway->SetMorning(Mode==5);
    Camera->PostProcessSettings.AutoExposureBias=Mode==5?-.28f:.1f;
    bHolding=false;
    if(Mode==5) bTelemetry=false;
    StopRumble();
    Race={};
    WetTarget=0.;
    Drive.wetness=0.;
    if (Mode==3) Race.qualify(Drive);
    else if (Mode==4) Race.grid(Drive);
    else Drive.reset(Mode,Drive.paint);
    TelemetryFile.Reset();
    TelemetryNext=0.;
    if (Mode!=3 && Mode!=4) Drive.run.bestLap = BestTimes[Drive.paint];
    AdjustCamera();
    ApplyPose();
    RaceAudio->ResetDrive(Mode==5);
    RaceAudio->SetScene(InCockpit(),Drive.paint,EngineLevel*.1f,AmbientLevel*.1f,RadioLevel*.1f);
    if(Mode==5) RaceAudio->UpdateDrive(Drive);
}

void AShanghaiCar::UpdateMirrors()
{
    if (!InCockpit() || !RearFeed || !RightMirrorFeed) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now-MirrorLast<1./(Quality==0?20.:Quality==1?30.:45.)) return;
    RearCamera->CaptureScene();
    RightMirrorCamera->CaptureScene();
    MirrorLast=Now;
}

void AShanghaiCar::ApplyPose()
{
    const auto& Car = Drive.car;
    const int32 Film=FMath::RoundToInt(Drive.wetness*50.);
    if(!bClay && (Film!=FinishWetness || ShownCompound==INDEX_NONE))
    {
        FinishWetness=Film;
        auto Finish=[this,Film](UProceduralMeshComponent* Part,int32 Slot){
            if(auto* Surface=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Slot))) {
                Surface->SetScalarParameterValue(TEXT("RainFilm"),Film*.02f);
                constexpr float Intensity[]={.56f,.99f,.90f};
                constexpr float Gloss[]={.255f,.117f,.151f};
                const int32 PaintIndex=FMath::Clamp(int32(Drive.paint),0,2);
                Surface->SetScalarParameterValue(TEXT("Coat"),FMath::Lerp(Intensity[PaintIndex],1.f,Film*.02f));
                Surface->SetScalarParameterValue(TEXT("Polish"),FMath::Lerp(Gloss[PaintIndex],.073f,Film*.02f));
            }
        };
        // Tread water is driven per wheel by FShanghaiCasing::Update.
        for(int32 Slot : {0,2,9}) Finish(Body,Slot);
        for(int32 Slot : {0,2}) Finish(RearFlap,Slot);
    }
    if (ShownCompound != Drive.run.compound)
    {
        ShownCompound = Drive.run.compound;
        const FLinearColor Sidewalls[] = {{.87f,.018f,.014f},{.957f,.488f,.013f},{.88f,.90f,.93f},{.017f,.77f,.21f},{.026f,.27f,1.f}};
        for(const auto& Wheel:Wheels)
            if(auto* Tread=Cast<UMaterialInstanceDynamic>(Wheel->GetMaterial(0)))
                Tread->SetScalarParameterValue(TEXT("Layer"),ShownCompound==4?3.34f:ShownCompound==3?3.18f:3.f);
        for (const auto& Wheel : Wheels)
            if (auto* Label = Cast<UMaterialInstanceDynamic>(Wheel->GetMaterial(3)))
                Label->SetVectorParameterValue(TEXT("Color"),Sidewalls[ShownCompound]);
    }
    auto Contact = shsim::contactAt(Drive.track, Car, Drive.wetness);
    Drive.history.apply(Contact);
    SetActorLocationAndRotation(FVector(Car.x*100, Car.y*100, Contact.z*100),
        FRotator(FMath::RadiansToDegrees(Contact.pitch), FMath::RadiansToDegrees(Car.yaw),
            FMath::RadiansToDegrees(Contact.roll)));
    // Place the patch on the sampled road. A wheel inherits steering and
    // spin, not sprung body pitch/roll. The tyre and its brake hardware share
    // a hub frame. This keeps both shoulders seated under brake dive.
    const double Grade=FMath::Atan(Contact.forces.uphill);
    const double Bank=-FMath::Atan(Contact.forces.riseRight*FMath::Cos(Grade));
    const FQuat ToBody=GetActorQuat().Inverse();
    const FQuat RoadInBody=ToBody*FRotator(FMath::RadiansToDegrees(Grade),
        FMath::RadiansToDegrees(Car.yaw),FMath::RadiansToDegrees(Bank)).Quaternion();
    const double C=FMath::Cos(Car.yaw),S=FMath::Sin(Car.yaw);
    for (int32 Index = 0; Index < Wheels.Num(); ++Index)
    {
        const auto& Tyre=Car.wheels[Index];
        const double X=Index<2?Car.setup.frontArm:-Car.setup.rearArm;
        const double Side=Index%2==0?-.5:.5;
        const double CentreY=Car.setup.contactTrack(Index<2)*Side;
        const FVector Patch(C*X-S*CentreY,S*X+C*CentreY,Contact.wheelZ[Index]-Contact.z);
        const double Squash=Casings[Index].Update(Wheels[Index],Index,Tyre,Drive.run.servicing());
        const FRotator Steering(0.,FMath::RadiansToDegrees(Car.roadWheelAngle(Index)),0.);
        const FQuat HubFrame=RoadInBody*Steering.Quaternion();
        const FVector Hub=ToBody.RotateVector(Patch*100.)+
            HubFrame.RotateVector(FVector(0.,(Car.setup.track*Side-CentreY)*100.,36.-Squash));
        const FQuat Spin=FRotator(-FMath::RadiansToDegrees(Tyre.rollingAngle),0.,0.).Quaternion();
        Wheels[Index]->SetRelativeLocationAndRotation(Hub,HubFrame*Spin);
        Calipers[Index]->SetRelativeLocationAndRotation(Hub,HubFrame);
        Rotors[Index]->SetRelativeRotation(Spin);
        // The upright aero guard tracks steering without tyre pitch or spin.
        if(Index<2) Deflectors[Index]->SetRelativeLocationAndRotation(Hub,Steering);
    }
    UpdateAeroHardware();
    UpdateCockpit();
    UpdatePitCrew();
    UpdateField();
    UpdateMirrors();
}

#include "ShanghaiOpening.inl"
#include "ShanghaiPreferences.inl"
#include "Tests/ShanghaiKeyboard.inl"
#include "ShanghaiPhoto.inl"

void AShanghaiCar::ReleaseControls()
{
    Drive.releaseSteering();
    StopRumble();
    WheelController.Suspend();
    DriverView={};
}

void AShanghaiCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalPlayerController()) return;
    static const bool bCapture = FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCapture"));
    if (bCapture && GetWorld()->WorldType == EWorldType::Game)
    {
        CaptureDrive();
        AnimateStage(DeltaSeconds,-1.f);
        return;
    }
    FreezeSprays(bPhoto || bHolding || bSettings);
    if(bReviewOpening) { OpeningReview(); return; }
    static const bool bKeyCheck=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiKeyboardCheck")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        FCString::Strifind(FCommandLine::Get(),TEXT("-UserDir="))!=nullptr;
    if(bKeyCheck && GetWorld()->WorldType==EWorldType::Game) {
        DeltaSeconds=1.f/60.f;
        KeyboardReview(PC);
    }
    if(Screen==EDriveScreen::Select && (PC->WasInputKeyJustPressed(EKeys::F2)||PC->WasInputKeyJustPressed(EKeys::F3) ||
        PC->WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick)))
        AdvanceSelect(0.f,true);
    if(PhotoInput(PC,DeltaSeconds))return;
    if(SettingsInput(PC))return;
    if(Screen==EDriveScreen::Opening || Screen==EDriveScreen::Walk)RaceAudio->SetScene(false,Drive.paint,EngineLevel*.1f,AmbientLevel*.1f,RadioLevel*.1f);
    const auto Press=[&](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
    const bool Accept=Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Bottom);
    if (Press(EKeys::V)) RaceAudio->ToggleMute();
    if (Press(EKeys::G) || (!bGarage && Press(EKeys::Gamepad_Special_Left))) { Garage(false); return; }
    if (bGarage && Press(EKeys::Zero)) { Garage(true); return; }
    if (Screen==EDriveScreen::Opening || Screen==EDriveScreen::Walk || Screen==EDriveScreen::Power)
    {
        AdvanceOpening(FMath::Min(DeltaSeconds,.1f),Accept || Press(EKeys::SpaceBar) || Press(EKeys::Escape)
            || Press(EKeys::Gamepad_FaceButton_Right) || Press(EKeys::LeftMouseButton));
        return;
    }
    if(!bGarage && (Press(EKeys::Escape)||Press(EKeys::Gamepad_Special_Right))) {
        bHolding=!bHolding;
        PauseChoice=0;
        ReleaseControls();
        return;
    }
    if(bHolding) {
        const int32 Prev=Press(EKeys::Up)||Press(EKeys::Gamepad_DPad_Up);
        const int32 Next=Press(EKeys::Down)||Press(EKeys::Gamepad_DPad_Down);
        PauseChoice=(PauseChoice+4+Next-Prev)%4;
        if(Press(EKeys::Gamepad_FaceButton_Right)) bHolding=false;
        else if(Press(EKeys::R) || (Accept && PauseChoice==2)) {
            if(Practice==5){ Garage(false); Practice=5; BeginBoarding(); }
            else StartDrive(Practice);
        }
        else if(Accept && PauseChoice==3) Garage(false);
        else if(Accept && PauseChoice==1) bSettings=true;
        else if(Accept) bHolding=false;
        return;
    }
    int32 ChosenMode = INDEX_NONE;
    if (PC->WasInputKeyJustPressed(EKeys::One)) ChosenMode = 0;
    if (PC->WasInputKeyJustPressed(EKeys::Two)) ChosenMode = 1;
    if (PC->WasInputKeyJustPressed(EKeys::Three)) ChosenMode = 2;
    if (Press(EKeys::Four)) ChosenMode=3;
    if (Press(EKeys::Five)) ChosenMode=4;
    if (Press(EKeys::Six)) ChosenMode=5;
    if (bGarage)
    {
        if(Press(EKeys::Tab) || Press(EKeys::Gamepad_FaceButton_Top)) bModeList=!bModeList;
        if(bModeList && (Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right))) { bModeList=false; return; }
        if (Press(EKeys::Escape)) { UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);return; }
        if (Press(EKeys::B)||Press(EKeys::Gamepad_FaceButton_Left)) ShowClay(!bClay);
        if (Press(EKeys::Gamepad_DPad_Up) || (bModeList && Press(EKeys::Up))) Practice=(Practice+5)%6;
        if (Press(EKeys::Gamepad_DPad_Down) || (bModeList && Press(EKeys::Down))) Practice=(Practice+1)%6;
        const int32 Orbit = int32(PC->IsInputKeyDown(EKeys::E)) - int32(PC->IsInputKeyDown(EKeys::Q));
        const int32 Lift = bModeList ? 0 : int32(PC->IsInputKeyDown(EKeys::Up)) - int32(PC->IsInputKeyDown(EKeys::Down));
        const int32 Scroll=int32(Press(EKeys::MouseScrollUp))-int32(Press(EKeys::MouseScrollDown));
        if (Orbit || Lift || Scroll)
        {
            Zoom=FMath::Clamp(Zoom-Scroll*.05f,.88f,1.13f);
            OrbitAngle = FMath::UnwindDegrees(OrbitAngle + Orbit*DeltaSeconds*66.);
            OrbitHeight = FMath::Clamp(OrbitHeight + Lift*DeltaSeconds*240., 64., 350.);
            AdjustCamera();
        }
        if (Press(EKeys::A) || Press(EKeys::Left) || Press(EKeys::Gamepad_DPad_Left))
            RequestCar(-1);
        if (Press(EKeys::D) || Press(EKeys::Right) || Press(EKeys::Gamepad_DPad_Right))
            RequestCar(1);
        if (ChosenMode != INDEX_NONE) {Practice=ChosenMode; bModeList=false;}
        AdvanceSelect(DeltaSeconds,Accept || Press(EKeys::LeftMouseButton));
        RaceAudio->SetScene(false,Drive.paint,EngineLevel*.1f,AmbientLevel*.1f,RadioLevel*.1f);
        RaceAudio->Intro(22.f);
        AnimateStage(DeltaSeconds,-1.f);
        if (Accept || Press(EKeys::LeftMouseButton))
        {
            if(Practice==5) BeginBoarding();
            else StartDrive(Practice);
        }
        return;
    }
    if (ChosenMode==5) {Garage(false);Practice=5;BeginBoarding();return;}
    if (ChosenMode != INDEX_NONE) StartDrive(ChosenMode);
    if (Press(EKeys::H)||Press(EKeys::Gamepad_DPad_Up)) bTelemetry=!bTelemetry;
    if (Press(EKeys::F)) { bFixedView=!bFixedView; Motion=bFixedView?0:1; AdjustCamera(); }
    const bool Answer=Press(EKeys::T)||Press(EKeys::Gamepad_DPad_Down);
    if (Drive.prologue.waiting()) {
        RadioAge=FMath::Min(10.f,RadioAge+DeltaSeconds);
        if (Answer || Accept) Drive.confirmRadio();
        else {
            RaceAudio->UpdateDrive(Drive);
            AnimateStage(DeltaSeconds,-1.f);
            return;
        }
    }
    else if (Answer) RaceAudio->RadioCheck();
    WheelMenu=FMath::Max(0.f,WheelMenu-DeltaSeconds);
    if (Press(EKeys::C)||Press(EKeys::Gamepad_FaceButton_Top))
    {
        bCockpit = !bCockpit;
        AdjustCamera();
    }
    if (Race.phase==shsim::RacePhase::Finished) { StopRumble(); return; }
    if ((Press(EKeys::R)||Press(EKeys::Gamepad_FaceButton_Right)) && Race.phase!=shsim::RacePhase::Grid)
    {
        Drive.recover();
        DriverView={};
        AdjustCamera();
    }
    if (Press(EKeys::P)||Press(EKeys::Gamepad_FaceButton_Left)) Drive.run.requestPit();
    if (Drive.run.servicing()) WheelMenu=0.f;
    else if (Press(EKeys::M)||Press(EKeys::Gamepad_DPad_Right)) {Drive.run.cycleTyre(true); WheelMenu=3.5f;}
    if (Press(EKeys::L)||Press(EKeys::Gamepad_DPad_Left)) Drive.limiter = !Drive.limiter;
    if (Press(EKeys::K)) Race.deploySafety();
    if (Press(EKeys::N))
    {
        if (Race.phase!=shsim::RacePhase::Idle) Race.toggleWeather();
        else WetTarget=WetTarget>.1 ? 0. : 1.;
    }

    shsim::DriverInput Demand;
    Demand.throttle = PC->IsInputKeyDown(EKeys::W) ? 1.0 : 0.0;
    Demand.brake = PC->IsInputKeyDown(EKeys::S) ? 1.0 : 0.0;
    Demand.steer = (PC->IsInputKeyDown(EKeys::D) ? 1.0 : 0.0)
                 - (PC->IsInputKeyDown(EKeys::A) ? 1.0 : 0.0);
    shsim::DriverInput Pad;
    Pad.throttle=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
    Pad.brake=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
    Pad.steer=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    const bool bFree=Race.phase!=shsim::RacePhase::Grid && !Drive.run.servicing();
    auto WheelInput=WheelController.Poll(bFree?DriverView.trail:0.);
    WheelInput.steer=shsim::wheelTravel(WheelInput.steer,WheelRange,WheelLock);
    Demand=shsim::combineInput(Demand,Pad,WheelInput);
    RunSession(DeltaSeconds,Demand,
        PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::Gamepad_RightShoulder),
        PC->IsInputKeyDown(EKeys::SpaceBar) || PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder));
    AnimateStage(DeltaSeconds,-1.f);
}

#include "ShanghaiOpeningHUD.inl"

void AShanghaiHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Car = Cast<AShanghaiCar>(GetOwningPawn());
    if (!Car || !Canvas || !GEngine) return;
    OpeningHUD(Car);
}
