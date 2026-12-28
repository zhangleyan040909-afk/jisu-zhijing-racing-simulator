// The opening and the race share the same vehicle, circuit and camera.
void AShanghaiCar::Garage(bool bReplay,bool bContinueSound)
{
    if(GhostMesh)GhostMesh->SetVisibility(false);
    ClearCineLens();
    bShortIntro=bModeList=false;
    SelectAge=RadioAge=0.f;
    SwapAge=1.f;
    SwapTarget=INDEX_NONE;
    bPhoto=false;
    WheelController.Suspend();
    DriverView={};
    StopRumble();
    if(!bContinueSound) RaceAudio->ResetDrive();
    Race={};
    Drive.wetness=WetTarget=0.;
    bHolding=false;
    bGarage=true;
    bCockpit=false;
    bOpeningStage=true;
    if (bReplay) Practice=5;
    Screen=bReplay?EDriveScreen::Opening:EDriveScreen::Select;
    Intro=bReplay?0.f:22.f;
    OrbitAngle=48.; OrbitHeight=116.; Zoom=1.f;
    Camera->PostProcessSettings.AutoExposureBias=-.28f;
    Raceway->SetMorning(true);
    ShowClay(false);
    SelectSetup(Drive.paint);
    DirectCamera();
    AnimateStage(0.f,-1.f);
}

void AShanghaiCar::BeginBoarding()
{
    ShowClay(false);
    Screen=EDriveScreen::Walk;
    Intro=22.f;
    DirectCamera();
    AnimateStage(0.f,0.f);
}

void AShanghaiCar::AdvanceOpening(float Dt,bool bSkip)
{
    using S=EDriveScreen;
    const float Previous=Intro;
    Intro+=Dt;
    if(Screen==S::Opening && bShortIntro && Previous<5.f && Intro>=5.f) Intro+=12.f;
    if(Screen==S::Opening && (bSkip || Intro>=22.f))
    {
        if(!bReviewOpening && !bSkip && !bShortIntro && !FApp::IsUnattended()) {
            GConfig->SetBool(TEXT("Shanghai.Driver"),TEXT("FirstLightSeen"),true,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        Garage(false,!bSkip);
        RaceAudio->Intro(22.f);
        return;
    }
    if(Screen!=S::Opening && (bSkip || Intro>=38.f))
    {
        Intro=38.f;
        bCockpit=true;
        StartDrive(5);
        AnimateStage(Dt,-1.f);
        return;
    }
    if(Screen==S::Walk && Intro>=30.45f)
    {
        bGarage=false; bCockpit=true;
        Screen=S::Power;
        Drive.place(shsim::Session::boxS,shsim::Session::boxOffset);
        AdjustCamera();
        ApplyPose();
    }
    DirectCamera();
    AnimateStage(Dt,Screen==S::Walk?Intro-22.f:-1.f);
    if(Screen==S::Power) UpdateMirrors();
    RaceAudio->Intro(Intro);
}

// A queued swap is applied under an opaque shutter. Enter always takes the
// latest requested car, even with several taps between two render frames.
void AShanghaiCar::RequestCar(int32 Delta)
{
    const int32 From=SwapTarget==INDEX_NONE ? Drive.paint : SwapTarget;
    SwapTarget=(From+Delta+3)%3;
    if(SwapAge>.36f) SwapAge=FMath::Max(0.f,.72f-SwapAge);
}

void AShanghaiCar::AdvanceSelect(float Dt,bool bFinish)
{
    SelectAge=FMath::Min(1.f,SelectAge+Dt);
    if(SwapAge>=1.f && SwapTarget==INDEX_NONE) return;
    SwapAge=bFinish ? 1.f : FMath::Min(1.f,SwapAge+FMath::Min(Dt,.08f));
    if(SwapAge>=.36f && SwapTarget!=INDEX_NONE) {
        if(Drive.paint!=SwapTarget) SelectSetup(SwapTarget);
        SwapTarget=INDEX_NONE;
    }
}

void AShanghaiCar::ClearCineLens()
{
    auto& PP=Camera->PostProcessSettings;
    PP.bOverride_DepthOfFieldFocalDistance=false;
    PP.bOverride_DepthOfFieldFstop=false;
    PP.VignetteIntensity=.17f;
}

void AShanghaiCar::DirectCamera()
{
    using S=EDriveScreen;
    auto Blend=[this](float Start,float End){ return double(FMath::SmoothStep(Start,End,Intro)); };
    auto Lens=[this](FVector Pos,FVector Target,float Fov,double Aperture=0.) {
        Camera->SetRelativeLocationAndRotation(Pos,(Target-Pos).Rotation());
        Camera->SetFieldOfView(Fov);
        if(Aperture>0. && Quality>0) {
            auto& PP=Camera->PostProcessSettings;
            PP.bOverride_DepthOfFieldFocalDistance=PP.bOverride_DepthOfFieldFstop=true;
            PP.DepthOfFieldFocalDistance=float((Pos-Target).Size());
            PP.DepthOfFieldFstop=float(Aperture);
            PP.VignetteIntensity=.31f;
        }
    };
    ClearCineLens();
    if(Screen==S::Opening) {
        if(Intro<5.f) {
            const double A=Intro/5.;
            Lens({-4090.+1450.*A,-4230.+632.*A,1180.-372.*A},{4100.,-2400.,400.-168.*A},55.f);
        } else if(Intro<8.5f) {
            const double A=(Intro-5.)/3.5;
            Lens({-3270.+3580.*A,-2770.+248.*A,82.+25.*A},{9900.,-2040.,512.},64.f);
        } else if(Intro<11.7f) {
            const double A=Blend(8.5f,11.9f);
            const auto& Chassis=Drive.car.setup;
            const FVector Hub(100.*Chassis.frontArm,50.*Chassis.contactTrack(true),36.);
            Lens(Hub+FVector(153.-54.*A,96.+43.*A,-3.+23.*A),
                Hub+FVector(-13.*A,10.,-3.+10.*A),35.f,4.5);
        } else if(Intro<15.5f) {
            const double A=Blend(11.25f,16.f);
            Lens({112.-143.*A,-228.+18.*A,83.-27.*A},{-16.-58.*A,-61.,45.-4.*A},49.f,5.4);
        } else {
            // Resolve into the same composition used by the player's orbit camera.
            AdjustCamera();
            const auto Last=Camera->GetRelativeRotation();
            const auto EndPos=Camera->GetRelativeLocation();
            const double A=Blend(15.13f,22.f);
            const FVector Start(383.,107.,41.);
            const auto Aim=(FVector(182.,30.,33.)-Start).Rotation();
            Camera->SetRelativeLocationAndRotation(FMath::Lerp(Start,EndPos,A),
                FQuat::Slerp(Aim.Quaternion(),Last.Quaternion(),A));
            Camera->SetFieldOfView(float(42.+15.*A));
        }
    } else if(Screen==S::Walk) {
        const double T=Intro-22.;
        const auto& Setup=Drive.car.setup;
        if(T<2.55) {
            const double A=Blend(22.f,24.85f);
            const FVector Axle(Setup.frontArm*100.,-Setup.contactTrack(true)*50.,0.);
            Lens(Axle+FVector(148.-17.*A,19.-69.*A,111.+7.*A),
                 Axle+FVector(0.,-14.-52.*A,70.+4.*A),41.f,5.6);
        } else if(T<5.5) {
            const double A=Blend(24.28f,27.7f);
            const double Step=bFixedView?0.:FMath::Sin(10.95*T)*1.1;
            Lens({432.-448.*A,-292.+207.*A,150.+Step+6.*A},
                 {111.-131.*A,-17.-A,51.+15.*A},70.f);
        } else {
            // Follow the head over the near halo rail before lowering into the seat.
            const double Reach=Blend(27.5f,29.10f),Sit=Blend(28.64f,30.38f);
            const double Look=Blend(28.73f,30.35f),Rise=Blend(27.50f,28.20f);
            const double Settle=bFixedView?0.:Blend(29.28f,29.57f)*(1.-Blend(29.57f,30.02f));
            const double Weight=bFixedView?0.:FMath::Sin(Reach*UE_DOUBLE_PI);
            Lens({-16.-35.*Reach,-85.+85.*Reach,156.+27.*Rise-81.8*Sit-1.65*Settle},
                 {-20.+4.*Rise+60.*Look,-18.+16.*Reach+2.*Look,66.-15.*Rise+16.*Look},
                 float(70.+9.*Reach));
            // Roll follows the supported shoulder. The fixed view keeps a level horizon.
            FRotator Head=Camera->GetRelativeRotation();
            Head.Roll+=3.4*Weight-1.1*Settle;
            Camera->SetRelativeRotation(Head);
        }
    } else if(Screen==S::Power) {
        const double A=Blend(31.45f,37.85f);
        const double Align=1.-Blend(30.62f,31.92f);
        const double Latch=bFixedView?0.:Blend(31.64f,31.73f)*(1.-Blend(31.73f,31.9f));
        const double Shock=bFixedView?0.:Blend(34.17f,34.35f)*(1.-Blend(34.4f,35.18f));
        Camera->SetRelativeLocationAndRotation(FVector(-51.+2.3*Align-.26*Latch,0,98.5+2.7*(1.-A)+.19*Shock*FMath::Sin(42.*Intro)),
            FRotator(-18.-13.*Align+11.*A+.085*Shock*FMath::Sin(29.*Intro),0.,0.));
        Camera->SetFieldOfView(float(79.+(CockpitFov-79.)*A));
    }
}

// Opt-in packaged regression run. Use the same transitions as the player, without writing a save.
void AShanghaiCar::OpeningReview()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("OpeningReview"));
    auto Shot=[&](const TCHAR* Name) {
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),false,false);
    };
    const int32 N=ReviewFrame++;
    if(N==0) IFileManager::Get().MakeDirectory(*Dir,true);
    if(N<15) return;
    if(N<285) {
        if(Screen==EDriveScreen::Opening) AdvanceOpening(.1f,false);
        else { AdvanceSelect(.1f,false); AnimateStage(.1f,-1.f); }
        if(N==43) Shot(TEXT("Title"));
        if(N==79) Shot(TEXT("Grandstand"));
        if(N==112) Shot(TEXT("Tyre"));
        if(N==150) Shot(TEXT("Intake"));
        if(N==192) Shot(TEXT("Garage"));
        if(N==245) Shot(TEXT("Select"));
        if(N==246) bModeList=true;
        if(N==249) Shot(TEXT("Modes"));
        if(N==251) { bModeList=false; RequestCar(1); }
        if(N==263) Shot(TEXT("W15"));
        if(N==264) RequestCar(1);
        if(N==276) Shot(TEXT("SF24"));
        if(N==278) { RequestCar(-1); RequestCar(-1); AdvanceSelect(0,true); }
        if((N==263 && Drive.paint!=1)||(N==276 && Drive.paint!=2)||(N==279 && Drive.paint!=0)){
            FPlatformMisc::RequestExit(false);
            return;
        }
    }
    else if(N<456) {
        if(N==285) BeginBoarding();
        if(Screen!=EDriveScreen::Racing) AdvanceOpening(.1f,false);
        if(N==293) Shot(TEXT("Grip"));
        if(N==301) Shot(TEXT("Peel"));
        if(N==312) Shot(TEXT("Crew"));
        if(N==329) Shot(TEXT("Walk"));
        if(N==338) Shot(TEXT("Reach"));
        if(N==342) Shot(TEXT("Brace"));
        if(N==344) Shot(TEXT("Seat"));
        if(N==347) Shot(TEXT("Halo"));
        if(N==345) Shot(TEXT("Sill"));
        if(N==348) Shot(TEXT("LeadBoot"));
        if(N==350) Shot(TEXT("Step"));
        if(N==352) Shot(TEXT("TrailBoot"));
        if(N==354) Shot(TEXT("Belt"));
        if(N==356) Shot(TEXT("Unhook"));
        if(N==376) Shot(TEXT("RimLift"));
        if(N==377) Shot(TEXT("Hands"));
        if(N==381) Shot(TEXT("Couple"));
        if(N==398) Shot(TEXT("Power"));
    }
    else if(N<504) {
        RunSession(1./30.,{1.,0.,0.},false,false);
        RadioAge=(N-455)/15.f;
        if(N==493) Shot(TEXT("Radio"));
    }
    else if(N<690) {
        if(N==504 && (!Drive.prologue.waiting() || Drive.car.speed>.01 || !Drive.confirmRadio()))
        {
            FFileHelper::SaveStringToFile(TEXT("FAIL radio"),*(Dir/TEXT("Result.txt")));
            FPlatformMisc::RequestExit(false);
            return;
        }
        RunSession(1./30.,{1.,0.,0.},false,false);
        AnimateStage(1.f/30.f,-1.f);
        if(N==605) Shot(TEXT("Release"));
    }
    else if(N<760) {
        if(N==690) {
            const bool bDriven=Drive.car.speed>10 && !Drive.prologue.waiting() && Drive.limiter;
            Garage(false);
            SelectSetup(2);
            Practice=4;
            if(bDriven && Screen==EDriveScreen::Select) ReviewFrame=691;
            else { FPlatformMisc::RequestExit(false); return; }
        }
        if(N<745)AdvanceSelect(.1f,false);
        if(N==715)Shot(TEXT("Weekend"));
        if(N==745) StartDrive(4);
        if(N>=745)RunSession(1./30.,{},false,false);
        if(N==757)Shot(TEXT("Grid"));
    }
    else if(N<770) {
        if(N==760) {
            if(!Race.showField() || Rivals.Num()!=5 || bOpeningStage || Drive.prologue.active()){
                FPlatformMisc::RequestExit(false);
                return;
            }
            StartDrive(3);
        }
        RunSession(1./30.,{},false,false);
        if(N==768) Shot(TEXT("Qualifying"));
    } else {
        bool bReady=Race.phase==shsim::RacePhase::Qualifying;
        Garage(true);
        bShortIntro=true;
        for(int32 I=0;I<101;++I) {
            AdvanceOpening(.1f,false);
            if(I==59) bReady &= Screen==EDriveScreen::Opening && FMath::Abs(Intro-18.f)<.01f;
        }
        bReady &= Screen==EDriveScreen::Select;
        for(int32 I=0;I<3;++I) {
            Garage(true);
            AdvanceOpening(.016f,true);
            bReady &= Screen==EDriveScreen::Select;
            SelectSetup(I);
            // Preserve the chosen chase, cockpit or T-Cam view through boarding.
            SetDriveCamera(I);
            BeginBoarding();
            AdvanceOpening(.1f,false);
            AdvanceOpening(.016f,true);
            bReady &= Screen==EDriveScreen::Racing && !bGarage && CameraMode==I &&
                InCockpit()==(I==1) && HasMirrorView()==(I!=0) && Drive.paint==I && Drive.prologue.waiting() &&
                !Camera->PostProcessSettings.bOverride_DepthOfFieldFocalDistance;
        }
        FFileHelper::SaveStringToFile(bReady?TEXT("PASS opening, radio, release, return, 6-car grid, qualifying, short replay, all skips"):TEXT("FAIL transitions"),*(Dir/TEXT("Result.txt")));
        FPlatformMisc::RequestExit(false);
    }
}
