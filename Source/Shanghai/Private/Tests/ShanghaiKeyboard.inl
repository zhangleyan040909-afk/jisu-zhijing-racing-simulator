// Only used by the isolated Win64 keyboard check. Input goes to the local UE
// player controller, never to desktop applications. Each tick otherwise runs
// the normal settings menu, input arbitration, physics and presentation path.
void AShanghaiCar::KeyboardReview(APlayerController* PC)
{
    const int32 TickNumber=++ReviewFrame;
    constexpr int32 EndAtlas=352+4*(1+int32(UE_ARRAY_COUNT(ShanghaiAtlas::Views)));
    const int32 Frame=TickNumber>=EndAtlas?TickNumber-EndAtlas+180:TickNumber;
    auto Key=[PC](const FKey& Code,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Code,
            Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Write=[](const FString& Report){
        FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Keyboard.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExit(false);
    };
    if(TickNumber>=352 && TickNumber<EndAtlas){
        const int32 Phase=(TickNumber-352)%4;
        if(Phase==0 || Phase==2)Key(EKeys::I,Phase==0);
        const int32 Expected=TickNumber>=EndAtlas-4?0:42+(TickNumber-352)/4;
        if(Phase==3 && (PhotoSite!=Expected || InspectWheel!=INDEX_NONE || !bPhoto)){
            Write(TEXT("FAIL stand and park cameras"));
        }
        return;
    }
    if(TickNumber>=300 && TickNumber<352){
        const int32 Phase=(TickNumber-300)%4;
        if(Phase==0 || Phase==2)Key(EKeys::U,Phase==0);
        const int32 Expected=TickNumber>=348?0:30+(TickNumber-300)/4;
        if(Phase==3 && (PhotoSite!=Expected || InspectWheel!=INDEX_NONE || !bPhoto)){
            Write(TEXT("FAIL verge cameras"));
        }
        return;
    }
    if(TickNumber>=276 && TickNumber<300){
        const int32 Phase=(TickNumber-276)%4;
        if(Phase==0 || Phase==2)Key(EKeys::K,Phase==0);
        constexpr int32 Sites[]={25,26,27,28,29,0};
        if(Phase==3 && (PhotoSite!=Sites[(TickNumber-276)/4] || InspectWheel!=INDEX_NONE || !bPhoto)){
            Write(TEXT("FAIL pit and grandstand cameras"));
        }
        return;
    }
    if(TickNumber>=252 && TickNumber<276){
        const int32 Phase=(TickNumber-252)%4;
        if(Phase==0 || Phase==2)Key(EKeys::J,Phase==0);
        constexpr int32 Sites[]={-4,-5,-6,-7,-8,0};
        if(Phase==3 && (PhotoSite!=Sites[(TickNumber-252)/4] || InspectWheel!=INDEX_NONE || !bPhoto)){
            Write(TEXT("FAIL live tyre and contact cameras"));
        }
        return;
    }
    if(TickNumber>=200 && TickNumber<252){
        const int32 Phase=(TickNumber-200)%4;
        if(Phase==0 || Phase==2)Key(EKeys::F10,Phase==0);
        const int32 Expected=TickNumber>=248?0:13+(TickNumber-200)/4;
        if(Phase==3 && (PhotoSite!=Expected || InspectWheel!=INDEX_NONE || !bPhoto)){
            Write(TEXT("FAIL Anting photo views"));
        }
        return;
    }
    if(TickNumber>=180 && TickNumber<200) {
        const int32 Phase=(TickNumber-180)%4;
        if(Phase==0 || Phase==2)Key(EKeys::F8,Phase==0);
        constexpr int32 Sites[]={9,10,11,12,0};
        if(Phase==3 && (PhotoSite!=Sites[(TickNumber-180)/4] || InspectWheel!=INDEX_NONE || !bPhoto)){
            Write(TEXT("FAIL world photo views"));
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("CheckSavedKeys"))) {
        if(Frame==12) Write(Drive.keyResponse==0?TEXT("PASS saved soft"):TEXT("FAIL preference"));
        return;
    }
    if(Frame==1) {
        SelectSetup(0);
        StartDrive(1);
        Drive.place(3850.,0.,12.);
        bTelemetry=true;
    }
    const double Deg=FMath::RadiansToDegrees(Drive.car.steering);
    if(Frame<43) {
        TapPeak=FMath::Max(TapPeak,Deg);
        TapTime=FMath::Max(TapTime,Drive.keyHoldSeconds());
    }
    if(Frame>45 && Frame<89) HoldPeak=FMath::Max(HoldPeak,-Deg);
    if(Frame==20 || Frame==26) Key(EKeys::D,Frame==20);
    if(Frame==48 || Frame==78) Key(EKeys::A,Frame==48);
    if(Frame==69) {
        const auto Shot=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Steering.png"));
        FScreenshotRequest::RequestScreenshot(Shot,false,false);
    }
    if(Frame==96 || Frame==99) Key(EKeys::F2,Frame==96);
    if(Frame==103 || Frame==105) Key(EKeys::Left,Frame==103);
    if(Frame==111 || Frame==113) Key(EKeys::Enter,Frame==111);
    if(Frame==119 || Frame==121 || Frame==181 || Frame==183) Key(EKeys::F3,Frame==119 || Frame==181);
    if(Frame==122 || Frame==124 || Frame==130 || Frame==132) Key(EKeys::F5,Frame==122 || Frame==130);
    if(Frame==126 && (InspectWheel!=0 || Wheels[0]->IsVisible())) { Write(TEXT("FAIL front inspection")); return; }
    if(Frame==127 || Frame==129) Key(EKeys::F9,Frame==127);
    if(Frame==133 && (InspectWheel!=2 || Wheels[2]->IsVisible() || !Wheels[0]->IsVisible())) { Write(TEXT("FAIL rear inspection")); return; }
    if(Frame==134 && !bPhoto) { Write(TEXT("FAIL photo mode")); return; }
    if(Frame==135 || Frame==137) Key(EKeys::F4,Frame==135);
    if(Frame==139 && (PhotoSite!=1 || InspectWheel!=INDEX_NONE || !Wheels[2]->IsVisible())) { Write(TEXT("FAIL venue camera")); return; }
    if(Frame>=140 && Frame<160) {
        const int32 Phase=(Frame-140)%4;
        if(Phase==0 || Phase==2)Key(EKeys::F6,Phase==0);
        constexpr int32 Sites[]={-1,4,5,6,0};
        if(Phase==3 && (PhotoSite!=Sites[(Frame-140)/4] || InspectWheel!=INDEX_NONE)){
            Write(TEXT("FAIL detail camera")); return;
        }
    }
    if(Frame>=160 && Frame<180) {
        const int32 Phase=(Frame-160)%4;
        if(Phase==0 || Phase==2)Key(EKeys::F7,Phase==0);
        constexpr int32 Sites[]={-2,-3,7,8,0};
        if(Phase==3 && (PhotoSite!=Sites[(Frame-160)/4] || InspectWheel!=INDEX_NONE || !bPhoto)){
            Write(TEXT("FAIL contact and workshop views")); return;
        }
    }
    // Keep the steering measurement at the original sample frame. Subsequent
    // inputs reset the drive and must not change the reported return angle.
    if(Frame<193)return;
    static FString SteeringResult;
    if(Frame==193) {
        const bool Ok=FMath::Abs(TapTime-.1)<.005 && TapPeak>.45 && TapPeak<2. &&
            HoldPeak>12. && FMath::Abs(Deg)<.12 && Drive.keyHoldSeconds()==0. &&
            !bSettings && !bPhoto && PhotoSite==0 && Drive.keyResponse==0;
        SteeringResult=FString::Printf(TEXT("%s tap_ms=%.2f right_peak_deg=%.3f left_held_deg=%.3f return_deg=%.4f profile=%d f7_sites=5 f8_sites=5 f10_sites=13 j_sites=6 k_sites=6 u_sites=13"),
            Ok?TEXT("PASS"):TEXT("FAIL"),TapTime*1000.,TapPeak,HoldPeak,Deg,Drive.keyResponse);
        if(!Ok)Write(SteeringResult);
        return;
    }

    // Key events are consumed by the regular player controller on the next
    // tick. Allow two ticks down, release, then verify before the next key.
    int32 NextFrame=194;
    auto CheckKey=[&](const FKey& Code,bool Expected,const TCHAR* Action){
        const int32 Phase=Frame-NextFrame;
        NextFrame+=4;
        if(Phase==0 || Phase==2)Key(Code,Phase==0);
        if(Phase==3 && !Expected){
            SteeringResult=FString::Printf(TEXT("FAIL %s at frame %d"),Action,Frame);
            Write(SteeringResult);
        }
    };
    const bool OnTrack=Screen==EDriveScreen::Racing && !bGarage;
    const bool Paused=OnTrack && bHolding && !bSettings;
    const bool Configuring=OnTrack && bHolding && bSettings;
    const bool Driving=OnTrack && !bHolding && !bSettings;
    CheckKey(EKeys::Escape,Paused && PauseChoice==0,TEXT("pause"));
    CheckKey(EKeys::Down,Paused && PauseChoice==1,TEXT("pause settings focus"));
    CheckKey(EKeys::Enter,Configuring && SettingRow==0 && Drive.keyResponse==0,TEXT("pause settings"));

    // The steering profile is already soft. Move each other setting away
    // from default so a partial restore cannot pass by coincidence.
    const int32 Values[]={Drive.keyResponse,SessionLight,Quality,CockpitFov,Motion,Hands,EngineLevel,AmbientLevel,RadioLevel};
    constexpr int32 Edits[]={0,1,0,92,0,0,9,8,9};
    constexpr int32 Defaults[]={1,0,1,94,1,1,10,9,10};
    for(int32 Row=1;Row<9;++Row){
        CheckKey(EKeys::Down,Configuring && SettingRow==Row,TEXT("settings focus"));
        CheckKey(Row==1?EKeys::Right:EKeys::Left,Configuring && Values[Row]==Edits[Row],TEXT("settings edit"));
    }
    CheckKey(EKeys::Down,Configuring && SettingRow==0,TEXT("settings wrap"));
    bool Restored=true;
    for(int32 Row=0;Row<9;++Row)if(Values[Row]!=Defaults[Row])Restored=false;
    CheckKey(EKeys::R,Configuring && Restored,TEXT("restore all defaults"));
    CheckKey(EKeys::Left,Configuring && Drive.keyResponse==0,TEXT("soft steering"));
    CheckKey(EKeys::Enter,Paused && PauseChoice==1 && Drive.keyResponse==0,TEXT("save to pause"));
    CheckKey(EKeys::Escape,Driving && !Drive.run.requested && Drive.run.selected==1,TEXT("resume"));

    CheckKey(EKeys::F6,bReplaying && Tape && Tape->Count>5,TEXT("open replay"));
    CheckKey(EKeys::C,bReplaying && Tape->View==1 && Tape->Live.Time==Tape->Time,TEXT("replay chase"));
    CheckKey(EKeys::C,bReplaying && Tape->View==2,TEXT("replay trackside"));
    if(Frame==NextFrame && bReplaying)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Replay.png")),false,false);
    CheckKey(EKeys::Tab,bReplaying && Tape->Half,TEXT("slow replay"));
    CheckKey(EKeys::Escape,Driving && !bReplaying,TEXT("restore live car"));
    CheckKey(EKeys::M,Driving && WheelMenu>0.f && Drive.run.selected==1 && TyrePreview==1,TEXT("inspect without changing compound"));
    CheckKey(EKeys::Down,TyrePreview==2 && Drive.run.selected==1,TEXT("preview hard"));
    CheckKey(EKeys::Escape,Driving && WheelMenu==0.f && Drive.run.selected==1,TEXT("discard preview"));
    CheckKey(EKeys::M,Driving && TyrePreview==1,TEXT("reopen"));
    CheckKey(EKeys::M,Driving && TyrePreview==2 && Drive.run.selected==1,TEXT("cycle preview"));
    CheckKey(EKeys::Enter,Driving && WheelMenu==0.f && Drive.run.selected==2 && Drive.run.compound==1 &&
        !Drive.run.requested,TEXT("select hard tyres"));
    CheckKey(EKeys::P,Driving && Drive.run.requested && Drive.run.selected==2,TEXT("request pit"));
    CheckKey(EKeys::P,Driving && !Drive.run.requested && Drive.run.selected==2,TEXT("cancel pit"));
    CheckKey(EKeys::Escape,Paused && PauseChoice==0 && Drive.run.clock>1.,TEXT("pause before restart"));
    CheckKey(EKeys::R,Driving && Practice==1 && Drive.run.clock<.1 && Drive.run.selected==1 &&
        WheelMenu==0.f && Drive.keyResponse==0,TEXT("restart practice"));

    const bool GarageView=bGarage && Screen==EDriveScreen::Select && !bHolding && !bSettings;
    const bool Modes=GarageView && bModeList;
    CheckKey(EKeys::G,GarageView && !bModeList && Practice==1,TEXT("garage"));
    CheckKey(EKeys::Tab,Modes && Practice==1,TEXT("mode list"));
    CheckKey(EKeys::Up,Modes && Practice==0,TEXT("previous mode"));
    CheckKey(EKeys::Up,Modes && Practice==5,TEXT("wrap to prologue"));
    CheckKey(EKeys::Down,Modes && Practice==0,TEXT("wrap to time trial"));
    CheckKey(EKeys::Escape,GarageView && !bModeList && Practice==0,TEXT("close mode list"));
    CheckKey(EKeys::Tab,Modes && Practice==0,TEXT("reopen mode list"));
    CheckKey(EKeys::Down,Modes && Practice==1,TEXT("next mode"));
    CheckKey(EKeys::Enter,Driving && Practice==1 && Drive.keyResponse==0,TEXT("start selected mode"));
    CheckKey(EKeys::One,Driving && Practice==0,TEXT("stationary start"));
    CheckKey(EKeys::X,Drive.car.gear<0 && FMath::Abs(Drive.car.speed)<.5,TEXT("reverse on standstill"));
    CheckKey(EKeys::X,Drive.car.gear==1,TEXT("restore forward"));
    if(Frame==NextFrame)Write(SteeringResult+TEXT(" pause=ok settings=9 pit=ok restart=ok garage=ok replay=ok reverse=ok"));
}
