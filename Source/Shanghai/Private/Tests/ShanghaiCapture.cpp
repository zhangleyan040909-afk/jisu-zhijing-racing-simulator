#include "ShanghaiRace.h"
#if WITH_EDITOR
#include "ShanghaiAudio.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Opt-in offscreen integration run. Exercise the real pawn, camera, HUD,
// materials, and service loop without injecting keyboard events on the desktop.
void AShanghaiCar::CaptureDrive()
{
    if (FScreenshotRequest::IsScreenshotRequested()) return;
    ++CaptureFrame;
    auto Shot = [](const TCHAR* Name)
    {
        const auto File = FPaths::ConvertRelativePathToFull(
            FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ShanghaiCapture"),FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(File, false, false);
    };
    if (CaptureFrame==48) Shot(TEXT("Garage"));
    if (CaptureFrame==50)
    {
        OrbitAngle = 132.;
        SelectSetup(1);
    }
    if (CaptureFrame==64) Shot(TEXT("Silver"));
    if (CaptureFrame==66)
    {
        OrbitAngle = 83.;
        OrbitHeight = 135.;
        SelectSetup(2);
    }
    if (CaptureFrame==80) Shot(TEXT("Scarlet"));
    if (CaptureFrame==82)
    {
        OrbitAngle = -46.;
        OrbitHeight = 340.;
        ShowClay(true);
    }
    if (CaptureFrame==98) Shot(TEXT("Clay"));
    if (CaptureFrame==100)
    {
        StartDrive(0);
    }
    if (CaptureFrame>=100 && CaptureFrame<175)
    {
        Drive.advance(1./30.,{1.,0.,0.});
        ApplyPose();
        RaceAudio->UpdateDrive(Drive);
    }
    if (CaptureFrame==145) Shot(TEXT("Track"));
    if (CaptureFrame==152)
    {
        bCockpit = true;
        AdjustCamera();
    }
    if (CaptureFrame==172) Shot(TEXT("Cockpit"));
    if (CaptureFrame==175)
    {
        bCockpit = false;
        SelectSetup(1);
        StartDrive(2);
        Drive.run.cycleTyre();
        Drive.run.cycleTyre();
    }
    if (CaptureFrame>=175)
    {
        const bool bBrake = Drive.road.s>=5334.;
        Drive.advance(1./30.,bBrake ? shsim::DriverInput{0.,1.,0.} : shsim::DriverInput{1.,0.,0.});
        ApplyPose();
        RaceAudio->UpdateDrive(Drive);
    }
    if (CaptureFrame==249) Shot(TEXT("PitEntry"));
    if (Drive.run.servicing() && Drive.run.serviceLeft>1.60 && Drive.run.serviceLeft<=1.64)
        Shot(TEXT("Service"));
    if (Drive.run.stops==1 || CaptureFrame>595)
    {
        const bool bPassed = Drive.run.stops==1 && !Drive.run.speeding && Drive.run.compound==2 && Drive.paint==1;
        UE_LOG(LogTemp,Display,TEXT("Shanghai capture result %s | stops=%d tyre=%d station=%.2f"),
            bPassed ? TEXT("PASS") : TEXT("FAIL"),Drive.run.stops,Drive.run.compound,Drive.road.s);
        FPlatformMisc::RequestExit(false);
    }
}
#endif
