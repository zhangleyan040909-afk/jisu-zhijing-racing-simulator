#include "AntingSun.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace shsim::anting;
    const auto a=preset(0),b=preset(1),c=preset(2),noon=solar(12.08);
    std::printf("Shanghai rays (pitch/yaw) day %.4f %.4f, morning %.4f %.4f, evening %.4f %.4f\n",
                a.pitch,a.yaw,b.pitch,b.yaw,c.pitch,c.yaw);
    std::fflush(stdout);
    assert(noon.pitch < -55. && noon.pitch > -58.);
    assert(noon.yaw>100. && noon.yaw<106.);
    assert(b.yaw>12. && b.yaw<40. && std::abs(c.yaw)>162.);
    assert(a.pitch < -36. && a.pitch > -46. && b.pitch< -17. && c.pitch> -16.);
    assert(preset(-1).yaw==a.yaw && preset(4).pitch==c.pitch);
}
