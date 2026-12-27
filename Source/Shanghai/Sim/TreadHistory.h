#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace shsim {

// Rubber carried through a recovery. Instantaneous road film, slip, etc.
// belong to the contact, not to a fitted set. Game calibrations in SI.
struct TreadHistory {
    static constexpr int sectors=64;
    static constexpr double radians=6.283185307179586/sectors;
    using Ring=std::array<double,sectors>;
    std::array<Ring,3> wearPatch{}; // inner shoulder, crown, outer shoulder
    std::array<double,3> wearBand{}, tempBand{{72.,72.,72.}};
    Ring flatDepth{}; // normalised local radius loss, independent of rolling wear
    double flatSpot=0., flatPhase=0.; // deepest damage and wheel angle at contact
    double pickup=0., graining=0.;

    double flatAt(double phase) const {
        if(flatSpot==0.)return 0.;
        const double u=phase/radians;
        const int i=static_cast<int>(std::floor(u));
        return flatDepth[i&(sectors-1)]*(1.-(u-i))+flatDepth[(i+1)&(sectors-1)]*(u-i);
    }

    // Convolve the pressure footprint with the distance swept in a tick.
    // Both stationary lock and reverse rotation stay continuous across zero.
    // Normalise per tick, so higher rim speed spreads the same abrasion over
    // more cells and cannot increase total wear by itself.
    double abrade(double phase,double sweep,double halfAngle,double dose,
                  double gouge,const std::array<double,3>& share) {
        const double u=(phase-.5*sweep)/radians;
        const double half=std::clamp((halfAngle+.5*std::abs(sweep))/radians,1.25,32.);
        const int first=static_cast<int>(std::ceil(u-half));
        const int last=static_cast<int>(std::floor(u+half));
        const auto pressure=[&](int j) {
            const double dx=(j-u)/half;
            return (std::max)(0.,1.-dx*dx);
        };
        double total=0., added=0.;
        for(int j=first;j<=last;++j)total+=pressure(j);
        for(int j=first;j<=last;++j) {
            const int cell=j&(sectors-1);
            const double weight=pressure(j)/total;
            for(int band=0;band<3;++band) {
                auto& patch=wearPatch[band][cell];
                const double delta=(std::min)(1.-patch,dose*sectors*share[band]*weight);
                patch+=delta;
                wearBand[band]=(std::min)(1.,wearBand[band]+delta/sectors);
                added+=delta/(3.*sectors);
            }
            auto& depth=flatDepth[cell];
            depth=(std::min)(1.,depth+gouge*weight);
            if(depth>flatSpot){flatSpot=depth;flatPhase=cell*radians;}
        }
        return added;
    }
};
} // namespace shsim
