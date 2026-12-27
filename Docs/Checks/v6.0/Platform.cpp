// Rebuild against the shared simulation, C++17, -ISource/Shanghai/Sim.
// Each sample is the end of a six-tick block, including the loads and road
// heights used on the last tick. Physics 240 Hz, retained telemetry 40 Hz.
#include "Controls.h"
#include "Drive.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
constexpr double deg=57.29577951308232;
constexpr int stride=6, duration=780;
static_assert(Vehicle::dt==1./240.,"update event schedule");

void check(bool ok) {
    if(!ok) {
        std::fprintf(stderr,"Main straight telemetry outside expected range\n");
        std::exit(1);
    }
}
void trace(int setup,double film) {
    constexpr const char* names[]={"RB20","W15","SF-24"};
    Drive d;
    d.reset(1,setup);
    d.place(5390.,0.,55.);
    d.wetness=film;
    auto& v=d.car;
    // Cross the line under power to settle the suspension from placement.
    int warm=0;
    while(d.road.s>5000.) {
        d.tick(combineInput({1.,0.,0.},{},{}));
        check(++warm<480);
    }
    double previous=-1.;
    for(int i=0;i<=duration;++i) {
        if(i%stride==0) {
            check(d.road.s>previous && d.road.s<265. && std::abs(d.road.offset)<4. &&
                  v.speed>20. && v.frontDownforce>0. && v.downforce>v.frontDownforce);
            previous=d.road.s;
            std::printf("%s,%.1f,%d,%.3f,%.2f,%.4f,%.4f,%.5f,%.4f,%.6f,%.6f,%.1f,%.1f",
                names[setup],film,i/stride*25,d.road.s,v.speed*3.6,d.input.throttle,d.input.brake,
                v.steering*deg,v.body.heave*1000.,v.body.dive*deg,v.body.lean*deg,
                v.frontDownforce,v.downforce-v.frontDownforce);
            for(const auto& w:v.wheels) {
                check(w.load>=0. && w.load<18000.);
                std::printf(",%.1f",w.load);
            }
            for(const auto& w:v.wheels) {
                check(std::abs(w.lastBump)<.0023);
                std::printf(",%.4f",w.lastBump*1000.);
            }
            std::printf("\n");
        }
        if(i==duration)break;
        const double direction=i<360?0.:i<420?1.:i<480?-1.:0.;
        const double throttle=i<240?1.:0.;
        const double brake=i>=528 && i<684 ? 1.:0.;
        d.tick(combineInput({throttle,brake,direction},{},{}));
    }
}
}
int main() {
    std::puts("car,wetness,time_ms,station_m,speed_kph,throttle,brake,rack_deg,heave_mm,dive_deg,"
              "lean_deg,front_aero_n,rear_aero_n,fl_load_n,fr_load_n,rl_load_n,rr_load_n,"
              "fl_road_mm,fr_road_mm,rl_road_mm,rr_road_mm");
    for(int setup=0;setup<3;++setup)
        for(double film:{0.,.7})trace(setup,film);
}
