#pragma once
#include "Circuit.h"
#include "Session.h"
#include "Vehicle.h"

namespace shsim {
struct Drive {
    Circuit track;
    Vehicle car;
    Session run;
    Projection road{};
    DriverInput input{};
    double remainder=0, spin=0;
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
    }
    // 0 standing time trial, 1 T13 approach, 2 practice stopping at the box.
    void reset(int start=0, int setup=0) {
        run=Session{};
        paint=std::clamp(setup,0,2);
        spin=0; running=(start==1); limiter=start==2;
        if(start==2){place(5240,14);
            const auto box=track.at(Session::boxS);
            car.yaw=std::atan2(box.y+14*std::cos(box.yaw)-car.y,
                               box.x-14*std::sin(box.yaw)-car.x);
            run.requestPit();run.selected=0;}
        else if(start==1)place(3390,0,22);
        else place(0);
        if(start!=0)run.step(road.s,road.offset,car.speed);
    }
    void recover() {
        if(run.servicing())return;
        place(road.s);
        run.valid=false;
        limiter=false;
    }
    bool lane() const {
        return (road.s>=5050 || road.s<=230) && road.offset>8 && road.offset<=18;
    }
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
            const bool grass=std::abs(road.offset)>9.1&&!lane();
            car.step(input,run.grip()*(grass?.47:1.));
            if(grass)car.speed*=1.-.78*Vehicle::dt;
        }
        road=track.project(car.x,car.y);
        run.step(road.s,road.offset,car.speed);
        spin=std::fmod(spin+car.speed*Vehicle::dt/.355,6.283185307);
        // Prototype run-off containment. Keep a recovery from earning a clean lap.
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
