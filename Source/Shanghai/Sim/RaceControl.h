#pragma once

#include "Drive.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace shsim {

enum class RacePhase { Idle, Qualifying, Grid, Racing, Finished };

// Opponents follow a sampled speed envelope and a lateral driving line. They
// share the centreline and timing gates with the player's four-wheel model.
struct Rival {
    double s=0, offset=0, speed=0, yawOffset=0, distance=0;
    double qualifyingTime=0, finishTime=0;
    int color=0, position=0;
    double passLine=0, passUntil=0;
};

struct RaceControl {
    static constexpr int laps=3;
    static constexpr int fieldSize=6;
    // Shared one-based slots for physical cars, painted boxes and launch rubber.
    static constexpr double gridStation(int place) { return -8.*place; }
    static constexpr double gridLane(int place) { return place%2 ? -2.55 : 2.55; }
    static constexpr double vscLimit=80./3.6;
    RacePhase phase=RacePhase::Idle;
    std::array<Rival,fieldSize-1> bots{};
    int position=fieldSize, gridPosition=fieldSize, lap=1, lights=0, contacts=0;
    double elapsed=0, qualifyingTime=0, safetyLeft=0, wetness=0, finishTime=0;
    bool showField() const {
        return phase==RacePhase::Grid || phase==RacePhase::Racing || phase==RacePhase::Finished;
    }

    void qualify(Drive& d) {
        *this=RaceControl{};
        phase=RacePhase::Qualifying;
        d.reset(0,d.paint);
        previousStation=d.road.s;
        buildPlan(d.track);
    }

    // A direct start skips qualifying. A valid timed lap sets the grid order.
    void grid(Drive& d) {
        if (plan.empty()) buildPlan(d.track);
        phase=RacePhase::Grid;
        position=1;
        for (int i=0; i<fieldSize-1; ++i) {
            auto& b=bots[i];
            b=Rival{};
            b.color=i;
            b.qualifyingTime=qualifyingPace[i];
            const bool ahead=qualifyingTime<=0 || b.qualifyingTime<qualifyingTime;
            if (ahead) ++position;
            b.position=i+(ahead?1:2);
            b.distance=gridStation(b.position);
            b.s=Circuit::Length+b.distance;
            b.offset=gridLane(b.position);
        }
        gridPosition=position;
        d.reset(0,d.paint);
        d.place(gridStation(position),gridLane(position));
        // Prime Session on the negative side of the timing line. Its first
        // crossing synchronises the clock and cannot award a free lap.
        d.run.step(d.road.s,d.road.offset,0.);
        playerDistance=d.road.s-Circuit::Length;
        previousStation=d.road.s;
        lap=1;
        contacts=lights=gridTicks=0;
        safetyLeft=elapsed=finishTime=buffer=contactLock=0.;
        if (!manualWeather) wetness=rainTarget=0.;
    }

    void deploySafety() {
        if (phase==RacePhase::Racing && safetyLeft<=0.) safetyLeft=18.;
    }
    void toggleWeather() {
        manualWeather=true;
        rainTarget=rainTarget>.01?0.:1.;
    }

    // A replacement for Drive::advance only while running the race weekend.
    // A held throttle is accepted as soon as the lights go out.
    void advance(Drive& d, double frameSeconds, DriverInput demand) {
        if (phase==RacePhase::Idle || phase==RacePhase::Finished) return;
        buffer+=std::clamp(frameSeconds,0.,.125);
        while (buffer+1.e-12>=Vehicle::dt) {
            buffer-=Vehicle::dt;
            if (phase==RacePhase::Grid) {
                ++gridTicks;
                lights=(std::min)(5,gridTicks/240+1);
                if (gridTicks>=1440) {
                    lights=0;
                    phase=RacePhase::Racing;
                    d.running=true;
                }
                continue;
            }
            weather();
            d.wetness=wetness;
            if (phase==RacePhase::Qualifying) {
                d.tick(demand);
                elapsed=d.run.clock;
                const bool crossed=previousStation>Circuit::Length-1. && d.road.s<1.;
                const double travel=updateProgress(d);
                if (crossed && travel>0. && playerDistance>Circuit::Length-1.) {
                    qualifyingTime=d.run.lastValid?d.run.lastLap:0.;
                    const double remaining=buffer;
                    grid(d);
                    buffer=remaining;
                }
                continue;
            }
            raceTick(d,demand);
            if (phase==RacePhase::Finished) break;
        }
    }

private:
    struct Sample { double speed, line; };
    static constexpr int count=1817;
    static constexpr double step=Circuit::Length/count;
    static constexpr double finish=Circuit::Length*laps;
    // Dry standing-start targets in seconds. Pace is intentionally varied in
    // the race to create overtaking opportunities even from a sorted grid.
    static constexpr double qualifyingPace[fieldSize-1]={143.,151.,160.,174.,194.};
    static constexpr double pace[fieldSize-1]={1.025,.933,.985,.81,.755};
    std::vector<Sample> plan;
    int gridTicks=0;
    double buffer=0, playerDistance=0, previousStation=0, contactLock=0, rainTarget=0;
    bool manualWeather=false;

    static double gap(double a,double b) {
        const double delta=a-b;
        if (delta>Circuit::Length*.5) return delta-Circuit::Length;
        if (delta<-Circuit::Length*.5) return delta+Circuit::Length;
        return delta;
    }
    void weather() {
        if (!manualWeather && phase==RacePhase::Racing)
            rainTarget=(elapsed>=65. && elapsed<190.)?.48:0.;
        const double rate=(rainTarget>wetness?.012:.006)*Vehicle::dt;
        wetness+=std::clamp(rainTarget-wetness,-rate,rate);
    }
    static double curve(const Circuit& track,double s) {
        const double angle=track.at(s+7.).yaw-track.at(s-7.).yaw;
        return std::atan2(std::sin(angle),std::cos(angle))/14.;
    }
    void buildPlan(const Circuit& track) {
        plan.resize(count);
        for (int i=0; i<count; ++i) {
            const double s=i*step;
            const double k=curve(track,s);
            const double line=std::clamp(148.*k - 84.*curve(track,s+82.),-2.85,2.85);
            plan[i]={std::sqrt(9.8/(std::max)(std::abs(k),.00183)),line};
        }
        // Back-propagate corner limits using v^2 = u^2 + 2as. Two sweeps
        // allow the braking envelope to cross the lap boundary.
        for (int i=2*count-1;i>=0;--i) {
            const double v=plan[(i+1)%count].speed;
            double& u=plan[i%count].speed;
            u=(std::min)(u,std::sqrt(v*v+2.*8.4*step));
        }
    }
    void moveRival(Rival& b,const Drive& d) {
        const double f=b.s/step;
        const int index=static_cast<int>(f)%count;
        const auto& a=plan[index];
        const auto& next=plan[(index+1)%count];
        const double blend=f-std::floor(f);
        double limit=(a.speed+(next.speed-a.speed)*blend)*pace[b.color]*(1.-.27*wetness);
        if (b.finishTime>0.) limit*=.78; // clear the timing line on a cooldown lap
        if (safetyLeft>0.) limit=(std::min)(limit,vscLimit);
        double line=a.line+(next.line-a.line)*blend;
        if (b.distance<72.) line=gridLane(b.position);
        double closest=100., leadSpeed=0., leadOffset=0.;
        bool leftFree=true,rightFree=true;
        double minLine=-4.8,maxLine=4.8;
        auto observe=[&](double s,double offset,double speed) {
            const double ahead=gap(s,b.s);
            if (ahead>-12. && ahead<20.) {
                if (offset<-.7) leftFree=false;
                if (offset>.7) rightFree=false;
            }
            if (std::abs(ahead)<8.) {
                if (offset>b.offset) maxLine=(std::min)(maxLine,offset-2.45);
                else minLine=(std::max)(minLine,offset+2.45);
            }
            if (ahead>0. && ahead<closest && std::abs(offset-b.offset)<2.65) {
                closest=ahead;
                leadSpeed=speed;
                leadOffset=offset;
            }
        };
        for (const auto& other:bots)
            if (other.color!=b.color) observe(other.s,other.offset,other.speed);
        observe(d.road.s,d.road.offset,d.car.speed);
        if (b.passUntil<elapsed && closest<8.+.7*b.speed && limit>leadSpeed+.6 &&
            safetyLeft<=0. && b.distance>60.) {
            const double target=leadOffset>0. ? -3.65 : 3.65;
            if (target<0.?leftFree:rightFree) {
                b.passLine=target;
                b.passUntil=elapsed+3.8;
            }
        }
        if (elapsed<b.passUntil && safetyLeft<=0.) line=b.passLine;
        if (minLine<=maxLine) line=std::clamp(line,minLine,maxLine);
        else line=b.offset;
        // Limit lateral velocity and model yaw relative to the local tangent.
        const double lateral=std::clamp((line-b.offset)*2.4,-3.5,3.5);
        b.offset+=lateral*Vehicle::dt;
        b.yawOffset=std::atan2(lateral,(std::max)(b.speed,16.));
        if (closest<90.) {
            const double headway=6.4+b.speed*(safetyLeft>0.?.48:.18);
            limit=(std::min)(limit,(std::max)(0.,leadSpeed+(closest-headway)*1.65));
        }
        if (elapsed<.12+.032*(b.color%3)) limit=0.;
        const double accel=(b.speed<38.?10.3:6.4)*(1.-wetness*.33);
        b.speed+=std::clamp(limit-b.speed,-14.*Vehicle::dt,accel*Vehicle::dt);
        if (closest<6.25) b.speed=(std::min)(b.speed,leadSpeed);
        const double previous=b.distance;
        b.distance+=b.speed*Vehicle::dt;
        b.s=std::fmod(b.distance+Circuit::Length,Circuit::Length);
        if (previous<finish && b.distance>=finish)
            b.finishTime=elapsed-(b.distance-finish)/(std::max)(b.speed,.001);
    }

    // Rear contact in the player's lane dissipates closing speed and shifts
    // the rival forward. Do not pull the player across a timing or pit gate.
    void playerContact(Drive& d) {
        contactLock=(std::max)(0.,contactLock-Vehicle::dt);
        if (d.lane() || d.run.servicing()) return;
        for (auto& b:bots) {
            const double ahead=gap(b.s,d.road.s);
            if (std::abs(ahead)>=5.4 || std::abs(b.offset-d.road.offset)>2.05) continue;
            if (contactLock<=0.) {
                ++contacts;
                contactLock=.65;
            }
            if (ahead>=0.) {
                const double closing=(std::max)(0.,d.car.speed-b.speed);
                d.car.speed-=.74*closing;
                b.speed+=.3*closing;
            } else b.speed=(std::min)(d.car.speed*.94,b.speed);
            const double sign=b.offset>=d.road.offset ? 1. : -1.;
            b.offset=std::clamp(b.offset+sign*5.2*Vehicle::dt,-5.0,5.0);
        }
    }

    void rankField() {
        position=1;
        for (auto& b:bots) {
            b.position=1;
            for (const auto& other:bots) {
                if (other.color==b.color) continue;
                if (b.finishTime>0.) {
                    if (other.finishTime>0. && (other.finishTime<b.finishTime ||
                        (other.finishTime==b.finishTime && other.color<b.color))) ++b.position;
                } else if (other.distance>b.distance ||
                    (other.distance==b.distance && other.color<b.color)) ++b.position;
            }
            const bool ahead=b.finishTime>0. ? (finishTime<=0. || b.finishTime<=finishTime)
                                              : b.distance>playerDistance;
            if (ahead) ++position;
            else ++b.position;
        }
    }

    // Recovery can move the car before the next tick (e.g. to the box
    // approach). Keep the previous sample across calls to debit that retreat.
    double updateProgress(const Drive& d) {
        const double travel=gap(d.road.s,previousStation);
        previousStation=d.road.s;
        if (travel>=1. || travel<=-25.) return 0.;
        playerDistance+=travel;
        return travel;
    }
    void raceTick(Drive& d, DriverInput demand) {
        elapsed+=Vehicle::dt;
        if (safetyLeft>0.) {
            demand.throttle=(std::min)(demand.throttle,std::clamp((vscLimit-d.car.speed)*.8,0.,1.));
            if (d.car.speed>vscLimit) demand.brake=(std::max)(demand.brake,.43);
        }
        const bool allowPower=safetyLeft<=0.;
        const bool requestedBoost=d.boost, requestedWing=d.drsRequest;
        d.boost=allowPower && requestedBoost;
        d.drsRequest=allowPower && requestedWing;
        d.tick(demand);
        d.boost=requestedBoost;
        d.drsRequest=requestedWing;
        const double travel=updateProgress(d);
        if (playerDistance>=finish-1.e-7 && travel>0.) {
            finishTime=elapsed-std::clamp((playerDistance-finish)/travel,0.,1.)*Vehicle::dt;
            phase=RacePhase::Finished;
        }
        lap=std::clamp(1+static_cast<int>(playerDistance/Circuit::Length),1,laps);
        for (auto& b:bots) {
            moveRival(b,d);
            // Envelope opponents displace water and gently rubber in two
            // tracks. They have no independent wheel locks or plank loads.
            for(double side:{-.79,.79})
                d.history.deposit(b.s,b.offset+side,b.speed*Vehicle::dt*2.,wetness,0.,0.);
        }
        playerContact(d);
        rankField();
        safetyLeft=(std::max)(0.,safetyLeft-Vehicle::dt);
        if (phase==RacePhase::Finished) {
            elapsed=finishTime;
            d.car.speed=d.car.lateralSpeed=d.car.yawRate=0.;
            d.input={};
        }
    }
};
} // namespace shsim
