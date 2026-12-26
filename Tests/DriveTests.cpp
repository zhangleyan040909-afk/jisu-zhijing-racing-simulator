#include "../Source/Shanghai/Sim/Drive.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
static void check(bool ok,const char* error) {
    if(!ok){ std::fprintf(stderr,"FAIL: %s\n",error);std::exit(1); }
}
int main() {
    using namespace shsim;
    Drive a,b;
    a.reset(); b.reset();
    for(int i=0;i<600;i++)a.advance(1./60,{});
    check(a.run.clock==0,"stationary clock");
    for(int i=0;i<5*60;i++)a.advance(1./60,{1,0,0});
    for(int i=0;i<5*144;i++)b.advance(1./144,{1,0,0});
    check(a.car.x==b.car.x&&a.run.clock==5&&b.run.clock==5,"60 vs 144 Hz");
    check(a.road.s>70&&a.run.valid,"valid straight launch");
    a.recover();check(!a.run.valid && !a.car.speed,"recovery invalidates");
    a.reset(2);
    check(a.run.inPit() && a.run.requested && a.limiter,"pit mode");
    while(a.road.s<5334 && a.run.clock<15)a.tick({1,0,0});
    check(a.run.clock<15 && !a.run.speeding,"pit approach");
    for(int i=0;i<1500;i++)a.tick({0,1,0});
    std::printf("pit s=%.2f offset=%.2f stops=%d\n",a.road.s,a.road.offset,a.run.stops);
    check(a.run.stops==1 && a.run.compound==0,"drive directly to service");
    a.reset(1);check(!a.run.valid && a.car.speed>0,"practice");
    for (int i=0;i<180;++i) a.tick({.18,0.,.4});
    check(a.wheelSpin[0]!=a.wheelSpin[1],"per-wheel corner rotation");
    check(a.tyreTemp[0]>a.tyreTemp[1] && a.tyreWear[0]>a.tyreWear[1],"outside tyre under load");
    const double meanWear=.25*(a.tyreWear[0]+a.tyreWear[1]+a.tyreWear[2]+a.tyreWear[3]);
    check(std::abs(meanWear-a.run.wear)<1e-8,"local wear preserves nominal stint life");
    std::puts("PASS: drive integration");
}
