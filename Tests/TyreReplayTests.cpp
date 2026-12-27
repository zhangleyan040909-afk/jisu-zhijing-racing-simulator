// Default invocation is a regression test. The optional --braking and
// --combined switches emit the same checked measurements as CSV.
#include "Controls.h"
#include "Drive.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using namespace shsim;
constexpr const char* cars[]={"RB20","W15","SF-24"};
constexpr const char* lanes[]={"centre","left_joint","right_joint","right_edge"};
constexpr double dt=Vehicle::dt;
constexpr double station=3840., speed=64.;

void check(bool ok,const char* why) {
    if(!ok) {
        std::fprintf(stderr,"FAIL tyre replay %s\n",why);
        std::exit(EXIT_FAILURE);
    }
}

Drive begin(int setup,double film,int lane) {
    Drive d;
    d.reset(1,setup);
    const auto& s=d.car.setup;
    const double front=station+s.frontArm;
    const double offset=paving::sealCentre(front)-.5*s.contactTrack(true);
    // Lay the outside tread edge on the road boundary, with its load split
    // across the paint and the asphalt. Subsequent movement is unconstrained.
    const double edge=surfaceAt(front).halfWidth-.5*s.contactTrack(true)
                     -coachwork::TyreProfile::fitted(true).halfTread;
    d.place(station,lane==3?edge:lane==2?offset:lane==1?-offset:0.,speed);
    d.wetness=film;
    d.running=true;
    return d;
}

struct Stop {
    double distance=0.,seconds=0.,sliding=0.,regen=0.,lock=0.;
    double least=2.,most=0.,usage=0.,shift=0.;
    int ticks=0;
};

Stop stop(int setup,double film,int lane,bool csv) {
    auto d=begin(setup,film,lane);
    Stop result;
    auto& v=d.car;
    const double start=d.road.offset;
    const auto key=combineInput({0.,1.,0.},{},{});
    while(v.speed>0. && result.ticks<2400) {
        const double x=v.x,y=v.y;
        d.tick(key);
        ++result.ticks;
        result.distance+=std::hypot(v.x-x,v.y-y);
        result.regen-=dt*v.ersPower; // kJ at the axle, before charging losses
        bool locked=false;
        for(const auto& w:v.wheels) {
            result.least=(std::min)(result.least,w.roadGrip);
            result.most=(std::max)(result.most,w.roadGrip);
            result.usage=(std::max)(result.usage,w.utilization);
            result.sliding+=dt*w.scrubWatts*.001;
            if(w.brakeLock>.8 && v.speed>5.)locked=true;
            check(w.capacity>0. && w.utilization<=1.+1.e-10 && w.scrubWatts>=0. &&
                  std::isfinite(w.roadGrip+w.scrubWatts),"loaded tyre telemetry");
        }
        if(locked)result.lock+=dt;
    }
    result.seconds=result.ticks*dt;
    result.shift=d.road.offset-start;
    check(v.speed==0. && result.distance>65. && result.distance<175. &&
          result.regen>0. && result.sliding>0. && result.usage>.7 &&
          std::abs(result.shift)<.8,"bounded stop and wet split");
    if(csv)std::printf("%s,%.1f,%s,%.4f,%.4f,%.5f,%.5f,%.6f,%.6f,%.6f,%.5f,%.4f,%.4f\n",
        cars[setup],film,lanes[lane],start,result.shift,result.distance,result.seconds,
        result.least,result.most,result.usage,result.lock,result.sliding,result.regen);
    return result;
}

void brakeLanes(bool csv) {
    if(csv)std::puts("car,film,lane,initial_offset_m,offset_change_m,distance_m,seconds,"
                     "min_road,max_road,peak_use,lock_s,scrub_kj,regen_axle_kj");
    for(int setup=0;setup<3;++setup) {
        Stop dry[4];
        for(double film:{0.,.7})for(int lane=0;lane<4;++lane) {
            const auto r=stop(setup,film,lane,csv);
            if(lane==1 || lane==2)check(r.least<(film>.1?.95:.985),"crossed seal");
            if(!film)dry[lane]=r;
            else {
                check(r.distance>dry[lane].distance+20.,"water increases stopping distance");
                if(lane==3)check(r.least<.93,"paint carries water");
            }
            if(lane==0)check(r.lock<.05,"centre lane key pressure");
        }
    }
}

void sweep(bool csv) {
    if(csv)std::puts("car,film,angle_deg,brake_fraction,load_n,road_multiplier,capacity_n,"
                     "fx_n,fy_n,slip_ratio,utilization,lock,scrub_w");
    for(int setup=0;setup<3;++setup)for(double film:{0.,.7}) {
        // Settle the real front axle on the back straight. The roller rig
        // holds these measured conditions constant during each torque sweep.
        auto d=begin(setup,film,0);
        for(int i=0;i<120;++i)d.tick({});
        const auto& s=d.car.setup;
        const auto& front=d.car.wheels[0];
        const double forward=d.car.speed;
        const double limit=front.capacity;
        for(int angle:{0,2,4,6,8,10}) {
            const double across=forward*std::tan(angle*.017453292519943295);
            double freeSide=0.;
            for(int j=0;j<=12;++j) {
                WheelState w;
                w.load=front.load;
                w.pressure=front.pressure;
                const double fraction=.1*j;
                for(int i=0;i<240;++i) {
                    w.resolveSpin(forward,across,0.,fraction*limit,limit,s.stiffness,s.frontInertia,dt,
                                  coachwork::TyreProfile::fitted(true).halfTread);
                    check(w.utilization<=1.+1.e-10 && w.scrubWatts>=0. && w.angularSpeed>=0.,
                          "constant-load combined envelope");
                }
                if(j==0)freeSide=-w.lateralForce;
                if(j==12)check(w.brakeLock>.99 && (!angle || -w.lateralForce<freeSide*.4),
                               "locked brake costs cornering authority");
                if(csv)std::printf("%s,%.1f,%d,%.1f,%.4f,%.6f,%.4f,%.4f,%.4f,%.6f,%.6f,%.6f,%.3f\n",
                    cars[setup],film,angle,fraction,w.load,front.roadGrip,limit,w.longitudinalForce,
                    w.lateralForce,w.slipRatio,w.utilization,w.brakeLock,w.scrubWatts);
            }
        }
    }
}

Vehicle replay(int setup,double film,int hz) {
    auto d=begin(setup,film,2);
    for(int frame=0;frame<hz;++frame) {
        const double side=frame<hz/3?1.:frame<2*hz/3?-1.:0.;
        d.advance(1./hz,combineInput({0.,1.,side},{},{}));
    }
    return d.car;
}
void deterministic() {
    for(int setup=0;setup<3;++setup)for(double film:{0.,.7}) {
        const auto a=replay(setup,film,30);
        for(int hz:{60,120,240}) {
            const auto b=replay(setup,film,hz);
            check(a.x==b.x && a.y==b.y && a.yaw==b.yaw && a.speed==b.speed,"chassis replay");
            for(int i=0;i<4;++i) {
                const auto& x=a.wheels[i];
                const auto& y=b.wheels[i];
                check(x.roadGrip==y.roadGrip && x.capacity==y.capacity &&
                      x.utilization==y.utilization && x.scrubWatts==y.scrubWatts &&
                      x.slipRatio==y.slipRatio && x.tyreTemp==y.tyreTemp && x.wear==y.wear,
                      "tyre and heat replay");
            }
        }
    }
}
}

int main(int argc,char** argv) {
    const bool brakes=argc==2 && !std::strcmp(argv[1],"--braking");
    const bool combined=argc==2 && !std::strcmp(argv[1],"--combined");
    check(argc==1 || brakes || combined,"expected --braking or --combined");
    if(!combined)brakeLanes(brakes);
    if(!brakes)sweep(combined);
    if(argc==1) {
        deterministic();
        std::puts("PASS: 24 full stops, 468 combined cases, tyre telemetry replay at 30/60/120/240 Hz");
    }
}
