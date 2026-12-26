#include "ShanghaiRace.h"
#include "ShanghaiAudio.h"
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

    auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    KeyLight = Sun;
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-39, -37, 0));
    Sun->SetAtmosphereSunLight(true);
    Sun->SetLightSourceAngle(.84f);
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
    Clouds->SetViewSampleCountScale(.46f);
    Clouds->SetReflectionViewSampleCountScale(.24f);
    Clouds->SetShadowViewSampleCountScale(.36f);
    auto* Fill = CreateDefaultSubobject<USkyLightComponent>(TEXT("Ambient"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(1.03f);
    Mist=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("CircuitHaze"));
    Mist->SetupAttachment(RootComponent);
    Mist->SetMobility(EComponentMobility::Movable);
    Mist->SetStartDistance(4600.f);
    Mist->SetFogDensity(.007f);
}

void AShanghaiCircuit::SetMorning(bool bEnabled)
{
    if(bDawn==bEnabled) return;
    bDawn=bEnabled;
    KeyLight->SetRelativeRotation(bDawn?FRotator(-24,57,0):FRotator(-39,-37,0));
    KeyLight->SetLightColor(bDawn?FLinearColor(1.f,.72f,.48f):FLinearColor::White);
    Moisture=INDEX_NONE;
    SetWeather(0.);
}

void AShanghaiCircuit::SetWeather(double Wetness)
{
    const int32 Level=FMath::RoundToInt(Wetness*100.);
    if (Moisture==Level) return;
    Moisture=Level;
    const float Amount=Level*.01f;
    KeyLight->SetIntensity((bDawn?9.8f:7.25f)-5.95f*Amount);
    Mist->SetFogDensity((bDawn?.010f:.007f)+.045f*Amount);
    for (int32 Index : {1,2,3,4,8,9,10,11,12})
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
    RearCamera->SetupAttachment(RootComponent);
    RearCamera->SetRelativeLocationAndRotation(FVector(-90.,0.,102.),FRotator(-5.,180.,0.));
    RearCamera->FOVAngle=100.f;
    RearCamera->bCaptureEveryFrame=false;
    RearCamera->bCaptureOnMovement=false;
    RearCamera->bAlwaysPersistRenderingState=true;
    RearCamera->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
    RearCamera->ShowFlags.SetDynamicShadows(false);
    RearCamera->ShowFlags.SetMotionBlur(false);
    RearCamera->ShowFlags.SetCloud(false);
    RearCamera->MaxViewDistanceOverride=26000.f;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("DriverView"));
    Camera->SetupAttachment(RootComponent);
    Camera->bUsePawnControlRotation = false;
    Camera->SetAutoActivate(true);
    Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->PostProcessSettings.AutoExposureBias = .1f;
    Camera->PostProcessSettings.bOverride_AmbientOcclusionIntensity=true;
    Camera->PostProcessSettings.AmbientOcclusionIntensity=.88f;
    Camera->PostProcessSettings.bOverride_AmbientOcclusionRadius=true;
    Camera->PostProcessSettings.AmbientOcclusionRadius=68.f;
    RaceAudio = CreateDefaultSubobject<UShanghaiAudio>(TEXT("RaceAudio"));
}

void AShanghaiCar::BeginPlay()
{
    Super::BeginPlay();
    Drive.reset();
    Raceway = GetWorld()->SpawnActor<AShanghaiCircuit>();
    if (ensure(Raceway)) Raceway->BuildRoad(Drive.track);
    RearFeed=NewObject<UTextureRenderTarget2D>(this);
    RearFeed->RenderTargetFormat=ETextureRenderTargetFormat::RTF_RGBA16f;
    RearFeed->InitAutoFormat(640,192);
    RearCamera->TextureTarget=RearFeed;
    RearCamera->HideActorComponents(this);
    BuildCar();
    BuildCockpit();
    BuildGloves();
    bFixedView=FParse::Param(FCommandLine::Get(),TEXT("FixedCamera"));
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
        Screen=EDriveScreen::Select;
        bOpeningStage=false;
        Practice=0;
        AdjustCamera();
        ApplyPose();
    }
    else {
        BuildStage();
        Garage(!FParse::Param(FCommandLine::Get(),TEXT("SkipIntro")));
    }
}

void AShanghaiCar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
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
    for(int32 I=69;I<=71;++I) SteeringWheel->SetMeshSectionVisible(I,InCockpit());
    for(const auto& Sleeve:Forearms) Sleeve->SetVisibility(InCockpit());
    if(InCockpit()) PoseForearms();
    Body->SetMeshSectionVisible(8,InCockpit());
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
    if(bOpeningStage && bGarage) { Drive.run.compound=0; Drive.place(5350.,24.); }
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
    WheelController.Suspend();
    ShowClay(false);
    bGarage = false;
    bOpeningStage=false;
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
    Drive.run.bestLap = BestTimes[Drive.paint];
    AdjustCamera();
    ApplyPose();
    RaceAudio->ResetDrive();
    if(Mode==5) RaceAudio->UpdateDrive(Drive);
}

void AShanghaiCar::UpdateMirrors()
{
    if (!InCockpit() || !RearFeed) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now-MirrorLast<1./30.) return;
    RearCamera->CaptureScene();
    MirrorLast=Now;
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
    const auto Contact = shsim::contactAt(Drive.track, Car, Drive.wetness);
    SetActorLocationAndRotation(FVector(Car.x*100, Car.y*100, Contact.z*100),
        FRotator(FMath::RadiansToDegrees(Contact.pitch), FMath::RadiansToDegrees(Car.yaw),
            FMath::RadiansToDegrees(Contact.roll)));
    for (int32 Index = 0; Index < Wheels.Num(); ++Index)
    {
        const double Yaw = FMath::RadiansToDegrees(Car.roadWheelAngle(Index));
        // Fit residual wheel travel after the support plane accounts for pitch and roll.
        const double X = Index<2 ? Car.setup.frontArm : -Car.setup.rearArm;
        const double Y = Car.setup.track*(Index%2==0 ? -.5 : .5);
        const double GroundZ = Contact.z + X*FMath::Tan(Contact.pitch) - Y*FMath::Tan(Contact.roll);
        const double Travel = Contact.wheelZ[Index] - GroundZ;
        Wheels[Index]->SetRelativeLocationAndRotation(FVector(X,Y,.36+Travel)*100.,
            FRotator(-FMath::RadiansToDegrees(Car.wheels[Index].rollingAngle), Yaw, 0));
        if(Index<2)
            Deflectors[Index]->SetRelativeLocationAndRotation(
                Wheels[Index]->GetRelativeLocation(),FRotator(0.,Yaw,0.));
    }
    UpdateAeroHardware();
    UpdateCockpit();
    UpdatePitCrew();
    UpdateField();
    UpdateMirrors();
}

#include "ShanghaiOpening.inl"

void AShanghaiCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalPlayerController()) return;
    static const bool bCapture = FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCapture"));
    if (bCapture && GetWorld()->WorldType == EWorldType::Game)
    {
        CaptureDrive();
        return;
    }
    if(bReviewOpening) { OpeningReview(); return; }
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
    int32 ChosenMode = INDEX_NONE;
    if (PC->WasInputKeyJustPressed(EKeys::One)) ChosenMode = 0;
    if (PC->WasInputKeyJustPressed(EKeys::Two)) ChosenMode = 1;
    if (PC->WasInputKeyJustPressed(EKeys::Three)) ChosenMode = 2;
    if (Press(EKeys::Four)) ChosenMode=3;
    if (Press(EKeys::Five)) ChosenMode=4;
    if (Press(EKeys::Six)) ChosenMode=5;
    if (bGarage)
    {
        if (Press(EKeys::Escape)) { UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);return; }
        if (Press(EKeys::B)||Press(EKeys::Gamepad_FaceButton_Left)) ShowClay(!bClay);
        if (Press(EKeys::Gamepad_DPad_Up)) Practice=(Practice+5)%6;
        if (Press(EKeys::Gamepad_DPad_Down)) Practice=(Practice+1)%6;
        const int32 Orbit = int32(PC->IsInputKeyDown(EKeys::E)) - int32(PC->IsInputKeyDown(EKeys::Q));
        const int32 Lift = int32(PC->IsInputKeyDown(EKeys::Up)) - int32(PC->IsInputKeyDown(EKeys::Down));
        const int32 Scroll=int32(Press(EKeys::MouseScrollUp))-int32(Press(EKeys::MouseScrollDown));
        if (Orbit || Lift || Scroll)
        {
            Zoom=FMath::Clamp(Zoom-Scroll*.05f,.88f,1.13f);
            OrbitAngle = FMath::UnwindDegrees(OrbitAngle + Orbit*DeltaSeconds*66.);
            OrbitHeight = FMath::Clamp(OrbitHeight + Lift*DeltaSeconds*240., 64., 350.);
            AdjustCamera();
        }
        if (Press(EKeys::A) || Press(EKeys::Left) || Press(EKeys::Gamepad_DPad_Left))
            SelectSetup((Drive.paint+2)%3);
        if (Press(EKeys::D) || Press(EKeys::Right) || Press(EKeys::Gamepad_DPad_Right))
            SelectSetup((Drive.paint+1)%3);
        if (ChosenMode != INDEX_NONE) Practice = ChosenMode;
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
    if (Press(EKeys::Escape)||Press(EKeys::Gamepad_Special_Right))
    {
        bHolding=!bHolding;
        StopRumble();
        WheelController.Suspend();
        DriverView.trail=DriverView.buzz=0.;
        // Paused frames stop feeding the short PCM queue. Preserve the current radio exchange.
    }
    if (bHolding) return;
    if (Press(EKeys::H)||Press(EKeys::Gamepad_DPad_Up)) bTelemetry=!bTelemetry;
    if (Press(EKeys::F)) { bFixedView=!bFixedView; AdjustCamera(); }
    const bool Answer=Press(EKeys::T)||Press(EKeys::Gamepad_DPad_Down);
    if (Drive.prologue.waiting()) {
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
    if (Press(EKeys::M)||Press(EKeys::Gamepad_DPad_Right)) {Drive.run.cycleTyre(); WheelMenu=3.5f;}
    if (Press(EKeys::L)||Press(EKeys::Gamepad_DPad_Left)) Drive.limiter = !Drive.limiter;
    if (Press(EKeys::K)) Race.deploySafety();
    if (Press(EKeys::N))
    {
        if (Race.phase!=shsim::RacePhase::Idle) Race.toggleWeather();
        else WetTarget=WetTarget>.1 ? 0. : .78;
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
    if(Car->Screen!=EDriveScreen::Racing || (Car->Practice==5 && !Car->bHolding && (!Car->bTelemetry || Car->Drive.prologue.waiting())))
    {
        OpeningHUD(Car);
        return;
    }
    const auto& Sim = Car->GetDrive();
    const auto& Run = Sim.run;
    const auto& Race = Car->GetRace();
    using shsim::RacePhase;
    const float Scale = FMath::Clamp(FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 720.f), .5f, 2.6f);
    const float Bottom = Canvas->SizeY - 110*Scale;
    const FLinearColor Panel(.009f,.017f,.032f,.86f), Accent(0.f,.87f,.76f);
    const FLinearColor Caution(1.f,.52f,.08f);
    const TCHAR* Tyres[] = {TEXT("SOFT"),TEXT("MEDIUM"),TEXT("HARD")};
    auto Row = [&](float Y, const FString& Line, FLinearColor Ink, float Size = 1.f)
    {
        DrawText(Line, Ink, 32*Scale, Y, GEngine->GetMediumFont(), Size*Scale);
    };
    const TCHAR* State = Race.phase==RacePhase::Qualifying ? (Run.valid?TEXT("QUALI"):TEXT("INVALID")) :
        Race.showField()?TEXT("RACE"):Run.valid ? TEXT("TIMED") : Run.outLap ? TEXT("OUT LAP") :
        (Car->GetPractice()!=0 && Run.lap==1 ? TEXT("PRACTICE") : TEXT("INVALID"));
    if (Sim.wetness>.01)
    {
        const double Clock=GetWorld()->GetTimeSeconds();
        const float Speed=static_cast<float>(Sim.car.speed*.28);
        for (int32 I=0; I<int32(190*Sim.wetness); ++I)
        {
            const float X=FMath::Frac((I*79%197)/197.f+.019f*Clock)*Canvas->SizeX;
            const float Y=FMath::Frac(I*.317+Clock*(1.31+.08*(I%7)))*Canvas->SizeY;
            DrawLine(X,Y,X+4*Scale,Y+(11+Speed)*Scale,FLinearColor(.68f,.8f,.96f,.24f),.93f*Scale);
        }
    }
    DrawRect(Panel, 18*Scale, 16*Scale, 475*Scale, 100*Scale);
    DrawRect(Accent,18*Scale,16*Scale,4*Scale,100*Scale);
    const int32 LapMillis = FMath::RoundToInt(Run.lapTime*1000.);
    Row(24*Scale, FString::Printf(TEXT("SHANGHAI    LAP %02d     %02d:%02d.%03d    %s"),
        Race.showField()?Race.lap:Run.lap, LapMillis/60000, (LapMillis/1000)%60, LapMillis%1000, State),
        Run.valid ? Accent : Caution, 1.22f);
    // Bake the circuit outline once, then draw sector gates and the live car.
    struct FMap
    {
        FVector2D P[181];
        double Left=1.e6, Top=1.e6, Span=1.;
        explicit FMap(const shsim::Circuit& Track)
        {
            double Right=-1.e6, Base=-1.e6;
            for (int32 I=0; I<=180; ++I)
            {
                const auto Point = Track.at(shsim::Session::length*I/180.);
                P[I]=FVector2D(-Point.x,-Point.y);
                Left=FMath::Min(Left,P[I].X); Top=FMath::Min(Top,P[I].Y);
                Right=FMath::Max(Right,P[I].X); Base=FMath::Max(Base,P[I].Y);
            }
            Span=FMath::Max(Right-Left,Base-Top);
        }
    };
    static const FMap Map(Sim.track);
    const float MapX=Canvas->SizeX-183*Scale;
    auto MapPoint = [&](FVector2D P)
    {
        return FVector2D(MapX,32*Scale)+(P-FVector2D(Map.Left,Map.Top))*(149.*Scale/Map.Span);
    };
    DrawRect(Panel,MapX-15*Scale,16*Scale,180*Scale,198*Scale);
    for (int32 I=1; I<=180; ++I)
    {
        const auto A=MapPoint(Map.P[I-1]), B=MapPoint(Map.P[I]);
        DrawLine(A.X,A.Y,B.X,B.Y,FLinearColor::White,2.3f*Scale);
    }
    for (double Station : {0.,1430.,2999.})
    {
        const auto Gate=Sim.track.at(Station);
        const auto P=MapPoint(FVector2D(-Gate.x,-Gate.y));
        DrawRect(Accent,P.X-3*Scale,P.Y-3*Scale,6*Scale,6*Scale);
    }
    if (Race.showField())
        for (const auto& Bot : Race.bots)
        {
            const auto Point=Sim.track.at(Bot.s);
            const auto Pixel=MapPoint(FVector2D(-Point.x,-Point.y));
            DrawRect(FLinearColor(.92f,.02f,.12f),Pixel.X-3*Scale,Pixel.Y-3*Scale,6*Scale,6*Scale);
        }
    const auto Dot=MapPoint(FVector2D(-Sim.car.x,-Sim.car.y));
    DrawRect(Panel,Dot.X-6*Scale,Dot.Y-6*Scale,12*Scale,12*Scale);
    DrawRect(Caution,Dot.X-4*Scale,Dot.Y-4*Scale,8*Scale,8*Scale);
    int32 Turn=0;
    while (Turn<16 && shsim::Circuit::TurnS[Turn]<Sim.road.s) ++Turn;
    const double Distance=shsim::Circuit::TurnS[Turn%16]+(Turn==16 ? shsim::Session::length : 0.)-Sim.road.s;
    DrawText(FString::Printf(TEXT("T%02d      %04.0f m"),Turn%16+1,Distance),Accent,MapX+12*Scale,185*Scale,
        GEngine->GetMediumFont(),1.04f*Scale);
    const auto Split = [&](int32 Index)
    {
        if (Run.sector[Index]<=0) return FString(TEXT("---"));
        return FString::Printf(TEXT("%s%.3f"), Index<Run.completedSectors ? TEXT("") : TEXT("prev "), Run.sector[Index]);
    };
    Row(54*Scale, FString::Printf(TEXT("S1 %s    S2 %s    S3 %s"),
        *Split(0), *Split(1), *Split(2)), FLinearColor::White);
    Row(81*Scale, FString::Printf(TEXT("BEST  %.3f     LAST  %.3f     %04.0f / 5451 m"),
        Run.bestLap, Run.lastLap, Sim.road.s), FLinearColor::White);

    FString Status = FString::Printf(TEXT("P PIT %s    M NEXT %s    L LIMITER %s"),
        Run.requested ? TEXT("YES") : TEXT("NO"), Tyres[Run.selected],
        Sim.limiter ? TEXT("ON") : TEXT("OFF"));
    if (Run.servicing()) Status = FString::Printf(TEXT("HOLD    Changing to %s    %.2f s"), Tyres[Run.selected], Run.serviceLeft);
    else if (Sim.lane() && Sim.road.s<=230.)
    {
        Status = Sim.road.s<=150. ?
            FString::Printf(TEXT("LIMIT 80 km/h     Merge left in %.0f m"),150.-Sim.road.s) :
            FString::Printf(TEXT("MERGE LEFT     %.0f m remaining    %s"),230.-Sim.road.s,Sim.limiter ? TEXT("L release limiter") : TEXT(""));
    }
    else if (Run.missedBox && Sim.road.s>=shsim::Session::boxS) Status = TEXT("Missed box. Press P to queue another stop");
    else if (Run.requested && Sim.lane() && Sim.road.s<=shsim::Session::boxS+4.)
        Status = FString::Printf(TEXT("BOX %+.1f m   Offset %+.1f    M %s    L %s"),
            shsim::Session::boxS-Sim.road.s, Sim.road.offset-shsim::Session::boxOffset, Tyres[Run.selected],
            Sim.limiter ? TEXT("ON") : TEXT("OFF"));
    if (Run.speeding && Sim.lane()) Status += TEXT("    PIT SPEED!");
    if (Car->InCockpit())
    {
        // Leave the wheel, driver display and shift lights clear.
        DrawRect(Panel,18*Scale,Bottom+32*Scale,314*Scale,66*Scale);
        Row(Bottom+40*Scale,FString::Printf(TEXT("%s    %.0f C   %.0f%% wear"),Tyres[Run.compound],
            Run.temperature,Run.wear*100),FLinearColor::White,1.08f);
        Row(Bottom+70*Scale,TEXT("C  Camera     G  Garage     T  Radio"),Accent,.94f);
        if (Run.requested || Sim.lane() || Run.missedBox || Sim.limiter)
        {
            DrawRect(Panel,18*Scale,170*Scale,535*Scale,36*Scale);
            Row(177*Scale,Status,Run.speeding && Sim.lane() ? Caution : Accent);
        }
    }
    else
    {
        DrawRect(Panel, 18*Scale, Bottom, 590*Scale, 98*Scale);
        Row(Bottom+6*Scale, FString::Printf(TEXT("%03.0f km/h    G%d    %05.0f rpm    %s    %.0f C   %.0f%% wear"),
            Sim.car.speed*3.6, Sim.car.gear, Sim.car.rpm, Tyres[Run.compound],
            Run.temperature, Run.wear*100), FLinearColor::White, 1.18f);
        Row(Bottom+37*Scale, Status, Run.speeding && Sim.lane() ? Caution : Accent);
        const TCHAR* Model[]={TEXT("RB20"),TEXT("W15"),TEXT("SF-24")};
        auto Caption=[&](float X,const TCHAR* Label) {
            DrawText(Label,FLinearColor::White,X*Scale,Bottom+65*Scale,GEngine->GetMediumFont(),.94f*Scale);
        };
        Caption(32,Model[Sim.paint]);
        Caption(95,TEXT("GAS"));
        Caption(196,TEXT("BRK"));
        Caption(296,TEXT("STEER"));
        Caption(397,Car->bFixedView?TEXT("F  Fixed     C  Camera"):TEXT("F  Dynamic    C  Camera"));
        // Use stable anchors for the gauges, independent of the font metrics.
        const auto Gauge=[&](float Left,double Value,FLinearColor Ink,bool Centre=false){
            const float Width=64*Scale;
            const float X=Left*Scale,Y=Bottom+89*Scale;
            DrawRect(FLinearColor(.09f,.115f,.14f),X,Y,Width,4*Scale);
            const float Amount=static_cast<float>(FMath::Clamp(Value,-1.,1.))*Width*(Centre?.5f:1.f);
            DrawRect(Ink,X+(Centre?.5f*Width:0.f)+FMath::Min(Amount,0.f),Y,FMath::Abs(Amount),4*Scale);
            if(Centre)DrawRect(FLinearColor::White,X+Width*.5f,Y-2*Scale,Scale,8*Scale);
        };
        Gauge(95,Sim.input.throttle,{.05f,.92f,.42f});
        Gauge(196,Sim.input.brake,{.96f,.054f,.012f});
        Gauge(296,Sim.input.steer,Accent,true);
    }
    const int32 Cue = Car->GetRadioCue();
    if (Cue>=0 && Cue<18)
    {
        DrawRect(Panel,18*Scale,124*Scale,498*Scale,38*Scale);
        Row(130*Scale,FString(Car->IsRadioMuted()?TEXT("MUTE    "):TEXT("RADIO   "))+UShanghaiAudio::Caption(Cue), Accent,.94f);
    }
    #include "ShanghaiDashboard.inl"
}
