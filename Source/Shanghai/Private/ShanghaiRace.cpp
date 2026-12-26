#include "ShanghaiRace.h"
#include "ShanghaiAudio.h"
#include "Camera/CameraComponent.h"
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
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Paint = Material.Object;

    auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-39, -37, 0));
    Sun->SetAtmosphereSunLight(true);
    Sun->SetIntensity(8.0f);
    auto* Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
    Atmosphere->SetupAttachment(RootComponent);
    auto* Fill = CreateDefaultSubobject<USkyLightComponent>(TEXT("Ambient"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(0.8f);
}

AShanghaiCar::AShanghaiCar()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("VehicleOrigin")));
    Body = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Monocoque"));
    Body->SetupAttachment(RootComponent);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for (int32 Index = 0; Index < 4; ++Index)
    {
        auto* Wheel = CreateDefaultSubobject<UProceduralMeshComponent>(
            FName(*FString::Printf(TEXT("Wheel%d"), Index)));
        Wheel->SetupAttachment(RootComponent);
        Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wheels.Add(Wheel);
    }
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Paint = Material.Object;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("DriverView"));
    Camera->SetupAttachment(RootComponent);
    Camera->bUsePawnControlRotation = false;
    Camera->SetAutoActivate(true);
    RaceAudio = CreateDefaultSubobject<UShanghaiAudio>(TEXT("RaceAudio"));
}

void AShanghaiCar::BeginPlay()
{
    Super::BeginPlay();
    Drive.reset();
    Raceway = GetWorld()->SpawnActor<AShanghaiCircuit>();
    if (ensure(Raceway)) Raceway->BuildRoad(Drive.track);
    BuildCar();
    AdjustCamera();
    ApplyPose();
}

void AShanghaiCar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (EndPlayReason == EEndPlayReason::Destroyed && IsValid(Raceway)) Raceway->Destroy();
    Super::EndPlay(EndPlayReason);
}

void AShanghaiCar::AdjustCamera()
{
    if (bGarage)
    {
        const FVector Position(530.,472.,225.);
        Camera->SetRelativeLocation(Position);
        Camera->SetRelativeRotation((FVector(-44.,25.,35.)-Position).Rotation());
        Camera->SetFieldOfView(57.f);
        return;
    }
    Camera->SetRelativeLocation(bCockpit ? FVector(-48,0,100) : FVector(-734,0,266));
    Camera->SetRelativeRotation(FRotator(bCockpit ? -4.0 : -12.0, 0, 0));
    Camera->SetFieldOfView(bCockpit ? 94.f : 78.f);
}

int32 AShanghaiCar::GetRadioCue() const { return RaceAudio->CurrentCue(); }
bool AShanghaiCar::IsRadioMuted() const { return RaceAudio->IsMuted(); }

void AShanghaiCar::SelectSetup(int32 NewSetup)
{
    const bool bChanged = Drive.paint != NewSetup;
    Drive.reset(0,NewSetup);
    Drive.run.bestLap = BestTimes[NewSetup];
    if (bChanged) BuildCar();
    ApplyPose();
    AdjustCamera();
}

void AShanghaiCar::StartDrive(int32 Mode)
{
    bGarage = false;
    Practice = Mode;
    Drive.reset(Mode,Drive.paint);
    Drive.run.bestLap = BestTimes[Drive.paint];
    AdjustCamera();
    ApplyPose();
    RaceAudio->ResetDrive();
}

void AShanghaiCar::ApplyPose()
{
    const auto& Car = Drive.car;
    SetActorLocationAndRotation(FVector(Car.x*100, Car.y*100, 0),
        FRotator(0, FMath::RadiansToDegrees(Car.yaw), 0));
    for (int32 Index = 0; Index < Wheels.Num(); ++Index)
    {
        const double Yaw = Index < 2 ? FMath::RadiansToDegrees(Car.steering) : 0;
        Wheels[Index]->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(Drive.spin), Yaw, 0));
    }
}

void AShanghaiCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalPlayerController()) return;
#if WITH_EDITOR
    static const bool bCapture = FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCapture"));
    if (bCapture && GetWorld()->WorldType == EWorldType::Game)
    {
        CaptureDrive();
        return;
    }
#endif
    if (PC->WasInputKeyJustPressed(EKeys::V)) RaceAudio->ToggleMute();
    if (PC->WasInputKeyJustPressed(EKeys::G))
    {
        RaceAudio->ResetDrive();
        bGarage = true;
        SelectSetup(Drive.paint);
        return;
    }
    int32 ChosenMode = INDEX_NONE;
    if (PC->WasInputKeyJustPressed(EKeys::One)) ChosenMode = 0;
    if (PC->WasInputKeyJustPressed(EKeys::Two)) ChosenMode = 1;
    if (PC->WasInputKeyJustPressed(EKeys::Three)) ChosenMode = 2;
    if (bGarage)
    {
        if (PC->WasInputKeyJustPressed(EKeys::A) || PC->WasInputKeyJustPressed(EKeys::Left))
            SelectSetup((Drive.paint+2)%3);
        if (PC->WasInputKeyJustPressed(EKeys::D) || PC->WasInputKeyJustPressed(EKeys::Right))
            SelectSetup((Drive.paint+1)%3);
        if (ChosenMode != INDEX_NONE) Practice = ChosenMode;
        if (PC->WasInputKeyJustPressed(EKeys::Enter)) StartDrive(Practice);
        return;
    }
    if (ChosenMode != INDEX_NONE) StartDrive(ChosenMode);
    if (PC->WasInputKeyJustPressed(EKeys::T)) RaceAudio->RadioCheck();
    if (PC->WasInputKeyJustPressed(EKeys::C))
    {
        bCockpit = !bCockpit;
        AdjustCamera();
    }
    if (PC->WasInputKeyJustPressed(EKeys::R)) Drive.recover();
    if (PC->WasInputKeyJustPressed(EKeys::P)) Drive.run.requestPit();
    if (PC->WasInputKeyJustPressed(EKeys::M)) Drive.run.cycleTyre();
    if (PC->WasInputKeyJustPressed(EKeys::L)) Drive.limiter = !Drive.limiter;

    shsim::DriverInput Demand;
    Demand.throttle = PC->IsInputKeyDown(EKeys::W) ? 1.0 : 0.0;
    Demand.brake = PC->IsInputKeyDown(EKeys::S) ? 1.0 : 0.0;
    Demand.steer = (PC->IsInputKeyDown(EKeys::D) ? 1.0 : 0.0)
                 - (PC->IsInputKeyDown(EKeys::A) ? 1.0 : 0.0);
    Drive.advance(DeltaSeconds, Demand);
    BestTimes[Drive.paint] = Drive.run.bestLap;
    RaceAudio->UpdateDrive(Drive);
    ApplyPose();
}

void AShanghaiHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Car = Cast<AShanghaiCar>(GetOwningPawn());
    if (!Car || !Canvas || !GEngine) return;
    const auto& Sim = Car->GetDrive();
    const auto& Run = Sim.run;
    const float Scale = FMath::Clamp(Canvas->SizeX / 1280.f, .65f, 1.75f);
    const float Bottom = Canvas->SizeY - 110*Scale;
    const FLinearColor Panel(.009f,.017f,.032f,.86f), Accent(0.f,.87f,.76f);
    const FLinearColor Caution(1.f,.52f,.08f);
    const TCHAR* Tyres[] = {TEXT("SOFT"),TEXT("MEDIUM"),TEXT("HARD")};
    auto Row = [&](float Y, const FString& Line, FLinearColor Ink, float Size = 1.f)
    {
        DrawText(Line, Ink, 32*Scale, Y, GEngine->GetMediumFont(), Size*Scale);
    };
    if (Car->IsInGarage())
    {
        const TCHAR* Cars[] = {TEXT("INDIGO    /    Balanced"), TEXT("SILVER    /    Low drag"),
                               TEXT("SCARLET  /    High downforce")};
        const TCHAR* Modes[] = {TEXT("1     Time trial"), TEXT("2     Back straight"), TEXT("3     Pit stop drill")};
        const float Y = FMath::Max(16.f,Canvas->SizeY*.5f-211*Scale);
        DrawRect(Panel,18*Scale,Y,347*Scale,422*Scale);
        DrawRect(Accent,18*Scale,Y,347*Scale,4*Scale);
        Row(Y+18*Scale,TEXT("PROJECT  SHANGHAI"),FLinearColor::White,1.55f);
        Row(Y+60*Scale,TEXT("5.451 km     /     16 turns     /     DRY"),Accent);
        Row(Y+108*Scale,TEXT("A   /   D        SELECT CAR"),FLinearColor::Gray);
        for (int32 I=0; I<3; ++I)
        {
            Row(Y+(140+I*29)*Scale,Cars[I],Sim.paint==I ? Accent : FLinearColor::White,1.05f);
            Row(Y+(247+I*29)*Scale,Modes[I],Car->GetPractice()==I ? Accent : FLinearColor::White,1.05f);
        }
        Row(Y+356*Scale,TEXT("ENTER    /    DRIVE"),Accent,1.35f);
        Row(Y+391*Scale,TEXT("G   Garage             V   Mute"),FLinearColor::Gray,.88f);
        return;
    }
    DrawRect(Panel, 18*Scale, 16*Scale, 475*Scale, 100*Scale);
    Row(24*Scale, FString::Printf(TEXT("SHANGHAI     LAP %02d      %07.3f s    %s"),
        Run.lap, Run.lapTime, Run.valid ? TEXT("TIMED") : TEXT("INVALID")),
        Run.valid ? Accent : Caution, 1.15f);
    const auto Split = [&](int32 Index)
    {
        if (Run.sector[Index]<=0) return FString(TEXT("---"));
        return FString::Printf(TEXT("%s%.3f"), Index<Run.completedSectors ? TEXT("") : TEXT("prev "), Run.sector[Index]);
    };
    Row(54*Scale, FString::Printf(TEXT("S1 %s    S2 %s    S3 %s"),
        *Split(0), *Split(1), *Split(2)), FLinearColor::White);
    Row(81*Scale, FString::Printf(TEXT("BEST  %.3f     LAST  %.3f     %04.0f / 5451 m"),
        Run.bestLap, Run.lastLap, Sim.road.s), FLinearColor::White);

    DrawRect(Panel, 18*Scale, Bottom, 720*Scale, 98*Scale);
    Row(Bottom+6*Scale, FString::Printf(TEXT("%03.0f km/h    G%d    %05.0f rpm    %s    %.0f C   %.0f%% wear"),
        Sim.car.speed*3.6, Sim.car.gear, Sim.car.rpm, Tyres[Run.compound],
        Run.temperature, Run.wear*100), FLinearColor::White, 1.18f);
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
    Row(Bottom+37*Scale, Status, Run.speeding && Sim.lane() ? Caution : Accent);
    Row(Bottom+66*Scale, TEXT("WASD    C camera    R recover    G garage    T radio    V mute    1 / 2 / 3 restart"),
        FLinearColor::White);
    const TCHAR* Cues[] = {TEXT("Radio check. Do you copy?"),TEXT("Copy. Box this lap."),
        TEXT("Stay out."),TEXT("Watch pit speed."),TEXT("Go, go, go!"),
        TEXT("Personal best!"),TEXT("Lap invalid."),TEXT("Front lock up. Ease off the brakes."),
        TEXT("On the marks. Hold the brakes.")};
    const int32 Cue = Car->GetRadioCue();
    if (Cue>=0 && Cue<static_cast<int32>(UE_ARRAY_COUNT(Cues)))
    {
        DrawRect(Panel,18*Scale,124*Scale,475*Scale,38*Scale);
        Row(130*Scale,FString(Car->IsRadioMuted()?TEXT("MUTE    "):TEXT("RADIO   "))+Cues[Cue], Accent);
    }
}
