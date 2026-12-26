#include "ShanghaiInput.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Sim/Drive.h"
#include "Misc/ConfigCacheIni.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
#endif

struct FShanghaiInput::FWheel
{
    bool bConnected = false;
#if PLATFORM_WINDOWS
    IDirectInput8W* Api = nullptr;
    IDirectInputDevice8W* Device = nullptr;
    IDirectInputEffect* Motor = nullptr;
    HWND Window = nullptr;
    double NextScan = 0.;
    bool bDrivingForce = false;
    bool bReady = false;
    bool bThrottleReleased = false, bBrakeReleased = false;
    int32 ThrottleAxis = 1, BrakeAxis = 5;
    float ForceGain = .16f;
    bool bReverseForce = false, bInvertThrottle = true, bInvertBrake = true;
    DIJOYSTATE2 Last{};

    ~FWheel()
    {
        Disconnect();
        if (Api) Api->Release();
    }
    void Disconnect()
    {
        if (Motor)
        {
            Motor->Stop();
            Motor->Release();
            Motor = nullptr;
        }
        if (Device)
        {
            Device->Unacquire();
            Device->Release();
            Device = nullptr;
        }
        bDrivingForce = bReady = bConnected = bThrottleReleased = bBrakeReleased = false;
        Window = nullptr;
    }
    static BOOL CALLBACK Enumerate(const DIDEVICEINSTANCEW* Info, void* Context)
    {
        // Some driving peripherals identify as generic joysticks. Avoid
        // treating ordinary gamepads or flight sticks as pedals.
        const FString Name(Info->tszProductName);
        if (GET_DIDEVICE_TYPE(Info->dwDevType) != DI8DEVTYPE_DRIVING &&
            !Name.Contains(TEXT("Wheel")) && !Name.Contains(TEXT("G29")) &&
            !Name.Contains(TEXT("G920")) && !Name.Contains(TEXT("G923")) &&
            !Name.Contains(TEXT("T300")) && !Name.Contains(TEXT("方向盘"))) return DIENUM_CONTINUE;
        FWheel& State = *static_cast<FWheel*>(Context);
        return State.Connect(Info->guidInstance) ? DIENUM_STOP : DIENUM_CONTINUE;
    }
    bool Connect(const GUID& Id)
    {
        IDirectInputDevice8W* Candidate = nullptr;
        if (FAILED(Api->CreateDevice(Id, &Candidate, nullptr))) return false;
        DIDEVCAPS Caps{};
        Caps.dwSize = sizeof(Caps);
        Candidate->GetCapabilities(&Caps);
        bool MotorRequested = ForceGain > 0 && (Caps.dwFlags & DIDC_FORCEFEEDBACK);
        if (FAILED(Candidate->SetDataFormat(&c_dfDIJoystick2)))
        {
            Candidate->Release();
            return false;
        }
        if (MotorRequested && FAILED(Candidate->SetCooperativeLevel(Window, DISCL_FOREGROUND | DISCL_EXCLUSIVE)))
            MotorRequested = false;
        if (!MotorRequested && FAILED(Candidate->SetCooperativeLevel(Window,DISCL_FOREGROUND | DISCL_NONEXCLUSIVE)))
        {
            Candidate->Release();
            return false;
        }
        // DirectInput's default range is 0..65535. Make the intended
        // range explicit for drivers with different logical axis bounds.
        const ::DWORD Axes[] = {DIJOFS_X,DIJOFS_Y,DIJOFS_Z,DIJOFS_RX,DIJOFS_RY,DIJOFS_RZ,
                                DIJOFS_SLIDER(0),DIJOFS_SLIDER(1)};
        for (const ::DWORD Offset : Axes)
        {
            DIPROPRANGE Range{};
            Range.diph.dwSize = sizeof(Range);
            Range.diph.dwHeaderSize = sizeof(Range.diph);
            Range.diph.dwObj = Offset;
            Range.diph.dwHow = DIPH_BYOFFSET;
            Range.lMin = 0; Range.lMax = 65535;
            Candidate->SetProperty(DIPROP_RANGE,&Range.diph);
        }
        if (FAILED(Candidate->Acquire()))
        {
            Candidate->Release();
            return false;
        }
        Device = Candidate;
        if (MotorRequested)
        {
            ::DWORD Axis = DIJOFS_X;
            LONG Direction = 1;
            DICONSTANTFORCE Constant{};
            DIEFFECT Effect{};
            Effect.dwSize = sizeof(Effect);
            Effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
            Effect.dwDuration = 120000; // 120 ms watchdog even if the game stalls
            Effect.dwGain = DI_FFNOMINALMAX;
            Effect.dwTriggerButton = DIEB_NOTRIGGER;
            Effect.cAxes = 1;
            Effect.rgdwAxes = &Axis;
            Effect.rglDirection = &Direction;
            Effect.cbTypeSpecificParams = sizeof(Constant);
            Effect.lpvTypeSpecificParams = &Constant;
            Device->CreateEffect(GUID_ConstantForce, &Effect, &Motor, nullptr);
        }
        return true;
    }
    static double AxisValue(const DIJOYSTATE2& State, int32 Axis)
    {
        const LONG Values[] = {State.lX,State.lY,State.lZ,State.lRx,State.lRy,State.lRz,
                               State.rglSlider[0],State.rglSlider[1]};
        return FMath::Clamp(Values[FMath::Clamp(Axis,0,7)]/65535.,0.,1.);
    }
    void Poll(FShanghaiKeys& Keys)
    {
        HWND Foreground = ::GetForegroundWindow();
        ::DWORD Owner = 0;
        if (Foreground) ::GetWindowThreadProcessId(Foreground,&Owner);
        if (!Foreground || Owner != ::GetCurrentProcessId() || (Window && Foreground != Window))
        {
            if (Device || Window) Disconnect();
            return;
        }
        if (!Device)
        {
            const double Now = FPlatformTime::Seconds();
            if (Now < NextScan) return;
            NextScan = Now + 4.;
            if (!Api)
            {
                if (GConfig)
                {
                    const TCHAR* Section = TEXT("Shanghai.Wheel");
                    GConfig->GetInt(Section,TEXT("ThrottleAxis"),ThrottleAxis,GGameUserSettingsIni);
                    GConfig->GetInt(Section,TEXT("BrakeAxis"),BrakeAxis,GGameUserSettingsIni);
                    GConfig->GetBool(Section,TEXT("InvertThrottle"),bInvertThrottle,GGameUserSettingsIni);
                    GConfig->GetBool(Section,TEXT("InvertBrake"),bInvertBrake,GGameUserSettingsIni);
                    GConfig->GetBool(Section,TEXT("ReverseForce"),bReverseForce,GGameUserSettingsIni);
                    GConfig->GetFloat(Section,TEXT("ForceGain"),ForceGain,GGameUserSettingsIni);
                    ForceGain = FMath::Clamp(ForceGain,0.f,.25f);
                }
                if (FAILED(::DirectInput8Create(::GetModuleHandleW(nullptr),DIRECTINPUT_VERSION,
                    IID_IDirectInput8W,reinterpret_cast<void**>(&Api),nullptr))) return;
            }
            Window = Foreground;
            Api->EnumDevices(DI8DEVCLASS_GAMECTRL,&Enumerate,this,DIEDFL_ATTACHEDONLY);
            if (!Device) return;
        }
        DIJOYSTATE2 Current{};
        if (FAILED(Device->Poll()) || FAILED(Device->GetDeviceState(sizeof(Current),&Current)))
        {
            Disconnect();
            NextScan = FPlatformTime::Seconds()+.5;
            return;
        }
        bConnected = true;
        const auto Edge = [&](int Index) {
            return bReady && (Current.rgbButtons[Index]&128) && !(Last.rgbButtons[Index]&128);
        };
        Keys.Accept |= Edge(0);
        Keys.Confirm |= Edge(0);
        Keys.Back |= Edge(1);
        Keys.Limiter |= Edge(2);
        Keys.Camera |= Edge(3);
        Keys.Tyre |= Edge(4);
        Keys.Pit |= Edge(5);
        Keys.Recover |= Edge(6);
        Keys.Pause |= Edge(7);
        if (bReady && Current.rgdwPOV[0]!=Last.rgdwPOV[0])
        {
            Keys.Up |= Current.rgdwPOV[0]==0;
            Keys.Right |= Current.rgdwPOV[0]==9000;
            Keys.Down |= Current.rgdwPOV[0]==18000;
            Keys.Left |= Current.rgdwPOV[0]==27000;
        }
        const double Turn = AxisValue(Current,0)*2.-1.;
        if (FMath::Abs(Turn) > .015 && FMath::Abs(Turn) > FMath::Abs(Keys.Demand.steer))
            Keys.Demand.steer = (Turn-(Turn<0. ? -.015 : .015))/.985;
        auto Pedal = [&](int32 Axis, bool bInvert, bool& bReleased) {
            double Value = AxisValue(Current,Axis);
            if (bInvert) Value = 1.-Value;
            // Never launch on a missing, stuck or uncalibrated pedal.
            bReleased |= Value < .055;
            return bReleased ? FMath::Clamp((Value-.025)/.965,0.,1.) : 0.;
        };
        Keys.Demand.throttle = FMath::Max(Keys.Demand.throttle,Pedal(ThrottleAxis,bInvertThrottle,bThrottleReleased));
        Keys.Demand.brake = FMath::Max(Keys.Demand.brake,Pedal(BrakeAxis,bInvertBrake,bBrakeReleased));
        Last = Current;
        bReady = true;
    }
    void Force(double Value)
    {
        if (!Motor || !bConnected) return;
        const double Scale = (bReverseForce ? -1. : 1.)*DI_FFNOMINALMAX*ForceGain;
        DICONSTANTFORCE Constant{};
        Constant.lMagnitude = static_cast<LONG>(FMath::Clamp(Value,-1.,1.) * Scale);
        if (Constant.lMagnitude == 0)
        {
            if (bDrivingForce) Motor->Stop();
            bDrivingForce = false;
            return;
        }
        DIEFFECT Effect{};
        Effect.dwSize = sizeof(Effect);
        Effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
        Effect.cbTypeSpecificParams = sizeof(Constant);
        Effect.lpvTypeSpecificParams = &Constant;
        bDrivingForce = SUCCEEDED(Motor->SetParameters(&Effect,DIEP_TYPESPECIFICPARAMS | DIEP_START));
    }
#else
    void Poll(FShanghaiKeys&) {}
    void Force(double) {}
#endif
};

FShanghaiInput::~FShanghaiInput()
{
    delete Wheel;
}

bool FShanghaiInput::HasWheel() const
{
    return Wheel && Wheel->bConnected;
}

FShanghaiKeys FShanghaiInput::Poll(APlayerController* PC)
{
    FShanghaiKeys K;
    if (!PC) return K;
    auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
    auto Press = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
    K.Confirm = Press(EKeys::T) || Press(EKeys::Gamepad_FaceButton_Bottom);
    K.Accept = Press(EKeys::Enter) || Press(EKeys::Gamepad_FaceButton_Bottom);
    K.Back = Press(EKeys::Escape) || Press(EKeys::Gamepad_FaceButton_Right);
    K.Pause = Press(EKeys::Escape) || Press(EKeys::Gamepad_Special_Right);
    K.Left = Press(EKeys::A) || Press(EKeys::Left) || Press(EKeys::Gamepad_DPad_Left);
    K.Right = Press(EKeys::D) || Press(EKeys::Right) || Press(EKeys::Gamepad_DPad_Right);
    K.Up = Press(EKeys::Up) || Press(EKeys::Gamepad_DPad_Up);
    K.Down = Press(EKeys::Down) || Press(EKeys::Gamepad_DPad_Down);
    K.Pit = Press(EKeys::P) || Press(EKeys::Gamepad_RightShoulder);
    K.Tyre = Press(EKeys::M) || Press(EKeys::Gamepad_LeftShoulder);
    K.Limiter = Press(EKeys::L) || Press(EKeys::Gamepad_FaceButton_Left);
    K.Camera = Press(EKeys::C) || Press(EKeys::Gamepad_FaceButton_Top);
    K.Recover = Press(EKeys::R) || Press(EKeys::Gamepad_Special_Left);
    const double Axis = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    const double T = FMath::Clamp((FMath::Abs(Axis) - .09) / .91, 0., 1.);
    K.Demand.steer = (Axis < 0. ? -1. : 1.) * T * (.55 + .45 * T);
    K.Demand.throttle = FMath::Clamp(PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis), 0.f, 1.f);
    K.Demand.brake = FMath::Clamp(PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis), 0.f, 1.f);
    if (!Wheel) Wheel = new FWheel;
    Wheel->Poll(K);
    if (Down(EKeys::W) || Down(EKeys::Up)) K.Demand.throttle = 1.;
    if (Down(EKeys::S) || Down(EKeys::Down)) K.Demand.brake = 1.;
    const bool Left = Down(EKeys::A) || Down(EKeys::Left);
    const bool Right = Down(EKeys::D) || Down(EKeys::Right);
    if (Left || Right) K.Demand.steer = int(Right) - int(Left);
    return K;
}

void FShanghaiInput::Stop(APlayerController* PC)
{
    if (PC && RumbleHandle)
        PC->PlayDynamicForceFeedback(0.f, 0.f, true, true, true, true,
            EDynamicForceFeedbackAction::Stop, RumbleHandle);
    RumbleHandle = 0;
    if (Wheel) Wheel->Force(0.);
    FeedbackTime = 0.f;
}

void FShanghaiInput::Feedback(APlayerController* PC, const shsim::Drive& Drive, float DeltaSeconds)
{
    if (!PC || Drive.car.speed < .5 || Drive.run.servicing() || Drive.prologue.waiting())
    {
        Stop(PC);
        return;
    }
    FeedbackTime = FMath::Fmod(FeedbackTime + DeltaSeconds, 100.f);
    const auto& Car = Drive.car;
    const double Lock = FMath::Max(Car.wheels[0].brakeLock, Car.wheels[1].brakeLock);
    const double Speed = FMath::Clamp(Car.speed / 80., 0., 1.);
    const double Load = FMath::Clamp(FMath::Abs(Car.lateralAccel) / 23., 0., 1.);
    const double Road = .025 * Speed + .25 * Drive.kerbSound + .13 * Drive.looseSound;
    const double Grip = (1. - .85 * Lock) * FMath::Min(Car.speed / 8., 1.);
    const double Align = -Car.steering * (1. + Load) * Grip;
    if (Wheel) Wheel->Force(Align + Road * FMath::Sin(106.81415 * FeedbackTime));
    const float Strength = static_cast<float>(FMath::Clamp(Road + .18 * Load * Grip + .28 * Car.slip + .20 * Lock, 0., .75));
    RumbleHandle = PC->PlayDynamicForceFeedback(Strength, .15f, true, true, true, true,
        RumbleHandle ? EDynamicForceFeedbackAction::Update : EDynamicForceFeedbackAction::Start, RumbleHandle);
}
