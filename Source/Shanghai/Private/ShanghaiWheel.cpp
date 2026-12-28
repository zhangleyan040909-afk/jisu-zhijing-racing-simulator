#include "ShanghaiWheel.h"
#include "Sim/Controls.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include "Windows/HideWindowsPlatformTypes.h"

struct FShanghaiWheel::FState {
    IDirectInput8W* Api=nullptr;
    IDirectInputDevice8W* Device=nullptr;
    IDirectInputEffect* Motor=nullptr;
    HWND Window=nullptr;
    int Gas=2, Brake=5;
    bool bIdleSeen=false;
    static BOOL CALLBACK Select(const DIDEVICEINSTANCEW* Info,void* Context) {
        auto& Self=*static_cast<FState*>(Context);
        if(GET_DIDEVICE_TYPE(Info->dwDevType)!=DI8DEVTYPE_DRIVING) return DIENUM_CONTINUE;
        if(FAILED(Self.Api->CreateDevice(Info->guidInstance,&Self.Device,nullptr)))return DIENUM_CONTINUE;
        return DIENUM_STOP;
    }
    ~FState(){
        if(Motor){Motor->Stop();Motor->Release();}
        if(Device){Device->Unacquire();Device->Release();}
        if(Api)Api->Release();
    }
};
void FShanghaiWheel::Open(bool bForce,int GasAxis,int BrakeAxis)
{
    Close();
    FState* S=new FState;
    S->Window=GetActiveWindow();
    if (!S->Window || FAILED(DirectInput8Create(GetModuleHandleW(nullptr),DIRECTINPUT_VERSION,
         IID_IDirectInput8W,reinterpret_cast<void**>(&S->Api),nullptr))) {delete S;return;}
    S->Api->EnumDevices(DI8DEVCLASS_GAMECTRL,&FState::Select,S,DIEDFL_ATTACHEDONLY);
    if(!S->Device || FAILED(S->Device->SetDataFormat(&c_dfDIJoystick2)) ||
       FAILED(S->Device->SetCooperativeLevel(S->Window,DISCL_FOREGROUND |
           (bForce?DISCL_EXCLUSIVE:DISCL_NONEXCLUSIVE)))) {delete S;return;}
    S->Gas=std::clamp(GasAxis,1,7);
    S->Brake=std::clamp(BrakeAxis,1,7);
    S->Device->Acquire();
    if(bForce){
        // Explicit opt-in. Bounded to 12% and expires on its own if gameplay stops.
        DWORD Axis=DIJOFS_X;
        LONG Direction=0; // Single axis, sign is carried by lMagnitude.
        DICONSTANTFORCE Force{};
        DIEFFECT Spec{};
        Spec.dwSize=sizeof(Spec); Spec.dwFlags=DIEFF_CARTESIAN|DIEFF_OBJECTOFFSETS;
        Spec.dwDuration=80000; Spec.dwGain=1200; Spec.dwTriggerButton=DIEB_NOTRIGGER;
        Spec.cAxes=1;Spec.rgdwAxes=&Axis;Spec.rglDirection=&Direction;
        Spec.cbTypeSpecificParams=sizeof(Force);Spec.lpvTypeSpecificParams=&Force;
        if(FAILED(S->Device->CreateEffect(GUID_ConstantForce,&Spec,&S->Motor,nullptr)))
            S->Motor=nullptr;
    }
    State=S;
}
void FShanghaiWheel::Suspend()
{
    if (!State) return;
    if (State->Motor) State->Motor->Stop();
    State->bIdleSeen=false;
}
shsim::DriverInput FShanghaiWheel::Poll(double Trail)
{
    if(!State)return {};
    auto& S=*State;
    if(GetForegroundWindow()!=S.Window){
        Suspend();
        return {};
    }
    if(FAILED(S.Device->Poll())){
        Suspend();
        if(FAILED(S.Device->Acquire()) || FAILED(S.Device->Poll()))return {};
    }
    DIJOYSTATE2 Data{};
    if(FAILED(S.Device->GetDeviceState(sizeof(Data),&Data))){Suspend();return {};}
    const LONG Axis[]={Data.lX,Data.lY,Data.lZ,Data.lRx,Data.lRy,Data.lRz,Data.rglSlider[0],Data.rglSlider[1]};
    const double Gas=Axis[S.Gas]/65535.,Decel=Axis[S.Brake]/65535.;
    const double Throttle=(Inversion&1)?Gas:1.-Gas, Brake=(Inversion&2)?Decel:1.-Decel;
    const double Centered=Axis[0]/32767.5-1.;
    const double Steer=shsim::axisCurve(Centered,DeadZone,1.);
    if(bPreview)return {Throttle,Brake,Steer};
    if(!S.bIdleSeen && shsim::pedal(Throttle)==0. && shsim::pedal(Brake)==0.){S.bIdleSeen=true;Trail=0.;}
    if(!S.bIdleSeen)return {};
    if(S.Motor){
        DICONSTANTFORCE Force{};
        Force.lMagnitude=static_cast<LONG>(std::clamp(Trail,-1.,1.)*10000.);
        DIEFFECT Spec{};
        Spec.dwSize=sizeof(Spec); Spec.cbTypeSpecificParams=sizeof(Force);Spec.lpvTypeSpecificParams=&Force;
        if(std::abs(Force.lMagnitude)<90)S.Motor->Stop();
        else S.Motor->SetParameters(&Spec,DIEP_TYPESPECIFICPARAMS|DIEP_START);
    }
    return {Throttle,Brake,Steer};
}
void FShanghaiWheel::Close(){delete State;State=nullptr;}
#else
void FShanghaiWheel::Open(bool,int,int){}
void FShanghaiWheel::Close(){}
shsim::DriverInput FShanghaiWheel::Poll(double){return {};}
void FShanghaiWheel::Suspend(){}
#endif
FShanghaiWheel::~FShanghaiWheel(){Close();}
