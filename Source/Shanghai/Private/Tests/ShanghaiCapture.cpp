#include "ShanghaiRace.h"
#include "Sim/GardenDrive.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Engine/World.h"
#include "ShanghaiAudio.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "HAL/PlatformMemory.h"
#include "Misc/CommandLine.h"
#include "Sim/TyreConditioning.h"
#include "ShanghaiEndurance.inl"
#include "ShanghaiExperience.inl"

// Opt-in offscreen integration run. Exercise the real pawn, camera, HUD,
// materials, and service loop without injecting keyboard events on the desktop.
void AShanghaiCar::CaptureDrive()
{
    if (FScreenshotRequest::IsScreenshotRequested()) return;
    ++CaptureFrame;
    static const bool bUX=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiExperience")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
        FCString::Strifind(FCommandLine::Get(),TEXT("-UserDir="))!=nullptr;
    if(bUX){ExperienceReview();return;}
    static const bool bLong=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiLongRun"));
    if(bLong){CaptureEndurance();return;}
    auto Shot = [](const TCHAR* Name)
    {
#if UE_BUILD_SHIPPING
        static const bool bGallery=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiGallery"));
        if(!bGallery)return;
#endif
        const auto File = FPaths::ConvertRelativePathToFull(
            FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ShanghaiCapture"),FString(Name)+TEXT(".png")));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
        FScreenshotRequest::RequestScreenshot(File, false, false);
    };
#include "ShanghaiGardenReview.inl"
#include "ShanghaiStraightReview.inl"
#include "ShanghaiFlexReview.inl"
#include "ShanghaiContactReview.inl"
#include "ShanghaiGroundReview.inl"
    if(RaceFrame>0)
    {
        if(RaceFrame==1)
        {
            bCockpit=false;
            SelectSetup(2); // Keep the same driver for comparisons across survey runs.
            bTelemetry=false;
            StartDrive(4);
        }
        if(RaceFrame==184) Race.toggleWeather();
        if(RaceFrame==315) Race.deploySafety();
        if(RaceFrame==355) bTelemetry=true;
        // Render the live pause menu after the timed window and Rain shot.
        // Stay on this simulation step until the screenshot request clears.
        if(RaceFrame==470)
        {
            if(!bHolding)
            {
                bHolding=true;
                Shot(TEXT("PauseMenu"));
                return;
            }
            bHolding=false;
        }
        RunSession(1./30.,{RaceFrame<300?1.:.18,0.,0.},true,false);
        if(RaceFrame==155) Shot(TEXT("Grid"));
        if(RaceFrame==242) Shot(TEXT("Field"));
        if(RaceFrame==460) Shot(TEXT("Rain"));
        const double Now=FPlatformTime::Seconds();
        if(RaceFrame>197 && RaceFrame<440 && RaceFrame!=243)
            FrameTimes.Add(static_cast<float>((Now-PerfStart)*1000.));
        PerfStart=Now;
        if(RaceFrame==482)
        {
            FrameTimes.Sort();
            const bool bValid=Race.phase==shsim::RacePhase::Racing && Race.safetyLeft>0. &&
                Drive.wetness>.1 && Rivals.Num()==5 && Race.elapsed>9 && Drive.road.s>5. &&
                Drive.road.s<480. && IFileManager::Get().FileSize(*TelemetryFile)>200;
            const FString Report=FString::Printf(TEXT("%s cars=%d racing_s=%.2f wet=%.2f vsc=%.2f station=%.2f frames=%d p50_ms=%.2f p95_ms=%.2f"),
                bValid?TEXT("PASS"):TEXT("FAIL"),Rivals.Num()+1,Race.elapsed,Drive.wetness,Race.safetyLeft,Drive.road.s,
                FrameTimes.Num(),FrameTimes[FrameTimes.Num()/2],FrameTimes[FrameTimes.Num()*95/100]);
            const FString Folder=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
            IFileManager::Get().MakeDirectory(*Folder,true);
            FFileHelper::SaveStringToFile(Report,*(Folder/TEXT("Acceptance.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            UE_LOG(LogTemp,Display,TEXT("Shanghai weekend %s"),*Report);
            FPlatformMisc::RequestExit(false);
        }
        ++RaceFrame;
        return;
    }
    // Preserve the driven pit test result. Only the following scenic inspection
    // points are staged and do not count towards lap or service validation.
    if (SurveyFrame>0)
    {
        struct FView { double S, Right, Steer; const TCHAR* Name; bool Cockpit; };
        static constexpr FView Views[] = {
            {400.,-3.,.0,TEXT("T1"),false},
            {722.,3.,.10,TEXT("T2"),true},
            {1485.,-4.,.0,TEXT("T6"),false},
            {3050.,3.,-.04,TEXT("T11"),false},
            {3410.,6.9,.06,TEXT("T13"),false},
            {4675.,-3.,0.,TEXT("Hairpin"),false},
            {4310.,1.,0.,TEXT("Lotus"),false},
            {5195.,.2,0.,TEXT("Galleries"),false},
            {5320.,-1.,0.,TEXT("MainStraight"),true},
            {4720.,0.,.41,TEXT("Uprights"),true},
            {3850.,0.,0.,TEXT("WingClosed"),false},
            {3850.,0.,0.,TEXT("WingOpen"),false},
            {4270.,2.,0.,TEXT("WetTyres"),false},
            {460.,0.,0.,TEXT("Preferences"),false},
            {4270.,2.,0.,TEXT("Tread"),false},
            {5320.,-1.,0.,TEXT("CockpitData"),true},
            {5428.,0.,.0,TEXT("RB20Day"),false},
            {5428.,0.,.0,TEXT("W15Day"),false},
            {5428.,0.,.0,TEXT("SF24Day"),false},
            {5414.,0.,.0,TEXT("Dusk"),false},
            {5428.,0.,.0,TEXT("Dawn"),false},
            {5250.,0.,.0,TEXT("Overpass"),false},
            {3100.,0.,.0,TEXT("Trees"),false},
            {3880.,0.,.0,TEXT("Mirrors"),true},
            {5400.,0.,0.,TEXT("Paddock"),false},
            {5400.,0.,0.,TEXT("Clubhouse"),false},
            {5400.,0.,0.,TEXT("TowerView"),false},
            {5428.,0.,0.,TEXT("RB20Profile"),false},
            {5428.,0.,0.,TEXT("W15Profile"),false},
            {5428.,0.,0.,TEXT("SF24Profile"),false},
            {4300.,0.,0.,TEXT("Helmet"),false},
            {3100.,0.,0.,TEXT("Groves"),false},
            {5428.,0.,0.,TEXT("Floor"),false},
            {5428.,0.,0.,TEXT("RB20Brake"),false},
            {5428.,0.,0.,TEXT("W15Brake"),false},
            {5428.,0.,0.,TEXT("SF24Brake"),false},
            {5428.,0.,0.,TEXT("RearBrake"),false},
            {5428.,0.,0.,TEXT("WetGrid"),false},
            {shsim::RaceControl::gridStation(3),shsim::RaceControl::gridLane(3),0.,TEXT("StartBoxes"),false},
            {5390.,0.,0.,TEXT("Gantry"),false},
            {4570.,0.,0.,TEXT("BackStraight"),false},
            {135.,0.,0.,TEXT("Verge"),false},
            {3688.,-4.,0.,TEXT("DRSBack"),false},
            {5258.,-4.,0.,TEXT("DRSMain"),false},
            {5428.,0.,0.,TEXT("RB20Shoulder"),false},
            {5428.,0.,0.,TEXT("W15Shoulder"),false},
            {5428.,0.,0.,TEXT("SF24Shoulder"),false},
            {5428.,0.,0.,TEXT("Forecourt"),false},
            {5428.,0.,0.,TEXT("Vault"),false},
            {5428.,0.,0.,TEXT("Supporters"),false},
            {116.,-2.,0.,TEXT("Paving"),false},
            {116.,-2.,0.,TEXT("WetPaving"),false},
            {4624.,-4.,0.,TEXT("BrakingLine"),false},
            {390.,-5.,0.,TEXT("Turf"),false},
            {5428.,0.,0.,TEXT("Tail"),false},
            {4310.,0.,0.,TEXT("LotusRow"),false},
            {4540.,0.,0.,TEXT("LotusAerial"),false},
            {116.,-2.66,0.,TEXT("ContactDry"),false},
            {116.,-2.66,0.,TEXT("ContactWet"),false},
            {5428.,0.,0.,TEXT("Harness"),false},
            {5428.,0.,0.,TEXT("Workshop"),false},
            {5428.,0.,0.,TEXT("PitRooftop"),false},
            {3930.,0.,0.,TEXT("Recovery"),false},
            {435.,0.,0.,TEXT("TrackStation"),false},
            {1592.,0.,0.,TEXT("CircuitPanorama"),false},
            {4532.,0.,0.,TEXT("SafetyFence"),false},
            {3500.,0.,0.,TEXT("Anting"),false},
            {0.,0.,0.,TEXT("Plaza"),false},
            {64.,0.,0.,TEXT("Waterfront"),false},
            {1574.,0.,0.,TEXT("Karting"),false},
            {5202.,0.,0.,TEXT("SkyBridge"),false},
            {150.,0.,0.,TEXT("PaddockWalk"),false},
            {5332.,0.,0.,TEXT("FanPortrait"),false},
            {120.,0.,0.,TEXT("ChipSeal"),false},
            {5295.,0.,0.,TEXT("RoofLanterns"),false},
            {5435.,0.,0.,TEXT("PitGallery"),false},
            {833.,.45,0.,TEXT("Crest"),false},
            {693.,0.,0.,TEXT("Snail"),false}
        };
        const int32 I = (SurveyFrame-1)/18;
        if (I>=static_cast<int32>(UE_ARRAY_COUNT(Views)))
        {
            SetInspection(INDEX_NONE);
            bSettings=bPhoto=false;
            PhotoSite=0;
            Raceway->SetDaylight(SessionLight);
            RaceFrame=1;
            return;
        }
        const auto& View = Views[I];
        if (SurveyFrame%18==1)
        {
            SetInspection(INDEX_NONE);
            bPhoto=false;
            PhotoSite=0;
            bSettings=I==13;
            bTelemetry=I==15;
            bCockpit=View.Cockpit;
            SelectSetup(I>=44 && I<=46?I-44:I>=47 || I==38?0:I>=27?(I-27)%3:I>=16?(I-16)%3:I==11?1:I==14?0:I%3);
            StartDrive(1);
            if(I==12 || I==14)Drive.run.compound=4;
            Drive.place(View.S,View.Right,I==38 ? 0. : I==9 ? 12. : (I==10 || I==11) ? 65. : 31.);
            if(I==12 || I==14)
            {
                Drive.wetness=.94;
                Drive.run.selected=3;
                WheelMenu=2.f;
            }
            if(I==15){Drive.run.selected=2;Drive.run.requestPit();}
            if(I==37 || I==51 || I==58){Drive.wetness=.87;Drive.run.compound=4;}
            Drive.car.steering=View.Steer;
            Drive.tick({});
            ApplyPose();
            if(I>=16 && I<=22) {
                Raceway->SetDaylight(I==19?2:I==20?1:0);
                bPhoto=true;
                AdjustCamera();
                SetPhotoView(-39.,121.,1.08);
                if(I==21 || I==22){
                    const FVector Eye=I==21?FVector(-2550.,-400.,515.):FVector(-1140.,275.,175.);
                    Camera->SetRelativeLocationAndRotation(Eye,(FVector(500.,0.,145.)-Eye).Rotation());
                    Camera->SetFieldOfView(I==21?76.f:62.f);
                }
            }
            if(I>=24) {
                bPhoto=true;
                AdjustCamera();
                Raceway->SetDaylight(I==25?1:0);
                if(I>=66 && I<78){
                    Raceway->SetWeather(0.);
                    PhotoSite=13+I-66;
                    SetPhotoView(0.,120.,1.);
                }
                else if(I>=62 && I<66){
                    Raceway->SetWeather(0.);
                    PhotoSite=9+I-62;
                    SetPhotoView(0.,120.,1.);
                }
                else if(I<27) {
                    PhotoSite=I-23;
                    SetPhotoView(0.,120.,1.);
                }
                else if(I>=33 && I<=36) {
                    SetInspection(I==36?2:0);
                    SetPhotoView(0.,120.,1.);
                }
                else if(I>=44 && I<=49) {
                    PhotoSite=I<=46?-1:I-43;
                    SetPhotoView(0.,120.,1.);
                }
                else if(I>=57) {
                    Raceway->SetWeather(I==58?.87:0.);
                    PhotoSite=I<59?-2:I==59?-3:I==60?7:8;
                    SetPhotoView(0.,120.,1.);
                }
                else if(I==55 || I==56) {
                    const FVector Eye=I==55?FVector(-1760.,223.,400.):FVector(-3600.,600.,2700.);
                    const FVector Aim=I==55?FVector(1830.,-2210.,1210.):FVector(800.,-2500.,1800.);
                    Camera->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
                    Camera->SetFieldOfView(I==55?72.f:77.f);
                }
                else if(I>=50) {
                    Raceway->SetWeather(I==51?.87:0.);
                    const FVector Eye=I==54?FVector(-520.,-268.,135.):I==53?FVector(-550.,-436.,35.):
                        I==52?FVector(-840.,284.,206.):FVector(-845.,-163.,82.);
                    const FVector Aim=I==54?FVector(-65.,0.,62.):I==53?FVector(477.,-345.,81.):
                        I==52?FVector(805.,-247.,32.):FVector(290.,103.,-24.);
                    Camera->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
                    Camera->SetFieldOfView(I==54?39.f:68.f);
                }
                else if(I>=37) {
                    Raceway->SetWeather(I==37?.87:0.);
                    if(I==37)SetPhotoView(-36.,92.,1.08);
                    else if(I==42 || I==43) {
                        const FVector Eye(-710.,-225.,215.), Target(1580.,I==42?-695.:-459.,207.);
                        Camera->SetRelativeLocationAndRotation(Eye,(Target-Eye).Rotation());
                        Camera->SetFieldOfView(62.f);
                    }
                    else {
                        const FVector Eye=I==38?FVector(-1750.,35.,815.):I==39?FVector(-1050.,366.,118.):
                            I==40?FVector(-1330.,-327.,157.):FVector(-978.,-584.,71.);
                        const FVector Subject=I==38?FVector(540.,255.,20.):I==39?FVector(760.,-305.,352.):
                            I==40?FVector(520.,70.,134.):FVector(30.,-218.,84.);
                        Camera->SetRelativeLocationAndRotation(Eye,(Subject-Eye).Rotation());
                        Camera->SetFieldOfView(I==38?61.f:I==39?84.f:64.f);
                    }
                }
                else if(I<30) {
                    // Identical side-on framing. Keep the lens inside the 13 m barrier.
                    Camera->SetRelativeLocationAndRotation(FVector(18.,-1190.,92.),FRotator(-1.83,90.,0.));
                    Camera->SetFieldOfView(31.f);
                }
                else {
                    const FVector Eye=I==30?FVector(119.,-151.,128.):
                        I==31?FVector(-1840.,0.,285.):FVector(-515.,302.,91.);
                    const FVector Subject=I==30?FVector(-28.,0.,74.):I==31?FVector(380.,-320.,211.):FVector(-28.,0.,38.);
                    Camera->SetRelativeLocationAndRotation(Eye,(Subject-Eye).Rotation());
                    Camera->SetFieldOfView(I==30?41.f:I==31?69.f:49.f);
                }
            }
            if(I==23){
                StartDrive(4);
                Race.phase=shsim::RacePhase::Racing;
                Race.position=1;
                Drive.place(View.S,0.,26.);
                int32 Other=0;
                for(auto& Bot:Race.bots){
                    Bot.s=View.S-7.5-Other*3.7;
                    Bot.offset=Other%2==0?-3.3:3.3;
                    ++Other;
                }
                Mirrors={};
                ApplyPose();
            }
            if(I==14)
            {
                const FVector RearWheel(-338,158,96);
                Camera->SetRelativeLocationAndRotation(RearWheel,(FVector(-157,82,42)-RearWheel).Rotation());
                Camera->SetFieldOfView(40.f);
            }
            if (I==7)
            {
                Camera->SetRelativeLocationAndRotation(FVector(-5300,0,780),FRotator(3.,0.,0.));
                Camera->SetFieldOfView(83.f);
            }
            if(I==9)
            {
                for(int32 Wheel=0;Wheel<2;++Wheel)
                {
                    const auto* Guard=Deflectors[Wheel].Get();
                    const double Angle=FMath::RadiansToDegrees(Drive.car.roadWheelAngle(Wheel));
                    const FRotator Rot=Guard->GetRelativeRotation();
                    if(FMath::Abs(Angle)<12. || !FMath::IsNearlyEqual(Rot.Yaw,Angle,.01) ||
                       !FMath::IsNearlyZero(Rot.Pitch,.01) ||
                       !Guard->GetRelativeLocation().Equals(Wheels[Wheel]->GetRelativeLocation(),.01))
                    {
                        UE_LOG(LogTemp,Error,TEXT("Front deflector test failed for wheel %d"),Wheel);
                        FPlatformMisc::RequestExit(false);
                        return;
                    }
                }
            }
            if (I==4)
            {
                if(FParse::Param(FCommandLine::Get(),TEXT("ShanghaiGallery")))
                {
                    const FString Report=FString::Printf(TEXT("Shanghai T13 kerb=%.3f roll=%.2f"),
                        Drive.kerbSound,GetActorRotation().Roll);
                    FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture/Kerb.txt")));
                }
                UE_LOG(LogTemp,Display,TEXT("Shanghai T13 kerb=%.3f roll=%.2f"),
                    Drive.kerbSound,GetActorRotation().Roll);
            }
        }
        if(I==23)UpdateMirrors();
        if(I==10 || I==11)
        {
            Drive.drsRequest=I==11;
            Drive.advance(1./60.,{.55,0.,0.});
            ApplyPose();
            const FVector Viewpoint(-484,218,176);
            Camera->SetRelativeLocationAndRotation(Viewpoint,(FVector(-105.,0.,72.)-Viewpoint).Rotation());
            Camera->SetFieldOfView(59.f);
            if(SurveyFrame%18==0 && Drive.car.drsOpen!=(I==11))
            {
                UE_LOG(LogTemp,Error,TEXT("DRS comparison failed"));
                FPlatformMisc::RequestExit(false);
                return;
            }
        }
        RaceAudio->UpdateDrive(Drive);
        if (SurveyFrame%18==0) Shot(View.Name);
        ++SurveyFrame;
        return;
    }
    if (CaptureFrame==48) Shot(TEXT("Garage"));
    if (CaptureFrame==49)
    {
        bModeList=true;
        Shot(TEXT("ModeList"));
    }
    if (CaptureFrame==50)
    {
        bModeList=false;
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
        Drive.run.cycleTyre(true);
        Drive.run.cycleTyre(true);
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
        if (bPassed) SurveyFrame=1;
        else FPlatformMisc::RequestExit(false);
    }
}
