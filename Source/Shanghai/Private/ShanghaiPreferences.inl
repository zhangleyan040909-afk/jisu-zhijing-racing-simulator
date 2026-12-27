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
    if(bSave) AdjustCamera();
}

bool AShanghaiCar::SettingsInput(APlayerController* PC)
{
    const auto Hit=[PC](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
    if(!bSettings)
    {
        if(Screen!=EDriveScreen::Select && Screen!=EDriveScreen::Racing)return false;
        if(!Hit(EKeys::F2)&&!Hit(EKeys::Gamepad_RightThumbstick))return false;
        bSettings=true;
        ReleaseControls();
        return true;
    }
    if(Hit(EKeys::Enter)||Hit(EKeys::F2)||Hit(EKeys::Escape)||Hit(EKeys::Gamepad_FaceButton_Bottom)
        || Hit(EKeys::Gamepad_FaceButton_Right)||Hit(EKeys::Gamepad_RightThumbstick))
    {
        Preferences(true);
        bSettings=false;
        return true;
    }
    if(Hit(EKeys::R)) {
        Drive.keyResponse=1;
        SessionLight=0;
        Quality=1;
        CockpitFov=94;
        Motion=Hands=1;
        EngineLevel=RadioLevel=10;
        AmbientLevel=9;
        return true;
    }
    const int32 Up=int32(Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up));
    const int32 Down=int32(Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down));
    SettingRow=(SettingRow+9+Down-Up)%9;
    const int32 D=int32(Hit(EKeys::Right)||Hit(EKeys::Gamepad_DPad_Right))-int32(Hit(EKeys::Left)||Hit(EKeys::Gamepad_DPad_Left));
    if(D)
    {
        switch(SettingRow)
        {
        case 0: Drive.keyResponse=FMath::Clamp(Drive.keyResponse+D,0,2);break;
        case 1: SessionLight=FMath::Clamp(SessionLight+D,0,2);break;
        case 2: Quality=FMath::Clamp(Quality+D,0,2);break;
        case 3: CockpitFov=FMath::Clamp(CockpitFov+D*2,78,108);break;
        case 4: Motion=1-Motion;break;
        case 5: Hands=1-Hands;break;
        case 6: EngineLevel=FMath::Clamp(EngineLevel+D,0,10);break;
        case 7: AmbientLevel=FMath::Clamp(AmbientLevel+D,0,10);break;
        case 8: RadioLevel=FMath::Clamp(RadioLevel+D,0,10);break;
        }
    }
    return true;
}
