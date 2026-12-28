void AShanghaiCar::ConfigureWheel(bool bTest)
{
    WheelController.Suspend();
    WheelController.bPreview=bTest;
    if(bWheelOverride)return;
    WheelController.Close();
    if(!DeviceMode || GasChannel==BrakeChannel || GIsEditor || FApp::IsUnattended())return;
    constexpr float Arc[]={360.f,540.f,720.f,900.f,1080.f};
    constexpr float Travel[]={300.f,360.f,450.f,540.f};
    WheelRange=Arc[WheelArc]; WheelLock=Travel[LockArc];
    WheelController.Inversion=PedalInvert;
    WheelController.DeadZone=.02*WheelDead;
    WheelController.Open(!bTest && DeviceMode==2,GasChannel+1,BrakeChannel+1);
}

void AShanghaiCar::PollPreview(APlayerController* PC)
{
    const auto Rim=WheelController.Poll(0.);
    shsim::DriverInput Pad,Keys;
    Keys.throttle=PC->IsInputKeyDown(EKeys::W)?1.:0.;
    Keys.brake=PC->IsInputKeyDown(EKeys::S)?1.:0.;
    Keys.steer=double(PC->IsInputKeyDown(EKeys::D))-double(PC->IsInputKeyDown(EKeys::A));
    Pad.steer=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    Pad.throttle=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
    Pad.brake=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
    auto Tested=Rim;
    Tested.steer=shsim::wheelTravel(Rim.steer,WheelRange,WheelLock);
    TestAxes=shsim::combineInput(Keys,Pad,Tested);
}

// Game-only preferences. Never alter the editor's scalability preferences.
void AShanghaiCar::Preferences(bool bSave)
{
    constexpr const TCHAR* Section=TEXT("Shanghai.Driver");
    auto Value=[&](const TCHAR* Name,int32& Item,int32 Min,int32 Max)
    {
        if(!bSave) GConfig->GetInt(Section,Name,Item,GGameUserSettingsIni);
        Item=FMath::Clamp(Item,Min,Max);
        if(bSave)GConfig->SetInt(Section,Name,Item,GGameUserSettingsIni);
    };
    Value(TEXT("CockpitFov"),CockpitFov,78,108);
    Value(TEXT("VisualQuality"),Quality,0,2);
    Value(TEXT("Engine"),EngineLevel,0,10);
    Value(TEXT("Track"),AmbientLevel,0,10);
    Value(TEXT("Radio"),RadioLevel,0,10);
    Value(TEXT("Hands"),Hands,0,1);
    Value(TEXT("Motion"),Motion,0,1);
    Value(TEXT("KeyResponse"),Drive.keyResponse,0,2);
    Value(TEXT("SessionLight"),SessionLight,0,2);
    Value(TEXT("GuideMode"),GuideMode,0,4);
    Value(TEXT("HudStyle"),HudStyle,0,2);
    Value(TEXT("MapMode"),MapMode,0,1);
    Value(TEXT("CameraMode"),CameraMode,0,5);
    Value(TEXT("RaceLength"),RaceLength,0,5);
    Value(TEXT("WearRate"),WearRate,0,4);
    Value(TEXT("GhostMode"),GhostMode,0,1);
    Value(TEXT("PedalMode"),PedalMode,0,2);
    Value(TEXT("BrakeAssist"),BrakeAssist,0,2);
    Value(TEXT("TractionAssist"),TractionAssist,0,2);
    Value(TEXT("LineWeight"),LineWeight,0,2);
    Value(TEXT("SeatHeight"),SeatHeight,0,4);
    Value(TEXT("SeatPitch"),SeatPitch,0,4);
    Value(TEXT("ShowAdvice"),ShowAdvice,0,1);
    Value(TEXT("Transmission"),Transmission,0,1);
    Value(TEXT("GripAssist"),GripAssist,0,1);
    Value(TEXT("ShowHalo"),ShowHalo,0,1);
    Value(TEXT("WeatherMode"),WeatherMode,0,3);
    Value(TEXT("CoachMode"),CoachMode,0,1);
    Value(TEXT("DisplayMode"),DisplayMode,0,2);
    Value(TEXT("FrameLimit"),FrameLimit,0,4);
    Value(TEXT("DeviceMode"),DeviceMode,0,2);
    Value(TEXT("WheelArc"),WheelArc,0,4);
    Value(TEXT("LockArc"),LockArc,0,3);
    Value(TEXT("GasChannel"),GasChannel,0,6);
    Value(TEXT("BrakeChannel"),BrakeChannel,0,6);
    Value(TEXT("PedalInvert"),PedalInvert,0,3);
    Value(TEXT("WheelDead"),WheelDead,0,3);
    Drive.manualShift=Transmission!=0;
    Drive.keyAssist=GripAssist!=0;
    ConfigureWheel(false);
    if(!GIsEditor && !FApp::IsUnattended() && GEngine && bSave){
        if(auto* Options=GEngine->GetGameUserSettings()){
            if(DisplayMode){
                const auto Size=Options->GetDesktopResolution();
                const bool Window=DisplayMode==1;
                Options->SetFullscreenMode(Window?EWindowMode::Windowed:EWindowMode::WindowedFullscreen);
                Options->SetScreenResolution(Window?FIntPoint(FMath::Min(1600,Size.X*5/6),FMath::Min(900,Size.Y*5/6)):Size);
                Options->ApplyResolutionSettings(false);
                Options->ConfirmVideoMode();
            }
            constexpr float Rates[]={0.f,60.f,90.f,120.f,144.f};
            Options->SetFrameRateLimit(Rates[FrameLimit]);
            Options->ApplyNonResolutionSettings();
            Options->SaveSettings();
        }
    }
    Drive.pedalMode=PedalMode;
    Drive.brakeAssist=BrakeAssist;
    Drive.tractionAssist=TractionAssist;
    if(Raceway){Raceway->SetDetail(Quality);Raceway->SetVerge(Quality,Drive.track);Raceway->SetDaylight(SessionLight);}
    if(bSave) GConfig->Flush(false,GGameUserSettingsIni);
    if(!bSave && FParse::Param(FCommandLine::Get(),TEXT("FixedCamera")))Motion=0;
    bFixedView=Motion==0;
    RaceAudio->SetScene(InCockpit(),Drive.paint,EngineLevel*.1f,AmbientLevel*.1f,RadioLevel*.1f);
    if(!GIsEditor)
    {
        auto Tune=[](const TCHAR* Name,int32 Amount){
            if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Name))
                Var->Set(Amount,ECVF_SetByGameSetting);
        };
        // Screen resolution is untouched. Preserve device / command-line overrides.
        Tune(TEXT("r.ShadowQuality"),Quality==0?3:5);
        Tune(TEXT("r.Shadow.MaxResolution"),1024<<Quality);
        Tune(TEXT("r.SSR.Quality"),Quality==0?0:Quality==1?2:3);
        Tune(TEXT("r.AmbientOcclusionLevels"),Quality==0?0:Quality==1?2:3);
        Tune(TEXT("r.VolumetricCloud"),Quality==0?0:1);
    }
    if(bSave){
        if(Screen==EDriveScreen::Racing) SetDriveCamera(CameraMode);
        else AdjustCamera();
    }
}

void AShanghaiCar::BeginSettings()
{
    if(Screen==EDriveScreen::Select)AdvanceSelect(0.f,true);
    MouseUI.backup={Drive.keyResponse,SessionLight,Quality,CockpitFov,Motion,Hands,EngineLevel,AmbientLevel,RadioLevel,
        GuideMode,HudStyle,MapMode,CameraMode,RaceLength,WearRate,GhostMode,
        PedalMode,BrakeAssist,TractionAssist,LineWeight,SeatHeight,SeatPitch,ShowAdvice,
        Transmission,GripAssist,ShowHalo,WeatherMode,CoachMode,DisplayMode,FrameLimit,DeviceMode,WheelArc,LockArc,GasChannel,BrakeChannel,PedalInvert,WheelDead};
    MouseUI.startTabs();
    TestAxes={};
    SettingRow=0;
    bSettings=true;
    ReleaseControls();
}

bool AShanghaiCar::SettingsInput(APlayerController* PC)
{
    using UI=shsim::MenuPointer;
    const auto Hit=[PC](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
    if(!bSettings)
    {
        if(Screen!=EDriveScreen::Select && Screen!=EDriveScreen::Racing)return false;
        if(!Hit(EKeys::F2)&&!Hit(EKeys::Gamepad_RightThumbstick))return false;
        BeginSettings();return true;
    }
    const int32 Click=MouseUI.event;
    int32* const Values[]={&Drive.keyResponse,&SessionLight,&Quality,&CockpitFov,&Motion,&Hands,&EngineLevel,&AmbientLevel,&RadioLevel,
        &GuideMode,&HudStyle,&MapMode,&CameraMode,&RaceLength,&WearRate,&GhostMode,
        &PedalMode,&BrakeAssist,&TractionAssist,&LineWeight,&SeatHeight,&SeatPitch,&ShowAdvice,
        &Transmission,&GripAssist,&ShowHalo,&WeatherMode,&CoachMode,&DisplayMode,&FrameLimit,&DeviceMode,&WheelArc,&LockArc,&GasChannel,&BrakeChannel,&PedalInvert,&WheelDead};
    static_assert(UE_ARRAY_COUNT(Values)==UI::optionCount);
    const bool Cancel=Click==UI::Discard||Hit(EKeys::Escape)||Hit(EKeys::RightMouseButton)||Hit(EKeys::Gamepad_FaceButton_Right);
    if(Cancel || Click==UI::Defaults || Hit(EKeys::R)){
        for(int32 I=0;I<UI::optionCount;++I)*Values[I]=Cancel?MouseUI.backup[I]:UI::defaults[I];
        if(Cancel){bSettings=false;ConfigureWheel(false);}
        else ConfigureWheel(true);
        return true;
    }
    if(Click==UI::Submit||Hit(EKeys::Enter)||Hit(EKeys::F2)||Hit(EKeys::Gamepad_FaceButton_Bottom)||Hit(EKeys::Gamepad_RightThumbstick))
    {
        Preferences(true);
        bSettings=false;
        return true;
    }
    if(MouseUI.tab==4)PollPreview(PC);
    const bool TabClick=Click>=UI::Basic && Click<=UI::Hardware;
    if(TabClick || Hit(EKeys::Tab) || Hit(EKeys::Gamepad_RightShoulder) || Hit(EKeys::Gamepad_LeftShoulder)){
        const bool Previous=Hit(EKeys::Gamepad_LeftShoulder) || (Hit(EKeys::Tab) &&
            (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift)));
        SettingRow=MouseUI.showTab(TabClick?Click-UI::Basic:MouseUI.tab+(Previous?-1:1),SettingRow);
        if(MouseUI.tab==4)ConfigureWheel(true);
        return true;
    }
    const int32 Count=MouseUI.rowCount();
    const int32 Up=int32(Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up));
    const int32 Down=int32(Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down));
    SettingRow=(SettingRow+Count+Down-Up)%Count;
    int32 D=int32(Hit(EKeys::Right)||Hit(EKeys::Gamepad_DPad_Right))-int32(Hit(EKeys::Left)||Hit(EKeys::Gamepad_DPad_Left));
    for(int32 I=0;I<Count;++I){
        if(Click==UI::Row0+I)SettingRow=I;
        if(Click==UI::Less0+I || Click==UI::More0+I){SettingRow=I;D=Click==UI::Less0+I?-1:1;}
        if(!MouseUI.tab && I>=6 && (MouseUI.pressed==UI::Level0+I || Click==UI::Level0+I)){
            SettingRow=I;
            *Values[I]=FMath::Clamp(FMath::RoundToInt((MouseUI.last.x-262)/13.6f),0,10);
            return true;
        }
        if(MouseUI.hover==UI::Row0+I || MouseUI.hover==UI::Less0+I || MouseUI.hover==UI::More0+I || MouseUI.hover==UI::Level0+I){
            if(Hit(EKeys::MouseScrollUp)||Hit(EKeys::MouseScrollDown)){SettingRow=I;D=Hit(EKeys::MouseScrollUp)?1:-1;}
        }
    }
    int32& Value=*Values[MouseUI.optionIndex(SettingRow)];
    const int32 Before=Value;
    Value=MouseUI.adjusted(SettingRow,Value,D,Click==UI::Row0+SettingRow);
    if(MouseUI.tab==4 && (Before!=Value || Hit(EKeys::F5)))ConfigureWheel(true);
    return true;
}
#include "ShanghaiMenuInput.inl"
