#pragma once

#include "Drive.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace shsim {

enum class RacePhase { Idle, Qualifying, Grid, Racing, Finished };

// Opponents use the same four-contact integrator as the player. The line
// planner supplies only steering and pedal inputs, never a prescribed speed.
struct Rival {
    double s=0, offset=0, speed=0, yawOffset=0, distance=0;
    double qualifyingTime=0, finishTime=0;
    int color=0, position=0;
    double passLine=0., passUntil=0., aim=0.;
    int team=0;
    Vehicle car{};
    Contact contact{};
    DriverInput command{};
    bool touchingPlayer=false;
    enum class Stop { None, Requested, Enter, Service, Exit };
    Stop stop=Stop::None;
    int serviceTicks=0, stops=0;
    double bay() const {return 5240.+20.*color;}
};

struct RaceControl {
    static constexpr int laps=3;
    int lapLimit=laps;
    double raceMetres() const {return playerDistance;}
    static constexpr int fieldSize=6;
    // Shared one-based slots for physical cars, painted boxes and launch rubber.
    static constexpr double gridStation(int place) { return -8.*place; }
    static constexpr double gridLane(int place) { return place%2 ? -2.55 : 2.55; }
    static constexpr double vscLimit=80./3.6;
    RacePhase phase=RacePhase::Idle;
    // Tread cells live off the pawn. UHT stores reflected property offsets
    // in 16 bits and five complete tyre sets outgrow the inline budget.
    std::vector<Rival> bots=std::vector<Rival>(fieldSize-1);
    int position=fieldSize, gridPosition=fieldSize, lap=1, lights=0, contacts=0;
    double elapsed=0, qualifyingTime=0, safetyLeft=0, wetness=0, finishTime=0;
    double rainfall=0.; // instant precipitation, independent of retained surface water
    static double preset(int mode){return mode==2?.42:mode==3?.82:0.;}
    void startSky(Drive& d,int mode) {
        manualWeather=mode!=0;
        wetness=rainfall=rainTarget=d.wetness=preset(mode);
        if(wetness>.31){
            d.run.selected=d.run.compound=wetness>.68?4:3;
            d.car.fitTyres(d.run.compound);
            if(showField())for(auto& b:bots)b.car.fitTyres(d.run.compound);
        }
    }
    // Deterministic fronts, so a retry at a different frame rate is comparable.
    static double storm(double clock,int distance) {
        // Endurance events use broad weather windows on an estimated
        // 165 s lap clock. Even the slowest rival gets multiple laps on
        // one compound. No repeating late showers or progress-based jumps.
        if(distance>=14) {
            const double span=165.*distance;
            const double first=span*(distance<28?.29:.24);
            const double duration=std::clamp(.15*span,540.,1140.);
            if(clock>=first && clock<first+duration)return .52;
            const double second=.655*span;
            if(distance>=28 && clock>=second && clock<second+duration)return .77;
            return 0.;
        }
        const double arrival=distance<=3?65.:95.+(distance%7)*19.;
        if(clock>=arrival && clock<arrival+(distance<=3?125.:225.))return .48;
        if(distance<10 || clock<arrival+510.)return 0.;
        const double age=clock-arrival-510.;
        const double cycle=std::fmod(age,1350.);
        const bool heavy=static_cast<int>(age/1350.)%2==0;
        return cycle<240.?(heavy?.77:.51):cycle<315.?.31:0.;
    }
    bool showField() const {
        return phase==RacePhase::Grid || phase==RacePhase::Racing || phase==RacePhase::Finished;
    }

    void qualify(Drive& d) {
        const int length=lapLimit;
        *this=RaceControl{};
        lapLimit=length;
        phase=RacePhase::Qualifying;
        d.reset(0,d.paint);
        previousStation=d.road.s;
        buildPlan(d.track);
    }

    // A direct start skips qualifying. A valid timed lap sets the grid order.
    void grid(Drive& d) {
        if(lapLimit!=3 && lapLimit!=5 && lapLimit!=10 && lapLimit!=14 && lapLimit!=28 && lapLimit!=56)
            lapLimit=laps;
        finish=Circuit::Length*lapLimit;
        if (plan.empty()) buildPlan(d.track);
        phase=RacePhase::Grid;
        // Mirror UpdateField's two seats per constructor, skipping the player's
        // own seat. Reuse the drive's setup calibration only during grid build.
        Drive seed;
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
            b.aim=b.offset=gridLane(b.position);
            b.team=(i+(i>=d.paint*2?1:0))/2;
            seed.paint=b.team;
            seed.place(b.s,b.offset);
            b.car=seed.car;
            b.car.fitTyres(wetness>.68?4:wetness>.31?3:b.color%3);
            b.contact=contactAt(d.track,b.car,wetness);
        }
        gridPosition=position;
        d.reset(0,d.paint);
        d.eventLaps=lapLimit;
        d.place(gridStation(position),gridLane(position));
        // Prime Session on the negative side of the timing line. Its first
        // crossing synchronises the clock and cannot award a free lap.
        d.run.step(d.road.s,d.road.offset,0.);
        playerDistance=d.road.s-Circuit::Length;
        previousStation=d.road.s;
        lap=1;
        contacts=lights=gridTicks=0;
        safetyLeft=elapsed=finishTime=buffer=0.;
        if (!manualWeather) wetness=rainfall=rainTarget=d.wetness=0.;
        else if(wetness>.31){
            d.run.selected=d.run.compound=wetness>.68?4:3;
            d.car.fitTyres(d.run.compound);
        }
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
    double finish=Circuit::Length*laps;
    // Dry standing-start targets in seconds. Pace is intentionally varied in
    // the race to create overtaking opportunities even from a sorted grid.
    static constexpr double qualifyingPace[fieldSize-1]={143.,151.,160.,174.,194.};
    static constexpr double pace[fieldSize-1]={1.025,.933,.985,.81,.755};
    std::vector<Sample> plan;
    int gridTicks=0;
    double buffer=0, playerDistance=0, previousStation=0, rainTarget=0;
    bool manualWeather=false;

    static double gap(double a,double b) {
        const double delta=a-b;
        if (delta>Circuit::Length*.5) return delta-Circuit::Length;
        if (delta<-Circuit::Length*.5) return delta+Circuit::Length;
        return delta;
    }
    void weather() {
        if (!manualWeather && phase==RacePhase::Racing)
            rainTarget=storm(elapsed,lapLimit);
        rainfall+=std::clamp(rainTarget-rainfall,-.045*Vehicle::dt,.032*Vehicle::dt);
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
            plan[i]={std::sqrt(9.8/(std::max)(std::abs(k),.00128)),line};
        }
        // Back-propagate corner limits using v^2 = u^2 + 2as. Two sweeps
        // allow the braking envelope to cross the lap boundary.
        for (int i=2*count-1;i>=0;--i) {
            const double v=plan[(i+1)%count].speed;
            double& u=plan[i%count].speed;
            u=(std::min)(u,std::sqrt(v*v+2.*(8.4+std::clamp((v-48.)*.095,0.,3.2))*step));
        }
    }
    struct Traffic {double s,offset,speed;};
    using Pack=std::array<Traffic,fieldSize-1>;
    void moveRival(Rival& b,const Drive& d,const Pack& traffic) {
        auto& v=b.car;
        v.wearMultiplier=d.wearRate();
        const auto reference=d.track.at(b.s);
        v.x=reference.x-b.offset*std::sin(reference.yaw);
        v.y=reference.y+b.offset*std::cos(reference.yaw);
        v.yaw=reference.yaw+b.yawOffset;
        v.speed=b.speed;
        b.contact=contactAt(d.track,v,wetness);
        d.history.apply(b.contact);
        const double f=b.s/step;
        const int index=static_cast<int>(f)%count;
        const auto& a=plan[index];
        const auto& next=plan[(index+1)%count];
        const double blend=f-std::floor(f);
        double limit=(a.speed+(next.speed-a.speed)*blend)*pace[b.color]*(1.-.27*wetness);
        double tyre=0., worst=0.;
        for(const auto& wheel:v.wheels) {
            tyre+=wheel.tyreGrip(v.compound)*.25;
            worst=(std::max)(worst,wheel.leaking()?1.:wheel.wear);
        }
        using Stop=Rival::Stop;
        // A quick shower costs less than two stops. Sustained weather and
        // longer races justify crossing the compound thresholds with hysteresis.
        const bool changes=(manualWeather || lapLimit>=5) && b.distance>800. && finish-b.distance>2000. &&
            ((v.compound<3 && wetness>.39 && rainTarget>=.39) || (v.compound==3 && wetness>.73) ||
             (v.compound==4 && wetness<.50 && rainTarget<.5) || (v.compound>=3 && wetness<.18 && rainTarget<.18));
        if((worst>=.84 || changes) && b.stop==Stop::None && b.finishTime<=0.)b.stop=Stop::Requested;
        if(b.stop==Stop::Requested && b.s>=4900. && b.s<5075.)b.stop=Stop::Enter;
        if(b.stop==Stop::Exit && b.s>=230. && b.s<4900.)b.stop=Stop::None;
        if(b.stop!=Stop::None)b.passUntil=0.;
        if(v.limpMode())limit=(std::min)(limit,14.);
        else if(worst>=.95)limit=(std::min)(limit,27.);
        limit*=std::sqrt(std::clamp(tyre,.55,1.));
        if (b.finishTime>0.) limit*=.78; // clear the timing line on a cooldown lap
        if (safetyLeft>0.) limit=(std::min)(limit,vscLimit);
        double line=a.line+(next.line-a.line)*blend;
        if (b.distance<72.) line=gridLane(b.position);
        double closest=100., leadSpeed=0., leadOffset=0.;
        bool leftFree=true,rightFree=true;
        constexpr double edge=3.22;
        double minLine=-edge,maxLine=edge;
        auto observe=[&](double s,double offset,double speed) {
            const double ahead=gap(s,b.s);
            if (ahead>-12. && ahead<20.) {
                if (offset<-.7) leftFree=false;
                if (offset>.7) rightFree=false;
            }
            const bool defending=ahead<0. && speed>b.speed+1. && ahead> -8.-1.7*(speed-b.speed);
            if ((std::abs(ahead)<12. && (std::abs(offset-b.offset)>.85 || std::abs(ahead)<6.)) || defending) {
                if (offset>b.offset) maxLine=(std::min)(maxLine,offset-3.55);
                else minLine=(std::max)(minLine,offset+3.55);
            }
            if (ahead>0. && ahead<closest && std::abs(offset-b.offset)<2.65) {
                closest=ahead;
                leadSpeed=speed;
                leadOffset=offset;
            }
        };
        for(int i=0;i<fieldSize-1;++i)if(i!=b.color)
            observe(traffic[i].s,traffic[i].offset,traffic[i].speed);
        // A parked car at the player box is clear of the through lane.
        // Do not let projected headway queue every rival behind that bay.
        const bool inBox=d.lane() && std::abs(d.road.s-Session::boxS)<4. &&
                         std::abs(d.road.offset-Session::boxOffset)<1.75 && std::abs(d.car.speed)<.2;
        if(!inBox)observe(d.road.s,d.road.offset,d.car.speed);
        if (b.stop==Stop::None && b.passUntil<elapsed && closest<8.+.7*b.speed && limit>leadSpeed+.6 &&
            safetyLeft<=0. && b.distance>60.) {
            const double target=leadOffset>0. ? -3.45 : 3.45;
            if (target<0.?leftFree:rightFree) {
                b.passLine=target;
                b.passUntil=elapsed+3.8;
            }
        }
        if (elapsed<b.passUntil && safetyLeft<=0.) line=b.passLine;
        if (minLine<=maxLine) line=std::clamp(line,minLine,maxLine);
        else line=minLine>edge?edge:maxLine< -edge?-edge:b.offset;
        if (closest<90.) {
            const double headway=6.5+b.speed*(safetyLeft>0.?.48:.19);
            const double brakePath=(std::max)(0.,closest-headway);
            const double follow=leadSpeed+1.6*(closest-headway);
            const double safe=std::sqrt(leadSpeed*leadSpeed+2.*8.*brakePath);
            limit=(std::min)(limit,(std::max)(0.,(std::min)(follow,safe)));
        }
        if (elapsed<.12+.032*(b.color%3))limit=0.;
        const bool inLane=b.stop==Stop::Enter || b.stop==Stop::Service || b.stop==Stop::Exit;
        if(b.stop==Stop::Requested) {
            // A wounded car lets traffic by on its left, subject to room.
            if(rightFree && maxLine>2.)line=(std::min)(maxLine,2.95);
        }
        if(inLane) {
            // Enter to the right before the divider. Keep a through lane
            // beside the stationary cars and stagger the five service bays.
            const double left=b.bay()-b.s;
            if(b.stop==Stop::Exit) {
                limit=(std::min)(limit,16.);
                line=b.s>5000. || b.s<138.?11.35:2.6;
            } else {
                limit=(std::min)(limit,14.);
                line=b.s<5050.?3.65:left>34.?11.35:15.1;
                if(left<65.) {
                    const double remaining=(std::max)(0.,left-1.25);
                    limit=(std::min)({limit,std::sqrt(6.*remaining),1.7*remaining});
                    if(remaining<.6)limit=0.;
                }
                if(b.stop==Stop::Enter && std::abs(left)<4. && b.offset>13.5 && b.speed<.20)
                    b.stop=Stop::Service;
                if(b.stop==Stop::Service)limit=0.;
                // A missed bay must never grant a new set. Leave the lane
                // normally and request a stop again on the next approach.
                if(left< -4.)b.stop=Stop::Exit;
            }
        }
        // A rate-limited preview target keeps the driver in formation during
        // a pass. Only the car's forces can turn the actual tyres and chassis.
        b.aim+=std::clamp(line-b.aim,-3.0*Vehicle::dt,3.0*Vehicle::dt);
        const double lateral=v.speed*std::sin(b.yawOffset)+v.lateralSpeed*std::cos(b.yawOffset);
        const double future=b.offset+.34*lateral;
        const double escape=inLane?0.:std::clamp(future,-3.8,3.8)-future;
        const double aim=b.aim+escape;
        const double preview=4.4+.45*v.speed;
        const auto sight=d.track.at(b.s+preview);
        const double dx=sight.x-aim*std::sin(sight.yaw)-v.x;
        const double dy=sight.y+aim*std::cos(sight.yaw)-v.y;
        const double turn=2.*(dy*std::cos(v.yaw)-dx*std::sin(v.yaw))/(std::max)(dx*dx+dy*dy,.01);
        const auto& cfg=v.setup;
        const double rack=std::atan((cfg.frontArm+cfg.rearArm)*turn);
        DriverInput control;
        control.steer=std::clamp(rack/v.steeringRange(control.steeringSource),-1.,1.);
        const double wind=cfg.aeroDrag*v.speed*v.speed+140.+cfg.mass*9.81*b.contact.forces.uphill;
        const double accel=std::clamp(3.35*(limit-v.speed),-13.-std::clamp((v.speed-48.)*.22,0.,8.),10.8);
        const double demand=cfg.mass*accel+wind;
        const double engine=(std::min)(cfg.maxDriveForce,cfg.wheelPower/(std::max)(v.speed,1.));
        control.throttle=limit>0.?std::clamp(demand/engine,0.,1.):0.;
        control.brake=std::clamp((-demand-440.)/cfg.maxBrakeForce,0.,.58);
        if(!inLane && safetyLeft<=0. && limit>v.speed-.8 && control.brake<.001 && !v.limpMode()){
            control.drs=Drive::drsZone(b.s) && v.speed>20. && wetness<=.10 && std::abs(v.steering)<.05;
            control.boost=control.drs && control.throttle>.82 && v.ersCharge>.16 &&
                (b.passUntil>elapsed || (b.s>3700.+b.color*45. && b.s<4310.));
        }
        if(limit==0. && v.speed<1.)control.brake=.13;
        if(inLane)control.limiter=true;
        if(b.stop==Stop::Service) {
            // Stationary service only, in a dedicated box. The car is held
            // on jacks and is released after the same dwell as the player.
            v.speed=v.lateralSpeed=v.yawRate=0.;
            if(++b.serviceTicks==Session::serviceTicks) {
                v.fitTyres(wetness>.68?4:wetness>.31?3:2);
                ++b.stops;
                b.serviceTicks=0;
                b.stop=Stop::Exit;
            }
        }
        b.command=control;
        v.step(control,1.,b.contact.forces);

        // Race distance follows the integrated chassis pose, including
        // corner cutting, braking, understeer and time spent side by side.
        auto nextRoad=d.track.project(v.x,v.y);
        if(resolveWalls(d.track,v,nextRoad.offset))nextRoad=d.track.project(v.x,v.y);
        const double travel=gap(nextRoad.s,b.s);
        const double previous=b.distance;
        b.distance+=travel;
        b.speed=v.speed;
        b.offset=nextRoad.offset;
        b.s=nextRoad.s;
        b.yawOffset=std::remainder(v.yaw-d.track.at(b.s).yaw,6.283185307179586);
        if (previous<finish && b.distance>=finish && b.finishTime==0.)
            b.finishTime=elapsed-(b.distance-finish)/travel*Vehicle::dt;
    }

    static void layTracks(const Rival& b,TrackHistory& history) {
        const double velocity=std::hypot(b.speed,b.car.lateralSpeed);
        for(int i=0;i<4;++i) {
            const auto& w=b.car.wheels[i];
            if(w.load<=1.)continue;
            RoadEvent::Foot strip;
            RoadEvent::classify(strip,w,velocity);
            history.layGrass(b.contact,b.car,i);
            if(w.gravelCover>0.) {
                const double arm=i<2?b.car.setup.frontArm:-b.car.setup.rearArm;
                const double side=b.car.setup.contactTrack(i<2)*(i%2==0?-.5:.5);
                const double travel=std::hypot(b.car.speed-b.car.yawRate*side,b.car.lateralSpeed+b.car.yawRate*arm);
                history.gravel.press(b.contact.wheelS[i],b.contact.wheelOffset[i],travel*Vehicle::dt,w,i);
            }
            history.deposit(b.contact.wheelS[i],b.contact.wheelOffset[i],velocity*Vehicle::dt,
                w.waterFilm,strip.mark,strip.shed);
        }
    }

    // World-space box contact also handles spins and offset lines on a bend.
    // A small hysteresis band counts a sustained rub as a single incident.
    enum class Separation { Clear, Near, Touch };
    static Separation impact(Vehicle& left,Vehicle& right) {
        const double dx=right.x-left.x,dy=right.y-left.y;
        constexpr double length=2.7,width=1.025,margin=.30;
        if(dx*dx+dy*dy>6.3*6.3)return Separation::Clear;
        struct Axis {double x,y;};
        const Axis a{std::cos(left.yaw),std::sin(left.yaw)};
        const Axis b{std::cos(right.yaw),std::sin(right.yaw)};
        const auto extent=[](Axis f,Axis n) {
            return length*std::abs(f.x*n.x+f.y*n.y)+width*std::abs(f.x*n.y-f.y*n.x);
        };
        double depth=10.;
        Axis normal{};
        for(Axis axis:{a,Axis{-a.y,a.x},b,Axis{-b.y,b.x}}) {
            const double distance=dx*axis.x+dy*axis.y;
            const double overlap=extent(a,axis)+extent(b,axis)-std::abs(distance);
            if(overlap< -margin)return Separation::Clear;
            if(overlap<depth) {
                depth=overlap;
                normal=distance>=0.?axis:Axis{-axis.x,-axis.y};
            }
        }
        if(depth<=0.)return Separation::Near;
        // The centre of the common span along the contact tangent supplies
        // distinct moment arms, even for a nose striking a sideways chassis.
        const Axis tangent{-normal.y,normal.x};
        const double spanA=extent(a,tangent),spanB=extent(b,tangent);
        const double delta=dx*tangent.x+dy*tangent.y;
        const double point=.5*((std::max)(-spanA,delta-spanB)+(std::min)(spanA,delta+spanB));
        const double armA=-point,armB=delta-point;
        const auto normalSpeed=[&](const Vehicle& v,Axis f,double arm) {
            return v.speed*(f.x*normal.x+f.y*normal.y)+v.lateralSpeed*(f.x*normal.y-f.y*normal.x)+v.yawRate*arm;
        };
        const double closing=normalSpeed(left,a,armA)-normalSpeed(right,b,armB);
        const double bias=(std::min)(.85,7.*depth);
        if(closing+bias<=0.)return Separation::Touch;
        const double inverse=1./left.setup.mass+1./right.setup.mass+
            armA*armA/left.setup.yawInertia+armB*armB/right.setup.yawInertia;
        const double impulse=(closing+bias+.06*(std::max)(0.,closing))/inverse;
        const auto apply=[&](Vehicle& v,Axis f,double arm,double force) {
            const double change=force/v.setup.mass;
            v.speed+=change*(f.x*normal.x+f.y*normal.y);
            v.lateralSpeed+=change*(f.x*normal.y-f.y*normal.x);
            v.yawRate+=arm*force/v.setup.yawInertia;
        };
        apply(left,a,armA,-impulse);
        apply(right,b,armB,impulse);
        return Separation::Touch;
    }

    void resolveContacts(Drive& d) {
        for(int i=0;i<fieldSize-1;++i) {
            auto& b=bots[i];
            for(int j=0;j<i;++j) {
                auto& a=bots[j];
                if(impact(a.car,b.car)==Separation::Touch) {
                    a.speed=a.car.speed;
                    b.speed=b.car.speed;
                }
            }
            if(d.lane() || d.run.servicing()){b.touchingPlayer=false;continue;}
            const auto result=impact(d.car,b.car);
            if(result==Separation::Clear)b.touchingPlayer=false;
            if(result!=Separation::Touch)continue;
            if(!b.touchingPlayer){++contacts;b.touchingPlayer=true;}
            b.speed=b.car.speed;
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
        lap=std::clamp(1+static_cast<int>(playerDistance/Circuit::Length),1,lapLimit);
        Pack traffic;
        for(const auto& b:bots)traffic[b.color]={b.s,b.offset,b.speed};
        for(auto& b:bots)moveRival(b,d,traffic);
        for(const auto& b:bots)layTracks(b,d.history);
        resolveContacts(d);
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
