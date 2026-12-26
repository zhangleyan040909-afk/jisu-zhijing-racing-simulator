#include "../Source/Shanghai/Sim/BodyProfiles.h"
#include "../Source/Shanghai/Sim/Vehicle.h"
#include <cstdio>
#include <cstdlib>

int main() {
    using namespace shsim::coachwork;
    const shsim::VehicleSetup chassis;
    const auto require=[](bool ok,const char* message) {
        if (!ok) { std::fprintf(stderr,"FAIL: %s\n",message); std::exit(EXIT_FAILURE); }
    };
    for (const BodyProfile& style : profiles) {
        const auto& wing=style.front;
        const auto& duct=style.side;
        require(duct.z-duct.halfHeight>.14 && duct.z+duct.halfHeight<.64, "duct elevation");
        require(duct.y+duct.halfWidth*(1+std::abs(duct.taper))<.90, "sidepod envelope");
        require(style.tail.halfSpan+.016 < chassis.track*.5-.192, "rear wing vs rear tyre");
        require(style.nose.height-style.nose.halfDepth>.075, "nose clearance");
        for (int blade=0;blade<wing.blades;++blade) {
            for (int n=0;n<=100;++n) {
                const double u=n/100.;
                const auto lead=wing.sample(u,blade,false);
                const auto trail=wing.sample(u,blade,true);
                require(lead.z>.041 && trail.z<.42, "front wing clearance and height");
                require(lead.x>trail.x && lead.z<trail.z, "positive wing chord and pitch");
                require(trail.x > chassis.frontArm + std::hypot(.36,.153), "front wing vs steered tyre envelope");
                if (blade) require(lead.z>wing.sample(u,blade-1,true).z, "blade separation");
            }
        }
    }
    for (int i=0;i<3;++i) {
        const auto& a=profiles[i];
        const auto& b=profiles[(i+1)%3];
        require(a.front.blades!=b.front.blades && a.spokes!=b.spokes,"distinct topology");
        require(std::abs(a.side.x-b.side.x)>.075 && std::abs(a.tail.height-b.tail.height)>.06,
                "distinct sidepod and rear silhouette");
    }
    std::puts("PASS: 3 body profiles, 1212 front wing sections, intake, wheel and wing envelopes");
}
