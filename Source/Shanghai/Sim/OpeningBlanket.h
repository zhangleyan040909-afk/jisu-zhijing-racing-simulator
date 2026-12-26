#pragma once
#include "TyreProfile.h"
#include <algorithm>
#include <cmath>
#include <array>

namespace shsim::boarding {

// All lengths in metres, looking from the hub towards the technician (+Y).
// Station zero is the split in the blanket below the tyre. Both sides are
// open at the axle. Release the inner hem before translating over the tread.
struct Removal {
    static constexpr int arcs=64, lanes=10;
    static constexpr double top=.438, handle=.115, depth=.055;
    static constexpr double stagger=.23;
    static constexpr int frames=288;
    struct Mode { double sag{},trail{},bounce{}; };
    static const Mode& dynamics(bool front,bool right,int frame);
    double time, grip, peel, pull, back, fold;
    int station;
    static double ramp(double t,double a,double b) {
        double s=std::clamp((t-a)/(b-a),0.,1.);
        return s*s*(3.-2.*s);
    }
    explicit Removal(double elapsed,int wheel)
        :time(elapsed-wheel*stagger),grip(ramp(time,.1,.72)),peel(ramp(time,.72,1.12)),
         pull(ramp(time,1.,2.48)),back(ramp(time,2.35,3.60)),fold(ramp(time,3.15,4.6)),station(wheel) {}
    int clothFrame() const { return int(48.*std::clamp(time,.70,frames/48.)+.5); }
    static Removal clothPose(int frame) { return Removal(frame/48.,0); }
    double clothY() const { return .666*pull+.62*back; }
    double operatorY() const {
        return .747+.665*ramp(time,1.1+.021*station,2.56)+.62*back
            -.022*peel*(1.-pull)+.015*std::sin(6.*time+station)*back*(1.-fold);
    }
    double rootX() const { return (.49-.021*station)*back; }
    double lift() const { return .055*ramp(time,2.19,2.69)-.132*fold; }
    double gripZ() const { return .36+top+lift(); }
    double gripY() const { return depth+clothY()-operatorY(); }

    struct Vertex { double x,y,z; };
    double lean(int wheel) const {
        const double tension=ramp(time,.64,.92)*(1.-ramp(time,.93,1.42));
        const double exhale=ramp(time,1.29,1.83)*(1.-ramp(time,1.88,2.56));
        return .099*grip-.143*pull+.055*fold+.055*tension-.039*exhale
              +.018*std::sin(time*(2.71+.116*wheel)+wheel*1.384);
    }
    double roll() const { return -.30*(1.-grip)-.11*peel+.31*fold; }
    double lead(double side) const { return side*(station%2?-.057:.057); }
    double curl(double side) const { return -1.24*(1.-ramp(time-lead(side),.42,.755)); }
    Vertex grasp(double side) const {
        const double approach=1.-ramp(time-lead(side),.02,.69);
        return {side*(handle+.041*approach),gripY()+.07*approach,gripZ()-.018+.122*approach};
    }
    Vertex sample(bool front,int i,int j) const {
        const double u=2.*i/arcs-1., v=2.*j/lanes-1., a=2.63*u;
        const double edge=std::abs(v), h=coachwork::TyreProfile::fitted(front).halfWidth+.014;
        const double span=std::abs(u), freeEnd=ramp(span,.20,1.);
        const double open=peel*ramp(span,.12,.83)*(1.-fold);
        // Quilting and rolled selvedge. The ends trail the handles as the
        // operator pulls, then gather in broad, gravity-hung folds.
        const double r=.379+.004*std::cos(u*50.26548246+.52*v)+.0017*std::sin(11.*v+9.*u)
              -.007*ramp(edge,.78,1.)+.023*open;
        const auto& mode=dynamics(front,u>0.,clothFrame());
        const double phase=22.*span+.7*v;
        const double spread=a-.152*open*u;
        // Once clear, the free span sags under gravity and the two hems
        // trail the loaded webbing. No motion at either buckle foot.
        const double weight=fold*ramp(span,.20,.54);
        const double load=ramp(span,.20,.46);
        const double sag=load*mode.sag*(1.-fold);
        const double x=r*std::sin(spread);
        const double z=r*std::cos(spread);
        const double gathered=.202+.042*std::sin(phase)+.013*v;
        const double hang=.173+.036*std::sin(phase*.56)+.014*v;
        // Scallop the inside hem below the front deflector. The guard ends
        // 124 mm inboard of the contact centre and spans -.91 to .588 rad.
        // A mirrored cut works on both uprights without changing topology.
        const double notch=front&&v<0.? .089*(-v)*(1.-ramp(span,.40,.54)):0.;
        const double y=h*v + notch+mode.trail*freeEnd
                       +weight*(.016*std::sin(phase+.5)-.08*v);
        return {x+(std::copysign(gathered,u)-x)*weight+(std::copysign(hang,u)-x)*sag,y,
                z+weight*(.298-.501*span-.013*std::cos(phase)-z)
                 +sag*(.361-.66*span-.012*std::cos(phase)-z)+mode.bounce*freeEnd};
    }
};

// Reduced-order blanket model. Two hanging panels respond independently
// to gravity and bar acceleration. Integrate once at 240 Hz so a camera cut,
// a replay or a jump directly to the folded pose can read the same state.
struct BlanketResponse {
    using Sample=Removal::Mode;
    std::array<Sample,Removal::frames+1> pose{};
    BlanketResponse(bool front,bool right,double gravity=9.81) {
        constexpr double dt=1./240.;
        const double mass=(front?.79:.94)*(right?1.045:.955); // kg per half
        Sample q{},v{};
        double y=0.,z=0.,dy=0.,dz=0.;
        for(int step=1;step<=Removal::frames*5;++step) {
            const Removal cue(step*dt,0);
            const double vy=(cue.clothY()-y)/dt, vz=(cue.lift()-z)/dt;
            const double ay=(vy-dy)/dt, az=(vz-dz)/dt;
            y=cue.clothY(); z=cue.lift(); dy=vy; dz=vz;
            // The tread supports the blanket until the inner hem clears
            // the shoulder. End the load ramp later on the wider rear tyre.
            const double release=Removal::ramp(y,front?.481:.551,front?.57:.632);
            auto spring=[&](double& x,double& rate,double force,double k,double damping){
                const double accel=(force-k*x-damping*rate)/mass;
                rate+=accel*dt;
                x+=rate*dt;
            };
            spring(q.sag,v.sag,mass*gravity*release,102.,12.4);
            spring(q.trail,v.trail,-mass*ay,48.,6.6);
            spring(q.bounce,v.bounce,-mass*az*release,156.,12.1);
            if(step%5==0)pose[step/5]={std::clamp(q.sag/.096,0.,1.),
                std::clamp(q.trail,-.073,.073),std::clamp(q.bounce,-.022,.022)};
        }
    }
};

inline const Removal::Mode& Removal::dynamics(bool front,bool right,int frame) {
    static const BlanketResponse bank[4]={{true,false},{true,true},{false,false},{false,true}};
    return bank[(front?0:2)+(right?1:0)].pose[std::clamp(frame,0,frames)];
}

} // namespace shsim::boarding
