#include "Drive.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace shsim;
namespace {
void check(bool value,const char* message) {
    if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}
WheelState tyre() {
    WheelState w;w.gravelCover=1.;w.load=3200.;w.slipRatio=-.11;return w;
}
void bedTest() {
    auto w=tyre();GravelBed bed;
    bed.press(4734.,-16.,0.,w,0);
    bed.press(4734.,-12.,.25,w,0);
    bed.press(4734.,16.,.25,w,0);
    w.load=0.;bed.press(4734.,-16.,.25,w,0);
    check(!bed.activeTiles(),"rest, unloaded or hard surface cannot rut");
    w=tyre();
    for(double s=4731.;s<4737.;s+=.0625)bed.press(s,-16.,.0625,w,0);
    const auto centre=bed.sample(4734.,-16.);
    const auto edge=bed.sample(4734.,-16.3);
    check(centre.depth>.003 && centre.packing>.22 && centre.ridge==0.,"compressed furrow");
    check(edge.ridge>.0005 && edge.depth==0.,"material moves outwards");
    check(bed.sample(4734.,16.).packing==0. && bed.sample(4734.,-14.1).depth==0.,"bed locality");
    check(std::abs(bed.sample(4734.-1.e-6,-16.).depth-bed.sample(4734.+1.e-6,-16.).depth)<1.e-6,"tile seam");
    check(bed.revision(4731,-1)>0 && bed.revision(4734,-1)>0,"tile revisions");
    for(int i=0;i<60;++i)bed.press(4734.,-16.,.25,w,0);
    const auto worn=bed.sample(4734.,-16.);
    check(worn.packing>.98 && worn.depth<=.018001 && worn.depth>centre.depth,"bounded compaction");
    check(bed.sample(4734.,-16.3).ridge<=.016001,"bounded berm");
    Contact before;before.wheelS[0]=4734.;before.wheelOffset[0]=-16.;
    before.forces.gravelCover[0]=1.;before.forces.rollingLoss[0]=1.08;before.forces.resistance=.27;
    auto after=before;
    bed.apply(after);
    check(after.forces.rollingLoss[0]<1. && after.forces.gravelYield[0]<-.08 &&
       after.forces.friction[0]>1. && after.forces.rollingLoss[1]==0.,"lower loss, firmer wheel");
    std::printf("First-pass rut %.2f mm, shoulder %.2f mm; saturated depth %.2f mm, local drag scale %.4f\n",
         centre.depth*1000.,edge.ridge*1000.,worn.depth*1000.,1.+after.forces.gravelYield[0]);
}
struct Trace {
    double speed=0.,depth=0.,packing=0.,stoneX=0.;
    std::uint64_t emitted=0,ground=0,body=0;
};
Trace simulate(int fps,int setup,int passes) {
    Drive d;d.reset(0,setup);
    for(int pass=0;pass<passes;++pass){
        d.place(4727.,-15.13,27.);d.running=true;
        const auto prior=d.history.fragments.emitted;
        DriverInput demand{}; // Coast to isolate the change in loose-material drag.
        for(int frame=0;frame<fps;++frame)d.advance(1./fps,demand);
        const auto& f=d.history.fragments;
        check(f.emitted>prior,"active stones");
        if(pass==0)check(f.groundHits>0,"ground collisions");
        check(f.grains.size()<=GravelFlight::capacity,"bounded population");
    }
    auto& g=d.history.gravel;auto& f=d.history.fragments;
    const auto patch=g.sample(4735.,-15.94);
    check(g.activeTiles()>=4 && patch.packing>.18,"live T14 wheel path");
    double moment=0.;
    for(auto& p:f.grains)if(p.age<p.life){
        check(std::isfinite(p.x+p.y+p.z+p.vx+p.vy+p.vz) && p.radius>0.,"finite particles");
        check(p.z>=surfaceAt(p.s,p.d).z-.03,"stone above bed");
        moment+=p.x+.37*p.y+.11*p.z;
    }
    Trace t{d.car.speed,patch.depth,patch.packing,moment,f.emitted,f.groundHits,f.bodyHits};
    d.recover();
    check(g.sample(4735.,-15.94).depth==patch.depth && f.grains.empty(),"recover keeps packed bed and discards transient particles");
    d.reset();
    check(!g.activeTiles() && !f.emitted,"restart clears bed");
    return t;
}
void settlingTest(){
    // Watch individual physics steps, not only the last sample of a 60 Hz
    // frame. A period-two load oscillation looks like a missing right tyre.
    for(double offset:{-15.13,-15.55,-14.05}){
        Drive d;d.reset(0,0);d.place(4727.,offset,27.);d.running=true;
        DriverInput demand{0.,.16,0.};demand.axisBrake=true;
        int loaded[2]{},both=0;
        for(int i=0;i<144;++i){
            d.advance(1./240.,demand);
            const auto& e=d.history.event(d.history.serial);
            if(e.tyre[0].stones>.01)++loaded[0];
            if(e.tyre[1].stones>.01)++loaded[1];
            if(i%4==3 && e.tyre[0].stones>.01 && e.tyre[1].stones>.01)++both;
        }
        std::printf("Gravel %.2f m: left %d right %d of 144 steps, both %d of 36 frames\n",
                    offset,loaded[0],loaded[1],both);
        check(loaded[0]>128,"left front maintains contact through raked gravel");
        if(offset< -15.)check(loaded[1]>128 && both>=32,"stable two-wheel contact");
        else check(!loaded[1] && !both,"no stones on paved side");
    }
}
void flightTest() {
    Circuit track;GravelBed bed;GravelFlight f;Vehicle car;
    Contact c;
    const auto line=track.at(4765.);
    const double dx=std::cos(line.yaw),dy=std::sin(line.yaw);
    auto& p=f.grains.emplace_back();p.s=line.station;p.radius=.012;p.life=1.;
    p.x=line.x+dy*18.987;p.y=line.y-dx*18.987;
    p.z=surfaceAt(p.s,-18.987).z+.7;p.vx=dy*5.;p.vy=-dx*5.;
    f.advance(track,bed,c,car,0.,0.,0.,false);
    check(f.wallHits==1 && p.vy*dx-p.vx*dy>0.,"outward flight reflects from wall");
    p.x=line.x;p.y=line.y;p.z=surfaceAt(p.s).z+.013;p.vz=-2.;
    f.advance(track,bed,c,car,0.,0.,0.,false);
    check(f.groundHits==1 && p.vz>0. && p.vz<1.4,"dissipative asphalt impact");
    c.z=surfaceAt(p.s).z;
    p.x=line.x;p.y=line.y;p.z=c.z+car.setup.staticFloor-p.radius;p.vz=2.;
    f.advance(track,bed,c,car,line.x,line.y,line.yaw,true);
    check(f.bodyHits==1 && p.vz<0. && f.impact>0.,"floor deflection");
}
}
int main(){
    bedTest();flightTest();settlingTest();
    for(int car=0;car<3;++car){
        const auto first=simulate(60,car,1),again=simulate(60,car,3);
        std::printf("T14 car %d: 1s speed %.4f -> %.4f m/s, depth %.2f -> %.2f mm, first emitted %llu ground %llu body %llu\n",
            car,first.speed,again.speed,1000.*first.depth,1000.*again.depth,
            static_cast<unsigned long long>(first.emitted),static_cast<unsigned long long>(first.ground),
            static_cast<unsigned long long>(first.body));
        check(again.depth>first.depth && again.packing>first.packing && again.speed>first.speed,"repeated path");
        for(int fps:{30,120}){
            const auto t=simulate(fps,car,1);
            check(first.speed==t.speed && first.depth==t.depth && first.emitted==t.emitted &&
                first.ground==t.ground && first.body==t.body && first.stoneX==t.stoneX,"fixed-rate replay");
        }
    }
    std::puts("PASS gravel bed revisions, wheel yield, rebound and fixed-rate spray");
}
