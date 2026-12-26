#include "../Source/Shanghai/Sim/AcousticScene.h"
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <vector>
using namespace shsim::sound;
static void require(bool ok,const char* label) {
    if(!ok){std::fprintf(stderr,"FAIL %s\n",label);std::exit(1);}
}
int main() {
    constexpr int frames=rate;
    std::vector<float> audio[3];
    for(int id=0;id<3;++id) {
        Mixer mix; AcousticScene room; mix.profile=id;
        room.venue(10.,.37,.12,false);
        auto& pcm=audio[id];pcm.resize(2*frames);
        mix.setGear(5);
        room.rival(1,2.,4.,9.,56.);
        room.render(mix,pcm.data(),frames/2,11200.f,52.f,.93f,.1f);
        mix.setGear(3);
        room.render(mix,pcm.data()+frames,frames/2,9200.f,37.f,.11f,.41f);
        double power=0., width=0., peak=0.;
        for(int i=0;i<frames;++i) {
            double a=pcm[i*2], b=pcm[i*2+1];
            require(std::isfinite(a+b) && std::abs(a)<=.88 && std::abs(b)<=.88,"bounded stereo");
            width+=(a-b)*(a-b); power+=a*a+b*b; peak=(std::max)(peak,std::abs(a));
        }
        require(width>1. && power>45.,"stereo energy");
        std::printf("mix %d stereo RMS %.4f peak %.3f\n",id,std::sqrt(power/(2.*frames)),peak);
    }
    for(int i=0;i<3;++i){
        double delta=0.;
        for(int j=0;j<2*frames;++j)delta+=std::abs(audio[i][j]-audio[(i+1)%3][j]);
        require(delta/(2*frames)>.004,"separate vehicle timbres");
    }
    Mixer a,b;
    AcousticScene left,right;
    left.effects=right.effects=0.f;
    left.rival(0,0.,-3.,0.,49.);
    right.rival(0,0.,3.,0.,49.);
    left.render(a,audio[0].data(),frames,0,0,0,0);
    right.render(b,audio[1].data(),frames,0,0,0,0);
    double near=0., far=0.;
    for(int i=0;i<frames;++i) {
        require(audio[0][2*i]==audio[1][2*i+1],"opponent mirror");
        near+=std::abs(audio[0][2*i]);far+=std::abs(audio[0][2*i+1]);
    }
    require(near>far*3,"side separation");
    left.ambience=0.f;left.voice=0.f;a.radio(3);
    left.render(a,audio[0].data(),frames,10000,40,.7f,.1f);
    for(float v:audio[0])require(v==0.f,"all buses muted");
    a.radio(3);left.voice=1.f;
    left.render(a,audio[0].data(),frames,10000,40,.7f,.1f);
    require(audio[0][88]==audio[0][89] && std::abs(audio[0][88])>.0001f,"centred isolated radio");
    // A centreline impulse reaches the pit divider before the grandstand.
    // Move 3 m left and the order reverses. The headset stays isolated.
    for (double offset : {0.,-3.,13.}) {
        AcousticScene wall;
        wall.venue(5.,0.,0.,false,offset);
        wall.walls=1.f;
        int onset[2]={-1,-1};
        float pair[2];
        for(int j=0;j<6500;++j){
            wall.spread(j==0?1.f:0.f,0.f,1.f,pair);
            for(int k=0;k<2;++k)if(j>0 && onset[k]==-1 && std::abs(pair[k])>.0001f)onset[k]=j;
        }
        const double d[2]={offset>8.?offset-8.1:13.+offset,offset>8.?19.-offset:8.1-offset};
        for(int k=0;k<2;++k) require(std::abs(onset[k]-d[k]*2.*rate/343.)<1.1,"wall impulse time of flight");
        std::printf("wall return lateral %.1f sample L %d R %d\n",offset,onset[0],onset[1]);
    }
    std::puts("PASS: three exhaust profiles, stereo reflections, directional opponents, isolated radio");
}
