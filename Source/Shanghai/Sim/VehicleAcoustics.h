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
struct TreadImpacts {
    float angle=0.f, step=0.f, level=0.f, dust=0.f, spots=0.f;
    float impulse=0.f, tap=0.f, slow=0.f, sand=0.f, air=0.f;
    bool primed=false;
    static constexpr float turn=6.28318530718f;
    void aim(double roll,double angular,double flatPhase,double flat,double debris,
             double grass,double load) {
        const double contact=std::clamp(load/2600.,0.,1.);
        const double pace=std::clamp(std::abs(angular)/35.,0.,1.);
        level=float(contact*pace*std::clamp(flat,0.,1.));
        dust=float(contact*std::clamp(debris+.28*grass,0.,1.));
        // Integrate at audio rate so an entire revolution between two
        // render frames still emits one strike. Steer slowly onto phase.
        const float target=float(std::fmod(roll-flatPhase,turn));
        if(level<.0001f || !primed) {
            angle=target<0.f?target+turn:target;
            primed=level>=.0001f;
        }
        const float error=std::remainder(target-angle,turn);
        const float omega=float(std::clamp(angular,-550.,550.));
        const float limit=.12f*std::abs(omega);
        step=(omega+std::clamp(14.f*error,-limit,limit))/48000.f;
    }
    float tick(float speed,float noise) {
        if(level+dust+spots+impulse+tap+std::abs(slow)<.00001f)return 0.f;
        angle+=step;
        if(angle>=turn || angle<0.f) {
            angle+=angle<0.f?turn:-turn;
            impulse=level;
        }
        spots+=.0016f*(dust-spots);
        const float pace=std::clamp(speed*.045f,0.f,1.f);
        // Sparse hard impacts settle into a lower-frequency casing knock.
        if(noise>1.f-.0045f*spots*pace)tap=spots;
        tap*=.987f;
        impulse*=.993f;
        slow+=.017f*(impulse-slow);
        air+=.31f*(noise-air);
        sand+=.058f*(air-sand);
        return .19f*(impulse-slow)+.082f*impulse*sand+
               pace*(.094f*tap*(noise-sand)+.055f*spots*(air-sand));
    }
};

// Per-wheel air release and loose casing. Inputs come from the 240 Hz
// wheel solver. Envelopes and belt strikes advance at the 48 kHz mix rate.
struct BreachSound {
    bool active=false,ruptured=false;
    float bang=0.f,phase=0.f,vent=0.f,air=0.f;
    float belt=0.f,step=0.f,pulse=0.f,body=0.f,level=0.f,grind=0.f;
    void aim(bool failed,bool leaking,double reserve,double omega,double load,double crush,
             double softGround,bool silent) {
        if(silent || !(failed || leaking)) {
            if(active)*this=BreachSound{};
            // Keep the edge detector live through mute and service. An old
            // failure must not replay as a fresh rupture on returning.
            ruptured=failed;
            return;
        }
        active=true;
        const float gas=float(std::clamp(reserve,0.,1.));
        if(failed && !ruptured) {
            bang=std::sqrt(gas);
            phase=0.f;
        }
        ruptured=failed;
        vent=(failed?.27f:.039f)*gas;
        const float contact=float(std::clamp(load/950.,0.,1.));
        step=float(std::clamp(std::abs(omega),0.,550.)/48000.);
        level=contact*(1.f-gas)*float(std::clamp(std::abs(omega)/24.,0.,1.));
        // A loaded, collapsed sidewall close to the lower rim gives a
        // metallic rasp. No grinding while airborne or on grass / gravel.
        grind=contact*float(std::clamp((crush-.035)/.008,0.,1.)*
                            std::clamp(1.-softGround,0.,1.));
    }
    float tick(float speed,float noise,float low,float high) {
        if(!active)return 0.f;
        constexpr float turn=6.28318530718f;
        float wave=0.f;
        if(bang>.0001f) {
            phase+=turn*(65.f+130.f*bang)/48000.f;
            if(phase>turn)phase-=turn;
            wave=bang*(.47f*std::sin(phase)+.38f*high+.14f*noise);
            bang*=.99932f;
        }
        air+=.004f*(vent-air);
        wave+=air*(noise-high);
        belt+=step;
        if(belt>=turn) {belt-=turn;pulse=level;}
        pulse*=.995f;
        body+=.012f*(pulse-body);
        const float motion=std::clamp(speed/7.f,0.f,1.f);
        return wave+motion*(.39f*(pulse-body)+.18f*pulse*low+grind*(.115f*(noise-high)+.26f*low));
    }
};

struct ContactPatch {
    TreadImpacts impacts;
    BreachSound failure;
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
        const float contactSound=impacts.tick(speed,grain)+failure.tick(speed,grain,bass,treble);
        if(lock+shoulder+rub<.0001f || speed<=0.f)return contactSound;
        constexpr float circle=6.28318530718f;
        phase+=(circle/48000.f)*(632.f+speed*3.1f+159.f*lock+142.f*bass);
        if(phase>=circle)phase-=circle;
        const float audible=std::clamp(speed*.065f,0.f,1.f);
        const float scuff=shoulder*(.046f*(treble-bass)+.010f*std::sin(phase));
        const float squeal=lock*(.061f*std::sin(phase)+.089f*(grain-treble)+.058f*bass);
        const float shear=rub*(.145f*(resonance-bass)+.065f*(treble-resonance))*(1.f-.74f*lock);
        return contactSound+audible*(1.f-.59f*wet)*(scuff+squeal+shear);
    }
};
} // namespace shsim::sound
