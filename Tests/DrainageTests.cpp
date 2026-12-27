#include "Controls.h"
#include "Drive.h"
#include <cstdio>
#include <cstdlib>
using namespace shsim;

static void check(bool valid,const char* text){
    if(!valid){std::fprintf(stderr,"FAIL drainage: %s\n",text);std::exit(1);}
}
static paving::Drainage field(double s,double d){
    const auto b=surfaceAt(s,d);
    return paving::drainage(d,b,paving::sample(s,d,b.halfWidth,0.),paving::ripple(s,d));
}
static double keyTurn(int car,double wet,int frames) {
    Drive d;
    d.reset(0,car);d.place(3840.,0.,65.);
    d.wetness=wet;d.running=true;
    for(int i=0;i<frames;++i)d.tick(combineInput({0.,0.,1.},{},{}));
    return d.car.steering*57.295779513;
}
int main(){
    int n=0;
    for(int station=0;station<5451;++station){
        for(double d:{-8.,-6.,-4.,0.,4.,6.,8.,14.}){
            const auto road=field(station,d),wrap=field(station-5451,d);
            check(road.wet(0.)==0. && road.wet(1.)==1.,"film limits");
            check(road.bias==wrap.bias && road.debris==wrap.debris,"closed lap");
            check(road.debris>=0. && road.debris<=1.,"rubber coverage");
            for(int i=0;i<10;i++)check(road.wet(.1*i)<road.wet(.1*(i+1)),"monotone film");
            if(d>12.)check(!road.debris && !road.bias,"pit lane clear");
            ++n;
        }
    }
    check(field(72.,0.).wet(.6)>field(129.,0.).wet(.6)+.1,"settlement and raised areas");
    check(field(560.,-5.).debris>.3 && !field(560.,5.).debris,"clean inside");
    check(field(560.,-5.).wet(.55)+.06<field(560.,5.).wet(.55),"crossfall drainage");
    // Reconstruct the GPU field in the middle of the wide T1 shoulder.
    // Quantise the three linear vertex channels as the UE mesh does.
    {
        const double s=561.,lane=-5.;
        const auto bed=surfaceAt(s,lane);
        const double line=bed.halfWidth*paving::lineFraction(s);
        const double l=-bed.halfWidth+.17,r=line-1.6,t=(lane-l)/(r-l);
        auto enc=[](double v){return std::round(v*255.)/255.;};
        auto hold=[&](double d){
            return enc(.5+.5*paving::retentionBase(surfaceAt(s,d),paving::ripple(s,d)));
        };
        const auto exact=field(s,lane);
        const double bank=(enc(.5+6.*bed.bank)-.5)/6.;
        const double half=6.9+enc((bed.halfWidth-6.9)*.7)/.7;
        constexpr double cycle=5451./90.;
        const double phase=(std::fmod(s,cycle)/cycle+std::floor(s/cycle))*6.28318530718/90.;
        const double repair=.5+.32*std::sin(phase*49.+.26*lane)+.18*std::cos(phase*117.-.12*lane);
        const double pad=paving::smooth((half-std::abs(lane))/.78);
        const double debris=paving::smooth((std::abs(lane-line)-2.05)/1.2)*pad
            *paving::smooth((lane*bank-.012)/.064)*paving::smooth((std::abs(bank)-.012)/.029)*(.55+.45*repair);
        const double bias=pad*(2.*((1.-t)*hold(l)+t*hold(r))-1.
            +.23*std::clamp(-lane*bank/.245,-1.,1.)+.115*(repair-.5));
        check(t>0. && t<1. && std::abs(debris-exact.debris)<.015 &&
              std::abs(bias-exact.bias)<.016,"interior of wide shoulder");
        std::printf("T1 projection at 561m debris %.4f vs %.4f, bias %.4f vs %.4f\n",
                    exact.debris,debris,exact.bias,bias);
    }
    Drive d;
    d.reset(); d.place(560.,0.,43.);
    const auto g=contactAt(d.track,d.car,.55).forces;
    check(g.film(0)<g.film(1) && g.film(2)<g.film(3),"per-contact film");
    Vehicle ref=d.car;
    // Keep the axle mean fixed: on this uphill section both sides can
    // be drier than the global rain setting while still differing laterally.
    GroundForces even=g;
    even.filmCorrection[0]=even.filmCorrection[1]=.5*(g.film(0)+g.film(1))-g.wetness;
    ref.step({},1.,even);d.car.step({},1.,g);
    check(d.car.wheels[0].capacity>ref.wheels[0].capacity &&
          d.car.wheels[1].capacity<ref.wheels[1].capacity,"independent capacity");
    std::printf("PASS %d surface cells, T1 film FL FR RL RR %.4f %.4f %.4f %.4f\n",
                 n,g.film(0),g.film(1),g.film(2),g.film(3));
    for(int i=0;i<3;i++){
        double dry=keyTurn(i,0.,24),wet=keyTurn(i,.7,24);
        check(wet>0. && dry>wet && dry<.14,"tap progression");
        check(keyTurn(i,.7,96)>wet*5.,"hold authority");
        std::printf("65 m/s car %d keyboard 100ms dry %.5f wet %.5f deg\n",i,dry,wet);
    }
}
