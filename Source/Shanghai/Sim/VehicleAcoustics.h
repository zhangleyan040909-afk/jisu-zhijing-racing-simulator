#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace shsim::sound {
// Tuned by ear at 48 kHz. Two paths through the exhaust collector, with
// damping on the return. The delay constants are creative approximations,
// not measured lengths or sampled recordings of the three cars.
struct GasPath {
    std::array<float,256> bore{};
    unsigned write=0;
    float low=0.f, boost=0.f, release=0.f, valve=0.f, intake=0.f;
    float tick(int profile,float fire,float throttle,float rpm,float noise,float cut) {
        struct Tuning {unsigned shortTap,longTap;float damping,wet,fill;};
        constexpr Tuning palette[]={{73,147,.26f,.19f,.00016f},
            {91,186,.17f,.25f,.00021f},{61,113,.36f,.23f,.00012f}};
        const auto& spec=palette[std::clamp(profile,0,2)];
        const float primary=bore[(write-spec.shortTap)&255u];
        const float collector=bore[(write-spec.longTap)&255u];
        low+=spec.damping*(collector-low);
        bore[write]=fire+.31f*low-.16f*primary;
        write=(write+1u)&255u;
        const float demand=throttle*std::clamp((rpm-3800.f)/7400.f,0.f,1.f);
        boost+=(demand-boost)*(demand>boost?spec.fill:.00010f);
        const float differential=std::clamp(boost-demand-.15f,0.f,1.f);
        release+=(differential-release)*(differential>release?.002f:.0004f);
        intake+=.32f*(noise-intake);
        valve+=.026f*(intake-valve);
        // Simulate the short dump on throttle lift. No new oscillator
        // or restart at gear changes, and a soft cut while torque returns.
        const float vent=release*((intake-valve)*.082f+.018f*noise);
        return fire+spec.wet*(primary-.64f*low-.33f*fire)+vent*(1.f-.66f*cut);
    }
};

// Two tyres on each side. They use one noise source per side with separate
// shoulder rub / wheel-lock bands, preserving continuity through silence.
struct ContactPatch {
    float lock=0.f,shoulder=0.f,lockTarget=0.f,shoulderTarget=0.f;
    float bass=0.f,treble=0.f,phase=0.f;
    float rub=0.f,rubTarget=0.f,resonance=0.f;
    void aim(double brake,double slip,double load,double work=0.,double use=0.) {
        // Scrub power sets noise energy. Bring the casing resonance up as
        // the patch nears its force ceiling, before a fully locked squeal.
        const double edge=std::clamp((use-.46)/.49,0.,1.);
        const double watts=std::clamp((work-95.)/15600.,0.,1.);
        rubTarget=load>0. ? float(std::sqrt(watts)*(.22+.78*edge*edge*(3.-2.*edge))) : 0.f;
        const double contact=std::clamp(load/3900.,0.,1.);
        lockTarget=float(contact*std::clamp(brake,0.,1.));
        shoulderTarget=float(contact*std::clamp((slip-.14)*1.26,0.,1.));
    }
    float tick(float speed,float wet,float grain) {
        lock+=(lockTarget-lock)*(lockTarget>lock?.0019f:.00054f);
        shoulder+=.00074f*(shoulderTarget-shoulder);
        bass+=.046f*(grain-bass);
        treble+=.37f*(grain-treble);
        rub+=(rubTarget-rub)*(rubTarget>rub?.00173f:.00062f);
        resonance+=.115f*(treble-resonance);
        if(lock+shoulder+rub<.0001f || speed<=0.f)return 0.f;
        constexpr float circle=6.28318530718f;
        phase+=(circle/48000.f)*(632.f+speed*3.1f+159.f*lock+142.f*bass);
        if(phase>=circle)phase-=circle;
        const float audible=std::clamp(speed*.065f,0.f,1.f);
        const float scuff=shoulder*(.046f*(treble-bass)+.010f*std::sin(phase));
        const float squeal=lock*(.061f*std::sin(phase)+.089f*(grain-treble)+.058f*bass);
        const float shear=rub*(.145f*(resonance-bass)+.065f*(treble-resonance))*(1.f-.74f*lock);
        return audible*(1.f-.59f*wet)*(scuff+squeal+shear);
    }
};
} // namespace shsim::sound
