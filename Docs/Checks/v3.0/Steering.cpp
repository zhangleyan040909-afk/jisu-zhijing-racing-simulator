#include "Drive.h"
#include "Controls.h"
#include <cstdio>
int main() {
 using namespace shsim;
 std::printf("setup,speed_ms,press_ms,peak_deg,heading_deg,metres_right,steer_peak\n");
 for(int setup=0; setup<3; ++setup) for(int speed:{12,45,75}) for(int held:{12,24,36,48,72,96,120,144,192}) {
    Drive d; d.reset(1,setup); d.place(3850.,0.,speed);
    double peak=0., command=0.,yaw=d.car.yaw;
    for(int k=0;k<held+96;++k) {
        DriverInput keys; keys.steer=k<held?1.:0.;
        d.advance(1./240.,combineInput(keys,{},{}));
        peak=std::max(peak,std::abs(d.car.steering)*57.29578);
        command=std::max(command,std::abs(d.input.steer));
    }
    std::printf("%d,%d,%.0f,%.4f,%.4f,%.4f,%.4f\n",setup,speed,held*1000./240,peak,(d.car.yaw-yaw)*57.29578,d.road.offset,command);
 }
}
