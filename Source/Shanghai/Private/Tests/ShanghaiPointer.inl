// Isolated offscreen check. The normal controller processes actual button
// events; only the pointer location is injected. Never move the Windows mouse.
void AShanghaiCar::PointerReview(APlayerController* PC)
{
    const int32 Frame=++ReviewFrame;
    const auto Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
    auto Write=[&](const FString& Result){
        FFileHelper::SaveStringToFile(Result,*(Dir/TEXT("Pointer.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExit(false);
    };
    MouseUI.review=true;
    if(FParse::Param(FCommandLine::Get(),TEXT("CheckSavedPointer"))){
        if(Frame==12)Write(GuideMode==2 && CameraMode==2 && MapMode==0 && HudStyle==2 && RaceLength==1 && WearRate==1 &&
            GhostMode==1 && Drive.keyResponse==0 ? TEXT("PASS saved pointer options"):TEXT("FAIL saved pointer options"));
        return;
    }
    int32 NextFrame=44;
    auto Click=[&](float X,float Y,bool Expected,const TCHAR* Note,bool Right=false,const TCHAR* Picture=nullptr){
        const int32 Age=Frame-NextFrame;
        NextFrame+=7;
        if(Age<0 || Age>=7)return;
        MouseUI.probe={X,Y};
        if(Age==0 || Age==2){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Right?EKeys::RightMouseButton:EKeys::LeftMouseButton,Age==0?IE_Pressed:IE_Released,
                Age==0?1.f:0.f,false,FPlatformTime::Cycles64()));
        }
        if(Age==5){
            if(!Expected){
                Write(FString::Printf(TEXT("FAIL %s frame=%d page=%d hover=%d action=%d"),Note,Frame,
                    int32(MouseUI.page),MouseUI.hover,MouseUI.event));
                return;
            }
            if(Picture)FScreenshotRequest::RequestScreenshot(Dir/(FString(Picture)+TEXT(".png")),false,false);
        }
    };
    const bool GarageView=Screen==EDriveScreen::Select && !bSettings && !bModeList;
    const bool Driving=Screen==EDriveScreen::Racing && !bHolding && !bSettings;
    Click(755,609,GarageView && MouseUI.cursor==1,TEXT("empty footer"),false,TEXT("PointerGarage"));
    Click(1075,689,Screen==EDriveScreen::Opening,TEXT("replay"));
    Click(1111,605,GarageView,TEXT("skip without starting"));
    NextFrame+=37;
    Click(355,614,GarageView && (SwapTarget==1 || Drive.paint==1),TEXT("select W15"));
    NextFrame+=49;
    Click(230,486,Drive.paint==1 && bModeList,TEXT("open modes"));
    Click(125,497,GarageView && Practice==4,TEXT("race mode"));
    Click(369,693,bSettings,TEXT("open settings"));
    Click(421,195,Drive.keyResponse==0,TEXT("edit"));
    Click(945,688,GarageView && Drive.keyResponse==1,TEXT("cancel settings"));
    Click(370,682,bSettings,TEXT("reopen"));
    Click(420,196,Drive.keyResponse==0,TEXT("soft"));
    Click(325,124,MouseUI.extra,TEXT("assist tab"));
    Click(533,200,GuideMode==2,TEXT("all guides"));
    Click(533,260,HudStyle==2,TEXT("HUD"));
    Click(533,320,MapMode==0,TEXT("map"));
    Click(420,380,CameraMode==1,TEXT("cockpit"));
    Click(533,380,CameraMode==2,TEXT("T-Cam"));
    Click(533,440,RaceLength==1,TEXT("race length"));
    Click(533,500,WearRate==1,TEXT("wear rate"));
    Click(533,560,GhostMode==1,TEXT("ghost"),false,TEXT("PointerOptions"));
    Click(1128,683,GarageView,TEXT("save"));
    Click(1015,615,Driving && Practice==4 && Race.lapLimit==5 && MouseUI.cursor==0,TEXT("start"));
    Click(627,316,bHolding && MouseUI.cursor==1,TEXT("right pause"),true,TEXT("PointerPause"));
    Click(103,522,bHolding && MouseUI.pit,TEXT("strategy"));
    for(int32 I=0;I<5;++I)Click(142,296+42*I,Drive.run.selected==I,TEXT("select tyre"));
    Click(108,521,Drive.run.requested,TEXT("request"),false,TEXT("PointerPit"));
    Click(108,521,!Drive.run.requested,TEXT("cancel request"));
    Click(136,643,Drive.limiter,TEXT("limiter"));
    Click(1063,555,Driving,TEXT("resume"));
    Click(627,316,bHolding,TEXT("pause again"),true);
    Click(134,457,MouseUI.question==shsim::MenuPointer::ToGarage,TEXT("guard"),false,TEXT("PointerConfirm"));
    Click(537,416,bHolding && !MouseUI.question,TEXT("keep race"));
    Click(134,457,MouseUI.question==shsim::MenuPointer::ToGarage,TEXT("leave"));
    Click(704,416,GarageView,TEXT("return"));
    if(Frame==NextFrame)Write(TEXT("PASS pointer input, skip, car, mode, settings, T-Cam, pause, five tyres, limiter, cancellation and exit guard"));
}
