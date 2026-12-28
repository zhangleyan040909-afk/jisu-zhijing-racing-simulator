#pragma once
#include "Circuit.h"
#include <algorithm>
#include <cmath>
namespace shsim {
// A rolling split with two fixed gates, measured only on forward, continuous runs.
// The brake point is the first 12% crossing. No driver inputs are ever synthesized.
struct BrakeCoach {
    static constexpr double apex=Circuit::TurnS[13], entry=apex-300., exit=apex+115.;
    double previous=0.,time=0.,begin=-1.,brakeAt=-1.,apexKph=-1.,exitKph=0.,split=0.,lockSeconds=0.;
    bool invalid=false;
    void sample(double s,double clock,double speed,double brake,double lock,double offset) {
        const double ds=s-previous,dt=clock-time;
        const bool continuous=dt>0. && dt<=.15 && ds>0. && ds<=18.;
        if(continuous && previous<entry && s>=entry) {
            *this=BrakeCoach{};
            begin=clock-(s-entry)*dt/ds;
        }
        if(begin>=0. && !split) {
            if(std::abs(offset)>8. || ds<-.05 || ds>18. || dt<0. || dt>.15)invalid=true;
            if(brakeAt<0. && brake>=.12 && s<=apex)brakeAt=apex-s;
            if(lock>.52 && dt>0.)lockSeconds+=dt;
            if(apexKph<0. && s>=apex)apexKph=speed*3.6;
            if(s>=exit && continuous){split=clock-(s-exit)*dt/ds-begin;exitKph=speed*3.6;}
        }
        previous=s;time=clock;
    }
};
}
