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
    std::array<ContactPatch,4> patches{};
    float wake=0.f;
    void wheel(int id,double brake,double slip,double load,double work=0.,double use=0.) {
        if(id>=0&&id<4) patches[id].aim(brake,slip,load,work,use);
    }
    std::array<float,8192> early{};
    // First return from each wall in PCM frames. Interpolate the fractional
    // delay to avoid clicks or a pitch staircase while moving across the road.
    struct ReturnPath {
        float tap=0.f,target=0.f,level=.15f,levelTarget=.15f,low=0.f;
        void aim(double metres,float reflectivity) {
            const double d=std::clamp(metres,1.1,28.);
            target=static_cast<float>(2.*d*rate/343.);
            levelTarget=reflectivity*float(10./(d+5.));
            if(tap==0.f){tap=target;level=levelTarget;}
        }
        float reflect(const std::array<float,8192>& line,unsigned pos) {
            tap+=std::clamp((target-tap)*.0013f,-.11f,.11f);
            level+=(levelTarget-level)*.0009f;
            const unsigned whole=static_cast<unsigned>(tap);
            const float a=line[(pos-whole)&8191u],b=line[(pos-whole-1u)&8191u];
            const float sample=a+(b-a)*(tap-float(whole));
            low+=(sample-low)*.31f;
            return level*(sample*.31f+low*.69f);
        }
    };
    ReturnPath toLeft,toRight;
    float cabinBass=0.f,bodyRoll=0.f;
    unsigned cursor=0;
    float walls=0.f, wallsTarget=0.f, water=0.f, waterTarget=0.f;
    float cab=0.f, cabTarget=0.f, dull=0.f, grind=0.f, buzz=0.f, hiss=0.f;
    float skidEnvelope=0.f, skidFront=.5f;
    float effects=1.f, voice=1.f, ambience=1.f;
    std::uint32_t rng=0xa129caa3u;

    void venue(double distance,double wet,double scrape,bool cockpit,double lateral=0.) {
        // Pit exit and hairpin spectator banks return strong early reflections.
        const double pit=(std::min)(distance,5451.-distance);
        const double stand=std::abs(distance-4520.);
        wallsTarget=static_cast<float>(std::clamp((std::max)((310.-pit)/95.,(208.-stand)/73.),0.,1.));
        // Signed offset is positive towards the pits. Use the pit divider
        // as the left reflector while driving in the lane behind it.
        const bool lane=pit<275. && lateral>8.25;
        const double wide=stand<220.?19.:13.;
        toLeft.aim(lane?lateral-8.1:wide+lateral,lane?.142f:.209f);
        toRight.aim(lane?19.-lateral:(stand<220.?19.:8.1)-lateral,.178f);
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
        // Water from the tyres vanishes at a stop. Both contact pairs
        // have an independent noise field and a small near-ear bias.
        skidEnvelope+=(grind-skidEnvelope)*(grind>skidEnvelope?.0065f:.00082f);
        const float scrape=skidEnvelope*std::clamp(v*3.f,0.f,1.f)*
            ((.42f-.13f*skidFront)*buzz+.137f*(hiss-buzz)+(.019f+.045f*skidFront)*(white-hiss));
        const float spray=water*(.075f*std::clamp(v*6.f,0.f,1.f)+.18f*v)*hiss+scrape;
        rng=rng*1664525u+1013904223u;
        const float grain=static_cast<float>(rng>>8)/8388608.f-1.f;
        wake+=.193f*(grain-wake);
        const float lhs=patches[0].tick(speed,water,white)+.73f*patches[2].tick(speed,water,grain);
        const float rhs=patches[1].tick(speed,water,grain)+.73f*patches[3].tick(speed,water,white);
        const float shadow=.28f+.14f*cab;
        const float patchGain=duck*(1.f-.32f*cab);
        const float mist=.066f*v*water*(wake-hiss);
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
        // The helmet attenuates treble. The band between the two low-pass
        // poles preserves the engine's lower orders inside the monocoque.
        cabinBass+=.056f*(input-cabinBass);
        bodyRoll+=.017f*(cabinBass-bodyRoll);
        const float mono=input+cab*((dull-input)*.68f+.29f*(cabinBass-bodyRoll));
        const float l=toLeft.reflect(early,cursor),r=toRight.reflect(early,cursor);
        early[cursor]=mono+.26f*(l+r)*walls;
        cursor=(cursor+1u)&8191u;
        const float returnMix=walls*(1.f-.47f*cab);
        const float other=ambience*duck*(1.f-.28f*cab);
        pair[0]=effects*(mono+l*returnMix+patchGain*(lhs+shadow*rhs))+other*(left+spray+.013f*v*buzz-mist);
        pair[1]=effects*(mono+r*returnMix+patchGain*(rhs+shadow*lhs))+other*(right+spray-.013f*v*buzz+mist);
    }
    void render(Mixer& mix,float* stereo,int frames,float rpm,float speed,float gas,float slip) {
        for(int k=0;k<frames;++k) {
            float radio=0.f;
            // The stationary driver has far less masking noise than a car
            // on the straight. Smooth vehicle state sets the headset trim.
            const float load=std::clamp((mix.engineRpm-4500.f)/6500.f+mix.speed/75.f,0.f,1.f);
            const float signal=mix.sample(rpm,speed,gas,slip,&radio,voice*(.50f+.50f*load));
            auto* pair=stereo+k*2;
            spread(signal,mix.speed,mix.duck,pair);
            for(int ch=0;ch<2;++ch)
                pair[ch]=.87f*std::tanh(pair[ch]+radio);
        }
    }
};
} // namespace shsim::sound
