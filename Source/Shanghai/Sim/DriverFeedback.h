#pragma once
#include <algorithm>
#include <cmath>

namespace shsim {
// Camera and haptic output only. Never integrate these values into tyre forces.
struct DriverFeedback {
    double pitch=0., bank=0., glance=0., surge=0., sway=0., lift=0., lens=0.;
    double trail=0., buzz=0., distance=0.;
    void advance(double dt, double speed, double ax, double ay, double yawRate,
                 double kerb, double gravel, double slip, double lock, double torque) {
        dt=std::clamp(dt,0.,.1);
        const auto respond=[dt](double& state,double demand,double delay) {
            state+=(demand-state)*(-std::expm1(-dt/delay));
        };
        speed=std::clamp(speed,0.,110.);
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
        const double shake=std::clamp(rough+.39*lock+.18*slip,0.,1.)*rolling;
        respond(buzz,shake,shake>buzz?.025:.09);
        distance=std::fmod(distance+speed*dt,6.283185307179586*1024.);
        // A distance-based road signal goes still as the car comes to a stop.
        const double ripple=.66*std::sin(distance*.75)+.34*std::sin(distance*1.25);
        lift=(.12*pace+.76*buzz)*ripple*rolling;
        const double weighted=std::isfinite(torque)?std::tanh(torque/230.):0.;
        respond(trail,weighted*(1.-.55*std::clamp(lock,0.,1.))*rolling,.038);
    }
};

inline double wheelTravel(double normalized, double deviceDegrees, double virtualDegrees) {
    if (!std::isfinite(normalized) || !std::isfinite(deviceDegrees) || !std::isfinite(virtualDegrees)) return 0.;
    return std::clamp(normalized*std::clamp(deviceDegrees,90.,1440.)/std::clamp(virtualDegrees,180.,900.),-1.,1.);
}
} // namespace shsim
