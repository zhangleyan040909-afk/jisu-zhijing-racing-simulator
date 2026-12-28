#pragma once
#include <algorithm>
#include <cmath>

namespace shsim {

// Illustrative, wheel-side-equivalent crank torque and combined ratios.
// Each ratio includes the final drive. No proprietary team maps.
struct Transaxle {
    static constexpr double toRpm=60./6.283185307179586;
    static constexpr double idle=4100., shiftPoint=12400., downPoint=10900.;
    static constexpr int changeTicks=12; // 50 ms at 240 Hz
    int remaining=0;
    double clutch=0., pull=0., overrun=0.; // engagement, axle thrust N and engine braking N

    static double ratio(int gear,double finalTrim) {
        constexpr double ratios[]={17.25,12.05,9.52,7.94,6.83,6.05,5.40,4.55};
        return gear<0 ? -19.4 : ratios[std::clamp(gear,1,8)-1]*finalTrim;
    }
    static double torque(double rpm) {
        // N m, interpolated between dynamometer knots. The limiter cuts
        // torque before redline, including when a driver holds first gear.
        constexpr double curve[]={373.,445.,514.,585.,639.,661.,662.,634.,590.,510.,0.};
        const double bin=std::clamp((rpm-4000.)*.001,0.,10.);
        const int i=(std::min)(9,static_cast<int>(bin));
        return curve[i]+(curve[i+1]-curve[i])*(bin-i);
    }

    static int select(double angular,double trim) {
        int gear=1;
        while(gear<8 && angular*toRpm*ratio(gear,trim)>=shiftPoint)++gear;
        return gear;
    }

    bool paddle(int& gear,int delta,double shaft,double trim) {
        if(gear<1 || remaining || (delta!=1 && delta!=-1))return false;
        const int next=gear+delta;
        if(next<1 || next>8)return false;
        if(delta<0 && shaft*toRpm*ratio(next,trim)>13050.)return false;
        gear=next;
        remaining=changeTicks;
        return true;
    }

    void automatic(int& gear,double ground,double shaft,double trim) {
        if(gear<1 || remaining)return;
        // Wheelspin gets a small head start but cannot trigger a cascade
        // of shifts. A lock-up cannot request an unsafe early downshift.
        const double up=ground+.30*std::clamp(shaft-ground,0.,ground*.1);
        if(gear<8 && up*toRpm*ratio(gear,trim)>=shiftPoint)paddle(gear,1,shaft,trim);
        else if(gear>1 && (std::max)(ground,shaft)*toRpm*ratio(gear-1,trim)<downPoint)
            paddle(gear,-1,shaft,trim);
    }

    void couple(int gear,double& rpm,double shaft,double speed,double gas,double brake,double trim,
                double maxForce,double power,double radius) {
        const double reduction=ratio(gear,trim);
        const double coupled=shaft*toRpm*reduction;
        const double minimum=idle+gas*2450.;
        const double target=std::clamp(coupled,minimum,14500.);
        const double engage=std::clamp(coupled/minimum,0.,1.);
        // Anti-stall clutch slips on launch and disengages on a slow coast.
        // The engine follows shaft speed in gear. Open clutch revs coast to
        // their own target, also smoothing the blip on a downshift.
        rpm+=(target-rpm)*(remaining?.24:.15+.85*engage);
        clutch=engage+(1.-engage)*std::sqrt(gas);
        const double torqueRamp=1.-std::clamp((remaining-1.)/8.,0.,1.);
        if(remaining)--remaining;
        const double torqueLimit=power*toRpm/rpm;
        const double available=(std::min)(torque(rpm)*power/725000.,torqueLimit);
        const double leverage=std::abs(reduction)/radius;
        const double force=available*leverage;
        const double cap=gear<0 ? 5200.*std::clamp((8.+speed)*2.,0.,1.) : maxForce;
        const double demand=gas*(1.-brake)*clutch*torqueRamp;
        pull=(gear<0?-1.:1.)*demand*(std::min)(cap,force);
        // Pumping and friction torque at closed throttle. Only the driven
        // shafts see it, not the calipers, brake heat or ERS energy budget.
        const double drag=8.+.0015*rpm;
        overrun=drag*leverage*engage*torqueRamp*(1.-gas);
    }
};

} // namespace shsim
