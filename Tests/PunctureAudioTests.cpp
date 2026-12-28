#include "AcousticScene.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim::sound;
void check(bool ok, const char* why) {
    if(ok)return;
    std::fprintf(stderr,"FAIL puncture audio: %s\n",why);
    std::exit(1);
}
void impulse() {
    for(int id=0;id<4;++id) {
        AcousticScene scene;
        scene.ambience=0.f;
        auto& sound=scene.patches[id].failure;
        double near=0.,far=0.;
        float pair[2]{};
        for(int i=0;i<rate/3;++i) {
            if(i%800==0)sound.aim(true,false,.93,0.,1500.,.03,0.,false);
            scene.spread(0.f,0.f,1.f,pair);
            near+=std::abs(pair[id%2]);far+=std::abs(pair[1-id%2]);
        }
        check(near>200. && near>3.*far && sound.bang<.001f,"panned onset only once");
        sound.aim(true,false,.5,0.,0.,0.,0.,true);
        scene.spread(0.f,0.f,1.f,pair);
        check(pair[0]==0.f && pair[1]==0.f,"silence during service and mute");
        sound.aim(true,false,0.,0.,2200.,.04,0.,false);
        check(sound.bang==0.f,"no delayed bang after unmuting");
        sound.aim(false,false,1.,0.,0.,0.,0.,false);
        sound.aim(true,false,1.,0.,0.,0.,0.,false);
        check(sound.bang==1.f,"new tyre can rupture once more");
    }
}
void belt() {
    BreachSound sound;
    sound.aim(true,false,0.,TreadImpacts::turn*11.,1100.,.03,0.,false);
    int strikes=0;
    for(int i=0;i<rate+10;++i) {
        const float old=sound.belt;
        const float wave=sound.tick(16.f,.3f,.2f,.1f);
        check(std::isfinite(wave) && std::abs(wave)<1.f,"finite strike");
        if(old>sound.belt)++strikes;
    }
    check(strikes==11,"one strike per revolution");
    sound.aim(true,false,0.,0.,1200.,.047,0.,false);
    check(sound.grind>0.f && sound.tick(0.f,.7f,.2f,.3f)==0.f,"metal abrasion requires travel");
    sound.aim(true,false,0.,0.,1200.,.047,1.,false);
    check(sound.grind==0.f,"no metal on grass");
    sound.aim(true,false,0.,80.,0.,.047,0.,false);
    check(sound.grind==0.f && sound.level==0.f,"no rim or belt strikes in flight");
    BreachSound slow;
    slow.aim(false,true,.8,0.,0.,0.,0.,false);
    check(slow.tick(0.f,1.f,.0f,.25f)>0.f && slow.bang==0.f,"slow puncture vents without bang");
}
}
int main() {
    impulse();belt();
    std::puts("PASS four directional bursts, slow leak, re-arm, mute, service, abrasion and 11 belt strikes");
}
