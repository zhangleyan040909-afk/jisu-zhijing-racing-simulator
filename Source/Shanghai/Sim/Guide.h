#pragma once
#include "Drive.h"
#include <array>
#include <vector>

// Driver reference only. No mutable access to control inputs, timing or car state.
// Calibrated for this game's three cars and authored Shanghai alignment.
namespace shsim::guide {
enum class Mode { Off, Corners, Full, Brake, Apex };
enum class Cue { None, Clear, Lift, Brake, Pit, Apex };

struct Limits {
    double mu, brake, lift, drag, water, speed, reserve;
    int compound;
    bool vsc, pit, exit;
    static Limits read(const Drive& d,bool safety) {
        const auto& cfg=d.car.setup;
        double sum=0.,weakest=2.,brakes=0.,loads=0.;
        for(const auto& wheel:d.car.wheels) {
            const double g=wheel.tyreGrip(d.car.compound);
            sum+=g;
            weakest=(std::min)(weakest,g);
            brakes+=wheel.brakeEfficiency();
            loads+=wheel.load;
        }
        // Anchor on the weaker tyre as well as the axle average. Reduce the
        // margin during live cornering and when unloaded over a crest.
        const double v=d.car.speed;
        const double demand=std::abs(d.car.lateralAccel)/(cfg.peakMu*(9.81+cfg.aeroLift*v*v/cfg.mass));
        const double ratio=loads/(9.81*cfg.mass+cfg.aeroLift*v*v);
        const double margin=1.-.15*std::clamp(demand,0.,1.)-.10*std::clamp(1.-ratio,0.,1.);
        const double s=d.road.s;
        // Once committed on either side of the divider never cross through it.
        const bool enter=d.run.requested && s>4300. && s<5205.;
        const bool lane=d.lane() && (s>=5050. || s<231.);
        return {cfg.peakMu*(.15*sum+.40*weakest), cfg.maxBrakeForce*.25*brakes/cfg.mass,
            cfg.aeroLift/cfg.mass,cfg.aeroDrag/cfg.mass,d.wetness,v,margin,d.car.compound,
            safety, enter||lane,lane && (!d.run.requested || s>Session::boxS+4. || s<231.)};
    }
};

struct Gate {
    double s,offset,target;
    Cue cue;
};

struct Window {
    static constexpr int count=72;
    std::array<Gate,count> gates{};
    int visible=0;
};

class Plan {
    static constexpr int count=1817;
    static constexpr double step=Circuit::Length/count;
    // 216 m visible plus 552 m for braking even in poor weather.
    static constexpr int horizon=256;
    struct Node {
        double dry,wet,curveDry,curveWet,grade,bank,waterBias,repair;
        bool apex,corner;
    };
    std::vector<Node> nodes;
    static int wrap(int i) { return (i+count)%count; }
    static double mix(double a,double b,double f) { return a+(b-a)*f; }
    double curvature(const Circuit& track,int idx,bool rain) const {
        auto point=[&](int j) {
            const int k=wrap(j);
            auto p=track.at(step*k);
            const double right=rain?nodes[k].wet:nodes[k].dry;
            p.x-=std::sin(p.yaw)*right;
            p.y+=std::cos(p.yaw)*right;
            return p;
        };
        // Menger curvature, sampled over the *driven* path. Symmetric span
        // suppresses tiny bends in the digitised centreline.
        const auto a=point(idx-5),b=point(idx),c=point(idx+5);
        const double x=b.x-a.x,y=b.y-a.y,u=c.x-b.x,v=c.y-b.y;
        const double norm=std::sqrt((x*x+y*y)*(u*u+v*v)*((x+u)*(x+u)+(y+v)*(y+v)));
        return 2.*(x*v-y*u)/(std::max)(1.,norm);
    }

    static double laneOffset(double s,double racing) {
        if(s>=5050.) return mix(6.55,Session::boxOffset,paving::smooth((s-5050.)/113.));
        if(s>=4900.) return mix(racing,6.55,paving::smooth((s-4900.)/150.));
        if(s<260.) return mix(Session::boxOffset,racing,paving::smooth((s-130.)/115.));
        return racing;
    }
public:
    explicit Plan(const Circuit& track):nodes(count) {
        for(int i=0;i<count;++i) {
            const double s=step*i;
            auto& n=nodes[i];
            const auto centre=surfaceAt(s);
            n.dry=centre.halfWidth*paving::lineFraction(s);
            // Move off polished rubber in the wet without crossing a kerb.
            n.wet=.70*n.dry;
            n.grade=centre.grade;
            n.bank=centre.bank;
            const auto road=paving::sample(s,n.dry,centre.halfWidth,0.);
            n.waterBias=paving::drainage(n.dry,surfaceAt(s,n.dry),road,paving::ripple(s,n.dry)).bias;
            n.repair=road.repair;
            for(double apex:Circuit::TurnS) {
                const double d=apex-s;
                n.apex|=std::abs(d)<=4.5;
                n.corner|=d>=-74. && d<=92.;
            }
        }
        for(int i=0;i<count;++i) {
            nodes[i].curveDry=curvature(track,i,false);
            nodes[i].curveWet=curvature(track,i,true);
            if(std::abs(nodes[i].curveDry)>.0040)
                for(int j=-5;j<=5;++j)nodes[wrap(i+j)].corner=true;
        }
    }
    static bool aligned(const Drive& d) {
        return (std::abs(d.road.offset)<surfaceAt(d.road.s).halfWidth+.7 || d.lane())
            && d.car.speed>=0. && std::cos(d.car.yaw-d.track.at(d.road.s).yaw)>.40;
    }
    Window predict(double station,Mode mode,const Limits& limits) const {
        Window out;
        if(mode==Mode::Off)return out;
        const int first=int(profile::station(station)/step)+2;
        const double blend=paving::smooth((limits.water-.08)/.65);
        const auto& tyre=TyreSpec::get(limits.compound);
        const double maxV=limits.vsc?Vehicle::pitSpeed:102.;
        double speed2=maxV*maxV;
        for(int i=horizon-1;i>=0;--i) {
            const int index=wrap(first+i);
            const double s=step*index;
            const auto& n=nodes[index];
            const double d=mix(n.dry,n.wet,blend);
            const bool pit=limits.pit && (s>=4900. || s<245.);
            const bool slow=pit && (s>=5160. || s<150.);
            const double film=paving::Drainage{n.waterBias,0.}.wet(limits.water);
            const double pathGrip=paving::gripAt(.47*(1.-blend),n.repair,film);
            // Reverse pass using friction ellipse, tyre water model, available
            // brakes, speed-dependent downforce, grade and drag. Leave headroom
            // for steering and for a human rather than a perfect controller.
            const double waterGrip=tyre.waterScale(film,std::sqrt(speed2));
            const double normal=9.81+limits.lift*speed2;
            const double a=std::clamp(limits.mu*pathGrip*waterGrip,.14,2.2)*normal;
            const double k=mix(n.curveDry,n.curveWet,blend);
            const double side=(std::max)(0.,.84*a-std::copysign(9.81,k)*n.bank);
            const double cap=slow?Vehicle::pitSpeed:maxV;
            const double lateral=std::clamp(std::abs(k)*speed2/(std::max)(1.,side),0.,1.);
            const double brake=(std::min)(limits.brake,.77*a*std::sqrt(1.-lateral*lateral));
            const double decel=limits.reserve*brake+limits.drag*speed2+9.81*n.grade;
            speed2=(std::min)({cap*cap,side/(std::max)(.0001,std::abs(k)),speed2+2.*step*(std::max)(.1,decel)});
            if(i>=Window::count)continue;
            const double safe=std::sqrt(speed2);
            const bool hard=limits.speed>safe+.7;
            const bool lift=limits.speed>safe*.91-.5;
            const bool approaching=safe<maxV-1. && (lift||safe<50.);
            // The final metres of the approach should lead into a blue lane,
            // while an over-speed car still needs a red braking cue.
            Cue cue=hard?Cue::Brake:lift?Cue::Lift:Cue::Clear;
            if(mode==Mode::Apex)cue=n.apex && !pit?Cue::Apex:Cue::None;
            else if(mode==Mode::Brake)cue=hard?Cue::Brake:Cue::None;
            else if(pit)cue=hard?Cue::Brake:Cue::Pit;
            else if(mode==Mode::Corners && !n.corner && !approaching)cue=Cue::None;
            // Stop at the assigned stall until service or cancellation.
            if(limits.pit && !limits.exit && (s>Session::boxS || s<400.))cue=Cue::None;
            out.gates[i]={s,pit?laneOffset(s,d):d,safe,cue};
            if(cue!=Cue::None)++out.visible;
        }
        return out;
    }
};
} // namespace shsim::guide
