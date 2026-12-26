#pragma once
#include <algorithm>
#include <cmath>

namespace shsim {

// Tunable single-seater approximations. Each contact carries its history
// across physics ticks, including airborne ticks and stationary pit stops.
struct WheelState {
    double load = 0;               // N
    double slipAngle = 0;          // rad, velocity relative to wheel heading
    double slip = 0;               // normalized feedback signal, not slip ratio
    double brakeLock = 0;          // 0..1 force-demand estimate, not measured wheel RPM
    double longitudinalForce = 0;  // N, in wheel axes
    double lateralForce = 0;
    double aligningMoment = 0;     // N m at contact, positive clockwise
    double rollingAngle = 0.;      // rad, visual phase from the local contact velocity
    double compression = 0;        // m from static ride height, positive in bump
    double bodyRate = 0;           // m/s relative to the road bed, positive down
    double lastBump = 0;           // m above the road bed
    double brakeTemp = 160;        // deg C
    double tyreTemp = 72, gasTemp = 72; // deg C, blanket start
    double pressure = 22;          // gauge psi
    double wear = 0;               // 0..1

    void fitTyre() {
        rollingAngle = 0.;
        tyreTemp = gasTemp = 72;
        pressure = 22;
        wear = 0;
    }

    void roll(double forward, double dt) {
        // Visual kinematics only. Lock is estimated by the friction solver.
        rollingAngle = std::fmod(rollingAngle + forward*(1.-brakeLock)*dt/.355,6.283185307179586);
    }

    // Quarter-car spring and damper. The chassis is excited by load transfer
    // and by kerb height relative to the smooth road. Limit the rate seen by
    // the damper to represent tyre compliance on abrupt edges.
    void suspend(double staticLoad, double targetLoad, double bump, double mass,
                 double spring, double damper, double dt) {
        const double rise = bump - lastBump;
        lastBump = bump;
        compression += rise;
        const double rate = bodyRate + std::clamp(rise / dt, -0.85, 0.85);
        const double reaction = staticLoad + spring * compression + damper * rate;
        bodyRate += (targetLoad - reaction) * dt / mass;
        compression += bodyRate * dt;
        // Mechanical bump and droop stops.
        if (compression > .042 || compression < -.023) {
            compression = std::clamp(compression, -.023, .042);
            bodyRate = 0;
        }
        load = (std::max)(0., reaction);
        slipAngle = slip = brakeLock = longitudinalForce = lateralForce = aligningMoment = 0;
    }

    // Ratio and lateral demand are measured relative to the same tyre
    // budget. Join the linear and capped responses with matching slopes.
    static double forceScale(double ratio, double lateralDemand) {
        // Preserve the longitudinal driveline response at zero slip
        // angle. Blend in a wider shoulder as side force is requested.
        const double width=.28*std::clamp(lateralDemand/.35,0.,1.);
        if (ratio<=1.-width) return 1.;
        double peak=1.;
        if (ratio<1.+width && width>0.) {
            const double u=(ratio-1.+width)/(2.*width);
            peak=1.-width+2.*width*u*(1.-.5*u);
        }
        const double slide=std::clamp((lateralDemand-1.28)/1.7,0.,1.);
        return (peak/ratio)*(1.-.13*slide*slide*(3.-2.*slide));
    }

    double tyreGrip(int compound) const {
        constexpr double peak[] = {1.035, 1., .975};
        const double cold = std::clamp((92. - tyreTemp) / 65., 0., 1.);
        const double hot = std::clamp((tyreTemp - 108.) / 50., 0., 1.);
        const double inflation = std::clamp((std::abs(pressure - 24.) - 1.) / 7., 0., 1.);
        return peak[compound] * (1. - .18*cold - .26*hot - .24*wear*wear)
                              * (1. - .13*inflation*inflation);
    }

    double brakeEfficiency() const {
        const double cold = std::clamp((110. - brakeTemp) / 90., 0., 1.);
        const double fade = std::clamp((brakeTemp - 850.) / 350., 0., 1.);
        return 1. - .10*cold - .36*fade;
    }

    // Wheel work is split between friction brakes, the motor-generator
    // and contact heating. Slip velocity is estimated, not a wheel RPM model.
    void heat(double rollingPower, double slipPower, double speed, double water,
              int compound, double dt) {
        constexpr double nominalLaps[] = {14., 21., 31.};
        const double air = 28. - water*6.;
        const double cooling = (1. + .021*speed + water*.45) / 31.;
        const double conduction = (brakeTemp - tyreTemp) * 3.5;
        brakeTemp += dt*((rollingPower - conduction) / 1150. - (brakeTemp - air)*cooling);
        brakeTemp = std::clamp(brakeTemp, air, 1300.);
        const double motion = std::clamp(speed / 55., 0., 1.);
        const double target = air + (70. - 18.*water) * motion;
        tyreTemp += dt*((target - tyreTemp) / 21. + (slipPower + conduction) / 13000.);
        tyreTemp = std::clamp(tyreTemp, air, 185.);
        // At fixed volume absolute pressure follows absolute gas temperature.
        // The gas lags a sudden spike in tread temperature.
        gasTemp += (tyreTemp - gasTemp) * dt / 9.;
        pressure = (22. + 14.7) * (gasTemp + 273.15) / (72. + 273.15) - 14.7;
        if (load > 0.) {
            const double hot = std::clamp((tyreTemp - 108.) / 40., 0., 1.);
            const double stress = std::clamp(load / 3500., 0., 2.);
            const double scrub = std::clamp(slipPower / 18000., 0., 8.);
            const double abrasion = (.65 + .28*stress + .65*scrub) * (1. + 1.5*hot);
            wear = (std::min)(1., wear + speed*dt*abrasion / (5451.*nominalLaps[compound]));
        }
    }
};

} // namespace shsim
