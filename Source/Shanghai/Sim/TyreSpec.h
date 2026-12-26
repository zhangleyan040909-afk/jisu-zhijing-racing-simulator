#pragma once

#include <algorithm>

namespace shsim {

// Shared by session-only replays and the four-contact solver. Losses and
// operating windows are game calibration, not supplier or team measurements.
struct TyreSpec {
    double dryPeak, nominalLaps, lowerTemp, upperTemp;
    double filmLoss, speedLoss, dryScrub, deepLoss;
    static constexpr int count=5;
    static const TyreSpec& get(int compound) {
        static constexpr TyreSpec specs[count]={
            {1.035,14.,92.,108.,.330,.180,0.,0.},
            {1.000,21.,92.,108.,.330,.180,0.,0.},
            { .975,31.,92.,108.,.330,.180,0.,0.},
            { .901,20.,67., 86.,.127,.067,2.2,.132}, // intermediate
            { .775,24.,55., 74.,.050,.035,3.6,0.}    // wet
        };
        return specs[std::clamp(compound,0,count-1)];
    }
    double grip(double temp,double wear) const {
        const double cold=std::clamp((lowerTemp-temp)/65.,0.,1.);
        const double hot=std::clamp((temp-upperTemp)/50.,0.,1.);
        return dryPeak*(1.-.18*cold-.26*hot-.24*wear*wear);
    }
    double waterScale(double water,double speed) const {
        const double film=std::clamp(water,0.,1.);
        const double deep=std::clamp((film-.52)/.48,0.,1.);
        // Beyond their drainage window intermediates lose their advantage.
        const double overflow=deepLoss*deep*deep;
        return 1.-film*(filmLoss+speedLoss*std::clamp((speed-32.)/48.,0.,1.))-overflow;
    }
};
} // namespace shsim
