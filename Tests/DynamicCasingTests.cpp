#include "CasingShape.h"
#include "Controls.h"
#include "Drive.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
using treadview::CasingShape;
constexpr double dt=Vehicle::dt;
constexpr double width=coachwork::TyreProfile::fitted(true).halfTread;
void check(bool ok,const char* message) {
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(EXIT_FAILURE);}
}

void stand() {
    WheelState w;
    w.load=1700.;
    w.advanceCasing(dt,true);
    const double light=footprint::deflectionM(1700.,22.,true);
    const double heavy=footprint::deflectionM(8500.,22.,true);
    check(std::abs(w.casing.radial-light)<1.e-12,"spawn settled");
    for(int step=0;step<3;++step){
        w.load=step==1?1700.:8500.;
        w.lateralForce=step==1?0.:-8000.;
        w.angularSpeed=step==2?240.:0.;
        for(int i=1;i<=48;++i){
            const auto before=w.casing;
            w.advanceCasing(dt,true);
            const auto& after=w.casing;
            check(step==1?after.radial<before.radial:after.radial>before.radial,"monotone load response");
            check(after.radial>light && after.radial<heavy,"no radial overshoot");
            check(step==1?after.shearY>before.shearY:after.shearY<before.shearY,"shear follows load");
            if(i==1 || i==4 || i==12 || i==48)
                std::printf("%.0f N %.0f rad/s tick %d: deflection %.4f mm, patch %.4f mm, shear %.4f mm\n",
                    w.load,w.angularSpeed,i,1000.*after.radial,2000.*after.half,1000.*after.shearY);
        }
        if(step==0)check(std::abs(w.casing.radial-heavy)<1.e-7,"loaded equilibrium");
        if(step==1)check(std::abs(w.casing.radial-light)<1.e-6,"relaxed equilibrium");
    }
    check(w.casing.radial<.96*heavy && w.casing.radial>.86*heavy,"belt tension stiffens rolling tyre");
    w.angularSpeed=0.;
    w.lateralForce*=-1.;
    w.advanceCasing(dt,true);
    check(w.casing.shearY<0.,"no instant shear reversal");
    for(int i=0;i<16;++i)w.advanceCasing(dt,true);
    check(w.casing.shearY>0.,"countersteer carries through");
    w.fitTyre();
    check(!w.casing.sampled(w.load,true) && w.casing.shearY==0. && w.casing.creep==0.,"new set");
}
void coupled() {
    WheelState rising,falling;
    rising.load=1200.;falling.load=9900.;
    for(auto* w:{&rising,&falling}){
        w->advanceCasing(dt,true);
        w->load=6000.;
        w->resolveSpin(30.,-.9,0.,1100.,9500.,15.5,1.06,dt,width);
        const auto shape=CasingShape::fromWheel(*w,true);
        check(std::abs(shape.travel-100.*w->radialDeflectionM(true))<1.e-10 &&
              std::abs(shape.half-100.*w->patchAngle*WheelState::radius)<1.e-10 &&
              shape.shearX==100.*w->casing.shearX && shape.shearY==100.*w->casing.shearY,
              "mesh uses solved travel, patch and shear");
    }
    check(rising.patchHalfLength(width)<falling.patchHalfLength(width) &&
          rising.lateralForce>falling.lateralForce &&
          rising.rollingDrag(30.,true)<falling.rollingDrag(30.,true),"load history affects contact and rolling drag");
    const double spin=falling.angularSpeed;
    falling.load=0.;
    falling.resolveSpin(30.,3.,0.,0.,0.,15.5,1.06,dt,width);
    const auto& c=falling.casing;
    check(c.radial==0. && c.creep==0. && c.half==0. && c.shearX==0. && c.shearY==0. &&
          falling.utilization==0. && falling.longitudinalForce==0. && falling.lateralForce==0. &&
          std::abs(falling.angularSpeed-spin)<1.e-10,"lift clears ground terms without spin impulse");
    falling.load=6000.;
    falling.resolveSpin(30.,0.,0.,0.,9500.,15.5,1.06,dt,width);
    check(c.radial>0. && c.radial<rising.casing.radial && falling.lateralForce==0.,"clean touchdown");
}

double gap(const CasingShape& f,double x,double loss) {
    const double r=CasingShape::radius;
    const double c=std::sqrt(1.-x*x/(r*r));
    const double depth=(r-loss)*c;
    const auto s=f.section(c,x/r);
    return f.support-depth+f.displacement(s,CasingShape::profile(r),0.,loss,depth).up;
}
void sweep() {
    for(bool front:{true,false})for(double psi:{8.,22.,45.})for(double speed:{0.,240.,600.}){
        WheelState w;
        w.pressure=psi;
        w.wearPatch[1].fill(.8);w.flatDepth.fill(.7);
        for(double load:{.1,100.,1900.,8500.,20000.,100000.,750.,0.,3500.}){
            w.load=load;
            w.angularSpeed=speed;
            w.lateralForce=-3.*load;w.longitudinalForce=5.*load;
            auto reversed=w;
            reversed.angularSpeed=-speed;
            reversed.advanceCasing(dt,front);
            w.advanceCasing(dt,front);
            if(!load)continue;
            const auto& c=w.casing;
            check(c.radial>0. && c.radial<=.032 && c.half>0. && c.half<=.115 &&
                  std::abs(c.shearX)<=.0045 && std::abs(c.shearY)<=.008,"bounded extreme flex");
            const auto f=CasingShape::fromWheel(w,front),r=CasingShape::fromWheel(reversed,front);
            const double mid=.5*(f.reach+f.half);
            const double sine=mid/CasingShape::radius,cosine=std::sqrt(1.-sine*sine);
            const double lag=f.section(cosine,-sine).indentation-f.section(cosine,sine).indentation;
            check(f.reach>f.half && (speed==0.?lag==0.:lag>0.) && lag<=f.travel/16.+1.e-10,
                  "recovery delay behind rolling contact");
            for(double x=-35.;x<=35.;x+=.125)for(double loss:{0.,.45}){
                const double h=gap(f,x,loss);
                check(h>=-1.e-9 && (std::abs(x)>f.half || std::abs(h)<1.e-9),"contact plane");
                check(std::abs(h-gap(r,-x,loss))<1.e-9,"reversed belt mirrors recovery");
            }
        }
    }
}

Vehicle replay(int setup,int hz) {
    Drive d;
    d.reset(1,setup);
    d.place(3840.,0.,64.);
    for(int i=0;i<hz;++i){
        const double side=i<hz/3?1.:i<2*hz/3?-1.:0.;
        d.advance(1./hz,combineInput({0.,1.,side},{},{}));
    }
    return d.car;
}
void deterministic() {
    for(int setup=0;setup<3;++setup){
        const auto a=replay(setup,30);
        for(int hz:{60,120,240}){
            const auto b=replay(setup,hz);
            for(int i=0;i<4;++i){
                const auto& x=a.wheels[i].casing;
                const auto& y=b.wheels[i].casing;
                check(x.radial>0. && x.radial==y.radial && x.creep==y.creep && x.half==y.half &&
                      x.shearX==y.shearX && x.shearY==y.shearY && a.speed==b.speed && a.yaw==b.yaw,
                      "deterministic contact and chassis at 30/60/120/240 Hz");
            }
        }
    }
}
}
int main() {
    for(int team=0;team<3;++team){
        Drive d;
        d.reset(0,team);
        const auto& cfg=d.car.setup;
        double sum=0.,moment=0.;
        for(int i=0;i<4;++i){
            const auto& tyre=d.car.wheels[i];
            const auto shape=CasingShape::fromWheel(tyre,i<2);
            check(shape.travel>0. && shape.half>0. && !tyre.spinPrimed,"stationary load on placement");
            check(CasingShape::fromWheel(tyre,i<2,true).travel==0.,"jack lifts parked car");
            sum+=tyre.load;
            moment+=tyre.load*(i<2?cfg.frontArm:-cfg.rearArm);
        }
        check(std::abs(sum-cfg.mass*9.81)<1.e-7 && std::abs(moment)<1.e-7,"parked axle balance");
    }
    stand();
    coupled();
    sweep();
    deterministic();
    std::puts("PASS: dynamic loading, speed, shear reversal, lift, contact shape and three-car replay");
}
