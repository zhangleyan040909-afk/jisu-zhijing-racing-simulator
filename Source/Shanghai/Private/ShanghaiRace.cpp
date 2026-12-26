#include "ShanghaiRace.h"
#include "ShanghaiAudio.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "UnrealClient.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "InputCoreTypes.h"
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

    auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-24, 57, 0));
    Sun->SetAtmosphereSunLight(true);
    Sun->SetLightColor(FLinearColor(1.f,.72f,.48f));
    Sun->SetIntensity(9.8f);
    auto* Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
    Atmosphere->SetupAttachment(RootComponent);
    auto* Fill = CreateDefaultSubobject<USkyLightComponent>(TEXT("Ambient"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(.72f);
}

AShanghaiCar::AShanghaiCar()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("VehicleOrigin")));
    Body = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Monocoque"));
    Body->SetupAttachment(RootComponent);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SteeringWheel = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SteeringWheel"));
    SteeringWheel->SetupAttachment(RootComponent);
    SteeringWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
    }
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Game/Finishes/M_Surface.M_Surface"));
    Paint = Material.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> CoachAsset(TEXT("/Game/Finishes/M_Coachwork.M_Coachwork"));
    CoachPaint=CoachAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SmokeAsset(TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
    SmokePaint=SmokeAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mirror(TEXT("/Game/Finishes/M_RearView.M_RearView"));
    MirrorPaint=Mirror.Object;
    RearCamera=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("RearCamera"));
    RearCamera->SetupAttachment(RootComponent);
    RearCamera->SetRelativeLocationAndRotation(FVector(-90.,0.,102.),FRotator(-5.,180.,0.));
    RearCamera->FOVAngle=100.f;
    RearCamera->bCaptureEveryFrame=false;
    RearCamera->bCaptureOnMovement=false;
    RearCamera->bAlwaysPersistRenderingState=true;
    RearCamera->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
    RearCamera->ShowFlags.SetDynamicShadows(false);
    RearCamera->ShowFlags.SetMotionBlur(false);
    RearCamera->MaxViewDistanceOverride=26000.f;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("DriverView"));
    Camera->SetupAttachment(RootComponent);
    Camera->bUsePawnControlRotation = false;
    Camera->SetAutoActivate(true);
    Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->PostProcessSettings.AutoExposureBias = -.28f;
    Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
    Camera->PostProcessSettings.VignetteIntensity = .41f;
    Camera->PostProcessSettings.bOverride_BloomIntensity = true;
    Camera->PostProcessSettings.BloomIntensity = .42f;
    RaceAudio = CreateDefaultSubobject<UShanghaiAudio>(TEXT("RaceAudio"));
}

void AShanghaiCar::BeginPlay()
{
    Super::BeginPlay();
    bAutoCheck=FParse::Param(FCommandLine::Get(),TEXT("FirstDriveReview"));
    bTrailer=FParse::Param(FCommandLine::Get(),TEXT("FirstDriveFilm"));
    bBench=FParse::Param(FCommandLine::Get(),TEXT("FirstDriveBench"));
    ReadProgress();
    Drive.reset(0,Drive.paint);
    Drive.place(5350.,24.);
    Drive.run.compound=RaceTyre;
    Raceway = GetWorld()->SpawnActor<AShanghaiCircuit>();
    if (ensure(Raceway)) Raceway->BuildRoad(Drive.track);
    RearFeed=NewObject<UTextureRenderTarget2D>(this);
    RearFeed->RenderTargetFormat=ETextureRenderTargetFormat::RTF_RGBA16f;
    RearFeed->InitAutoFormat(640,192);
    RearCamera->TextureTarget=RearFeed;
    RearCamera->HideActorComponents(this);
    BuildCar();
    BuildCockpit();
    BuildStage();
    auto* Clay = UMaterialInstanceDynamic::Create(Paint, Body);
    Clay->SetVectorParameterValue(TEXT("Color"), FLinearColor(.76f,.77f,.79f));
    ClayPaint = Clay;
    Screen=bIntroSeen ? EDriveScreen::Home : EDriveScreen::Opening;
    bFirstDrive=!bIntroSeen;
    Intro=bIntroSeen?22.f:0.f;
    AdjustCamera();
    ApplyPose();
}

void AShanghaiCar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    RaceInput.Stop(Cast<APlayerController>(GetController()));
    SaveProgress();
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
    AdjustCamera();
}

void AShanghaiCar::AdjustCamera()
{
    // In the driver's view the lens is inside the head and halo geometry.
    for (int32 Section=5; Section<=7; ++Section)
        Body->SetMeshSectionVisible(Section,!InCockpit() && ((!bGarage && !bClay) || Section==7));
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
    Camera->SetFieldOfView(bCockpit ? 94.f : 78.f);
}

int32 AShanghaiCar::GetRadioCue() const { return RaceAudio->CurrentCue(); }
bool AShanghaiCar::IsRadioMuted() const { return RaceAudio->IsMuted(); }

void AShanghaiCar::SelectSetup(int32 NewSetup)
{
    const bool bChanged = Drive.paint != NewSetup;
    Drive.reset(0,NewSetup);
    if(bGarage) { Drive.place(5350.,24.); Drive.run.compound=RaceTyre; }
    Drive.run.bestLap = BestTimes[NewSetup];
    if (bChanged)
    {
        const bool bRestoreClay = bClay;
        ShowClay(false);
        BuildCar();
        ShownCompound = INDEX_NONE;
        ShowClay(bRestoreClay);
    }
    ApplyPose();
    AdjustCamera();
}

void AShanghaiCar::StartDrive(int32 Mode)
{
    ShowClay(false);
    bGarage = false;
    Screen = EDriveScreen::Racing;
    WheelMenu=0.f;
    Practice = Mode;
    bIntroSeen=true;
    Drive.reset(Mode==4?0:Mode,Drive.paint);
    if(Mode==0 || Mode==4 || Mode==1) Drive.run.compound=Drive.run.selected=RaceTyre;
    Drive.run.bestLap = BestTimes[Drive.paint];
    AdjustCamera();
    ApplyPose();
    RaceAudio->ResetDrive();
}

void AShanghaiCar::ApplyPose()
{
    const auto& Car = Drive.car;
    if (ShownCompound != Drive.run.compound)
    {
        ShownCompound = Drive.run.compound;
        const FLinearColor Sidewalls[] = {{.87f,.018f,.014f},{.957f,.488f,.013f},{.88f,.90f,.93f}};
        for (const auto& Wheel : Wheels)
            if (auto* Label = Cast<UMaterialInstanceDynamic>(Wheel->GetMaterial(3)))
                Label->SetVectorParameterValue(TEXT("Color"),Sidewalls[ShownCompound]);
    }
    const auto Contact = shsim::contactAt(Drive.track, Car);
    SetActorLocationAndRotation(FVector(Car.x*100, Car.y*100, Contact.z*100),
        FRotator(FMath::RadiansToDegrees(Contact.pitch), FMath::RadiansToDegrees(Car.yaw),
            FMath::RadiansToDegrees(Contact.roll)));
    for (int32 Index = 0; Index < Wheels.Num(); ++Index)
    {
        const double Yaw = Index < 2 ? FMath::RadiansToDegrees(Car.steering) : 0;
        // Fit residual wheel travel after the support plane accounts for pitch and roll.
        const double X = Index<2 ? Car.setup.frontArm : -Car.setup.rearArm;
        const double Y = Car.setup.track*(Index%2==0 ? -.5 : .5);
        const double GroundZ = Contact.z + X*FMath::Tan(Contact.pitch) - Y*FMath::Tan(Contact.roll);
        const double Travel = Contact.wheelZ[Index] - GroundZ;
        Wheels[Index]->SetRelativeLocationAndRotation(FVector(X,Y,.36+Travel)*100.,
            FRotator(-FMath::RadiansToDegrees(Drive.wheelSpin[Index]), Yaw, 0));
    }
    UpdateCockpit();
    UpdateMirrors();
}

void AShanghaiCar::UpdateMirrors()
{
    if (!InCockpit() || !RearFeed) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now-MirrorLast<1./30.) return;
    RearCamera->CaptureScene();
    MirrorLast=Now;
}

// A continuous camera track on the actual car. A pillar wipe at 14 s and
// the visor close at 30 s hide only the two intentional physical cuts.
void AShanghaiCar::DirectCamera()
{
    auto Blend=[this](float Start,float End){ return FMath::SmoothStep(Start,End,Intro); };
    auto Lens=[&](FVector Pos,FVector Target,float Fov) {
        Camera->SetRelativeLocationAndRotation(Pos,(Target-Pos).Rotation());
        Camera->SetFieldOfView(Fov);
    };
    if(Screen==EDriveScreen::Opening)
    {
        if(Intro<14.f)
        {
            const double A=Blend(3.f,15.f);
            Lens(FMath::Lerp(FVector(-4560,-4900,1390),FVector(-1190,-3150,800),A),
                 FMath::Lerp(FVector(7500,-2600,510),FVector(3120,-1550,255),A),57.f);
        }
        else
        {
            const double A=Blend(14.f,22.f);
            const double Angle=FMath::DegreesToRadians(48.);
            const double Radius=648.+137.*FMath::Square(FMath::Sin(Angle));
            const FVector Pos=FMath::Lerp(FVector(388,69,34),FVector(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),116),A);
            AdjustCamera();
            const auto Last=Camera->GetRelativeRotation();
            const auto Start=(FVector(216,0,28)-FVector(388,69,34)).Rotation();
            Camera->SetRelativeLocationAndRotation(Pos,FQuat::Slerp(Start.Quaternion(),Last.Quaternion(),A));
            Camera->SetFieldOfView(float(43+14*A));
        }
    }
    if(Screen==EDriveScreen::Walk)
    {
        const double A=Blend(22.f,30.5f);
        FVector Eye=FMath::Lerp(FVector(433,-287,149),FVector(-36,-89,137),A);
        Eye.Z+=1.95*FMath::Sin(8.6*Intro);
        Lens(Eye,FMath::Lerp(FVector(120,-22,51),FVector(-22,0,57),A),73.f);
    }
    if(Screen==EDriveScreen::Power)
    {
        double A=Blend(31.f,37.9f);
        Camera->SetRelativeLocationAndRotation(FVector(-51,0,98.5+2.7*(1.-A)),FRotator(-18.+11.*A,0.,0.));
        Camera->SetFieldOfView(float(79.+15.*A));
        UpdateCockpit();
    }
    if(Screen==EDriveScreen::Racing && bCockpit && bShake)
    {
        const double Speed=FMath::Clamp(Drive.car.speed/86.,0.,1.);
        const double Jitter=.042+.14*Speed+.41*Drive.kerbSound+.31*Drive.looseSound;
        const double Brake=FMath::Clamp(-Drive.car.longitudinalAccel/41.,-.45,1.);
        Camera->SetRelativeLocation(FVector(-51.+Brake*1.4,0.,98.5+FMath::Sin(103.*Motion)*Jitter));
        Camera->SetRelativeRotation(FRotator(-7.-Brake*.72+FMath::Sin(79.*Motion)*Jitter*.18,
            FMath::Clamp(Drive.car.yawRate*1.2,-1.6,1.6),0.));
    }
}

void AShanghaiCar::ReadProgress()
{
    if(bAutoCheck || bTrailer || bBench) return;
    static const TCHAR* Section=TEXT("Shanghai.FirstDrive");
    GConfig->GetBool(Section,TEXT("Seen"),bIntroSeen,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Completed"),bFinished,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Chinese"),bChinese,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Motion"),bShake,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Map"),bMap,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Feedback"),bFeedback,GGameUserSettingsIni);
    bool Muted=false;
    GConfig->GetBool(Section,TEXT("Muted"),Muted,GGameUserSettingsIni);
    if(Muted!=RaceAudio->IsMuted()) RaceAudio->ToggleMute();
    auto Number=[&](const TCHAR* K,double& V) {
        GConfig->GetDouble(Section,K,V,GGameUserSettingsIni);
        if(!FMath::IsFinite(V) || V<0.) V=0.;
    };
    Number(TEXT("Km"),TotalDistance); Number(TEXT("Laps"),Laps); Number(TEXT("Stops"),Stops);
    for(int32 I=0;I<3;++I) Number(*FString::Printf(TEXT("Best%d"),I),BestTimes[I]);
    auto Choice=[&](const TCHAR* K,int32& V) {
        GConfig->GetInt(Section,K,V,GGameUserSettingsIni);
        V=FMath::Clamp(V,0,2);
    };
    Choice(TEXT("Car"),Drive.paint); Choice(TEXT("Tyre"),RaceTyre);
    Choice(TEXT("Quality"),Quality); Choice(TEXT("Limit"),FrameLimit);
    if(auto* Settings=GEngine->GetGameUserSettings()){
        Settings->SetOverallScalabilityLevel(Quality+1);
        Settings->SetFrameRateLimit(FrameLimit==0?30.f:FrameLimit==1?60.f:120.f);
        Settings->ApplyNonResolutionSettings();
    }
}
void AShanghaiCar::SaveProgress()
{
    if(!GConfig || bAutoCheck || bTrailer || bBench) return;
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCapture"))) return;
#endif
    static const TCHAR* Section=TEXT("Shanghai.FirstDrive");
    GConfig->SetBool(Section,TEXT("Seen"),bIntroSeen,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Completed"),bFinished,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Chinese"),bChinese,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Motion"),bShake,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Muted"),RaceAudio->IsMuted(),GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Map"),bMap,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Feedback"),bFeedback,GGameUserSettingsIni);
    GConfig->SetDouble(Section,TEXT("Km"),TotalDistance,GGameUserSettingsIni);
    GConfig->SetDouble(Section,TEXT("Laps"),Laps,GGameUserSettingsIni);
    GConfig->SetDouble(Section,TEXT("Stops"),Stops,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Car"),Drive.paint,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Tyre"),RaceTyre,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Quality"),Quality,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Limit"),FrameLimit,GGameUserSettingsIni);
    for(int32 I=0;I<3;++I) GConfig->SetDouble(Section,*FString::Printf(TEXT("Best%d"),I),BestTimes[I],GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
    LastSavedTime=HUDClock;
}
void AShanghaiCar::ChangeSetting(int32 Direction)
{
    auto* Settings=GEngine->GetGameUserSettings();
    switch(OptionIndex)
    {
    case 0: Quality=(Quality+Direction+3)%3;
        if(Settings) Settings->SetOverallScalabilityLevel(Quality+1); break;
    case 1: FrameLimit=(FrameLimit+Direction+3)%3;
        if(Settings) Settings->SetFrameRateLimit(FrameLimit==0?30.f:FrameLimit==1?60.f:120.f); break;
    case 2: RaceAudio->ToggleMute(); break;
    case 3: bChinese=!bChinese; break;
    case 4: bMap=!bMap; break;
    case 5: bShake=!bShake; AdjustCamera(); break;
    case 6: bFeedback=!bFeedback; break;
    case 7:
        if(Settings) {
            bool Windowed=Settings->GetFullscreenMode()==EWindowMode::Windowed;
            Settings->SetFullscreenMode(Windowed?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
            Settings->SetScreenResolution(Windowed?Settings->GetDesktopResolution():FIntPoint(1280,720));
            Settings->ApplyResolutionSettings(false);
            Settings->ConfirmVideoMode();
        }
        break;
    default: Screen=PreviousScreen; return;
    }
    if(Settings && (OptionIndex<=1 || OptionIndex==7)) {Settings->ApplyNonResolutionSettings(); Settings->SaveSettings();}
    SaveProgress();
}
void AShanghaiCar::OpenGarage(bool bStory)
{
    RaceInput.Stop(Cast<APlayerController>(GetController()));
    RaceAudio->ResetDrive();
    bGarage=true; bCockpit=false; bFirstDrive=bStory;
    Screen=bStory?EDriveScreen::Select:EDriveScreen::Home;
    Intro=22.f; Zoom=1.f; OrbitHeight=116.; OrbitAngle=48.;
    ShowClay(false);
    if(bStory) { Practice=3; RaceTyre=0; } else bIntroSeen=true;
    SelectSetup(Drive.paint);
    SaveProgress();
}
void AShanghaiCar::ResumeDrive()
{
    Screen=EDriveScreen::Racing;
    AdjustCamera();
}
void AShanghaiCar::UpdateScreen(APlayerController* PC,float Dt)
{
    using S=EDriveScreen;
    auto K=bBench?FShanghaiKeys{}:RaceInput.Poll(PC);
    if(bBench) BenchInput(K,Dt);
    auto Tap=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    const bool Click=Tap(EKeys::LeftMouseButton);
    float MX=-1,MY=-1;
    if(Click) {
        int32 W,H;
        PC->GetViewportSize(W,H);
        const float Scale=FMath::Max(.1f,FMath::Min(W/1280.f,H/720.f));
        PC->GetMousePosition(MX,MY);
        MX=(MX-W*.5f)/Scale+640; MY=(MY-H*.5f)/Scale+360;
    }
    auto Move=[&](int32& Current,int32 Count,float Y,float Line,float X=54,float Width=310){
        Current=(Current+Count+int32(K.Down)-int32(K.Up))%Count;
        int32 Row=FMath::FloorToInt((MY-Y)/Line);
        if(Click && MX>=X && MX<X+Width && Row>=0 && Row<Count) {Current=Row;return true;}
        return K.Accept;
    };
    if(Tap(EKeys::V)) {RaceAudio->ToggleMute();SaveProgress();}
    if(Tap(EKeys::F11)) {int32 Prev=OptionIndex;OptionIndex=7;ChangeSetting(1);OptionIndex=Prev;}
    if(Screen==S::Opening || Screen==S::Walk || Screen==S::Power)
    {
        const bool Skip=K.Accept || K.Back || Tap(EKeys::SpaceBar) || Click;
        Intro+=FMath::Min(Dt,.1f);
        if(Screen==S::Opening && (Skip || Intro>=22.f)) { OpenGarage(true); return; }
        if(Screen==S::Walk && Intro>=30.45f)
        {
            Screen=S::Power; bGarage=false; bCockpit=true;
            Drive.place(5350.,14.); AdjustCamera(); ApplyPose();
        }
        if(Screen!=S::Opening && (Skip || Intro>=38.f))
        {
            Intro=38; bCockpit=true;
            StartDrive(3); SaveProgress(); return;
        }
        DirectCamera();
        return;
    }
    if(Screen==S::Options)
    {
        if(K.Back){Screen=PreviousScreen;return;}
        if(Move(OptionIndex,9,171,43,67,485) || K.Right || K.Left) ChangeSetting(K.Left?-1:1);
        return;
    }
    if(Screen==S::Record)
    {
        if(K.Back || K.Accept || Click) Screen=S::Home;
        return;
    }
    if(Screen==S::Quit)
    {
        if(K.Left || K.Right) QuitIndex=1-QuitIndex;
        if(K.Back){ Screen=PreviousScreen;return; }
        bool Hit=Click && MY>369 && MY<430 && MX>467 && MX<814;
        if(Hit) QuitIndex=MX>=640?1:0;
        if(K.Accept || Hit) {
            if(QuitIndex) {SaveProgress(); FPlatformMisc::RequestExit(false);}
            else Screen=PreviousScreen;
        }
        return;
    }
    if(Screen==S::Pause)
    {
        if(K.Back || K.Pause){ResumeDrive();return;}
        if(Move(PauseIndex,5,248,48))
        {
            if(PauseIndex==0) ResumeDrive();
            if(PauseIndex==1) StartDrive(Practice);
            if(PauseIndex==2) {PreviousScreen=Screen;Screen=S::Options;}
            if(PauseIndex==3) OpenGarage(false);
            if(PauseIndex==4) {PreviousScreen=Screen;Screen=S::Quit; QuitIndex=0;}
        }
        return;
    }
    int32 Quick=Tap(EKeys::One)?0:Tap(EKeys::Two)?1:Tap(EKeys::Three)?2:-1;
    if(Screen==S::Home)
    {
        bool Start=Move(MenuIndex,8,197,47);
        if(K.Back) {PreviousScreen=Screen;Screen=S::Quit;QuitIndex=0;return;}
        if(Quick!=-1){MenuIndex=Quick==0?1:Quick==1?3:4;Start=true;}
        if(Start)
        {
            if(MenuIndex==0) {
                OpenGarage(true); Screen=S::Opening; Intro=0; DirectCamera();
            } else if(MenuIndex<5) {
                const int32 Modes[]={3,0,4,1,2};
                Practice=Modes[MenuIndex]; Screen=S::Select; bFirstDrive=false;
            } else if(MenuIndex==5) Screen=S::Record;
            else if(MenuIndex==6) {PreviousScreen=Screen;Screen=S::Options;}
            else {PreviousScreen=Screen;Screen=S::Quit;QuitIndex=0;}
        }
        return;
    }
    if(Screen==S::Select)
    {
        if(K.Back || Tap(EKeys::G) || (Click && MY>=620 && MX<390)) {OpenGarage(false);return;}
        if(Quick!=-1){Practice=Quick;bFirstDrive=false;}
        if(Tap(EKeys::B)) ShowClay(!bClay);
        float Orbit=int32(PC->IsInputKeyDown(EKeys::E))-int32(PC->IsInputKeyDown(EKeys::Q))+PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
        float Lift=int32(PC->IsInputKeyDown(EKeys::Up))-int32(PC->IsInputKeyDown(EKeys::Down))+PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
        int32 Scroll=int32(Tap(EKeys::MouseScrollDown))-int32(Tap(EKeys::MouseScrollUp));
        if(Orbit || Lift || Scroll){
            OrbitAngle=FMath::UnwindDegrees(OrbitAngle+Orbit*Dt*63.);
            OrbitHeight=FMath::Clamp(OrbitHeight+Lift*Dt*173.,52.,360.);
            Zoom=FMath::Clamp(Zoom+.07f*Scroll,.68f,1.04f); AdjustCamera();
        }
        int32 Choice=Drive.paint;
        if(K.Left || K.Right) Choice=(Choice+3+int32(K.Right)-int32(K.Left))%3;
        if(Click && MY>=222 && MY<402 && MX>54 && MX<390) Choice=FMath::FloorToInt((MY-222)/60);
        if(Choice!=Drive.paint) SelectSetup(Choice);
        if(!bFirstDrive && Practice!=2 && (K.Tyre || (Click && MY>=415 && MY<474 && MX<390))){
            RaceTyre=(RaceTyre+1)%3;Drive.run.compound=RaceTyre;ApplyPose();
        }
        if(K.Accept || (Click && MY>=512 && MY<570 && MX>=54 && MX<390))
        {
            ShowClay(false);
            if(bFirstDrive){Intro=22.f; Screen=S::Walk; DirectCamera();}
            else {bCockpit=false;StartDrive(Practice);}
            SaveProgress();
        }
        return;
    }
    if(K.Pause || K.Back || (!bAutoCheck && !bTrailer && !bBench && !FApp::HasFocus()))
    {
        RaceInput.Stop(PC);PauseIndex=0;Screen=S::Pause;SaveProgress();return;
    }
    if(Tap(EKeys::G)) {OpenGarage(false);return;}
    if(Quick!=-1) StartDrive(Quick);
    if(K.Confirm){ if(!Drive.confirmRadio()) RaceAudio->RadioCheck(); }
    if(K.Camera) { bCockpit=!bCockpit;AdjustCamera(); }
    if(K.Recover) {
        if(Drive.run.missedBox && Drive.lane()){
            Drive.place(5240.,14.);Drive.limiter=true;Drive.run.valid=false;
            if(!Drive.run.requested) Drive.run.requestPit();
        } else Drive.recover();
    }
    if(K.Pit) {Drive.run.requestPit();WheelMenu=3.f;}
    if(K.Tyre) {Drive.run.cycleTyre();WheelMenu=5.f;}
    if(K.Limiter) Drive.limiter=!Drive.limiter;
    int32 OldStops=Drive.run.stops,OldLap=Drive.run.lap;
    double Time=Drive.run.clock;
    Drive.advance(Dt,K.Demand);
    if(bFeedback && !bBench) RaceInput.Feedback(PC, Drive, Dt);
    TotalDistance+=FMath::Max(0.,Drive.run.clock-Time)*Drive.car.speed*.001;
    if(Drive.run.lap>OldLap && Drive.run.lastValid && Practice!=4) ++Laps;
    if(Drive.run.stops>OldStops) ++Stops;
    if(Drive.prologue.phase==shsim::Phase::Complete) bFinished=true;
    if(Practice!=4) BestTimes[Drive.paint]=Drive.run.bestLap;
    if(Drive.run.lap>OldLap || Drive.run.stops>OldStops || HUDClock-LastSavedTime>30) SaveProgress();
    ApplyPose(); DirectCamera();
}

void AShanghaiCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !PC->IsLocalPlayerController()) return;
    using S=EDriveScreen;
    HUDClock+=DeltaSeconds;
    WheelMenu=FMath::Max(0.f,WheelMenu-DeltaSeconds);
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCapture")) && GetWorld()->WorldType==EWorldType::Game){
        Screen=bGarage?S::Select:S::Racing;
        CaptureDrive();
        AnimateStage(DeltaSeconds,-1.f);return;
    }
#endif
    if(bAutoCheck || bTrailer){ Review(DeltaSeconds);return; }
    bool Mouse=Screen!=S::Racing && Screen!=S::Walk && Screen!=S::Power && Screen!=S::Opening;
    if(!bBench && Mouse!=PC->bShowMouseCursor) {
        PC->SetShowMouseCursor(Mouse);
        if(Mouse) PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        else PC->SetInputMode(FInputModeGameOnly());
    }
    Motion+=DeltaSeconds;
    UpdateScreen(PC,DeltaSeconds);
    if(Screen==S::Pause || (Screen==S::Options && !bGarage) || Screen==S::Quit) return;
    if(Screen==S::Racing) RaceAudio->UpdateDrive(Drive); else RaceAudio->SetIntro(Intro);
    AnimateStage(DeltaSeconds,Screen==S::Walk ? Intro-22.f:-1.f);
}

#include "FirstDriveReview.inl"
#include "FirstDriveHUD.inl"
