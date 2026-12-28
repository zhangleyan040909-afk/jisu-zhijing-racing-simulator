#include "Drive.h"
#include "Controls.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool condition,const char* reason) {
    if(!condition) {
        std::fprintf(stderr,"T14: %s\n",reason);
        std::exit(1);
    }
}

// Independent of the guide and of the slower endurance test driver.
// Fixed left approach, 306 to 75.6 km/h, no pre-filled pedal command.
// These are bounds for our authored surface and car, not measured telemetry.
double brakingRun(int team,double film,double wear) {
    Drive d;
    d.reset(1,team);
    d.place(4470.,-3.8,85.);
    d.wetness=film;
    for(auto& tyre:d.car.wheels) {
        tyre.wear=wear;
        tyre.tyreTemp=tyre.gasTemp=98.;
        tyre.pressure=24.;
        tyre.brakeTemp=510.;
    }
    double metres=0.,transfer=0.,peak=0.;
    for(int tick=0;tick<240*10 && d.car.speed>21.;++tick) {
        const auto x=d.car.x,y=d.car.y;
        d.tick(combineInput({0.,1.,0.},{},{}));
        metres+=std::hypot(d.car.x-x,d.car.y-y);
        const auto& t=d.car.wheels;
        transfer=(std::max)(transfer,t[0].load+t[1].load-t[2].load-t[3].load);
        peak=(std::max)(peak,-d.car.longitudinalAccel);
        check(std::abs(d.road.offset)<7.8 && d.road.s<Circuit::TurnS[13],"missed braking zone");
    }
    std::printf("T14 team=%d water=%.2f wear=%.2f 306-75.6 km/h %.2f m peak %.2fg front-rear %.0f N\n",
        team,film,wear,metres,peak/9.81,transfer);
    check(d.car.speed<=21. && metres>80. && metres<260.,"braking distance");
    check(transfer>(film>0.?500.:1000.) && peak>20. && peak<70.,"front axle load and peak deceleration");
    return metres;
}
}

int main() {
    for(int team=0;team<3;++team) {
        const double dry=brakingRun(team,0.,0.);
        const double wet=brakingRun(team,.70,0.);
        const double worn=brakingRun(team,0.,.90);
        check(wet>dry+12. && worn>dry+5.,"film and wear have measurable penalties");
    }
}
