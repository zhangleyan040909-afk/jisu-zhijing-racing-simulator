#pragma once
#include "TyreProfile.h"
#include <algorithm>
#include <cmath>

namespace shsim::boarding {

// All lengths in metres, looking from the hub towards the technician (+Y).
// Station zero is the split in the blanket below the tyre. Both sides are
// open at the axle. Release the inner hem before translating over the tread.
struct Removal {
    static constexpr int arcs=64, lanes=10;
    static constexpr double top=.438, handle=.115, depth=.055;
    static constexpr double stagger=.23;
    double time, grip, peel, pull, back, fold;
    static double ramp(double t,double a,double b) {
        double s=std::clamp((t-a)/(b-a),0.,1.);
        return s*s*(3.-2.*s);
    }
    explicit Removal(double elapsed,int wheel)
        :time(elapsed-wheel*stagger),grip(ramp(time,.1,.72)),peel(ramp(time,.72,1.12)),
         pull(ramp(time,1.,2.48)),back(ramp(time,2.35,3.60)),fold(ramp(time,3.15,4.6)) {}
    int clothFrame() const { return int(48.*std::clamp(time,.70,4.61)+.5); }
    static Removal clothPose(int frame) { return Removal(frame/48.,0); }
    double clothY() const { return .666*pull+.62*back; }
    double operatorY() const { return .747+.665*ramp(time,1.1,2.56)+.62*back; }
    double rootX() const { return .49*back; }
    double lift() const { return .055*ramp(time,2.19,2.69)-.132*fold; }
    double gripZ() const { return .36+top+lift(); }
    double gripY() const { return depth+clothY()-operatorY(); }

    struct Vertex { double x,y,z; };
    double lean(int wheel) const {
        return .084*grip-.127*pull+.041*fold+.013*std::sin(time*2.81+wheel*1.384);
    }
    double roll() const { return -.30*(1.-grip)-.11*peel+.31*fold; }
    double curl(double side) const { return -1.14*(1.-ramp(time,.39+.024*side,.72+.024*side)); }
    Vertex grasp(double side) const {
        const double approach=1.-ramp(time,.02,.69);
        return {side*(handle+.041*approach),gripY()+.07*approach,gripZ()-.018+.122*approach};
    }
    Vertex sample(bool front,int i,int j) const {
        const double u=2.*i/arcs-1., v=2.*j/lanes-1., a=2.63*u;
        const double edge=std::abs(v), h=coachwork::TyreProfile::fitted(front).halfWidth+.014;
        const double span=std::abs(u), freeEnd=ramp(span,.13,1.);
        const double open=peel*ramp(span,.12,.83)*(1.-fold);
        // Quilting and rolled selvedge. The ends trail the handles as the
        // operator pulls, then gather in broad, gravity-hung folds.
        const double r=.378+.004*std::cos(u*50.26548246)
              -.007*ramp(edge,.78,1.)+.023*open;
        const double phase=22.*span+.7*v;
        const double spread=a-.152*open*u;
        const double gathered=.236+.038*std::sin(phase)+.013*v;
        const double weight=fold*ramp(span,.13,.54);
        const double x=r*std::sin(spread);
        const double z=r*std::cos(spread);
        const double y=h*v-.057*freeEnd*4.*pull*(1.-pull)
                       +weight*(.016*std::sin(phase+.5)-.08*v);
        return {x+(std::copysign(gathered,u)-x)*weight, y,
                z+weight*(.298-.501*span-.013*std::cos(phase)-z)};
    }
};

} // namespace shsim::boarding
