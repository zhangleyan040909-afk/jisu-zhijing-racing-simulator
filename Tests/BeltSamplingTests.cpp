#include "CasingShape.h"
#include "WheelDynamics.h"
#include <cstdio>
#include <cstdlib>

namespace {
using shsim::WheelState;
using shsim::treadview::CasingShape;
constexpr double step=1./240.;
constexpr int rows=144;
constexpr double da=6.283185307179586/rows;
constexpr double radius=CasingShape::radius;
void require(bool ok,const char* message) {
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(EXIT_FAILURE);}
}
double sweep(const WheelState& wheel,bool front) {
    const auto shape=CasingShape::fromWheel(wheel,front);
    const auto tread=CasingShape::profile(radius);
    double worst=0.;
    for(int sub=0;sub<rows;++sub){
        // Sweep an entire sample interval. Require the same 0.25 mm
        // tolerance and centreline projection used in the Win64 stand.
        double first=1.e6,last=-1.e6,previous=-1.e6;
        for(int row=-rows/4;row<rows/4;++row){
            const double phase=(row+double(sub)/rows)*da;
            const double c=std::cos(phase),s=std::sin(phase);
            const auto slice=shape.section(c,s,da*radius);
            const auto d=shape.displacement(slice,tread,0.,0.,radius*c);
            const double x=radius*s+d.forward;
            const double clearance=shape.support-radius*c+d.up;
            require(x>previous && clearance>=-1.e-9,"row order and road support");
            previous=x;
            if(std::abs(clearance)<.025){
                first=(std::min)(first,x);
                last=(std::max)(last,x);
            }
            if(slice.active) {
                const auto bead=shape.displacement(slice,CasingShape::profile(CasingShape::seam),
                                                    1.,0.,CasingShape::seam*c);
                require(bead.forward==0. && bead.up==0. && bead.right==0.,"fixed bead");
            }
        }
        const double error=10.*std::abs(last-first-2.*shape.half);
        if(!sub)std::printf("%.1f N projected %.3f mm, solved %.3f mm, error %.3f mm\n",
                            wheel.load,10.*(last-first),20.*shape.half,error);
        worst=(std::max)(worst,error);
    }
    return worst;
}
void transient(bool front){
    WheelState wheel;
    double worst=0.;
    auto sample=[&](){worst=(std::max)(worst,sweep(wheel,front));};
    wheel.load=1700.;
    wheel.advanceCasing(step,front);
    sample();
    for(int phase=0;phase<3;++phase){
        wheel.load=phase==1?1700.:8500.;
        wheel.lateralForce=phase==0?-8000.:0.;
        wheel.angularSpeed=phase==2?240.:0.;
        for(int i=1;i<=48;++i){
            wheel.advanceCasing(step,front);
            if(i==48 || (phase!=2 && (i==1 || i==4 || i==12)))sample();
        }
    }
    std::printf("%s worst of 1440 orientations %.4f mm\n",front?"front":"rear",worst);
    require(worst<=16.,"projected width within one circumferential pitch");
}
}
int main(){
    transient(true);
    transient(false);
    std::puts("PASS: dynamic footprint through rotation, bead attachment, support and row order");
}
