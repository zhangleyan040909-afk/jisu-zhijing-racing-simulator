#include "Drive.h"
#include "Controls.h"
#include <cstdio>
#include <cstdlib>
namespace {
using namespace shsim;
void expect(bool ok,const char* what){
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",what);std::exit(1);}
}
void contact() {
    for(bool front:{true,false}) {
        const double half=coachwork::TyreProfile::fitted(front).halfTread;
        for(double p:{16.,22.,28.}){
            double lastDepth=0.,lastSpan=0.;
            for(int f=0;f<=16000;f+=10) {
                WheelState wheel;
                wheel.load=f;wheel.pressure=p;
                const double depth=footprint::deflectionM(f,p,front);
                const double span=wheel.patchHalfLength(half);
                expect(depth>=lastDepth && depth<=.032 && span>=lastSpan && span<=.115,"load response");
                expect(span*span<=depth*(.72-depth)+1.e-12,"flat length fits available chord");
                if(!f)expect(depth==0. && span==0. && wheel.rollingDrag(22.,front)==0.,"no contact while lifted");
                else expect(wheel.rollingDrag(22.,front)>0.,"loaded rolling resistance");
                expect(wheel.rollingDrag(-22.,front)==-wheel.rollingDrag(22.,front),"no propulsive work");
                if(p==22. && (f==1700 || f==3400 || f==8500))
                    std::printf("%s %d N: squash %.3f mm, length %.3f mm, resistance %.3f N\n",
                        front?"front":"rear",f,depth*1000.,span*2000.,wheel.rollingDrag(22.,front));
                lastSpan=span;lastDepth=depth;
            }
        }
        WheelState firm,soft;
        firm.load=soft.load=4500.;firm.pressure=27.;soft.pressure=19.;
        expect(firm.rollingDrag(15.,front)<soft.rollingDrag(15.,front),"soft casing loses more energy");
        firm.brakeLock=1.;
        expect(firm.rollingDrag(15.,front)==0.,"locked contact does not roll");
    }
    expect(TreadFootprint{150.,0.}.beyond(150.)==.5,"point contact at discontinuity");
}
void trail() {
    for(int sign:{-1,1}) {
        Drive d;d.reset();d.place(3840.,0.,50.);d.running=true;
        for(int i=0;i<103;++i)d.tick(combineInput({0.,0.,double(sign)},{},{}));
        const double before=sign*d.input.steer;
        for(int i=0;i<2;++i)d.tick(combineInput({0.,1.,double(sign)},{},{}));
        const double tap=sign*d.input.steer;
        expect(before>.38 && tap>=before-.005,"no sudden loss of steering on a pedal tap");
        for(int i=0;i<60;++i)d.tick(combineInput({0.,1.,double(sign)},{},{}));
        const double held=sign*d.input.steer;
        expect(held<tap && held>.1,"maintain some steering under full key braking");
        for(int i=0;i<60;++i)d.tick(combineInput({0.,0.,double(sign)},{},{}));
        expect(sign*d.input.steer>held,"unwind brakes and restore lock");
        std::printf("key %d: before %.4f tap %.4f held %.4f released %.4f\n",
                    sign,before,tap,held,sign*d.input.steer);
    }
}
}
int main(){contact();trail();}
