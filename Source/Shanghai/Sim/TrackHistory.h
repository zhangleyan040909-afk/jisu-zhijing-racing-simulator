#pragma once
#include "GravelFlight.h"
#include "Sward.h"
#include <cstdint>
#include <vector>

namespace shsim {

// SI event samples. Anchors and slopes are from the contact query BEFORE
// integration. Power and coverage belong to the step that used that patch.
struct RoadEvent {
    struct Foot {
        double x=0.,y=0.,z=0.,heading=0.,slope=0.;
        double smoke=0.,dust=0.,spray=0.,stones=0.,mark=0.,rut=0.,damp=0.,shed=0.;
    };
    Foot tyre[4]{};
    double x=0.,y=0.,z=0.,vx=0.,vy=0.,slope=0.,spark=0.,scrubJoules=0.;
    static double unit(double v){return std::clamp(v,0.,1.);}
    static void classify(Foot& p,const WheelState& w,double speed) {
        if(w.load<=1. || speed<.25)return;
        const double move=unit(speed/14.),ground=unit(w.load/1200.);
        const double solid=unit(1.-w.gravelCover-w.grassCover);
        const double dry=unit(1.-1.65*w.waterFilm);
        const double drag=unit((std::hypot(w.slipRatio,1.5*w.slipAngle)-.125)/.44);
        const double heat=unit((w.scrubWatts-11500.)/68000.);
        const double scrape=drag*heat*move*solid;
        p.smoke=scrape*dry*dry*ground;
        p.mark=scrape*dry;
        p.spray=unit((w.waterFilm-.12)*1.9)*unit((speed-5.)/37.)*ground*(.4+.6*solid);
        p.damp=unit(w.waterFilm*2.)*solid*move*ground;
        p.rut=w.gravelCover*ground;
        p.stones=p.rut*move;
        p.shed=solid*unit(w.pickup*2.)*move*ground;
        p.dust=(p.stones+.27*move*ground*w.grassCover)*dry;
    }
};

class TrackHistory {
    // 3 m x 0.5 m tracks, with continuous interpolation at the control
    // line. No per-frame scan. Rain refill and wash-off are lazy in sim time.
    static constexpr int Rows=1817, Cols=41;
    struct Cell {float rubber=0.f,displaced=0.f,grit=0.f,stamp=0.f;};
    std::vector<Cell> grid;
    std::vector<RoadEvent> events;
    double time=0.;
    template<class F> static void visit(double s,double right,F fn) {
        if(std::abs(right)>=10.)return;
        const double r=profile::station(s)*(Rows/Circuit::Length), c=20.+2.*right;
        const int i=int(r)%Rows, j=(std::min)(39,int(c));
        const double u=r-std::floor(r), v=c-j;
        const int a=i*Cols+j,b=((i+1)%Rows)*Cols+j;
        fn(a,(1.-u)*(1.-v));fn(a+1,(1.-u)*v);
        fn(b,u*(1.-v));fn(b+1,u*v);
    }
    Cell aged(Cell c) const {
        const double age=(std::max)(0.,time-double(c.stamp));
        // No exponential is needed for a dry or clean cell, including untouched lanes.
        if(c.displaced>0.f)c.displaced*=float(std::exp(-age/34.));
        if(c.grit>0.f)c.grit*=float(std::exp(-age/185.));
        c.stamp=float(time);
        return c;
    }
public:
    Sward sward;
    double elapsed() const {return time;}
    void layGrass(const Contact& patch, const Vehicle& car,int i) {
        const auto& tyre=car.wheels[i];
        if(tyre.grassCover<=0. || tyre.load<=1.)return;
        const double a=i<2?car.setup.frontArm:-car.setup.rearArm;
        const double b=car.setup.contactTrack(i<2)*(i%2==0?-.5:.5);
        const double travel=std::hypot(car.speed-car.yawRate*b,car.lateralSpeed+car.yawRate*a);
        sward.press(patch.wheelX[i],patch.wheelY[i],time,travel*Vehicle::dt,tyre.grassCover,
                    tyre.load,tyre.waterFilm,tyre.slip,coachwork::TyreProfile::fitted(i<2).halfTread);
    }
    GravelBed gravel;
    GravelFlight fragments;
    static constexpr unsigned Count=32; // 30 steps even at Drive's 125 ms catch-up cap
    std::uint64_t serial=0, generation=0, session=0;
    struct Layer {double rubber=0.,displaced=0.,grit=0.;};
    const RoadEvent& event(std::uint64_t n)const{return events[n%Count];}
    void disconnect(){++generation;serial=0;fragments.disconnect();}
    void reset(){disconnect();++session;time=0.;grid.clear();sward.reset();gravel.reset();fragments.reset();}
    Layer sample(double s,double d) const {
        Layer out;
        if(!grid.empty())visit(s,d,[&](int k,double weight){
            const auto c=aged(grid[k]);
            out.rubber+=c.rubber*weight;out.displaced+=c.displaced*weight;out.grit+=c.grit*weight;
        });
        return out;
    }
    void deposit(double s,double d,double distance,double film,double scrub,double dirt) {
        if(distance<=0. || std::abs(d)>=10.)return;
        if(grid.empty())grid.resize(Rows*Cols);
        visit(s,d,[&](int k,double weight){
            if(weight<=0.)return;
            auto c=aged(grid[k]);
            const double pass=weight*distance/3.;
            const double add=(.0025+.093*scrub)*(1.-film);
            c.rubber=float(RoadEvent::unit(c.rubber+pass*(add*(1.-c.rubber)-.05*film*c.rubber)));
            c.displaced=float(RoadEvent::unit(c.displaced+pass*.24*film*(1.-c.displaced)));
            c.grit=float(RoadEvent::unit(c.grit+pass*(.32*dirt*(1.-c.grit)-(.21+.2*film)*c.grit)));
            grid[k]=c;
        });
    }
    void apply(Contact& contact) const {
        gravel.apply(contact);
        // Only modify the fraction actually carried by turf. Existing
        // tyre pickup and tread compound wet loss remain separate effects.
        auto& f=contact.forces;
        for(int i=0;i<4;++i)if(f.grassCover[i]>0.){
            const auto mass=sward.read(contact.wheelX[i],contact.wheelY[i],time);
            const double wet=f.film(i), cover=f.grassCover[i];
            f.friction[i]=std::max(.08,f.friction[i]-.47*cover*
                (.16*wet+.057*mass.lay+(.036+.19*wet)*mass.scour));
            const double drag=cover*(.084*wet-.067*mass.lay+(.102+.157*wet)*mass.scour);
            f.rollingLoss[i]=std::max(0.,f.rollingLoss[i]+drag);
            f.resistance+=.25*drag;
        }
        if(grid.empty())return;
        auto& ground=contact.forces;
        for(int i=0;i<4;++i) {
            const auto lane=sample(contact.wheelS[i],contact.wheelOffset[i]);
            ground.filmCorrection[i]-=ground.film(i)*.64*lane.displaced;
            ground.friction[i]*=1.+(.028-.086*ground.film(i))*lane.rubber-.095*lane.grit;
        }
    }
    void record(const Contact& contact,const Vehicle& car,double x,double y,double yaw,bool moving,const Circuit* track=nullptr) {
        time+=Vehicle::dt;
        if(events.empty())events.resize(Count);
        auto& e=events[(++serial)%Count];
        e={};
        if(track)fragments.advance(*track,gravel,contact,car,x,y,yaw,moving);
        if(!moving)return;
        const double c=std::cos(yaw),d=std::sin(yaw);
        const double speed=std::hypot(car.speed,car.lateralSpeed);
        e.vx=c*car.speed-d*car.lateralSpeed;e.vy=d*car.speed+c*car.lateralSpeed;
        e.x=x+c*car.skidX;e.y=y+d*car.skidX;
        e.slope=contact.forces.uphill;
        // Only loaded metal sliding on hard pavement produces a shower.
        // Dominant block height includes centreline kerb relief, even when
        // neither tyre touches the kerb.
        for(int k=0;k<3;++k)if(car.skidX==GroundForces::skidStations[k]) {
            e.z=contact.skidZ[k];
            if(contact.solidSkid[k])e.spark=std::sqrt(RoadEvent::unit(car.skidWatts/28500.));
        }
        for(int i=0;i<4;++i) {
            auto& p=e.tyre[i];const auto& w=car.wheels[i];
            const double a=i<2?car.setup.frontArm:-car.setup.rearArm;
            const double b=car.setup.contactTrack(i<2)*(i%2==0?-.5:.5);
            p.heading=yaw+car.roadWheelAngle(i);
            const double patch=w.patchHalfLength(coachwork::TyreProfile::fitted(i<2).halfTread);
            p.x=x+c*a-d*b-patch*std::cos(p.heading);
            p.y=y+d*a+c*b-patch*std::sin(p.heading);
            p.z=contact.wheelZ[i]-e.slope*patch;
            p.slope=contact.forces.riseRight;
            RoadEvent::classify(p,w,speed);
            layGrass(contact,car,i);
            if(w.gravelCover>0. && w.load>1.){
                const auto bed=gravel.sample(contact.wheelS[i],contact.wheelOffset[i]);
                const double loose=1.-.64*bed.packing;
                p.stones*=loose;
                p.dust*=loose;
                const double travel=std::hypot(car.speed-car.yawRate*b,car.lateralSpeed+car.yawRate*a);
                gravel.press(contact.wheelS[i],contact.wheelOffset[i],travel*Vehicle::dt,w,i);
            }
            if(track && p.stones+p.shed>0.)
                fragments.release(i,contact,car,p.x,p.y,p.heading,p.stones,p.shed);
            e.scrubJoules+=w.scrubWatts*Vehicle::dt;
            if(w.load>1.)deposit(contact.wheelS[i],contact.wheelOffset[i],speed*Vehicle::dt,
                w.waterFilm,p.mark,p.shed);
        }
    }
};
} // namespace shsim
