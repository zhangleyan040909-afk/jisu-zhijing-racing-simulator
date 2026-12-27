#include "Controls.h"
#include "Drive.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
using namespace shsim::paving;
constexpr double half=coachwork::TyreProfile::fitted(true).halfTread;
constexpr double dt=Vehicle::dt, inertia=1.06;

void require(bool ok,const char* why) {
    if(!ok) {
        std::fprintf(stderr,"FAIL tyre contact %s\n",why);
        std::exit(EXIT_FAILURE);
    }
}

void road() {
    // 3 m paint cells in the entry and exit lanes. The opposite edge
    // carries solid paint even at the same longitudinal station.
    require(lineCoverage(152.,.05,1)==0. && lineCoverage(154.,.05,1)==1. &&
            lineCoverage(153.,.05,1)==.5 && lineCoverage(152.,.05,-1)==1.,
            "dashed cells and longitudinal footprint");
    const double line=8.-stripeWidth*.5;
    const double stripe=pavementGrip(154.,line,8.,1.,.05,half,0.,1.);
    const double gap=pavementGrip(152.,line,8.,1.,.05,half,0.,1.);
    require(stripe>.66 && stripe<.80 && gap==1.,"wet paint distinct from dash gap");
    require(pavementGrip(154.,line,8.,0.,.05,half,0.,1.)==1.,"dry gritted paint");
    require(pavementGrip(154.,line,8.,1.,.05,half,1.5707963267948966,1.)<stripe,
            "yaw changes projected pressure width");

    double peak=0.;
    for(int station=0;station<5451;++station)for(int side:{-1,1}) {
        const double s=station+.125;
        const double d=side*sealCentre(s);
        const double w=surfaceAt(s).halfWidth;
        const auto dry=sample(s,d,w,0.), wet=sample(s,d,w,1.);
        require(dry.seal==1. && wet.seal==1. && wet.rubber>=0. && wet.rubber<=1. &&
                sample(s,d+.061,w,1.).seal==0.,"seal and rubber masks");
        const double a=pavementGrip(s,d,w,0.,.05,half,0.,1.);
        const double b=pavementGrip(s,d,w,1.,.05,half,0.,1.);
        const double wide=pavementGrip(s,d,w,1.,.05,.2025,0.,1.);
        const double u=sealHalf/half;
        const double fraction=1.5*u-.5*u*u*u;
        require(std::abs(a-((1.-fraction)*dry.grip+fraction*.957))<1.e-12,
                "pressure integral across sealed strip");
        require(a<dry.grip && b<wide && wide<wet.grip && b>.75,"width and wet binder response");
        require(std::abs(b-pavementGrip(s-Circuit::Length,d,w,1.,.05,half,0.,1.))<1.e-12,
                "finish line closure");
        peak=(std::max)(peak,wet.grip-b);
    }
    std::printf("10902 joint samples, largest wet multiplier loss %.5f, paint %.5f gap %.5f\n",peak,stripe,gap);
}

void stationary() {
    WheelState w;
    w.load=3000.;
    for(int tick=0;tick<240;++tick) {
        w.resolveSpin(0.,0.,1200.,1700.,4600.,15.5,inertia,dt,half);
        require(w.longitudinalForce==0. && w.angularSpeed==0. && w.scrubWatts==0.,
                "brake holds a driven stationary shaft without producing tyre work");
    }
    for(double v:{-.025,-.001,-.000001,.000001,.001,.025}) {
        w.resolveSpin(v,0.,0.,8000.,4600.,15.5,inertia,dt,half);
        require(w.angularSpeed==0. && w.longitudinalForce*v<=0. &&
                std::abs(w.longitudinalForce)<17000.*std::abs(v),"continuous near-rest opposition");
    }
    w.resolveSpin(0.,0.,1200.,100.,4600.,15.5,inertia,dt,half);
    require(w.longitudinalForce>0. && w.angularSpeed>0.,"drive breaks static hold");
}

void energy() {
    // Isolated hub on a stationary dynamometer. With no shaft or brake
    // torque, the only work is at the tread. Mean speed matches kinetic work.
    WheelState w;
    w.load=4000.;
    w.spinPrimed=true;
    w.angularSpeed=80.;
    const double initial=.5*inertia*w.angularSpeed*w.angularSpeed;
    double work=0.,heat=0.;
    for(int tick=0;tick<240;++tick) {
        const double old=w.angularSpeed;
        w.resolveSpin(0.,0.,0.,0.,6600.,15.5,inertia,dt,half);
        require(w.angularSpeed>=0. && w.angularSpeed<=old && w.scrubWatts>=0.,"unpowered shaft decays");
        work+=w.longitudinalForce*WheelState::radius*.5*(old+w.angularSpeed)*dt;
        heat+=w.scrubWatts*dt;
    }
    require(std::abs(work-initial)<1.e-7 && std::abs(heat-work)<1.e-7,
            "isolated kinetic energy and dissipative scrub");
    std::printf("isolated hub %.3f J, midpoint work %.3f J, tyre heat %.3f J\n",initial,work,heat);
}

void combined() {
    WheelState left,right;
    left.load=right.load=4100.;
    double work=0.,heat=0.;
    for(int i=0;i<1440;++i) {
        const double slip=i<1200 ? 1.2*std::sin(i*.07) : 0.;
        const double brake=i<1200 ? 850.*(1.+std::sin(i*.05)) : 0.;
        const double initial=i ? left.angularSpeed*WheelState::radius : 35.;
        left.resolveSpin(35.,slip,0.,brake,6100.,15.5,inertia,dt,half);
        right.resolveSpin(35.,-slip,0.,brake,6100.,15.5,inertia,dt,half);
        require(left.angularSpeed==right.angularSpeed && left.lateralForce==-right.lateralForce &&
                left.scrubWatts==right.scrubWatts && left.utilization==right.utilization,"mirror");
        work+=(left.longitudinalForce*(.5*(initial+left.angularSpeed*WheelState::radius)-35.)
              -left.lateralForce*slip)*dt;
        heat+=left.scrubWatts*dt;
    }
    require(work>0. && std::abs(heat-work)<.001*work,"cyclic elastic storage returns to zero");
    std::printf("cyclic demand work %.3f J scrub %.3f J\n",work,heat);
    for(int i=0;i<720;++i) {
        const double limit=i<120?6100.:i<480?1500.:0.;
        left.resolveSpin(35.,3.,0.,8000.,limit,15.5,inertia,dt,half);
        const double force=std::hypot(left.longitudinalForce,left.lateralForce);
        require(left.capacity==limit && left.utilization<=1.+1.e-10 && left.scrubWatts>=0. &&
                std::abs(force-limit*left.utilization)<1.e-7,"force telemetry and bound");
        if(i>=480)require(left.utilization==0. && left.scrubWatts==0.,"no unloaded contact heat");
    }
    left.fitTyre();
    require(left.capacity==0. && left.roadGrip==1. && left.utilization==0. && left.scrubWatts==0.,
            "telemetry reset after service");
}
}

int main() {
    road();
    stationary();
    energy();
    combined();
    std::puts("PASS: sealed seams, paint, static brake, hub energy and mirrored combined slip");
}
