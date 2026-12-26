#include "../Source/Shanghai/Sim/AcousticScene.h"
#include <cstdio>
#include <cstdlib>

using namespace shsim::sound;

static void require(bool ok,const char* label) {
    if (!ok) { std::fprintf(stderr,"FAIL: %s\n",label); std::exit(1); }
}
int main() {
    Mixer opening;
    constexpr int block=480;
    std::vector<float> pcm(2*rate*38);
    double maxValue=0.;
    for (int i=0;i<38*rate;i+=block) {
        opening.renderIntroStereo(pcm.data()+2*i,block,float(i)/rate,1.f,.81f);
    }
    for (float sample:pcm) {
        require(std::isfinite(sample),"finite stereo soundtrack");
        maxValue=(std::max)(maxValue,std::abs(double(sample)));
    }
    require(maxValue>.15 && maxValue<.6,"transient headroom");
    auto rms=[&](int ms,int duration,bool side=false) {
        double power=0.;
        for (int i=ms*48;i<(ms+duration)*48;++i) {
            const double a=pcm[2*i],b=pcm[2*i+1];
            power+=side?(a-b)*(a-b):.5*(a*a+b*b);
        }
        return std::sqrt(power/(duration*48));
    };
    const double bay=rms(16500,3000);
    require(rms(1760,60)>rms(1450,60)*2,"seal impact");
    require(rms(6200,400,true)>rms(16500,400,true)*2,"open air to garage stereo width");
    require(rms(8500,110)>bay*2,"garage coupler");
    require(rms(22720,70)>bay*1.8 && rms(23100,400,true)>bay*2,"clasp and directional cloth");
    require(rms(27030,90)>bay*1.6 && rms(27650,90)>bay*1.6,"last step and hand grip");
    require(rms(28840,90)>bay*1.6 && rms(29450,85)>bay*1.8,"seat and belt");
    require(rms(32600,400,true)<rms(19600,400,true)*.25,"visor attenuates external reflections");
    require(rms(31000,340)>bay && rms(34000,200)>bay*2 && rms(36300,800)>bay*2,
            "relay, starter and stable idle");
    std::printf("opening peak %.3f bay %.4f latch %.4f seat %.4f idle %.4f\n",
                maxValue,bay,rms(22720,70),rms(28840,90),rms(36300,800));

    // One game tick can request six consecutive 512-frame blocks. The
    // transient must cross the block boundaries only once.
    Mixer one, split;
    std::array<float,2*3072> a{},b{};
    one.renderIntroStereo(a.data(),3072,29.42f,1,1);
    for(int k=0;k<3072;k+=512)
        split.renderIntroStereo(b.data()+2*k,512,29.42f,1,1);
    require(a==b,"single belt click across queued blocks");
    for(int i=0;i<4;++i) split.renderIntroStereo(b.data(),3072,29.42f,1,1);
    for(float v:b)require(std::abs(v)<.00001f,"stalled transport cannot retrigger buckle");
    split.renderIntroStereo(b.data(),3072,24.7f,1,1);
    for(float v:b)require(std::abs(v)<.00001f,"backward timestamp cannot retrigger foley");
    Mixer replay;
    replay.renderIntroStereo(b.data(),3072,29.42f,1,1);
    require(a==b,"new replay restarts deterministic foley");
    one.renderIntroStereo(a.data(),3072,22.f,1,0);
    for(float v:a)require(v==0.f,"track mute during selection");
    one.profile=2;
    for(int i=0;i<400;++i)one.renderIntroStereo(a.data(),3072,22.f,1,1);
    require(one.introTime==22. && one.lockAge>.45f && one.crank==0.f,"menu waits without replaying latches or starting engine");
    one.renderIntroStereo(a.data(),3072,31.f,0,0);
    for(float v:a)require(v==0.f,"muted power and room");
    one.renderIntroStereo(a.data(),3072,36.f,1,0);
    double energy=0.;
    for(float v:a) energy+=v*v;
    require(energy>1.,"powertrain independent of track gain");

    AcousticScene cockpit;
    cockpit.voice=0.f;
    one.radio(0);
    cockpit.render(one,a.data(),3072,4100,0,0,0);
    require(one.duck==1.f && one.voiceLevel==0.f,"silent headset cannot duck the motor");
    cockpit.voice=1.f;
    one.radio(0);
    cockpit.render(one,a.data(),1536,4100,0,0,0);
    require(one.duck<.4f && one.voiceLevel>.02f && one.voiceLevel<=1.f,"active radio and HUD envelope");
    for (int i=0;i<16;++i)cockpit.render(one,a.data(),3072,4100,0,0,0);
    require(one.duck>.98f && one.voiceLevel<.001f,"duck and envelope release");
    std::puts("PASS: stereo opening, synchronized foley, controls and headset activity");
}
