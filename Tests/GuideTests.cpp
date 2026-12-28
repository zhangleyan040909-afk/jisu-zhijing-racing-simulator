#include "../Source/Shanghai/Sim/Guide.h"
#include <cstdio>
#include <cstdlib>

using namespace shsim;
using namespace shsim::guide;

static void check(bool okay,const char* why) {
    if(!okay){std::fprintf(stderr,"Guide: %s\n",why);std::exit(1);}
}

static int firstBrake(const Plan& plan,const Limits& l) {
    for(int s=4131;s<4796;s+=3) {
        const auto g=plan.predict(s,Mode::Full,l).gates.front();
        if(g.cue==Cue::Brake)return int(g.s);
    }
    return 0;
}

static void geometry(const Plan& plan,const Limits& dry) {
    auto wet=dry;
    wet.water=.91;
    for(const auto& state:{dry,wet}) {
        Gate prev{};
        int seen=0;
        for(int s=0;s<5451;s+=3) {
            const auto r=plan.predict(s,Mode::Full,state);
            check(r.visible==Window::count,"full line has a hole");
            const auto g=r.gates.front();
            check(g.target>=3. && g.target<=102.,"target outside a finite drivable range");
            check(std::abs(g.offset)<surfaceAt(g.s).halfWidth-1.4,"overlap of a kerb");
            if(seen++) {
                check(std::abs(prev.offset-g.offset)<1.35,"lateral jump");
                check(std::abs(profile::station(g.s-prev.s)-3.)<1.e-6,"track spacing");
            }
            prev=g;
        }
    }
    for(int i=0;i<16;++i) {
        const auto w=plan.predict(Circuit::TurnS[i]-90.,Mode::Apex,dry);
        bool found=false;
        for(const auto& g:w.gates) {
            check(g.cue==Cue::None || g.cue==Cue::Apex,"apex filter leaked another cue");
            if(g.cue==Cue::Apex && std::abs(g.s-Circuit::TurnS[i])<=4.5)found=true;
        }
        check(found,"missing turn apex");
    }
    const auto seam=plan.predict(-72.,Mode::Full,dry);
    const auto wrapped=plan.predict(5379.,Mode::Full,dry);
    for(int i=0;i<Window::count;++i) {
        const auto g=seam.gates[i],h=wrapped.gates[i];
        check(g.s==h.s && g.offset==h.offset && g.target==h.target,"wrap mismatch");
        if(i>0)check(std::abs(g.offset-seam.gates[i-1].offset)<.4,"seam kink");
    }
    auto slow=dry;
    slow.speed=8.;
    check(plan.predict(3910.,Mode::Corners,slow).visible==0,"cruise markers on back straight");
    check(plan.predict(4560.,Mode::Off,dry).visible==0,"off still drawing");
    check(plan.predict(4640.,Mode::Brake,slow).visible==0,"false braking below turn speed");
    const auto hard=plan.predict(4570.,Mode::Brake,dry);
    check(hard.visible>0 && hard.visible<Window::count,"brake mask never switches");
    for(const auto& g:hard.gates)
        check(g.cue==Cue::None || g.cue==Cue::Brake,"brake mode polluted");
    const auto t2=plan.predict(720.,Mode::Corners,slow);
    check(t2.visible>0,"no T2 to T3 guide");
    check(t2.gates[23].offset>3. && t2.gates[56].offset<-3.,"wrong side through T2/T3");
    check(plan.predict(4550.,Mode::Full,wet).gates.front().offset>
          plan.predict(4550.,Mode::Full,dry).gates.front().offset+.5,"no wet-line displacement");
}

static void dynamic(const Plan& plan,Drive& d) {
    const auto dry=Limits::read(d,false);
    geometry(plan,dry);
    const auto before=d.road;
    const int fresh=firstBrake(plan,dry);
    for(auto& w:d.car.wheels)w.wear=.92;
    const int worn=firstBrake(plan,Limits::read(d,false));
    for(auto& w:d.car.wheels)w.wear=0.;
    d.wetness=.70;
    const int wet=firstBrake(plan,Limits::read(d,false));
    d.wetness=0.;
    d.car.lateralAccel=23.;
    const int turning=firstBrake(plan,Limits::read(d,false));
    d.car.lateralAccel=0.;
    auto less=dry;
    less.speed=54.;
    const int easing=firstBrake(plan,less);
    std::printf("T14 approach m fresh=%d worn=%d wet=%d cornering=%d slower=%d\n",
        fresh,worn,wet,turning,easing);
    check(fresh>4550 && fresh<4740,"fresh braking point outside T14 approach");
    check(worn<fresh-9 && wet<fresh-12 && turning<fresh-3,"no early wet/wear/corner penalty");
    check(easing>fresh+25,"braking point ignores speed");
    const auto safety=plan.predict(4000.,Mode::Full,Limits::read(d,true));
    for(const auto& g:safety.gates)check(g.target<=Vehicle::pitSpeed+.01,"VSC limit");
    check(before.s==d.road.s && before.offset==d.road.offset && d.car.speed==dry.speed,"advice changed car");
    d.car.yaw+=3.14159;
    check(!Plan::aligned(d),"wrong-way line");
    d.car.yaw-=3.14159;
    d.road.offset=-11.;
    check(!Plan::aligned(d),"runoff guidance");
    d.road=before;
    check(Plan::aligned(d),"lost line after rejoining");
}

static void pit(const Plan& plan,Drive& d) {
    d.reset(0);
    d.place(5010.,4.,20.);
    d.run.requestPit();
    const auto entry=plan.predict(5010.,Mode::Corners,Limits::read(d,false));
    for(const auto& g:entry.gates) {
        check(g.cue==Cue::Pit,"missing blue entry");
        if(g.s<5049.)check(g.offset<7.,"early crossover through verge");
        if(g.s>=5160.)check(g.target<=Vehicle::pitSpeed+.01,"pit speed");
        if(g.s>=5205.)check(g.offset>11.,"divider crossed");
    }
    d.place(5268.,14.,12.);
    const auto box=plan.predict(d.road.s,Mode::Full,Limits::read(d,false));
    for(const auto& g:box.gates)if(g.s>Session::boxS || g.s<50.)
        check(g.cue==Cue::None,"guidance directed past assigned stall");
    d.run.requestPit();
    const auto exit=plan.predict(d.road.s,Mode::Full,Limits::read(d,false));
    check(exit.gates.back().cue==Cue::Pit,"missed pit exit");
    d.place(40.,14.,17.);
    const auto merge=plan.predict(d.road.s,Mode::Full,Limits::read(d,false));
    for(const auto& g:merge.gates) {
        if(g.s<126.)check(g.offset>=12.,"merge before divider end");
        if(g.s>=228.)check(g.offset<9.,"merge into end cap");
    }
    d.place(5220.,0.,47.);
    d.run.requestPit();
    check(!Limits::read(d,false).pit,"late pit request crosses wall");
}

static void brakingRig(const Plan& plan) {
    // Compare the predicted warning distance with the actual 240 Hz solver
    // on an unobstructed part of the back straight. No steering or driver
    // reaction delay: this establishes a lower bound, not a lap-time claim.
    Drive d;
    for(int car=0;car<3;++car)for(double wet:{0.,.7})for(double wear:{0.,.92}) {
        d.reset(0,car);
        d.place(4200.,-4.,85.);
        d.running=true;
        d.wetness=wet;
        for(auto& w:d.car.wheels) {
            w.wear=wear;
            w.tyreTemp=w.gasTemp=100.;
            w.pressure=24.;
            w.brakeTemp=490.;
        }
        const int warning=firstBrake(plan,Limits::read(d,false));
        DriverInput input;
        input.steeringSource=SteeringSource::Keys;
        input.brake=1.;
        input.digitalBrake=true;
        for(int i=0;i<2000 && d.car.speed>21.;++i)d.tick(input);
        const double margin=Circuit::TurnS[13]-warning-(d.road.s-4200.);
        check(warning>4200 && d.car.speed<=21. && margin>10. && margin<100.,
              "T14 reference vs full keyboard braking rig");
    }
}

int main() {
    Drive d;
    d.reset(0,2);
    d.place(4510.,-3.,85.);
    for(auto& w:d.car.wheels){w.tyreTemp=100.;w.pressure=24.;w.brakeTemp=490.;}
    const Plan plan(d.track);
    dynamic(plan,d);
    pit(plan,d);
    brakingRig(plan);
    std::puts("Guide OK: dry/wet full loop, 16 apexes, S1 seam, T14 limits, VSC and pit.");
}
