// Called before game hotkeys. HUD and player controller use the same logical
// rectangle even in letterboxed or high-DPI Windows viewports.
bool AShanghaiCar::MenuInput(APlayerController* PC,float Dt)
{
    using UI=shsim::MenuPointer;
    auto& Mouse=MouseUI;
    Mouse.event=UI::None;
    const bool Racing=Screen==EDriveScreen::Racing;
    const bool Done=Racing && Race.phase==shsim::RacePhase::Finished;
    const bool IntroScreen=!Racing && Screen!=EDriveScreen::Select;
    if(!FApp::IsUnattended() && !FApp::HasFocus()){
        if(Mouse.focused){
            Mouse.clear();Mouse.focused=false;Mouse.cursor=-1;
            PC->FlushPressedKeys();
            ReleaseControls();
            if(Racing && !Done && !bSettings && !bPhoto){bHolding=true;PauseChoice=0;}
            PC->SetShowMouseCursor(true);
        }
        return true;
    }
    if(!Mouse.focused){Mouse.focused=true;PC->FlushPressedKeys();return true;}
    if(!bHolding)Mouse.pit=false;
    if(Drive.run.servicing())WheelMenu=0.f;
    const UI::Page View=bReplaying?UI::Playback:Mouse.question?UI::Confirm:bPhoto?UI::Photo:bSettings?UI::Options:
        bHolding?(Mouse.pit?UI::Strategy:UI::Paused):Done?UI::Results:
        IntroScreen?UI::Intro:bGarage?(bModeList?UI::Modes:UI::Garage):
        Drive.prologue.waiting()?UI::Radio:
        WheelMenu>0.f && !Drive.run.servicing()?UI::LivePit:UI::Hidden;
    const bool Visible=View!=UI::Hidden && View!=UI::Photo;
    if(Mouse.cursor!=int32(Visible)){
        Mouse.cursor=int32(Visible);
        PC->SetShowMouseCursor(Visible);
        PC->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
            .SetHideCursorDuringCapture(false));
    }
    auto Hit=[PC](const FKey& Code){return PC->WasInputKeyJustPressed(Code);};
    const bool Right=Hit(EKeys::RightMouseButton);
    const bool Back=Right || Hit(EKeys::Escape) || Hit(EKeys::Gamepad_FaceButton_Right);
    UI::Point Point{};
    float X=0,Y=0;
    if(Visible && (Mouse.review || PC->GetMousePosition(X,Y))){
        int32 Width=0,Height=0;
        PC->GetViewportSize(Width,Height);
        if(Mouse.review){
            const float K=FMath::Min(Width/1280.f,Height/720.f);
            X=FMath::RoundToFloat(Width*.5f+(Mouse.probe.x-640)*K);
            Y=FMath::RoundToFloat(Height*.5f+(Mouse.probe.y-360)*K);
        }
        Point=UI::Point::logical(X,Y,Width,Height);
    }
    const auto Last=Mouse.last;
    const bool Down=Hit(EKeys::LeftMouseButton);
    const int32 Action=Mouse.update(View,Point,Down,PC->WasInputKeyJustReleased(EKeys::LeftMouseButton),
        PC->IsInputKeyDown(EKeys::LeftMouseButton));
    Mouse.event=Action;
    if(View==UI::Playback || View==UI::Options || View==UI::Photo)return false;
    if(View==UI::Confirm){
        if(Back || Action==UI::No){Mouse.question=UI::None;Mouse.clear();return true;}
        if(Action==UI::Yes || Hit(EKeys::Enter) || Hit(EKeys::Gamepad_FaceButton_Bottom)){
            const int32 Target=Mouse.question;
            Mouse.question=UI::None;
            Mouse.clear();
            if(Target==UI::Quit)UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
            else if(Target==UI::ToGarage)Garage(false);
            else {
                const int32 Mode=Target==UI::Restart?Practice:Target-UI::Mode0;
                if(Mode==5){Garage(false);Practice=5;BeginBoarding();}
                else StartDrive(Mode);
            }
        }
        return true;
    }
    if(View==UI::Intro){
        if(Action==UI::Skip){AdvanceOpening(FMath::Min(Dt,.1f),true);return true;}
        return false;
    }
    if(View==UI::Modes || View==UI::Garage){
        if(View==UI::Modes && (Right || Action==UI::Return)){bModeList=false;return true;}
        if(Action>=UI::Mode0 && Action<UI::Mode0+6){Practice=Action-UI::Mode0;bModeList=false;return true;}
        if(Action==UI::DriveNow){
            AdvanceSelect(0.f,true);
            if(Practice==5)BeginBoarding();else StartDrive(Practice);
            return true;
        }
        if(Action==UI::Setup){BeginSettings();return true;}
        if(Action==UI::Replay){Garage(true);return true;}
        if(Action==UI::Quit || (View==UI::Garage && Hit(EKeys::Escape))){Mouse.question=UI::Quit;return true;}
        if(Action==UI::Inspect){
            AdvanceSelect(0.f,true);SetInspection(INDEX_NONE);
            bPhoto=true;PhotoSite=0;ReleaseControls();AdjustCamera();SetPhotoView(42.,123.,1.);return true;
        }
        if(Action==UI::Clay)ShowClay(!bClay);
        if(Action==UI::ModesToggle)bModeList=true;
        if(Action==UI::Prev || Action==UI::Next)RequestCar(Action==UI::Prev?-1:1);
        if(Action>=UI::Car0 && Action<UI::Car0+3){
            const int32 From=SwapTarget==INDEX_NONE?Drive.paint:SwapTarget;
            if(Action-UI::Car0!=From)RequestCar(Action-UI::Car0-From);
        }
        if(Action==UI::OrbitL || Action==UI::OrbitR){
            OrbitAngle=FMath::UnwindDegrees(OrbitAngle+(Action==UI::OrbitL?-15.:15.));AdjustCamera();
        }
        if(Mouse.pressed==UI::Rotate && !Down && Point.x>=0 && Point.y>=0 && Last.x>=0 && Last.y>=0){
            OrbitAngle=FMath::UnwindDegrees(OrbitAngle+(Point.x-Last.x)*.28);
            OrbitHeight=FMath::Clamp(OrbitHeight+(Last.y-Point.y)*.7,64.,350.);
            AdjustCamera();
        }
        return false;
    }
    if(View==UI::Results){
        if(Action==UI::ReplayRace){StartDrive(Practice);return true;}
        if(Action==UI::ToGarage || Right){Garage(false);return true;}
    }
    if(View==UI::Radio && Action==UI::Answer){Drive.confirmRadio();return true;}
    if(View==UI::Strategy || View==UI::LivePit){
        auto& Run=Drive.run;
        if(View==UI::LivePit){
            if(Back){WheelMenu=0.f;Mouse.clear();return true;}
            const bool Prev=Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up)||Hit(EKeys::MouseScrollUp);
            const bool Next=Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down)||Hit(EKeys::MouseScrollDown);
            if(Prev || Next){
                TyrePreview=(TyrePreview+(Next?1:4))%5;
                WheelMenu=6.f;
            }
            if(Action>=UI::Tyre0 && Action<UI::Tyre0+5)TyrePreview=Action-UI::Tyre0;
            if(Action==UI::Request || (Action>=UI::Tyre0 && Action<UI::Tyre0+5) ||
                Hit(EKeys::Enter)||Hit(EKeys::Gamepad_FaceButton_Bottom)){
                Run.selected=TyrePreview;
                if(Action==UI::Request)Run.requestPit();
                WheelMenu=0.f;
                Mouse.clear();
                return true;
            }
            if(Action==UI::Limit)Drive.limiter=!Drive.limiter;
            if(Mouse.pressed!=UI::None || (Mouse.hover!=UI::None && (Point.x!=Last.x || Point.y!=Last.y)))WheelMenu=6.f;
            return false;
        }
        if(!Run.servicing()){
            if(Action>=UI::Tyre0 && Action<UI::Tyre0+5) Run.selected=Action-UI::Tyre0;
            if(Action==UI::Request)Run.requestPit();
            if(Action==UI::Limit)Drive.limiter=!Drive.limiter;
        }
        if(View==UI::Strategy){
            if(Back){Mouse.pit=false;return true;}
            if(Action==UI::Continue || Hit(EKeys::Enter)||Hit(EKeys::Gamepad_FaceButton_Bottom)){
                Mouse.pit=false;bHolding=false;WheelMenu=0.f;return true;
            }
            if(!Run.servicing()){
                if(Hit(EKeys::P)||Hit(EKeys::Gamepad_FaceButton_Left))Run.requestPit();
                if(Hit(EKeys::M)||Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down))Run.cycleTyre(true);
                if(Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up))Run.selected=(Run.selected+4)%5;
                if(Hit(EKeys::L)||Hit(EKeys::Gamepad_DPad_Left))Drive.limiter=!Drive.limiter;
            }
            return true;
        }
    }
    if(Right || (View==UI::Paused && Action==UI::Return)){
        bHolding=!bHolding;PauseChoice=0;ReleaseControls();return true;
    }
    return false;
}


#include "Tests/ShanghaiPointer.inl"
