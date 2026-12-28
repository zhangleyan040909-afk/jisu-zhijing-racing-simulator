#include "RaceControl.h"
#include "CasingShape.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
constexpr double dt=Vehicle::dt;
void check(bool pass,const char* why) {
    if(pass)return;
    std::fprintf(stderr,"FAIL tyre failure: %s\n",why);
    std::exit(1);
}

void sealAndMesh() {
    using treadview::CasingShape;
    for(int type=0;type<TyreSpec::count;++type)for(bool front:{true,false}) {
        WheelState w;
        w.load=4000.;
        w.wear=.996;
        check(w.wearPercent()==99 && !w.failed(),"no rounding into a false failure");
        w.wear=.99999999;
        w.heat(0.,1000.,50.,0.,type,dt);
        check(w.failed() && w.wearPercent()==100 && w.pressure<22.,"wear and rupture on the same step");
        w.load=0.;
        for(int i=0;i<240;++i)w.heat(0.,0.,0.,0.,type,dt);
        check(w.pressure<.05,"unloaded wheel still loses gas");
        w.gasTemp=155.;
        w.load=18000.;
        for(int i=0;i<480;++i) {
            w.heat(0.,0.,0.,0.,type,dt);
            w.advanceCasing(dt,front);
        }
        check(w.pressure==0. && w.tyreGrip(type)<.12 && w.deflation()==1.,"no self inflation");
        check(w.rollingDrag(10.,front)>.14*w.load && w.rollingRadius()>=.321 &&
              w.rollingRadius()<.323 && w.radialDeflectionM(front)<=.037,"drag and rigid rim limit");
        const auto shape=CasingShape::fromWheel(w,front);
        check(shape.half>0. && shape.half<shape.reach && shape.reach<shape.radius &&
              shape.support>shape.seam && std::isfinite(shape.derivative),"bounded footprint");
        for(int k=0;k<144;++k) {
            const double a=k*6.283185307179586/144.;
            const auto s=shape.section(std::cos(a),std::sin(a));
            const auto d=shape.displacement(s,CasingShape::profile(36.),1.,0.,36.*std::cos(a));
            check(std::isfinite(d.up+d.forward+d.right),"finite deflated shoulder");
        }
        w.fitTyre();
        check(!w.failed() && !w.leaking() && w.wearPercent()==0 &&
              w.pressure==22. && w.rollingRadius()==WheelState::radius,"fresh set");
    }
    WheelState slow;
    slow.load=4200.;slow.wear=.91;slow.flatSpot=1.;
    for(int i=0;i<720;++i)slow.heat(0.,0.,30.,0.,1,dt);
    check(slow.leaking() && !slow.failed() && slow.pressure<22.,"slow leak after sustained damage");
    for(int i=0;i<240*60;++i)slow.heat(0.,0.,0.,0.,1,dt);
    check(slow.failed() && slow.pressure==0.,"a stopped car cannot seal a puncture");
}

void damagedCar() {
    for(int corner=0;corner<4;++corner) {
        Vehicle v;
        v.wheels[corner].wear=1.;
        v.speed=46.;
        DriverInput input;
        input.throttle=1.;input.boost=input.drs=true;
        v.step(input);
        check(!v.drsOpen && v.ersPower==0. && v.speed>45.,"cut torque without rewriting momentum");
        for(int i=0;i<240;++i)v.step(input);
        const auto& bad=v.wheels[corner];
        const auto& good=v.wheels[corner^1];
        check(bad.pressure<.1 && good.pressure>15. && bad.capacity<good.capacity*.3,"local grip loss");
        check(std::abs(v.body.lean)>.001 && std::abs(v.yaw)>.0001,"broken corner loads the chassis");
        std::printf("failed %d: one second %.2f psi, loss %.1f mm, lean %.4f, yaw %.5f\n",
                    corner,bad.pressure,bad.collapse*1000.,v.body.lean,v.yaw);
        for(int i=0;i<240*18;++i)v.step(input);
        check(v.speed>1. && v.speed<Vehicle::pitSpeed+.1,"limp-home torque map");
    }
}

void persistenceAndPit() {
    Drive d;
    d.reset(1);
    d.car.wheels[2].wear=1.;
    for(int i=0;i<60;++i)d.advance(1./60.,{});
    const auto old=d.car.wheels[2];
    d.recover();
    check(d.run.wear==1. && d.car.wheels[2].reserve==old.reserve && d.car.limpMode(),
          "worst wheel displayed and recovery preserves fault");
    d.reset(2);
    d.place(Session::boxS,Session::boxOffset);
    d.running=true;
    d.car.wheels[1].wear=1.;
    d.run.selected=4;
    while(!d.run.servicing() && d.run.clock<.1)d.tick({});
    check(d.run.servicing(),"held in bay");
    for(int i=1;i<Session::serviceTicks-1;++i)d.tick({});
    check(d.car.limpMode() && d.run.stops==0,"no early repair");
    d.tick({});
    check(!d.car.limpMode() && d.run.stops==1 && d.car.compound==4 && d.run.wear==0.,"service complete");

    d.reset(1);
    d.car.wheels[0].wear=1.;
    Drive copy=d;
    for(int i=0;i<60;++i)d.advance(1./30.,{.65,0.,.1});
    for(int i=0;i<288;++i)copy.advance(1./144.,{.65,0.,.1});
    check(d.car.x==copy.car.x && d.car.yaw==copy.car.yaw &&
          d.car.wheels[0].collapse==copy.car.wheels[0].collapse,"30/144 Hz rupture replay");
}

void lengthAndRivals() {
    Drive d;
    RaceControl r;
    d.wearMultiplier=0.;
    for(const int laps:{3,5,10,14,28,56}) {
        r.lapLimit=laps;
        r.qualify(d);
        check(d.wearRate()==1. && r.lapLimit==laps,"qualifying keeps weekend length");
        r.grid(d);
        check(d.wearRate()==(laps<=5?5.:laps==10?3.:laps==14?2.:1.),"automatic race wear");
    }
    Drive single,fast;
    single.reset(1);
    fast.wearMultiplier=5.;fast.reset(1);
    single.tick({});fast.tick({});
    check(std::abs(fast.car.wheels[0].wear/single.car.wheels[0].wear-5.)<1.e-8,"five times dose");
    d.wearMultiplier=1.;
    r.grid(d);
    for(int frame=0;frame<60;++frame)r.advance(d,.1,{});
    auto& bot=r.bots.front();
    bot.s=bot.distance=4900.;bot.speed=14.;bot.offset=bot.aim=0.;
    bot.car.wheels[0].wear=1.;
    int held=0;
    for(int i=0;i<90*240;++i) {
        r.advance(d,dt,{});
        if(bot.stop==Rival::Stop::Service) {
            ++held;
            check(bot.offset>13.5 && std::abs(bot.s-bot.bay())<4. && bot.speed<.21,"real pit box");
        }
        if(bot.stops && bot.stop==Rival::Stop::None)break;
    }
    check(held==Session::serviceTicks-1 && bot.stops==1 && bot.s>=230. && bot.s<250. &&
        !bot.car.limpMode() && bot.offset<4.,"rival service and exit");
}
}

int main() {
    sealAndMesh();
    damagedCar();
    persistenceAndPit();
    lengthAndRivals();
    std::puts("PASS: independent puncture, persistent damage, four corners, five compounds, visible sag, rival pit and race settings");
}
