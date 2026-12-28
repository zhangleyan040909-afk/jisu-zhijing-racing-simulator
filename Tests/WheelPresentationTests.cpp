#include "TreadView.h"
#include "AcousticScene.h"
#include "DriverFeedback.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace shsim::treadview;
    assert(crush(0.,22.,true)==0.);
    assert(crush(11000.,22.,true)>crush(2400.,22.,true));
    assert(crush(2400.,18.,true)>crush(2400.,26.,true));
    assert(crush(250000.,22.,true)<3.3);
    for(int i=0;i<720;++i) {
        const double angle=i*6.283185307179586/720.;
        const auto a=sector(angle,64),b=sector(angle+6.283185307179586,64);
        assert(std::abs(std::remainder(a.cell+a.blend-b.cell-b.blend,64.))<1.e-8);
        const double projection=36.*std::cos(angle);
        for(double squash:{.21,.44,1.,1.9,3.}) {
            const double shift=flatten(projection,squash);
            assert(shift>=0. && projection-shift<=36.-squash+1.e-8);
            if(projection<32.)assert(shift==0.);
        }
    }
    assert(sector(-1.5707963267948966,64).cell==0 && sector(0.,64).cell==16);
    assert(bulge(20.)==0. && bulge(35.)==1.);
    assert(grind(-1.)==0. && grind(50000.)==1.);
    assert(thump(0.,0.,1.,1650.)==0. && thump(0.,25.,1.,0.)==0.);
    struct Tyre {
        double rollingAngle=0.,flatPhase=0.,angularSpeed=100.,flatSpot=.8,load=2300.;
        double gravelCover=.8,grassCover=.1,landingPulse=0.;
    };
    struct Car { Tyre wheels[4]; double skidWatts=30000.; } car;
    shsim::DriverFeedback feedback;
    feedback.contact(car);
    feedback.advance(.05,36.,0.,0.,0.,0.,0.,0.,0.,0.);
    assert(feedback.buzz>.25 && feedback.wheelKnock>.5);
    for(auto& w:car.wheels)w.load=0.;
    car.skidWatts=0.;
    feedback.contact(car);
    assert(feedback.wheelKnock==0. && feedback.chassis==0.);
    car.wheels[0].landingPulse=1.;
    feedback.contact(car);
    const double kick=feedback.rimKick;
    assert(kick<0. && feedback.wheelKnock>0.);
    car.wheels[1].landingPulse=1.;
    feedback.contact(car);
    assert(feedback.rimKick==0.);
    car.wheels[0].landingPulse=0.;
    feedback.contact(car);
    assert(feedback.rimKick==-kick);
    using shsim::sound::TreadImpacts;
    TreadImpacts strike;
    strike.aim(.01,20.*strike.turn,0.,.8,0.,0.,3200.);
    int pulses=0;
    float peak=0.f;
    for(int i=0;i<48000;++i) {
        const float out=strike.tick(44.f,0.f);
        if(out>.1f && peak<=.1f)++pulses;
        peak=out;
    }
    assert(pulses==20);
    TreadImpacts dirt;
    dirt.aim(0.,36.,0.,0.,1.,0.,3000.);
    double energy=0.;
    for(int i=0;i<4800;++i)energy+=std::abs(dirt.tick(40.f,i%17==0?1.f:-.4f));
    assert(energy>1.);
    dirt.aim(0.,0.,0.,0.,1.,0.,3000.);
    assert(dirt.tick(0.f,1.f)==0.f);
    std::printf("20 rps = %d impacts/s, debris signal %.3f, 2.4/11 kN squash %.2f/%.2f cm\n",
        pulses,energy,crush(2400.,22.,true),crush(11000.,22.,true));
}
