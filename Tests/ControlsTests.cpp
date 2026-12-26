#include "../Source/Shanghai/Sim/Controls.h"
#include <cstdio>
#include <limits>
int main(){
    using namespace shsim;
    if(combineInput({}, {0,0,.05}, {0,0,-.015}).steer!=0)return 1;
    if(combineInput({0,0,-1}, {0,0,1}, {}).steer!=-1)return 2;
    auto d=combineInput({},{.6,0,0},{.3,.4,1.25});
    if(d.steer!=1 || d.throttle<=.3 || d.brake<=.1 || d.brake>=.4)return 3;
    if(pedal(std::numeric_limits<double>::quiet_NaN())!=0)return 4;
    for(int i=1;i<=100;++i){
        const double x=i*.01;
        if(pedal(x)<pedal(x-.01) || axisCurve(x,.18,1.4)!=-axisCurve(-x,.18,1.4))return 5;
    }
    std::puts("PASS: input deadzones, saturation, monotonic pedal and keyboard priority");
}
