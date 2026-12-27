#pragma once
#include "WheelDynamics.h"

// Optional review bench only. Fixed speed and lateral velocity are imposed
// by a drum. The standard 240 Hz wheel solver supplies force, heat, pressure,
// abrasion and cooling. No preset damage values or custom wear multipliers.
namespace shsim::conditioning {
inline void run(WheelState& wheel,int compound,double side) {
    constexpr double dt=1./240.;
    WheelState rig;
    rig.load=3400.;
    for(int cycle=0;cycle<3;++cycle) {
        for(int frame=0;frame<240*172;++frame) {
            const int section=(frame/240)%24;
            const double across=section<6?5.8:section<15?3.85:section<20?-2.6:0.;
            const double forward=46.;
            const double budget=rig.load*1.78*rig.tyreGrip(compound)*rig.loadSensitivity();
            rig.resolveSpin(forward,across,0.,0.,budget,15.5,1.08,dt,.1525);
            rig.heat(0.,rig.scrubWatts,std::hypot(forward,across),0.,compound,dt,side);
        }
        for(int frame=0;frame<240*28;++frame) {
            rig.resolveSpin(0.,0.,0.,0.,5000.,15.5,1.08,dt,.1525);
            rig.heat(0.,0.,0.,0.,compound,dt,side);
        }
    }
    // Transfer the conditioned tyre, preserving pose and mechanical hub.
    static_cast<TreadHistory&>(wheel)=rig;
    wheel.wear=rig.wear;
    wheel.tyreTemp=rig.tyreTemp;
    wheel.gasTemp=rig.gasTemp;
    wheel.pressure=rig.pressure;
}
} // namespace shsim::conditioning
