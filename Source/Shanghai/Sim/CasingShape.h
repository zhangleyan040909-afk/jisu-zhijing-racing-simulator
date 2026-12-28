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
    double recovery,lipBend,inverseLip;
    template<class Wheel>
    static CasingShape fromWheel(const Wheel& w,bool front,bool onJack=false) {
        CasingShape f{};
        f.travel=onJack?0.:100.*w.radialDeflectionM(front);
        const auto tyre=coachwork::TyreProfile::fitted(front);
        f.half=onJack?0.:w.patchHalfLength(tyre.halfTread)*100.;
        const auto sample=sector(w.rollingAngle-1.5707963267948966,Wheel::sectors);
        f.wear=scars(w,sample.cell,sample.blend,0.).lossCM();
        // Never push the rigid lower wall through the road. Extra collapse
        // is handled by the hub solver once the flexible bands bottom out.
        f.travel=(std::min)(f.travel,radius-seam-.05-f.wear);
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
        // A deflated casing can reach the lateral tangent. Keep the
        // Hermite bridge strictly inside the circular shoulder.
        f.reach=(std::min)(radius-.5,1.82*chord);
        const double edge=std::sqrt(radius*radius-f.reach*f.reach);
        f.edgeGap=radius-f.travel-edge;
        f.derivative=(std::min)(3.*f.edgeGap,f.reach*(f.reach-f.half)/edge);
        // Near a lightly loaded patch the long Hermite bridge alone leaves
        // a shelf of almost-flat rubber beyond the physical footprint.
        // Resolve the shorter local bend of the belt before blending back
        // to the sidewall. Limit extra curvature for very small loads.
        const double span=f.reach-f.half;
        const double bend=(std::max)(0.,(3.*f.edgeGap-f.derivative)/(span*span));
        f.lipBend=std::clamp(.05-bend,0.,1.95*bend);
        f.inverseLip=1./(std::min)(3.,.40*span);
        // Downstream of the footprint the belt rolls away before the
        // sidewall has fully recovered. Reverse rotation swaps the flanks;
        // a locked tyre, even while sliding, has a symmetric radial profile.
        if(dynamic)f.recovery=std::clamp(w.angularSpeed*w.rollingRadius()/90.,-1.,1.);
        return f;
    }

    struct Section {
        double indentation=0.,influence=0.,cosine=0.;
        bool active=false;
        double shift=0.;
    };
    Section section(double cosine,double sine,double rowPitch=0.)const {
        const double nominal=std::abs(sine)*radius;
        if(cosine<=0. || nominal>=reach || travel<=0.)return {};
        // Redistribute the existing rows smoothly around each departure
        // point. The minimum mapping derivative is .72, so adjacent rows
        // cannot invert or snap as the tread rolls past the contact.
        // Analytical callers leave rowPitch at zero for an exact x query.
        const double band=(std::min)({1.5*rowPitch,half,reach-half});
        const double distance=nominal-half;
        double offset=0.;
        if(std::abs(distance)<band) {
            const double t=distance/band;
            offset=-.28*distance*(1.-t*t)*(1.-t*t);
        }
        const double x=nominal+offset;
        // A clamped circle yields a patch too long at light loads,
        // and a sharp kink. Match both height and slope at the flat belt and
        // unloaded circle with a monotone Hermite transition.
        const double u=(std::max)(0.,(x-half)/(reach-half));
        const double out=(std::max)(0.,x-half);
        const double lip=(std::min)(1.,out*inverseLip);
        const double roll=out*(1.-lip*lip);
        const double gap=u*u*(edgeGap*(3.-2.*u)-derivative*(1.-u))+lipBend*roll*roll;
        // Residual flattening and sidewall bulge decay together on exit.
        // The quartic vanishes with zero slope at both joins and peaks
        // at 1/16 of the loaded travel. It cannot move the contact plane.
        const double trail=sine*recovery<0.?std::abs(recovery)*u*u*(1.-u)*(1.-u):0.;
        return {radius*cosine-(radius-travel)+gap+travel*trail,1.-ease(u)+trail,cosine,true,
                sine<0.?-offset:offset};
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
        return {(std::max)(raise,actualDepth-support),shearX*follow+s.shift*p.sleeve,
                shearY*follow+swell};
    }
};
} // namespace shsim::treadview
