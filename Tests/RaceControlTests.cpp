#include "../Source/Shanghai/Sim/RaceControl.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;

void check(bool pass, const char* reason) {
    if (pass) return;
    std::fprintf(stderr,"FAIL: %s\n",reason);
    std::exit(1);
}

void positions(const RaceControl& race) {
    bool occupied[RaceControl::fieldSize+1]={};
    check(race.position>=1 && race.position<=6,"player classification");
    occupied[race.position]=true;
    for (const auto& b:race.bots) {
        check(b.position>=1 && b.position<=6 && !occupied[b.position],"unique race order");
        occupied[b.position]=true;
        check(b.s>=0 && b.s<Circuit::Length && std::abs(b.offset)<=5.01 &&
              b.speed>=0 && b.speed<92,"opponent on track");
    }
}

// End-to-end race check using steering and pedals only. Look farther ahead
// on straights and reduce speed before the first tight corner in view.
DriverInput pilot(const Drive& d) {
    const auto& c=d.car;
    const auto aim=d.track.at(d.road.s+4.+c.speed*.52);
    const double dx=aim.x-c.x, dy=aim.y-c.y;
    const double turn=2.*(dy*std::cos(c.yaw)-dx*std::sin(c.yaw))/(std::max)(dx*dx+dy*dy,1.);
    const double steer=std::atan((c.setup.frontArm+c.setup.rearArm)*turn)/
        (.010+.479/(1.+c.speed*c.speed/360.));
    double desired=57.;
    for (int ahead=0;ahead<=240;ahead+=8) {
        const double s=d.road.s+ahead+c.speed*.24;
        const double angle=d.track.at(s+5.).yaw-d.track.at(s-5.).yaw;
        const double curve=std::abs(std::atan2(std::sin(angle),std::cos(angle)))/10.;
        desired=(std::min)(desired,std::sqrt(8./(std::max)(curve,.001)+ahead*12.));
    }
    const double error=desired-c.speed;
    return {std::clamp(.07+.2*error,0.,1.),std::clamp(-.11*error,0.,.65),std::clamp(steer,-1.,1.)};
}

// Direct SF-24 start, matching the packaged long-run driver's input cadence.
// This run has no UE renderer, no pawn, and no pre-race qualifying session.
void directGridReference() {
    Drive d;d.reset(0,2);
    RaceControl race;race.grid(d);
    for(int i=0;i<900*60 && race.phase!=RacePhase::Finished;++i){
        race.advance(d,1./60.,pilot(d));
        if(i%15==0)positions(race);
    }
    check(race.phase==RacePhase::Finished && race.lap==3,"direct start three laps");
    positions(race);
    int ahead=0;
    for(const auto& b:race.bots){
        check(b.distance>2.*Circuit::Length && b.speed>0.,"all opponents still running or finished");
        check((b.finishTime>0.)==(b.distance>=3.*Circuit::Length),"opponent crossing record");
        if(b.finishTime>0.)++ahead;
        std::printf("GRID car=%d distance_m=%.3f finish_s=%.3f\n",b.color,b.distance,b.finishTime);
    }
    check(race.position==1+ahead,"direct start classification");
    std::printf("GRID place=%d race_s=%.3f\n",race.position,race.elapsed);
}

void green(RaceControl& race,Drive& d) {
    const double start=d.road.s;
    // A qualifying frame at 60 Hz can spend up to three of its four physics
    // ticks in Grid. Check every remaining tick including the actual release.
    int held=0, seen=0;
    while(race.phase==RacePhase::Grid && held<1440) {
        race.advance(d,Vehicle::dt,{1.,0.,0.});
        ++held;
        check(d.road.s==start && d.car.speed==0.,"no rolling before release");
        if (race.lights>0 && race.lights<=5) seen|=1<<(race.lights-1);
    }
    check(held>=1437 && held<=1440 && seen==31,"all five lights shown");
    check(race.phase==RacePhase::Racing && race.lights==0 && race.elapsed==0.,"lights out");
}

void controls() {
    Drive d;
    RaceControl r;
    r.grid(d);
    positions(r);
    check(r.gridPosition==6 && r.position==6 && r.showField(),"unqualified start at back");
    check(std::abs(d.road.s-(Circuit::Length-48.))<.01 && std::abs(d.road.offset-2.55)<.01,
          "P6 aligns with the right grid box");
    for(const auto& b:r.bots)
        check(std::abs(b.distance+8.*b.position)<.01 &&
              std::abs(b.offset-(b.position%2?-2.55:2.55))<.01,"staggered AI grid marks");
    r.qualifyingTime=156.;
    r.grid(d);
    positions(r);
    check(r.gridPosition==3 && r.position==3 && std::abs(d.road.s-(Circuit::Length-24.))<.01,
          "qualifying seeds staggered grid");
    green(r,d);
    r.toggleWeather();
    r.deploySafety();
    for (int i=0;i<1700;++i) {
        r.advance(d,.01,{1.,0.,0.});
        if (i%20==0) positions(r);
        if (i>350) check(d.car.speed<RaceControl::vscLimit+.25,"safety speed control");
    }
    check(r.safetyLeft>.95 && r.safetyLeft<1.05 && r.wetness>.19 && r.wetness<.22,"safety countdown and gradual rain");
    r.toggleWeather();
    for (int i=0;i<300;++i) r.advance(d,.01,{1.,0.,0.});
    check(r.safetyLeft==0. && d.car.speed>26. && r.wetness<.2,"green flag and drying");

    Drive other;
    RaceControl replay;
    replay.grid(other);
    r=RaceControl{};
    r.grid(d);
    r.toggleWeather();
    replay.toggleWeather();
    for (int i=0;i<300;++i) r.advance(d,1./30.,{1.,0.,0.});
    for (int i=0;i<1200;++i) replay.advance(other,1./120.,{1.,0.,0.});
    check(d.wetness>0. && d.wetness==r.wetness && d.wetness==other.wetness &&
          d.road.s==other.road.s && r.elapsed==replay.elapsed && r.position==replay.position,
          "player timing independent of frame rate");
    for (int i=0;i<5;++i) check(r.bots[i].s==replay.bots[i].s,"field independent of frame rate");
}

void invalidQualifyingAndContact() {
    Drive d;
    RaceControl race;
    race.qualify(d);
    d.place(-.1,0.,20.);
    for(int i=0;i<4;++i) race.advance(d,Vehicle::dt,{1.,0.,0.});
    check(d.road.s<1. && race.phase==RacePhase::Qualifying,"rocking at start does not end qualifying");
    race.qualify(d);
    d.run.valid=false;
    for (int i=0;i<300*60 && race.phase==RacePhase::Qualifying;++i)
        race.advance(d,1./60.,pilot(d));
    check(race.phase==RacePhase::Grid && race.qualifyingTime==0. && race.gridPosition==6,
          "invalid qualifying lap sends player to rear");
    green(race,d);
    auto& b=race.bots.back();
    b.distance=-8.*race.gridPosition+4.9;
    b.offset=d.road.offset;
    b.s=Circuit::Length+b.distance;
    d.car.speed=15.;
    race.advance(d,Vehicle::dt,{});
    check(race.contacts==1 && d.car.speed<10. && b.speed>0.,"contact reduces closing speed");
    for(int i=0;i<10;++i)race.advance(d,Vehicle::dt,{});
    check(race.contacts==1,"contact debounce");
}

void weekend() {
    Drive d;
    d.reset(0,2);
    RaceControl race;
    race.qualify(d);
    check(!race.showField() && d.paint==2,"solo qualifying in selected car");
    for (int i=0;i<300*60 && race.phase==RacePhase::Qualifying;++i)
        race.advance(d,1./60.,pilot(d));
    check(race.phase==RacePhase::Grid && race.qualifyingTime>110 && race.qualifyingTime<250,"timed qualifying lap");
    positions(race);
    green(race,d);
    bool sawRain=false, sawDry=false, gotPass=false;
    double maxWet=0.;
    for (int i=0;i<900*60 && race.phase==RacePhase::Racing;++i) {
        race.advance(d,1./60.,pilot(d));
        if (i%15==0) positions(race);
        if (race.wetness>.47) sawRain=true;
        if (sawRain && race.wetness<.01) sawDry=true;
        if (race.bots[2].distance>race.bots[1].distance) gotPass=true;
        maxWet=(std::max)(maxWet,race.wetness);
    }
    check(race.phase==RacePhase::Finished && race.lap==3 && d.run.lap==4,"three timed laps and finish flag");
    check(race.finishTime>350. && race.finishTime<850. && race.finishTime==race.elapsed,"finish clock");
    check(sawRain && sawDry && maxWet<.49,"scheduled weather cycle");
    check(gotPass,"AI can overtake");
    positions(race);
    const double final=race.elapsed, last=d.road.s;
    race.advance(d,.1,{1.,0.,0.});
    check(d.road.s==last && d.car.speed==0. && race.elapsed==final,"finish freezes player and order");
    std::printf("PASS: qualifying %.3f P%d, 3 laps %.3f P%d, %d contacts, VSC, weather and AI passing\n",
                race.qualifyingTime,race.gridPosition,race.finishTime,race.position,race.contacts);
}
}

int main() {
    controls();
    invalidQualifyingAndContact();
    weekend();
    directGridReference();
}
