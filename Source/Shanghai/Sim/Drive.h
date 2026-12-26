#pragma once
#include "Circuit.h"
#include "Session.h"
#include "Vehicle.h"
#include "Contact.h"
#include "Walls.h"
#include "Prologue.h"

namespace shsim {
struct Drive {
    Circuit track;
    Vehicle car;
    Session run;
    Prologue prologue;
    std::array<double,4> wheelSpin{}, tyreTemp{{72.,72.,72.,72.}}, tyreWear{};
    Projection road{};
    DriverInput input{};
    double remainder=0, spin=0;
    double kerbSound=0, looseSound=0;
    int paint=0;
    bool limiter=false, running=false;

    void place(double station, double right=0, double speed=0) {
        auto a=track.at(station);
        car=Vehicle{};
        // Three example setups. No real-world team telemetry is implied.
        if(paint==1) {car.setup.aeroDrag=.83; car.setup.aeroLift=2.32;}
        if(paint==2) {car.setup.aeroLift=2.72; car.setup.aeroDrag=.93;}
        car.x=a.x-right*std::sin(a.yaw);
        car.y=a.y+right*std::cos(a.yaw);
        car.yaw=a.yaw;
        car.speed=speed;
        road=track.project(car.x,car.y);
        input={};
        remainder=0;
        kerbSound=looseSound=0;
    }
    bool confirmRadio() { return prologue.confirm(run); }
    // 0 standing time trial, 1 T13 approach, 2 pit practice, 3 interactive opening.
    void reset(int start=0, int setup=0) {
        run=Session{};
        prologue=Prologue{};
        wheelSpin.fill(0.);
        paint=std::clamp(setup,0,2);
        spin=0; running=(start==1); limiter=start==2 || start==3;
        if(start==3){place(Session::boxS,Session::boxOffset);prologue.begin(run);}
        else if(start==2){place(5240,Session::boxOffset);aimAtBox();
            run.requestPit();run.selected=0;}
        else if(start==1)place(3390,0,22);
        else place(0);
        if(start!=0)run.step(road.s,road.offset,car.speed);
        tyreTemp.fill(run.temperature);
        tyreWear.fill(run.wear);
    }
    void recover() {
        // Never invalidate a standing start or interrupt an active tyre change.
        if(!running||run.servicing())return;
        const double s=road.s;
        // A car beyond the garage apron is still on the pit side of the divider.
        const bool pit=(s>=5050 || s<=230) && road.offset>8;
        if(!pit)place(s);
        else if(s>150 && s<=230){
            // The 13 m outer wall starts at s=231. Taper away from its nose,
            // then face the merge rather than sending the car into the end cap.
            place(s,Session::boxOffset-3.5*std::clamp((s-150)/70.,0.,1.));
            const auto target=track.at(s+52.);
            car.yaw=std::atan2(target.y-car.y,target.x-car.x);
        }else{
            // Recovery must not turn a drive-through into a completed stop.
            const bool inBox=std::abs(s-Session::boxS)<=4.01;
            place(inBox?Session::boxS-16.:s,Session::boxOffset);
            if(road.s>=5206 && road.s<Session::boxS-4.)aimAtBox();
        }
        run.valid=false;
        limiter=pit;
    }
    bool lane() const {
        return (road.s>=5050 || road.s<=230) && road.offset>8 && road.offset<=18;
    }
private:
    void advanceRubber(double oldTemp, double oldWear, int oldStops) {
        if (oldStops != run.stops) {
            tyreTemp.fill(run.temperature);
            tyreWear.fill(0.);
            return;
        }
        // Session supplies the base cooling and distance-dependent wear.
        // Redistribute that wear across the four patches by their load and
        // slip work. Extra slip heat is local and dissipates over time.
        double work[4]={}, total=0.;
        for (int i=0;i<4;++i) {
            const auto& w=car.wheels[i];
            wheelSpin[i]=std::fmod(wheelSpin[i]+w.omega*Vehicle::dt,6.283185307);
            work[i]=.55+.45*std::clamp(w.load/2600.,0.,3.)+w.slip+3.*w.brakeLock;
            total+=work[i];
        }
        const double heat=run.temperature-oldTemp;
        const double wearStep=(std::max)(0.,run.wear-oldWear);
        const double flow=std::clamp(car.speed/35.,0.,1.);
        for (int i=0;i<4;++i) {
            const auto& w=car.wheels[i];
            const double deformation=.65*std::clamp(w.load/3400.,0.,2.) *
                std::clamp(std::abs(w.slipAngle)*15.,0.,1.);
            const double slipHeat=flow*(deformation+2.0*w.slip+12.*w.brakeLock);
            tyreTemp[i]=std::clamp(tyreTemp[i]+heat+
                Vehicle::dt*((oldTemp-tyreTemp[i])/18.+slipHeat),25.,145.);
            tyreWear[i]=std::clamp(tyreWear[i]+wearStep*4.*work[i]/total,0.,1.);
        }
        run.temperature=(tyreTemp[0]+tyreTemp[1]+tyreTemp[2]+tyreTemp[3])*.25;
    }
    void aimAtBox() {
        const auto box=track.at(Session::boxS);
        car.yaw=std::atan2(box.y+Session::boxOffset*std::cos(box.yaw)-car.y,
                           box.x-Session::boxOffset*std::sin(box.yaw)-car.x);
    }
    // Match the preview's 3 m barrier chords and straight pit wall panels.
    // Three overlapping circles approximate the chassis at 240 Hz. At 100 m/s
    // the car advances 0.42 m in a tick, well below the 1 m contact radius.
    bool resolveWalls() {
        if(std::abs(road.offset)<5.0)return false;
        const auto& walls=wallsFor(track);

        const double c=std::cos(car.yaw),s=std::sin(car.yaw);
        bool touched=false;
        for(const auto& wall:walls){
            const double dx=wall.b.x-wall.a.x,dy=wall.b.y-wall.a.y;
            if(std::abs(car.x-wall.a.x)>std::abs(dx)+3.1||
               std::abs(car.y-wall.a.y)>std::abs(dy)+3.1)continue;
            for(double along:{1.7,0.,-1.7}){
                const double x=car.x+along*c-wall.a.x,y=car.y+along*s-wall.a.y;
                const double t=std::clamp((x*dx+y*dy)/(dx*dx+dy*dy),0.,1.);
                const double distance=std::hypot(x-t*dx,y-t*dy);
                if(distance>=wall.radius||distance<1e-9)continue;
                const double nx=(x-t*dx)/distance,ny=(y-t*dy)/distance;
                car.x+=nx*(wall.radius-distance);
                car.y+=ny*(wall.radius-distance);
                // Resolve only the closing normal velocity. A glancing scrape
                // loses a fraction of the normal impulse to tangential friction.
                const double forward=nx*c+ny*s,right=ny*c-nx*s;
                const double closing=-(car.speed*forward+car.lateralSpeed*right);
                if(closing>0){
                    const double drag=std::clamp(0.12*closing/(std::abs(car.speed)+1.),0.,0.4);
                    car.speed=(std::max)(0.,car.speed+closing*forward)*(1.-drag);
                    car.lateralSpeed=(car.lateralSpeed+closing*right)*(1.-drag);
                    car.yawRate*=0.55;
                }
                touched=true;
            }
        }
        return touched;
    }

public:
    void tick(DriverInput demand) {
        if(prologue.waiting())return;
        if(!running && demand.throttle<=.01)return;
        running=true;
        auto slew=[](double current,double target,double rate){
            return current+std::clamp(target-current,-rate*Vehicle::dt,rate*Vehicle::dt);
        };
        input.throttle=slew(input.throttle,demand.throttle,demand.throttle>input.throttle?3.1:11);
        input.brake=slew(input.brake,demand.brake,6.8);
        input.steer=slew(input.steer,demand.steer,demand.steer==0?6.0:3.5);
        input.limiter=limiter;
        if(run.servicing()) {
            input={};car.speed=car.lateralSpeed=car.yawRate=0;
            car.step(input,run.grip());
        }else{
            auto patches=contactAt(track,car);
            for(int i=0;i<4;++i)
                patches.forces.friction[i]*=run.gripFor(tyreTemp[i],tyreWear[i]);
            // Catch short contacts between audio blocks at low render rates.
            kerbSound=(std::max)(patches.onKerb,kerbSound*.91);
            looseSound=(std::max)(patches.loose,looseSound*.93);
            car.step(input,1.,patches.forces);
        }
        road=track.project(car.x,car.y);
        if(resolveWalls()){
            road=track.project(car.x,car.y);
            run.valid=false;
        }
        const double oldTemp=run.temperature, oldWear=run.wear;
        const int oldStops=run.stops;
        run.step(road.s,road.offset,car.speed,surfaceAt(road.s).halfWidth);
        advanceRubber(oldTemp,oldWear,oldStops);
        prologue.update(run,road.s);
        spin=std::fmod(spin+car.speed*Vehicle::dt/.355,6.283185307);
        // Last-resort reset for gaps between barriers and ambiguous projections.
        if(std::abs(road.offset)>24)recover();
    }
    void advance(double frameSeconds, DriverInput demand) {
        remainder+=std::clamp(frameSeconds,0.,.125);
        while(remainder+1e-12>=Vehicle::dt) {
            remainder-=Vehicle::dt;
            tick(demand);
        }
    }
};
} // namespace shsim
