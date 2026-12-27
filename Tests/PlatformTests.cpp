#include "Drive.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void require(bool ok,const char* message) {
    if(!ok){std::fprintf(stderr,"Platform failed: %s\n",message);std::exit(1);}
}

void axisTransfer() {
    Drive d;
    d.reset(0,0);
    auto& v=d.car;
    const auto& c=v.setup;
    const double g=c.mass*9.81, length=c.frontArm+c.rearArm;
    const double front=g*c.rearArm/length;
    const auto tick=[&]() {
        v.suspension(g,g,front-c.mass*v.contactAccel*c.cgHeight/length,{});
    };
    v.contactAccel=-12.;
    tick();
    const double moment=-c.mass*v.contactAccel*c.cgHeight;
    const double first=(1.-c.pitchBypass)*moment/c.pitchInertia*Vehicle::dt;
    require(std::abs(v.body.diveRate-first)<1.e-10,"brake pitch impulse");
    require(std::abs(v.body.heave)<1.e-14 && v.body.lean==0.,"pure first pitch impulse");
    for(int j=0;j<480;++j)tick();
    const double settledFront=v.wheels[0].load+v.wheels[1].load;
    require(std::abs(settledFront-front-moment/length)<1.e-5,"steady axle transfer");
    require(v.body.dive>.0006 && v.body.lean==0.,"nose dips on brake");
    std::printf("RB20 12 m/s2 braking settled pitch %.4f deg, front transfer %.2f N\n",
                v.body.dive*57.295779513,settledFront-front);
    v.contactAccel=0.;
    for(int j=0;j<480;++j)tick();
    require(std::abs(v.body.dive)<1.e-8,"pitch damps out");
    v.lateralAccel=12.;
    tick();
    const double turn=-c.mass*v.lateralAccel*c.cgHeight;
    require(std::abs(v.body.leanRate-(1.-c.rollBypass)*turn/c.rollInertia*Vehicle::dt)<1.e-10,
            "roll impulse");
    for(int j=0;j<480;++j)tick();
    const auto& w=v.wheels;
    const double cornerCouple=.5*((w[1].load-w[0].load)*c.contactTrack(true)
                            +(w[3].load-w[2].load)*c.contactTrack(false));
    require(std::abs(cornerCouple-turn)<1.e-5 && v.body.lean<0.,"lateral load moment and direction");
    require(w[0].load>w[1].load && w[2].load>w[3].load,"both outer contacts loaded");
    std::printf("RB20 12 m/s2 turn settled roll %.4f deg, lateral moment %.2f Nm\n",
                v.body.lean*57.295779513,cornerCouple);
}

void diagonal() {
    Vehicle v;
    GroundForces road;
    double peak=0.;
    for(int j=0;j<480;++j) {
        // A single 8 mm kerb cap exercises all four wheel supports. Even
        // before the rear tyre crosses it, front and rear body roll match.
        road.bump[0]=j<24?.008:0.;
        v.step({},1.,road);
        const auto height=[&](int i) {return v.wheels[i].compression-road.bump[i];};
        const double front=(height(1)-height(0))/v.setup.contactTrack(true);
        const double rear=(height(3)-height(2))/v.setup.contactTrack(false);
        require(std::abs(front-rear)<1.e-13 && std::abs(front-v.body.lean)<1.e-13,"rigid frame, no warp");
        if(!j) {
            require(v.body.heave<0. && v.body.dive<0. && v.body.lean>0.,"left front impulse orientation");
            require(std::abs(v.wheels[3].bodyRate)>1.e-4,"diagonal rate responds on first tick");
        }
        peak=(std::max)(peak,std::abs(v.body.lean));
    }
    require(peak>.001 && std::abs(v.body.lean)<1.e-8 && std::abs(v.body.heave)<1.e-8,
            "diagonal motion settles");
    std::printf("8 mm left-front bump peak roll %.4f deg, 480 rigid-plane checks\n",peak*57.295779513);
}

void straight() {
    Drive d;
    d.reset(1,0);
    d.place(20.,0.,55.);
    // Compare to an identical copy driven through the same contact inputs,
    // excluding only the short relief. Grade, camber and friction stay live.
    Vehicle control=d.car;
    double h=0.,r=0.,p=0.,load=0.;
    while(d.road.s<195.) {
        auto c=contactAt(d.track,d.car);
        require(c.onKerb==0.,"main straight is clear");
        c.forces.bump.fill(0.);
        control.step({},1.,c.forces);
        d.tick({});
        require(d.car.speed>40. && std::abs(d.road.offset)<.5,"straight coast");
        h=(std::max)(h,std::abs(d.car.body.heave-control.body.heave));
        p=(std::max)(p,std::abs(d.car.body.dive-control.body.dive));
        r=(std::max)(r,std::abs(d.car.body.lean-control.body.lean));
        for(int i=0;i<4;++i)
            load=(std::max)(load,std::abs(d.car.wheels[i].load-control.wheels[i].load));
    }
    std::printf("RB20 20 to 195 m with vs without settlement, max |difference| heave %.3f mm, "
        "dive %.4f deg, roll %.4f deg, wheel %.3f N\n",h*1000.,p*57.295779513,r*57.295779513,load);
    require(h>.001 && h<.004 && p>1.e-5 && p<.001 && r>1.e-5 && r<.001 && load>.1 && load<300.,
            "small but measurable response to resurfacing");
}
}

int main() {
    axisTransfer();
    diagonal();
    straight();
    std::puts("PASS: coupled heave, roll and pitch, load moments and main straight response");
}
