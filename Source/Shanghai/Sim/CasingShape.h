#pragma once
#include "BrakeStudy.h"
#include "TreadView.h"

namespace shsim::treadview {
// Deformation in the wheel's instantaneous road frame, centimetres. The
// template is independent of UE so the exact mesh equations can be replayed.
struct CasingShape {
    static constexpr double radius=36.;
    static constexpr double seam=100.*coachwork::wheelstudy::sidewall[
                                      coachwork::wheelstudy::flexibleBands].radius;
    static double ease(double t) {
        t=std::clamp(t,0.,1.);
        return t*t*(3.-2.*t);
    }
    struct Profile { double sleeve,flank; };
    static Profile profile(double radial) {
        // Upper moulded ribs are flexible. Lock the inner edge to the bead.
        const double sleeve=ease((radial-seam)/(35.65-seam));
        const double flank=ease((radial-seam)/(33.55-seam));
        return {sleeve,flank*(1.-.83*ease((radial-33.55)/2.45))};
    }
    double travel,half,support,wear,shearX,shearY,reach,edgeGap,derivative;
    double recovery;
    template<class Wheel>
    static CasingShape fromWheel(const Wheel& w,bool front,bool onJack=false) {
        CasingShape f{};
        f.travel=onJack?0.:100.*w.radialDeflectionM(front);
        const auto tyre=coachwork::TyreProfile::fitted(front);
        f.half=onJack?0.:w.patchHalfLength(tyre.halfTread)*100.;
        const auto sample=sector(w.rollingAngle-1.5707963267948966,Wheel::sectors);
        f.wear=scars(w,sample.cell,sample.blend,0.).lossCM();
        f.support=radius-f.wear-f.travel;
        if(f.travel<=0.)return f;
        const bool dynamic=w.casing.sampled(w.load,front);
        if(dynamic) {
            f.shearX=100.*w.casing.shearX;
            f.shearY=100.*w.casing.shearY;
        } else {
            // Static inspection poses have no tick history.
            const double traction=f.travel/(std::max)(1.,w.load);
            f.shearX=std::clamp(.17*traction*w.longitudinalForce,-.45,.45);
            f.shearY=std::clamp(.28*traction*w.lateralForce,-.80,.80);
        }
        // Include central tread loss in the repair span. Adjacent unworn
        // rubber can reach the support beyond the elastic chord at low load.
        const double depth=f.travel+f.wear;
        const double chord=std::sqrt(depth*(2.*radius-depth));
        f.reach=1.82*chord;
        const double edge=std::sqrt(radius*radius-f.reach*f.reach);
        f.edgeGap=radius-f.travel-edge;
        f.derivative=(std::min)(3.*f.edgeGap,f.reach*(f.reach-f.half)/edge);
        // Downstream of the footprint the belt rolls away before the
        // sidewall has fully recovered. Reverse rotation swaps the flanks;
        // a locked tyre, even while sliding, has a symmetric radial profile.
        if(dynamic)f.recovery=std::clamp(w.angularSpeed*Wheel::radius/90.,-1.,1.);
        return f;
    }

    struct Section {
        double indentation=0.,influence=0.,cosine=0.;
        bool active=false;
    };
    Section section(double cosine,double sine)const {
        const double x=std::abs(sine)*radius;
        if(cosine<=0. || x>=reach || travel<=0.)return {};
        // A clamped circle yields a patch too long at light loads,
        // and a sharp kink. Match both height and slope at the flat belt and
        // unloaded circle with a monotone Hermite transition.
        const double u=(std::max)(0.,(x-half)/(reach-half));
        const double gap=u*u*(edgeGap*(3.-2.*u)-derivative*(1.-u));
        // Residual flattening and sidewall bulge decay together on exit.
        // The quartic vanishes with zero slope at both joins and peaks
        // at 1/16 of the loaded travel. It cannot move the contact plane.
        const double trail=sine*recovery<0.?std::abs(recovery)*u*u*(1.-u)*(1.-u):0.;
        return {radius*cosine-(radius-travel)+gap+travel*trail,1.-ease(u)+trail,cosine,true};
    }

    struct Delta { double up,forward,right; };
    Delta displacement(const Section& s,Profile p,double yFraction,double loss,
                       double actualDepth)const {
        if(travel<=0.)return {};
        // Match the supported radius across the patch even on a worn set.
        // Rigid mesh and bead coordinates never see this displacement.
        const double follow=s.influence*p.sleeve;
        const double raise=s.indentation*p.sleeve+follow*(wear-loss*s.cosine);
        const double swell=.48*travel*s.influence*p.flank*yFraction*std::abs(yFraction);
        return {(std::max)(raise,actualDepth-support),shearX*follow,
                shearY*follow+swell};
    }
};
} // namespace shsim::treadview
