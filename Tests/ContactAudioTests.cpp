#include "AcousticScene.h"
#include <cstdio>
#include <cstdlib>
using namespace shsim::sound;
static void verify(bool ok,const char* msg){ if(!ok){std::puts(msg);std::exit(1);} }
int main(){
    // Isolate the two sides of the car. Centre signal, arena and opponent buses off.
    for(int wheel=0;wheel<4;++wheel) {
        AcousticScene s;
        s.ambience=0.f;
        s.wheel(wheel,1.,.38,4400.);
        float p[2]={};
        double near=0.,far=0.;
        for(int j=0;j<rate/3;++j) {
            s.spread(0.f,57.f,1.f,p);
            near+=std::abs(p[wheel%2]);far+=std::abs(p[1-wheel%2]);
        }
        verify(near>100. && near>far*3.,"directional lock");
        s.wheel(wheel,1.,1.,0.);
        for(int j=0;j<rate/2;++j)s.spread(0.f,57.f,1.f,p);
        verify(p[0]==0.f && p[1]==0.f,"airborne wheel");
        std::printf("wheel %d near/far %.2f\n",wheel,near/far);
    }
    auto shear=[](double watts,double use,double load,float wet) {
        AcousticScene s;
        s.ambience=0.f;
        s.water=s.waterTarget=wet;
        s.wheel(2,0.,0.,load,watts,use);
        double energy=0.;
        for(int j=0;j<rate/3;++j) {
            float p[2]={};
            s.spread(0.f,43.f,1.f,p);
            energy+=double(p[0])*p[0];
        }
        return energy;
    };
    const double sliding=shear(11800.,.98,3400.,0.f);
    verify(sliding>.1 && sliding>6.*shear(11800.,.4,3400.,0.f),"contact pressure cue");
    verify(sliding>4.*shear(11800.,.98,3400.,1.f),"rain attenuation");
    verify(shear(11800.,.98,0.,0.f)==0. && shear(0.,1.,3400.,0.f)==0.,"silent unloaded tread");
    std::printf("Patch energy %.4f, wet %.4f, partial %.4f\n",sliding,
        shear(11800.,.98,3400.,1.f),shear(11800.,.4,3400.,0.f));
    AcousticScene wet;
    wet.venue(1300.,1.,0.,false);
    for(int j=0;j<rate/2;++j) {
        float p[2]={};wet.spread(0.f,0.f,1.f,p);
        verify(p[0]==0.f && p[1]==0.f,"stationary spray");
    }
    for(int p=0;p<3;++p) {
        GasPath pipes;
        for(int j=0;j<rate;++j) pipes.tick(p,.24f,1.f,12000.f,.25f,0.f);
        verify(pipes.boost>.98f && pipes.release==0.f,"at load");
        for(int j=0;j<2400;++j) pipes.tick(p,0.f,0.f,8100.f,.15f,0.f);
        verify(pipes.release>.55f,"throttle lift");
        float tail=0.f;
        for(int j=0;j<rate;++j) tail=pipes.tick(p,0.f,0.f,4500.f,0.f,0.f);
        verify(std::abs(tail)<1.e-7f && pipes.release<.0001f,"bounded tail");
    }
    Mixer m;float wave[2*4800];
    m.renderIntroStereo(wave,4800,31.7f,1.f,0.f);
    double peak=0.;
    for(float x:wave)peak=(std::max)(peak,std::abs(double(x)));
    verify(peak>.075 && peak<.33,"wheel coupling sync");
    std::puts("PASS independent slip, lift-off, stationary spray and spline transient");
}
