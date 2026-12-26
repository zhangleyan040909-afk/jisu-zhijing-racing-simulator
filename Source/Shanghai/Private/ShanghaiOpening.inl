// The opening and the race share the same vehicle, circuit and camera.
void AShanghaiCar::Garage(bool bReplay)
{
    StopRumble();
    RaceAudio->ResetDrive();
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
    Intro+=Dt;
    if(Screen==S::Opening && (bSkip || Intro>=22.f))
    {
        Garage(false);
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
    RaceAudio->Intro(Intro);
}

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
    }
    if(Screen==EDriveScreen::Racing && bCockpit)
    {
        const double Speed=FMath::Clamp(Drive.car.speed/86.,0.,1.);
        const double Jitter=.042+.14*Speed+.41*Drive.kerbSound+.31*Drive.looseSound;
        const double Brake=FMath::Clamp(-Drive.car.longitudinalAccel/41.,-.45,1.);
        Camera->SetRelativeLocation(FVector(-51.+Brake*1.4,0.,98.5+FMath::Sin(103.*Motion)*Jitter));
        Camera->SetRelativeRotation(FRotator(-7.-Brake*.72+FMath::Sin(79.*Motion)*Jitter*.18,
            FMath::Clamp(Drive.car.yawRate*1.2,-1.6,1.6),0.));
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
        else AnimateStage(.1f,-1.f);
        if(N==57)Shot(TEXT("Title"));
        if(N==121)Shot(TEXT("Grandstand"));
        if(N==184)Shot(TEXT("Garage"));
        if(N==251)Shot(TEXT("Select"));
    }
    else if(N<456) {
        if(N==285) BeginBoarding();
        if(Screen!=EDriveScreen::Racing) AdvanceOpening(.1f,false);
        if(N==329) Shot(TEXT("Walk"));
        if(N==398) Shot(TEXT("Power"));
    }
    else if(N<504) {
        RunSession(1./30.,{1.,0.,0.},false,false);
        if(N==472) Shot(TEXT("Radio"));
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
        if(N==715)Shot(TEXT("Weekend"));
        if(N==745) StartDrive(4);
        if(N>=745)RunSession(1./30.,{},false,false);
        if(N==757)Shot(TEXT("Grid"));
    }
    else {
        bool bReady=Race.showField() && Rivals.Num()==5 && !bOpeningStage && !Drive.prologue.active();
        FFileHelper::SaveStringToFile(bReady?TEXT("PASS opening, radio, release, return, 6-car grid"):TEXT("FAIL grid"),*(Dir/TEXT("Result.txt")));
        FPlatformMisc::RequestExit(false);
    }
}
