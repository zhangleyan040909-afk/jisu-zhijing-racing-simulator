#pragma once
#include <algorithm>
#include <cmath>
#include "TreadView.h"

namespace shsim {
// Camera and haptic output only. Never integrate these values into tyre forces.
struct DriverFeedback {
    double pitch=0., bank=0., glance=0., surge=0., sway=0., lift=0., lens=0.;
    double trail=0., buzz=0., distance=0.;
    double chassis=0., wheelKnock=0., steeringTap=0., rimKick=0.;
    template<class Car> void contact(const Car& car) {
        double front=0., rear=0., stones=0.;
        for(int i=0;i<4;++i) {
            const auto& tyre=car.wheels[i];
            const double impulse=treadview::thump(tyre.rollingAngle-tyre.flatPhase,tyre.angularSpeed,
                                                   tyre.flatSpot,tyre.load);
            (i<2?front:rear)+=impulse+.85*tyre.landingPulse;
            if(tyre.load>0.)stones+=tyre.gravelCover+.18*tyre.grassCover;
        }
        wheelKnock=std::clamp(.52*front+.31*rear,0.,1.);
        steeringTap=.032*front;
        rimKick=.060*(car.wheels[1].landingPulse-car.wheels[0].landingPulse);
        chassis=std::clamp(.30*treadview::grind(car.skidWatts)+.046*stones,0.,.43);
    }
    void advance(double dt, double speed, double ax, double ay, double yawRate,
                 double kerb, double gravel, double slip, double lock, double torque) {
        dt=std::clamp(dt,0.,.1);
        const auto respond=[dt](double& state,double demand,double delay) {
            state+=(demand-state)*(-std::expm1(-dt/delay));
        };
        speed=std::clamp(std::abs(speed),0.,110.);
        const double stop=std::clamp(-ax/40.,-.48,1.);
        const double turn=std::clamp(ay/38.,-1.,1.);
        const double pace=std::clamp(speed/85.,0.,1.);
        // Gaze tracks the exit. The harness constrains translation in centimetres.
        respond(glance,std::clamp(yawRate*3.1,-3.8,3.8),.11);
        respond(sway,-1.9*turn,.09);
        respond(bank,-1.35*turn,.14);
        respond(surge,1.75*stop,.085);
        respond(pitch,-.89*stop,.115);
        respond(lens,pace*pace,.21);
        const double rolling=std::min(1.,speed/12.);
        const double rough=std::clamp(kerb*.62+gravel*.42,0.,1.);
        const double shake=std::clamp(rough+.39*lock+.18*slip+chassis+.32*wheelKnock,0.,1.)*rolling;
        respond(buzz,shake,shake>buzz?.025:.09);
        distance=std::fmod(distance+speed*dt,6.283185307179586*1024.);
        // A distance-based road signal goes still as the car comes to a stop.
        const double ripple=.66*std::sin(distance*.75)+.34*std::sin(distance*1.25);
        lift=((.12*pace+.76*buzz)*ripple+.105*wheelKnock)*rolling;
        const double weighted=std::isfinite(torque)?std::tanh(torque/230.):0.;
        const double rack=weighted*(1.-.55*std::clamp(lock,0.,1.)-steeringTap)+rimKick;
        respond(trail,std::clamp(rack,-1.,1.)*rolling,.038);
    }
};

inline double wheelTravel(double normalized, double deviceDegrees, double virtualDegrees) {
    if (!std::isfinite(normalized) || !std::isfinite(deviceDegrees) || !std::isfinite(virtualDegrees)) return 0.;
    return std::clamp(normalized*std::clamp(deviceDegrees,90.,1440.)/std::clamp(virtualDegrees,180.,900.),-1.,1.);
}
} // namespace shsim
