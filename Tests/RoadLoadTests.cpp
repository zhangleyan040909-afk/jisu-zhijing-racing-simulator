#include "Drive.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool ok,const char* text) {
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}
}
double measured(const Vehicle& v) {
    double sum=0.;
    for(const auto& w:v.wheels) {
        check(w.load>=0. && std::isfinite(w.load),"non-negative normal force");
        sum+=w.load;
    }
    return sum;
}

void vertical() {
    Drive d;
    d.reset(1);
    for(double s:{807.,864.,4300.}) {
        d.place(s,0.,35.);
        const auto g=contactAt(d.track,d.car).forces;
        const double normal=g.normalAccel;
        if(s==807.)check(normal<-1.5,"crest unloads tyres");
        else if(s==864.)check(normal>1.5,"compression loads tyres");
        else check(std::abs(normal)<.1,"long straight has small normal correction");
        d.car.speed=17.5;
        check(std::abs(contactAt(d.track,d.car).forces.normalAccel*4.-normal)<1.e-9,"speed squared curvature");
        d.car.speed=0.;
        check(contactAt(d.track,d.car).forces.normalAccel==0.,"no stationary curvature load");
        d.car.speed=35.;
        d.car.step({},1.,g);
        const double expected=d.car.setup.mass*(9.81/std::sqrt(1.+g.uphill*g.uphill+
            g.riseRight*g.riseRight)+normal)+d.car.downforce;
        check(std::abs(measured(d.car)-expected)<1.e-6,"road acceleration and gravity remain separate");
        std::printf("s %.0f m at 35 m/s vertical %.3f m/s2 change %+.1f N total %.1f N\n",
                    s,normal,normal*d.car.setup.mass,measured(d.car));
    }
}

void bars() {
    for(int side:{0,1}) {
        GroundForces g;
        g.bump[side]=.008;
        Vehicle linked,free;
        free.setup.frontBar=0.;
        linked.step({},1.,g);
        free.step({},1.,g);
        const auto& a=linked.wheels;
        const auto& b=free.wheels;
        check(a[side].load>b[side].load && a[1-side].load<b[1-side].load,
              "front bar couples one-wheel bump to opposite corner");
        check(std::abs(measured(linked)-measured(free))<1.e-8,"bar generates no net heave");
        if(side==0)std::printf("single bump 8 mm load %.2f to %.2f N opposite %.2f to %.2f N\n",
              b[0].load,a[0].load,b[1].load,a[1].load);
    }
    Vehicle linked,free;
    free.setup.frontBar=free.setup.rearBar=0.;
    for(int i=0;i<180;++i) {
        GroundForces ground;
        ground.bump.fill(i<6?.014:0.);
        linked.step({},1.,ground);
        free.step({},1.,ground);
        for(int j=0;j<4;++j)check(linked.wheels[j].compression==free.wheels[j].compression,
                                  "symmetric heave produces no bar travel");
    }
}

void verge() {
    Vehicle a,b,straight;
    a.speed=b.speed=straight.speed=38.;
    GroundForces left,right;
    left.rollingLoss={.78,0.,.78,0.};
    right.rollingLoss={0.,.78,0.,.78};
    left.resistance=right.resistance=.39;
    a.step({},1.,left); b.step({},1.,right); straight.step({});
    check(a.speed<straight.speed && a.yawRate<0. && b.yawRate>0.,"asymmetric soft ground resists and yaws");
    check(std::abs(a.yawRate+b.yawRate)<1.e-12 && std::abs(a.speed-b.speed)<1.e-12,"mirrored yaw response");
    check(a.frontTrailTorque()<0. && std::abs(a.frontTrailTorque()+b.frontTrailTorque())<1.e-9,
          "front steering pull mirrors the verge");
    check(straight.frontTrailTorque()==0.,"equal rolling losses cancel at rack");
    std::printf("left verge initial yaw rate %.5f rad/s steering moment %.3f Nm\n",
                a.yawRate,a.frontTrailTorque());
    for(int i=0;i<200;++i){
        a.step({},1.,left); b.step({},1.,right);
        check(std::abs(a.yaw+b.yaw)<1.e-8 && a.speed<=38. && b.speed<=38.,"stable split drag response");
    }
}

void longitudinal() {
    // A tyre entering a runoff boundary has tread on both sides, even
    // with zero steering. Locate the crossing by the right front wheel.
    Drive d;
    d.reset(1);
    double low=3055.,high=3064.;
    for(int i=0;i<35;++i){
        const double s=.5*(low+high);
        d.place(s,11.,24.);
        const double x=d.car.setup.frontArm,y=.5*d.car.setup.track;
        const double c=std::cos(d.car.yaw),sn=std::sin(d.car.yaw);
        const auto station=d.track.project(d.car.x+c*x-sn*y,d.car.y+sn*x+c*y).s;
        if(station<3060.)low=s;else high=s;
    }
    double prev=0.;
    for(int j=-100;j<=100;++j) {
        const double cover=runoffCoverage(3060.+j*.001,.10,1);
        check(cover>=prev && cover-prev<.008,"continuous longitudinal coverage");
        if(j==0)check(cover==.5,"centred tyre spans both materials equally");
        prev=cover;
    }
    d.place(.5*(low+high)-.01,11.,24.);
    auto& wheel=d.car.wheels[1];
    wheel.load=3200.;
    const auto cover=contactAt(d.track,d.car).forces;
    check(cover.friction[1]>.47 && cover.friction[1]<.78 && cover.rollingLoss[1]>.025 &&
          cover.rollingLoss[1]<.78,"longitudinal patch straddles runoff boundary");
    d.place(.5*(low+high)-.06,11.,24.);
    d.car.wheels[1].load=1800.;
    const double light=contactAt(d.track,d.car).forces.friction[1];
    d.car.wheels[1].load=9200.;
    const double heavy=contactAt(d.track,d.car).forces.friction[1];
    check(light<heavy,"larger footprint with higher load");
    std::printf("runoff crossing right front mu %.4f resistance %.4f light %.4f loaded %.4f\n",
                cover.friction[1],cover.rollingLoss[1],light,heavy);
}
}
int main(){
    vertical();
    bars();
    verge();
    longitudinal();
    std::puts("PASS: crest and compression, paired springs, verge yaw, loaded footprint");
}
