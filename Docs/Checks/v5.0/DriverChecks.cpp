#include "Controls.h"
#include "Drive.h"
#include <cstdlib>
#include <cstdio>
using namespace shsim;
void check(bool ok,const char *message){if(!ok){std::fprintf(stderr,"FAIL %s\n",message);std::exit(1);}}
void service(int setup,double water){
    Drive d;
    d.reset(1,setup);
    d.place(5347.,14.,0.);
    d.wetness=water;
    d.limiter=true;
    d.run.startFromBox();
    d.tick({});
    for(int i=0;i<5;++i){
        const int compound=(i+2)%5;
        bool primed=false;
        for(int j=0;j<41;++j) {
            d.tick(combineInput({1.,0.,i%2?-1.:1.},{},{}));
            const auto& w=d.car.wheels[3];
            if(std::abs(w.relaxedRatio)>.001&&std::abs(w.relaxedAngle)>1.e-8)primed=true;
        }
        check(primed,"nonzero tread state before stop");
        for(int j=0;j<300 && d.car.speed>0.;++j)d.tick(combineInput({0.,1.,0.},{},{}));
        check(d.car.speed==0. && d.car.yawRate==0.,"standstill");
        d.run.selected=compound;
        d.run.requestPit();
        for(int j=0;j<600;++j)d.tick({});
        check(d.run.stops==i+1 && d.run.compound==compound && d.car.compound==compound,"service completed");
        check(d.car.diffTorque==0. && d.keyHoldSeconds()==0. && d.car.frontTrailTorque()==0.,"clean driver state");
        for(auto& w:d.car.wheels)check(w.relaxedRatio==0. && w.relaxedAngle==0. && w.angularSpeed==0. &&
                w.slipRatio==0. && w.rollingAngle==0. && !w.spinPrimed && w.longitudinalForce==0. &&
                w.lateralForce==0. && w.aligningMoment==0. && w.brakeLock==0. && w.wear==0.,"service clears memory");
    }
    std::printf("setup %d wet %.1f five services station %.3f offset %.4f\n",setup,water,d.road.s,d.road.offset);
}
DriverInput pulse(int phase) {
    switch(phase%10) {
    case 0:return combineInput({0.,0.,1.},{},{});
    case 1:return combineInput({0.,0.,-1.},{},{});
    case 2:return combineInput({},{},{0.,0.,.7});
    case 3:return combineInput({},{0.,0.,-.58},{});
    case 4:return combineInput({0.,0.,1.},{0.,0.,-.55},{0.,0.,-.67});
    case 5:return combineInput({},{},{});
    case 6:return combineInput({},{0.,0.,.18},{0.,0.,-.35});
    case 7:return combineInput({0.,0.,1.},{},{});
    case 8:return combineInput({0.,0.,-1.},{},{});
    default:return combineInput({},{},{});
    }
}
Vehicle replay(int setup,double speed,double water,int hz){
    Drive d;d.reset(1,setup);d.place(3840.,0.,speed);d.wetness=water;
    for(int f=0;f<hz;++f)d.advance(1./hz,pulse(f*10/hz));
    return d.car;
}
void change(int setup,double speed,double water){
    auto base=replay(setup,speed,water,30);
    for(int hz:{60,120,240}){
        const auto other=replay(setup,speed,water,hz);
        check(base.x==other.x && base.y==other.y && base.yaw==other.yaw && base.diffTorque==other.diffTorque &&
              base.steering==other.steering,"handoff grouping changes outcome");
    }
    Drive d;d.reset(1,setup);d.place(3840.,0.,speed);d.wetness=water;
    for(int i=0;i<240;i++){
        auto p=pulse(i/24); const double angle=d.car.steering;
        d.tick(p);
        const auto source=p.steeringSource;
        const bool keys=source==SteeringSource::Keys;
        check(keys || (d.keyHoldSeconds()==0.&&!d.input.counterKey),"stale countersteer on handoff");
        check(source==SteeringSource::Neutral||d.input.steeringSource==source,"wrong active source");
        const double bound=d.input.steeringSource==SteeringSource::Rim?4.8:3.2;
        check(std::abs(d.car.steering-angle)<=bound*Vehicle::dt+1.e-10,"abrupt steering on handoff");
    }
}
int main(){
    for(int s=0;s<3;++s)for(double water:{0.,.7}){
        service(s,water);
        for(double v:{0.,.1,.5,1.,2.,5.,12.,45.,75.})change(s,v,water);
    }
    std::puts("PASS 30 services, 54 mixed source cases at 30/60/120/240 Hz");
}