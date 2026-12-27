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

inline double patchM(double loadN,double psi,double halfTread,double radial,double areaScale) {
    if(loadN<=0. || halfTread<=0. || radial<=0.)return 0.;
    // Inflation gives the pressure-supported area. The dynamic crown sets
    // the geometric chord and limits contact, even just after touching down.
    const double chord=std::sqrt(radial*(.72-radial));
    const double areaLength=loadN*areaScale/(4.*halfTread*6894.757*std::clamp(psi,8.,45.));
    return (std::min)({.115,.965*chord,.74*areaLength+.26*chord});
}
inline double halfLengthM(double loadN,double psi,double halfTread) {
    return patchM(loadN,psi,halfTread,deflectionM(loadN,psi,halfTread<.18),1.);
}

// Displacement under imposed normal load. A fast elastic branch in series
// with a retarded elastic branch approximates rubber creep and recovery.
// The suspension still owns normal reaction. Never solve a second vertical
// force or add a velocity-dependent load to that force budget.
struct CasingDynamics {
    double radial=0., creep=0., half=0.;     // metres
    double shearX=0., shearY=0.;             // metres, in road-aligned wheel axes
    double sourceLoad=-1., sourceWidth=0.;   // negative means no solve yet

    bool sampled(double force,bool front)const {
        return force>0. && force==sourceLoad && (sourceWidth<.18)==front;
    }

    void compress(double loadN,double psi,double halfTread,double beltSpeed,double dt) {
        const bool placed=sourceLoad<0.;
        sourceLoad=loadN;
        sourceWidth=halfTread;
        if(loadN<=0.) {
            // There is no footprint in the air, nor a previously loaded
            // spring to propel the wheel on landing. Keep landing distinct
            // from spawning an already loaded, stationary car.
            radial=creep=half=shearX=shearY=0.;
            return;
        }
        const double nominal=deflectionM(loadN,psi,halfTread<.18);
        // Centrifugal tension makes the crown less compliant. The limit
        // keeps extreme wheelspin bounded. Only belt speed stiffens a tyre,
        // so a locked wheel sliding at speed loses this contribution.
        const double v=std::clamp(beltSpeed,-110.,110.);
        const double equilibrium=nominal/(1.+.000011*v*v);
        const double tau=equilibrium>=creep?.012:.020;
        const double alpha=dt/(tau+dt);
        creep=placed?equilibrium:creep+alpha*(equilibrium-creep);
        // One-sided contact cannot sustain the old contact area when a
        // loaded tyre is lifted off a kerb. Limit retained compression as
        // support vanishes. Both elastic contributions decay to zero.
        creep=(std::min)(creep,2.25*equilibrium);
        radial=.62*equilibrium+.38*creep;
        // First-order approximation to sqrt(radial / nominal). The same
        // stored patch drives relaxation, pressure averaging and geometry.
        const double areaScale=.5+.5*radial/(std::max)(nominal,1.e-12);
        half=patchM(loadN,psi,halfTread,radial,areaScale);
    }

    // Belt shear follows delivered contact forces. It is a displacement,
    // not a second tyre force. Faster rotation refreshes the footprint
    // more rapidly; the finite time term also allows recovery at rest.
    void shear(double fx,double fy,double beltSpeed,double dt) {
        if(sourceLoad<=1.){shearX=shearY=0.;return;}
        const double compliance=radial/sourceLoad;
        const double x=std::clamp(.17*compliance*fx,-.0045,.0045);
        const double y=std::clamp(.28*compliance*fy,-.008,.008);
        const double rate=dt*(55.+(std::min)(110.,std::abs(beltSpeed))/.52);
        const double alpha=rate/(1.+rate);
        shearX+=alpha*(x-shearX);
        shearY+=alpha*(y-shearY);
        // Keep the restored carcass inside its new deformation envelope.
        const double bound=.65*radial;
        shearX=std::clamp(shearX,-bound,bound);
        shearY=std::clamp(shearY,-bound,bound);
    }
};
} // namespace shsim::footprint
