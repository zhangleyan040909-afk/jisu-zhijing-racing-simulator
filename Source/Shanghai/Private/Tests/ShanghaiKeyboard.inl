// Only used by the isolated Win64 keyboard check. Input goes to the local UE
// player controller, never to desktop applications. Each tick otherwise runs
// the normal settings menu, input arbitration, physics and presentation path.
void AShanghaiCar::KeyboardReview(APlayerController* PC)
{
    const int32 Frame=++ReviewFrame;
    auto Key=[PC](const FKey& Code,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Code,
            Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Write=[](const FString& Report){
        FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Keyboard.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExit(false);
    };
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
    if(Frame==193) {
        const bool Ok=FMath::Abs(TapTime-.1)<.005 && TapPeak>.45 && TapPeak<2. &&
            HoldPeak>12. && FMath::Abs(Deg)<.12 && Drive.keyHoldSeconds()==0. &&
            !bSettings && !bPhoto && PhotoSite==0 && Drive.keyResponse==0;
        Write(FString::Printf(TEXT("%s tap_ms=%.2f right_peak_deg=%.3f left_held_deg=%.3f return_deg=%.4f profile=%d f7_sites=5"),
            Ok?TEXT("PASS"):TEXT("FAIL"),TapTime*1000.,TapPeak,HoldPeak,Deg,Drive.keyResponse));
    }
}
