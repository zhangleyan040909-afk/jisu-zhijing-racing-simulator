#include "../Source/Shanghai/Sim/RaceControl.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool condition,const char* reason) {
    if(condition)return;
    std::fprintf(stderr,"FAIL rival physics: %s\n",reason);
    std::exit(1);
}

void launch(Drive& player,RaceControl& race) {
    race.grid(player);
    for(int frame=0;frame<60;++frame)race.advance(player,.1,{});
    check(race.phase==RacePhase::Racing && race.elapsed==0.,"clean release");
}
void setPose(Rival& b,double s,double speed,double offset=0.) {
    b.s=b.distance=s;
    b.speed=speed;
    b.aim=b.offset=offset;
    b.yawOffset=0.;
}

void gridAndTyres() {
    Drive d;
    RaceControl r;
    for(int paint=0;paint<3;++paint) {
        d.reset(0,paint);
        launch(d,r);
        int teams[3]{};
        ++teams[paint];
        for(const auto& b:r.bots) {
            ++teams[b.team];
            check(b.car.compound==b.color%3 && b.car.wheels[0].wear==0.,"fresh compounds");
            check(b.car.setup.aeroLift==(b.team==0?2.50:b.team==1?2.32:2.72),"constructor setup");
        }
        for(int seats:teams)check(seats==2,"two seats per constructor");
    }
    double maxOffset=0.,minWear=1.,maxRoll=0.,maxTurn=0.;
    int physicalWheels=0;
    for(int tick=0;tick<240*27;++tick) {
        double x[5]{},y[5]{};
        for(const auto& b:r.bots){x[b.color]=b.car.x;y[b.color]=b.car.y;}
        r.advance(d,Vehicle::dt,{});
        for(const auto& b:r.bots) {
            const auto& c=b.car;
            check(b.speed==c.speed && std::isfinite(c.yaw),"single source of speed and yaw");
            const double travel=std::hypot(c.x-x[b.color],c.y-y[b.color]);
            check(travel<=Vehicle::dt*(std::hypot(c.speed,c.lateralSpeed)+.25),"no route snapping");
            maxOffset=(std::max)(maxOffset,std::abs(b.offset));
            maxRoll=(std::max)(maxRoll,std::abs(c.body.lean));
            maxTurn=(std::max)(maxTurn,std::abs(c.roadWheelAngle(0)-c.roadWheelAngle(1)));
        }
    }
    for(const auto& b:r.bots) {
        const auto& c=b.car;
        double sum=c.skidLoad;
        for(int i=0;i<4;++i) {
            const auto& w=c.wheels[i];
            check(w.spinPrimed && w.load>1. && w.angularSpeed>1.,"turning loaded wheel");
            check(w.wear>0. && w.tyreTemp!=72. && w.brakeTemp!=160.,"persistent heat and wear");
            minWear=(std::min)(minWear,w.wear);
            sum+=w.load;
            const auto layer=d.history.sample(b.contact.wheelS[i],b.contact.wheelOffset[i]);
            check(layer.rubber>0.,"shared road deposited by rival tyres");
            ++physicalWheels;
        }
        const auto& g=b.contact.forces;
        const double support=c.setup.mass*(9.81/std::sqrt(1.+g.uphill*g.uphill+g.riseRight*g.riseRight)+g.normalAccel);
        check(std::abs(sum-support-c.downforce)<1.e-6,"suspension load conservation");
        check(b.distance>400.,"driver cleared the first straight");
    }
    check(physicalWheels==20 && maxOffset<5. && maxRoll>.0004 && maxTurn>.0001,"curving controlled field");
    std::printf("%d independent wheels, 27 s max offset %.3f m, max roll %.5f rad, minimum wear %.6f\n",
                physicalWheels,maxOffset,maxRoll,minWear);
}

void surfaceAndSkids() {
    Drive d;
    RaceControl r;
    launch(d,r);
    auto& lead=r.bots.front();
    setPose(lead,4050.,75.);
    lead.car.setup.staticFloor=.018;
    auto high=r;
    high.bots.front().car.setup.staticFloor=.066;
    auto rain=high;
    rain.toggleWeather();rain.wetness=.8;
    auto dryDrive=d,wetDrive=d;
    double peak=0.,energy=0.;
    for(int tick=0;tick<96;++tick) {
        r.advance(d,Vehicle::dt,{});
        high.advance(dryDrive,Vehicle::dt,{});
        rain.advance(wetDrive,Vehicle::dt,{});
        peak=(std::max)(peak,lead.car.skidWatts);
        energy+=lead.car.skidWatts*Vehicle::dt;
        check(high.bots.front().car.skidWatts==0.,"raised rival remains clear");
    }
    const auto& dry=high.bots.front().car;
    const auto& wet=rain.bots.front().car;
    check(energy>100. && peak>1000. && lead.speed<dry.speed-.05,"skid load and deceleration");
    check(wet.wheels[0].waterFilm>.5 && wet.wheels[0].capacity<dry.wheels[0].capacity*.85,
          "wetness changes rival friction budget");
    check(wet.speed<dry.speed-.5,"wet driver adjusts pace");
    std::printf("rival low/high %0.3f/%0.3f m/s, skid %.1f kJ, wet/dry front capacity %.1f/%.1f N\n",
                lead.speed,dry.speed,energy*.001,wet.wheels[0].capacity,dry.wheels[0].capacity);
}

void rotatedContactAndPitWall() {
    Drive d;
    RaceControl r;
    launch(d,r);
    d.place(4090.);
    d.car.yaw+=1.5707963267948966;
    // At right angles the combined projected half-extents are 3.725 m
    // along either road axis, not 5.4 longitudinal and 2.05 lateral.
    setPose(r.bots[0],4094.6,0.);
    r.advance(d,Vehicle::dt,{});
    check(r.contacts==0,"no phantom contact past sideways car");
    setPose(r.bots[0],4090.,0.,3.);
    d.car.speed=10.;
    r.advance(d,Vehicle::dt,{});
    check(r.contacts==1 && d.car.speed<8. && r.bots[0].car.lateralSpeed>2.,
          "nose hits side after spin");

    launch(d,r);
    auto& b=r.bots[0];
    setPose(b,40.,18.,7.30);
    b.car.lateralSpeed=6.;
    r.advance(d,Vehicle::dt,{});
    // Pit divider at 8.65, combined radius 1.34. Without a barrier
    // this step puts the car at 7.325 m with almost all lateral speed.
    check(b.offset<=7.315 && b.offset>7.28 && std::abs(b.car.lateralSpeed)<.2,
          "rival blocked by pit divider");
    const auto road=d.track.project(b.car.x,b.car.y);
    check(b.s==road.s && b.offset==road.offset && b.speed==b.car.speed,
          "wall correction reflected in progress and chassis");
}

void impactAndReplay() {
    Drive d;
    RaceControl r;
    launch(d,r);
    setPose(r.bots[0],4090.,20.);
    setPose(r.bots[1],4084.8,40.);
    r.advance(d,Vehicle::dt,{});
    const auto& a=r.bots[0];
    const auto& b=r.bots[1];
    check(a.speed>29. && b.speed<31. && std::abs(a.speed+b.speed-60.)<.25,"pair impulse");
    check(a.speed==a.car.speed && b.speed==b.car.speed,"contact velocity transfer");
    launch(d,r);
    r.toggleWeather();
    auto slow=r;auto trial=d;
    for(int i=0;i<5*120;++i)r.advance(d,1./120.,{});
    for(int i=0;i<5*30;++i)slow.advance(trial,1./30.,{});
    for(int j=0;j<5;++j) {
        const auto& x=r.bots[j].car;
        const auto& y=slow.bots[j].car;
        check(x.x==y.x && x.y==y.y && x.yaw==y.yaw && x.body.heave==y.body.heave,"body fixed step");
        for(int i=0;i<4;++i) {
            const auto& p=x.wheels[i];const auto& q=y.wheels[i];
            check(p.wear==q.wear && p.tyreTemp==q.tyreTemp && p.rollingAngle==q.rollingAngle &&
                  p.waterFilm==q.waterFilm && p.scrubWatts==q.scrubWatts,"tyre fixed step");
        }
    }
}
}
int main() {
    gridAndTyres();surfaceAndSkids();rotatedContactAndPitWall();impactAndReplay();
    std::puts("PASS: independent rivals, trajectory continuity, shared track, plank drag, wet grip, OBB impact, pit wall and 30/120 replay");
}
