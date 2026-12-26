// Deterministic camera and service checks. These modes write only to the game's Saved directory.
// No progress/config file is touched by review or trailer capture.
void AShanghaiCar::Review(float Dt)
{
    using S=EDriveScreen;
    if(FScreenshotRequest::IsScreenshotRequested()) return;
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),
        bTrailer?TEXT("OpeningFilm"):TEXT("FirstDriveReview")));
    const int32 N=ReviewFrame++;
    if(N==0) IFileManager::Get().MakeDirectory(*Folder,true);
    auto Shot=[&](const FString& Name){
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,Name+TEXT(".png")),false,false);
    };
    auto Early=[&](float T) {
        if(T<22){ Intro=T; Screen=S::Opening; DirectCamera(); }
        else if(T<24) { if(Screen!=S::Select) OpenGarage(true); }
        else if(T<32.45f){Screen=S::Walk;Intro=T-2;DirectCamera();}
        else if(T<40){
            if(Screen!=S::Power){bGarage=false;bCockpit=true;Screen=S::Power; Drive.place(5350.,14.); AdjustCamera();ApplyPose();}
            Intro=T-2; DirectCamera();
        }
        else {
            if(Screen!=S::Racing) {bCockpit=true;StartDrive(3);}
            if(T>=44.f) Drive.confirmRadio();
            Drive.advance(1./24.,{T>=44.5f?1.:0.,0.,0.});
            Motion=T; ApplyPose();DirectCamera();
        }
    };
    if(bTrailer){
        if(N<20) { Early(0.f); return; }
        const int32 Frame=N-20;
        if(Frame>=1200){ FPlatformMisc::RequestExit(false);return; }
        Early(Frame/24.f);
        AnimateStage(1.f/24.f,Screen==S::Walk?Intro-22:-1.f);
        Shot(FString::Printf(TEXT("Frame%04d"),Frame));return;
    }
    if(N<30) Early(4.5f);
    else if(N<52) Early(11.f);
    else if(N<74) Early(17.f);
    else if(N<105) Early(23.f);
    else if(N<130) Early(26.4f);
    else if(N<152) Early(35.16f);
    else if(N<182) Early(42.f);
    else if(N<233) Early(45.3f);
    else if(N==233) OpenGarage(false);
    else if(N==258) Screen=S::Options;
    else if(N==282) Screen=S::Record;
    else if(N==305) {SelectSetup(2); StartDrive(0);bCockpit=false; AdjustCamera();}
    else if(N>305 && N<400){
        if(N==360){bCockpit=true;AdjustCamera();}
        Drive.advance(1./30.,{1.,0.,0.});ApplyPose();DirectCamera();
    }
    else if(N==400){bCockpit=false;SelectSetup(1); StartDrive(2);Drive.run.cycleTyre();}
    else if(N>400 && N<746) {
        const bool Brake=Drive.road.s>=5334.;
        Drive.advance(1./30.,Brake?shsim::DriverInput{0.,1.,0.}:shsim::DriverInput{1.,0.,0.});
        ApplyPose();
        if(Drive.run.servicing() && Drive.run.serviceLeft>1.03 && Drive.run.serviceLeft<=1.067) Shot(TEXT("Service"));
    }
    else if(N==746){PauseIndex=1;Screen=S::Pause;}
    else if(N==771){
        const bool Passed=Drive.run.compound==1 && Drive.run.stops==1 && !Drive.run.speeding;
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("%s  stops=%d  tyre=%d  position=%.2f  limit=%d  intro=38s"),
            Passed?TEXT("PASS"):TEXT("FAIL"),Drive.run.stops,Drive.run.compound,Drive.road.s,Drive.run.speeding?0:1),
            *FPaths::Combine(Folder,TEXT("result.txt")));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(Screen==S::Racing) RaceAudio->UpdateDrive(Drive);else RaceAudio->SetIntro(Intro);
    AnimateStage(1.f/30.f,Screen==S::Walk?Intro-22:-1.f);
    switch(N) {
        case 28: Shot(TEXT("Title"));break;
        case 50: Shot(TEXT("Grandstand"));break;
        case 72: Shot(TEXT("Nose"));break;
        case 103: Shot(TEXT("Select"));break;
        case 128: Shot(TEXT("Boarding"));break;
        case 150: Shot(TEXT("Power"));break;
        case 180: Shot(TEXT("Radio"));break;
        case 231: Shot(TEXT("Release"));break;
        case 256: Shot(TEXT("Menu"));break;
        case 280: Shot(TEXT("Settings"));break;
        case 303: Shot(TEXT("Records"));break;
        case 356: Shot(TEXT("Track"));break;
        case 397: Shot(TEXT("Cockpit"));break;
        case 474: Shot(TEXT("Pit"));break;
        case 710: Shot(TEXT("ServiceComplete"));break;
        case 769: Shot(TEXT("Pause"));break;
    }
}

// Opt-in, offline input path measurement, no captures or physics time override.
// Reuses menu navigation through normal controls instead of setting the mode.
void AShanghaiCar::BenchInput(FShanghaiKeys& Keys,float Dt)
{
    using S=EDriveScreen;
    static TArray<double> Frames;
    static bool Passed=true;
    const int32 F=ReviewFrame++;
    if(F==30) Keys.Accept=true;
    if(F==40) {Passed&=Screen==S::Select; Keys.Right=true;}
    if(F==50) {Passed&=Drive.paint==1; Keys.Accept=true;}
    if(F==60) {Passed&=Screen==S::Walk; Keys.Accept=true;}
    if(F==90) {Passed&=Drive.prologue.waiting(); Keys.Confirm=true;}
    if(F==100) {Passed&=!Drive.prologue.waiting(); Keys.Pause=true;}
    if(F==110) {Passed&=Screen==S::Pause;Keys.Down=true;}
    if(F==120) {Keys.Down=true;}
    if(F==130) {Keys.Accept=true;}
    if(F==140) {Passed&=Screen==S::Options;Keys.Back=true;}
    if(F==150) {Passed&=Screen==S::Pause;Keys.Pause=true;}
    if(F>=151 && F<620) Keys.Demand.throttle=1.;
    if(F==300) {Passed&=Screen==S::Racing && Drive.car.speed>1. && bCockpit; Keys.Camera=true;}
    if(F>=181 && F<620) Frames.Add(Dt*1000.);
    if(F==620) Keys.Pause=true;
    if(F==630 || F==640 || F==650) Keys.Down=true;
    if(F==660) Keys.Accept=true;
    if(F==670) {
        Passed&=Screen==S::Home;
        double Sum=0.; for(double V:Frames) Sum+=V;
        Frames.Sort();
        int32 W=0,H=0;
        if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
        const FString Result=FString::Printf(TEXT("%s | %d x %d | keyboard action replay | %d frames | %.2f FPS | p50 %.2f ms | p95 %.2f ms | p99 %.2f ms"),
            Passed?TEXT("PASS"):TEXT("FAIL"),W,H,Frames.Num(),1000.*Frames.Num()/FMath::Max(Sum,1.),
            Frames[Frames.Num()/2],Frames[Frames.Num()*95/100],Frames[Frames.Num()*99/100]);
        FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/TEXT("FirstDriveBench.txt")));
        Keys.Back=true;
    }
    if(F==680)Keys.Right=true;
    if(F==690)Keys.Accept=true;
    if(F>730)FPlatformMisc::RequestExit(false);
}
