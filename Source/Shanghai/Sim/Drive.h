#pragma once
#include "Circuit.h"
#include "Session.h"
#include "Vehicle.h"
#include "Contact.h"
#include "Walls.h"

namespace shsim {
struct Drive {
    Circuit track;
    Vehicle car;
    Session run;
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
    // 0 standing time trial, 1 T13 approach, 2 practice stopping at the box.
    void reset(int start=0, int setup=0) {
        run=Session{};
        paint=std::clamp(setup,0,2);
        spin=0; running=(start==1); limiter=start==2;
        if(start==2){place(5240,Session::boxOffset);aimAtBox();
            run.requestPit();run.selected=0;}
        else if(start==1)place(3390,0,22);
        else place(0);
        if(start!=0)run.step(road.s,road.offset,car.speed);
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
            const auto patches=contactAt(track,car);
            // Catch short contacts between audio blocks at low render rates.
            kerbSound=(std::max)(patches.onKerb,kerbSound*.91);
            looseSound=(std::max)(patches.loose,looseSound*.93);
            car.step(input,run.grip(),patches.forces);
        }
        road=track.project(car.x,car.y);
        if(resolveWalls()){
            road=track.project(car.x,car.y);
            run.valid=false;
        }
        run.step(road.s,road.offset,car.speed,surfaceAt(road.s).halfWidth);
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
