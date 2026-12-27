#include "Drive.h"
#include "Controls.h"
#include "MirrorCadence.h"
#include <cassert>
#include <cstdio>

using namespace shsim;
static double pedalTick(DriverInput in,double slip,double wet=0.,double load=2400.,double start=0.) {
    Drive d;
    d.reset(0,0);
    d.place(3840.,0.,30.);
    d.running=true;
    d.wetness=wet;
    d.car.wheels[2].relaxedRatio=slip;
    d.car.wheels[2].load=load;
    d.input.throttle=start;
    d.tick(in);
    return d.input.throttle;
}

int main() {
    for(int q=0;q<=2;++q) {
        const int hz=q==0?20:q==1?30:45;
        MirrorCadence clock;
        for(int i=0;i<4*hz;++i) {
            const auto due=clock.next(i/(hz*2.),q);
            assert(due.left==(i%2==0));
            assert(due.right==(i==0 || i%2==1));
        }
        for(int i=0;i<10;++i) {
            const auto slow=clock.next(2.25+i*.07,q);
            assert(slow.left && slow.right);
        }
        assert(clock.next(.125,q).right);
    }
    auto w=combineInput({1.},{},{});
    auto both=combineInput({1.},{1.},{});
    assert(w.digitalThrottle && !both.digitalThrottle && both.axisThrottle);
    const double dry=pedalTick(w,0.), driven=pedalTick(w,.22), wet=pedalTick(w,.22,.93);
    assert(wet>0. && wet<driven && driven<dry && dry==pedalTick(w,-.3));
    assert(pedalTick(w,.5,.8,0.)==dry && pedalTick(both,.3)==pedalTick(both,0.));
    assert(pedalTick({},.3,.7,3000.,.7)==pedalTick({},0.,0.,3000.,.7));
    assert(pedalTick(w,.3,.8,3000.,.999)==1.);
    for(double axis:{.09,.37,.90,1.})for(double start:{0.,.25,.85,.95}) {
        auto mix=combineInput({1.},{axis},{});
        const double key=pedalTick(w,.22,.6,2400.,start);
        const double analog=pedalTick(combineInput({},{},{axis}),.22,.6,2400.,start);
        assert(pedalTick(mix,.22,.6,2400.,start)==(std::max)(analog,key));
    }
    for(int i=0;i<2048;i++) {
        const double s=5451.*i/2048.,d=(i%151-75)*.1;
        const auto state=paving::sample(s,d,7.,.75);
        for(double film:{0.,.12,.39,.74,1.}) {
            const double clean=pavementGrip(s,d,7.,film,.08,.16,.08,1.);
            assert(clean==pavementGrip(s,d,7.,film,.08,.16,.08,1.,&state));
        }
    }
    std::printf("PASS mirror timing, 10240 drained contacts, W first tick %.5f / %.5f / %.5f\n",dry,driven,wet);
}
