#include "TrackHistory.h"
#include <cassert>
#include <cstdio>

int main(){
    using namespace shsim;
    Sward dry, wet;
    for(int k=-24;k<24;++k){
        const double x=k*.04;
        dry.press(x,-.07,1.,.04,1.,3200.,0.,.1,.18);
        wet.press(x,-.07,1.,.04,1.,3200.,.89,.71,.18);
    }
    const auto firm=dry.read(-.0625,-.0625,1.), slick=wet.read(-.0625,-.0625,1.);
    assert(slick.lay>.62 && slick.scour>firm.scour && slick.scour<1.);
    assert(wet.read(.1,.44,1.).lay==0. && wet.count()==4);
    const auto lap=wet.read(-.0625,-.0625,100.);
    assert(lap.lay<.004 && lap.scour>.50*slick.scour);
    std::vector<std::uint8_t> buffer(128*128);
    wet.raster(-1,-1,2,1.,buffer.data());
    assert(buffer[63*128+63]>180 && buffer.front()==0 && buffer.back()==0);
    assert(wet.nearby(-1,-1,2) && !wet.nearby(2,0,1));
    Sward clear;
    clear.press(0.,0.,0.,0.,1.,4200.,1.,1.,.18);
    clear.press(0.,0.,0.,.1,0.,4200.,1.,1.,.18);
    clear.press(0.,0.,0.,.1,1.,0.,1.,1.,.18);
    assert(!clear.count());
    TrackHistory h;
    Contact c;
    c.forces.grassCover[2]=1.;
    c.forces.friction[2]=.47;c.forces.rollingLoss[2]=.78;c.forces.wetness=.95;
    c.wheelX[2]=-.063;c.wheelY[2]=-.06;
    auto first=c;h.apply(first);
    Vehicle v; v.speed=29.;
    auto& t=v.wheels[2];t.grassCover=1.;t.waterFilm=.95;t.load=4200.;t.slip=.78;
    h.layGrass(c,v,2);h.layGrass(c,v,2);
    auto second=c;h.apply(second);
    assert(first.forces.friction[2]<.47 && second.forces.friction[2]<first.forces.friction[2]);
    assert(second.forces.friction[1]==c.forces.friction[1] && second.forces.rollingLoss[2]>first.forces.rollingLoss[2]);
    h.disconnect();assert(h.sward.count()>0);
    h.reset();assert(!h.sward.count());
    for(int k=0;k<=Sward::Limit;++k)clear.press(8.*k+1.,1.,k,.12,1.,4000.,.68,.32,.18);
    assert(clear.count()==Sward::Limit && clear.read(1.,1.,300.).lay==0.);
    std::printf("PASS Sward: dry/wet scour %.4f/%.4f, first/repeat friction %.4f/%.4f, %zu tiles\n",
                firm.scour,slick.scour,first.forces.friction[2],second.forces.friction[2],clear.count());
}
