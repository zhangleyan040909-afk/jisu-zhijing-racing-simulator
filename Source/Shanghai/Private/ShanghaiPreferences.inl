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
        PedalMode,BrakeAssist,TractionAssist,LineWeight,SeatHeight,SeatPitch,ShowAdvice};
    MouseUI.startTabs();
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
        &PedalMode,&BrakeAssist,&TractionAssist,&LineWeight,&SeatHeight,&SeatPitch,&ShowAdvice};
    static_assert(UE_ARRAY_COUNT(Values)==UI::optionCount);
    const bool Cancel=Click==UI::Discard||Hit(EKeys::Escape)||Hit(EKeys::RightMouseButton)||Hit(EKeys::Gamepad_FaceButton_Right);
    if(Cancel || Click==UI::Defaults || Hit(EKeys::R)){
        for(int32 I=0;I<UI::optionCount;++I)*Values[I]=Cancel?MouseUI.backup[I]:UI::defaults[I];
        if(Cancel)bSettings=false;
        return true;
    }
    if(Click==UI::Submit||Hit(EKeys::Enter)||Hit(EKeys::F2)||Hit(EKeys::Gamepad_FaceButton_Bottom)||Hit(EKeys::Gamepad_RightThumbstick))
    {
        Preferences(true);
        bSettings=false;
        return true;
    }
    const bool TabClick=Click>=UI::Basic && Click<=UI::Handling;
    if(TabClick || Hit(EKeys::Tab) || Hit(EKeys::Gamepad_RightShoulder) || Hit(EKeys::Gamepad_LeftShoulder)){
        const bool Previous=Hit(EKeys::Gamepad_LeftShoulder) || (Hit(EKeys::Tab) &&
            (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift)));
        SettingRow=MouseUI.showTab(TabClick?Click-UI::Basic:MouseUI.tab+(Previous?-1:1),SettingRow);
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
    Value=MouseUI.adjusted(SettingRow,Value,D,Click==UI::Row0+SettingRow);
    return true;
}
#include "ShanghaiMenuInput.inl"
