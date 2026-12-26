#include "DriverFeedback.h"
#include <cassert>
#include <cstdio>
using namespace shsim;
int main() {
    DriverFeedback slow, fast;
    auto frame=[](DriverFeedback& f,double dt){f.advance(dt,60.,-32.,30.,.7,.5,0.,0.,0.,-185.);};
    for(int i=0;i<30;++i)frame(slow,1./30.);
    for(int i=0;i<120;++i)frame(fast,1./120.);
    assert(std::abs(slow.trail-fast.trail)<1.e-6 && std::abs(slow.surge-fast.surge)<1.e-6);
    assert(std::abs(slow.lift-fast.lift)<1.e-6 && std::abs(slow.bank-fast.bank)<1.e-6);
    assert(slow.pitch<0 && slow.glance>0 && slow.sway<0 && slow.trail<0);
    assert(slow.buzz>.2 && slow.lift<1.);
    DriverFeedback locked;
    for(int i=0;i<120;++i)locked.advance(1./120.,60.,-32.,30.,.7,.5,0.,0.,1.,-185.);
    assert(std::abs(locked.trail)<.5*std::abs(slow.trail));
    assert(wheelTravel(.4,900.,360.)==1. && wheelTravel(-.9,900.,360.)==-1.);
    assert(wheelTravel(.3,360.,360.)==.3 && wheelTravel(NAN,360.,360.)==0.);
    for (int i=0;i<120;++i)slow.advance(1./120.,0.,0.,0.,0.,1.,1.,1.,0.,NAN);
    assert(std::abs(slow.trail)<1.e-6 && slow.buzz<.001 && slow.lift==0.);
    std::printf("PASS: matched 30/120 Hz driver view, trail direction, lock fade and device ranges\n");
}
