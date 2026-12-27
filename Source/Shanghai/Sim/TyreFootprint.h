#pragma once
#include <algorithm>
#include <cmath>

namespace shsim::footprint {
// Quasi-static pneumatic casing in SI units, game calibration, not supplier data.
// The belt carries some stiffness independently of gas pressure. Progressive
// radial stiffness bounds deflection well before the rim touches the ground.
inline double deflectionM(double loadN,double psi,bool front) {
    const double stiffness=(front ? 289000. : 334000.)*
        (.30+.70*std::clamp(psi/22.,.48,1.62));
    const double load=(std::max)(0.,loadN);
    return load/(stiffness+load/.032);
}

inline double halfLengthM(double loadN,double psi,double halfTread) {
    if(loadN<=0. || halfTread<=0.)return 0.;
    const double radial=deflectionM(loadN,psi,halfTread<.18);
    // Inflation gives an area estimate. Limit the flat length to the chord
    // subtended by the flattened crown, with allowance for rounded shoulders.
    const double chord=std::sqrt(radial*(.72-radial));
    const double areaLength=loadN/(4.*halfTread*6894.757*std::clamp(psi,8.,45.));
    return (std::min)({.115,.965*chord,.74*areaLength+.26*chord});
}
} // namespace shsim::footprint
