#include "Drive.h"
#include "DriverFeedback.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool ok,const char* why) {
    if(!ok){std::fprintf(stderr,"Wheel hop: %s\n",why);std::exit(1);}
}

void testStand() {
    Vehicle left,right,both;
    left.speed=right.speed=both.speed=40.;
    for(int t=0;t<240;++t){
        left.step({});
        right.step({});
        both.step({});
    }
    double peak=0.,rise=0.;
    int freeTicks=0;
    bool returned=false;
    for(int t=0;t<480;++t){
        GroundForces g;
        if(t<7)g.bump[0]=.029;
        left.step({},1.,g);
        std::swap(g.bump[0],g.bump[1]);
        right.step({},1.,g);
        g.bump[0]=g.bump[1];
        both.step({},1.,g);
        const auto& l=left.wheels[0];
        const auto& r=right.wheels[1];
        check(std::abs(l.lift-r.lift)<1.e-9 && std::abs(l.load-r.load)<1.e-5 &&
              std::abs(left.yawRate+right.yawRate)<1.e-9,"mirror invariance");
        check(std::abs(both.wheels[0].load-both.wheels[1].load)<1.e-6 &&
              std::abs(both.body.lean)<1.e-9,"paired step does not twist the car");
        for(const auto& wheel:left.wheels) {
            check(wheel.load>=0. && wheel.load<30000. && wheel.lift<.08,"bounded vertical motion");
            if(wheel.lift>0.)
                check(wheel.load==0. && wheel.capacity==0. && wheel.scrubWatts==0. &&
                      wheel.longitudinalForce==0. && wheel.lateralForce==0.,"no force across an air gap");
        }
        if(l.lift>0.)++freeTicks;
        else if(freeTicks && l.load>100.)returned=true;
        rise=(std::max)(rise,l.lift);
        peak=(std::max)(peak,l.load);
    }
    std::printf("29 mm stand, %.2f mm maximum lift, %d unloaded samples, %.0f N peak\n",
                rise*1000.,freeTicks,peak);
    check(returned && freeTicks>1 && freeTicks<40 && rise>.005 &&
          peak>6000. && !left.wheels[0].hopping && left.wheels[0].landingPulse==0.,
          "hop, recontact and settlement");
}

double releaseStand(double speed) {
    // A four-post stand drops 30 mm. Distinguish true loss of the
    // total contact patch from merely sharing its load between axles.
    Vehicle car;
    car.speed=speed;
    for(int i=0;i<240;++i)car.step({});
    bool free=false;
    double maximum=0.;
    int landed=0;
    for(int i=0;i<300;++i) {
        GroundForces g;
        if(i<10)g.bump.fill(.030);
        car.step({},1.,g);
        double support=0.;
        for(const auto& w:car.wheels) {
            support+=w.load;
            maximum=(std::max)(maximum,w.lift);
        }
        if(support==0.) {
            check(car.skidLoad==0.,"floor unloaded after drop");
            free=true;
        }
        if(free && support>1000.)++landed;
    }
    check(free && landed>200 && maximum>.001,"full release followed by contact");
    return maximum;
}

Drive approach(int team) {
    Drive d;
    d.reset(1,team);
    d.place(4660.,-5.3,45.);
    // Deliberately cross the left kerb obliquely, holding no steering.
    // This is a repeatable disturbance, not the recommended racing line.
    d.car.yaw-=.22;
    return d;
}

void hairpin(int team) {
    auto d=approach(team);
    DriverFeedback cue;
    double maxLift=0.,height=0.,knock=0.,peak=0.;
    int air=0;
    bool landed=false;
    for(int tick=0;tick<90;++tick) {
        const auto g=contactAt(d.track,d.car);
        height=(std::max)(height,g.forces.bump[0]);
        d.tick({});
        const auto& w=d.car.wheels[0];
        cue.contact(d.car);
        knock=(std::max)(knock,cue.wheelKnock);
        peak=(std::max)(peak,w.load);
        if(w.lift>0.) {
            ++air;
            const auto airborne=contactAt(d.track,d.car);
            const auto lift=w.lift;
            d.car.wheels[0].lift=0.;
            const auto onRoad=contactAt(d.track,d.car);
            d.car.wheels[0].lift=lift;
            check(std::abs(airborne.wheelZ[0]-onRoad.wheelZ[0]-lift)<1.e-8 &&
                airborne.forces.bump==onRoad.forces.bump && airborne.z==onRoad.z,
                "hub rendering follows physical lift without changing terrain");
            maxLift=(std::max)(maxLift,lift);
        } else if(air && w.load>500.)landed=true;
    }
    std::printf("T14 team %d kerb %.1f mm gap %.2f mm airborne %.1f ms peak %.0f N\n",
                team,height*1000.,maxLift*1000.,air*1000.*Vehicle::dt,peak);
    check(height>.025 && maxLift>.0005 && peak>4000. && landed && knock>.01,
        "T14 response and driver cue");
    auto a=approach(team),b=a;
    for(int i=0;i<9;++i)a.advance(1./30.,{});
    for(int i=0;i<36;++i)b.advance(1./120.,{});
    check(a.car.x==b.car.x && a.car.yaw==b.car.yaw &&
        a.car.wheels[0].hubRise==b.car.wheels[0].hubRise,"30/120 Hz replay");
}
}

int main() {
    testStand();
    check(releaseStand(75.)<releaseStand(35.),"aero load limits lift on the stand");
    for(int team=0;team<3;++team)hairpin(team);
}
