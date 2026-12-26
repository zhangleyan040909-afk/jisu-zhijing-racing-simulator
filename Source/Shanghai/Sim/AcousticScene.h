#pragma once
#include "RaceSound.h"

namespace shsim::sound {
// The mono powertrain stays in the centre. A bounded delay line carries the
// two different wall paths, excluding the engineer's headset feed.
struct AcousticScene {
    struct PassingCar {
        float phase=0.f, pitch=260.f, gain=0.f, pan=0.f;
        float pitchTarget=260.f, gainTarget=0.f, panTarget=0.f;
    };
    std::array<PassingCar,5> field{};
    std::array<float,4096> early{};
    unsigned cursor=0;
    float walls=0.f, wallsTarget=0.f, water=0.f, waterTarget=0.f;
    float cab=0.f, cabTarget=0.f, dull=0.f, grind=0.f, buzz=0.f, hiss=0.f;
    float effects=1.f, voice=1.f, ambience=1.f;
    std::uint32_t rng=0xa129caa3u;

    void venue(double distance,double wet,double scrape,bool cockpit) {
        // Pit exit and hairpin spectator banks return strong early reflections.
        const double pit=(std::min)(distance,5451.-distance);
        const double stand=std::abs(distance-4520.);
        wallsTarget=static_cast<float>(std::clamp((std::max)((310.-pit)/95.,(208.-stand)/73.),0.,1.));
        waterTarget=static_cast<float>(std::clamp(wet,0.,1.));
        grind=static_cast<float>(std::clamp(scrape,0.,1.));
        cabTarget=cockpit ? 1.f:0.f;
    }
    void rival(int i,double ahead,double right,double relativeSpeed,double speed) {
        if(i<0||i>=static_cast<int>(field.size()))return;
        auto& car=field[i];
        const double range=std::sqrt(1.+ahead*ahead+right*right);
        const double closure=-relativeSpeed*ahead/range;
        car.pitchTarget=static_cast<float>((202.+std::fmod(22.*speed+42.*i,305.))*std::clamp(343./(343.-std::clamp(closure,-95.,95.)),.77,1.35));
        car.gainTarget=static_cast<float>(.065*std::clamp((78.-range)/35.,0.,1.)/(1.+range*.19));
        car.panTarget=static_cast<float>(right/range);
    }
    void quietField() { for(auto& car:field)car.gainTarget=0.f; }
    void spread(float input,float speed,float duck,float* pair) {
        walls+=.0004f*(wallsTarget-walls);
        water+=.0005f*(waterTarget-water);
        cab+=.001f*(cabTarget-cab);
        dull+=.22f*(input-dull);
        rng=rng*1664525u+1013904223u;
        const float white=static_cast<float>(rng>>8)/8388608.f-1.f;
        hiss+=.27f*(white-hiss);
        buzz+=.04f*(white-buzz);
        const float v=std::clamp(speed/85.f,0.f,1.f);
        const float spray=water*(.08f+.18f*v)*hiss+grind*v*(.47f*buzz+.052f*white);
        float left=0.f, right=0.f;
        for(auto& c:field){
            if(c.gainTarget==0.f && c.gain<.00002f)continue;
            c.pitch+=.00075f*(c.pitchTarget-c.pitch);
            c.gain+=.0006f*(c.gainTarget-c.gain);
            c.pan+=.001f*(c.panTarget-c.pan);
            Mixer::advance(c.phase,c.pitch);
            const float voiceCar=c.gain*(std::sin(c.phase)+.28f*std::sin(2.f*c.phase+.6f));
            left+=voiceCar*(1.f-.87f*c.pan);
            right+=voiceCar*(1.f+.87f*c.pan);
        }
        const float mono=input+(dull-input)*(.53f*cab);
        const float l=early[(cursor+4096u-2149u)&4095u],r=early[(cursor+4096u-3397u)&4095u];
        early[cursor]=mono+.12f*(l+r)*walls;
        cursor=(cursor+1u)&4095u;
        const float other=ambience*duck*(1.f-.28f*cab);
        pair[0]=effects*(mono+.19f*l*walls)+other*(left+spray+.013f*v*buzz);
        pair[1]=effects*(mono+.17f*r*walls)+other*(right+spray-.013f*v*buzz);
    }
    void render(Mixer& mix,float* stereo,int frames,float rpm,float speed,float gas,float slip) {
        for(int k=0;k<frames;++k) {
            float radio=0.f;
            const float signal=mix.sample(rpm,speed,gas,slip,&radio);
            auto* pair=stereo+k*2;
            spread(signal,mix.speed,mix.duck,pair);
            for(int ch=0;ch<2;++ch)
                pair[ch]=.87f*std::tanh(pair[ch]+voice*radio);
        }
    }
};
} // namespace shsim::sound
