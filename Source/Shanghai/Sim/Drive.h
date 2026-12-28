#pragma once
#include "Circuit.h"
#include "Session.h"
#include "Prologue.h"
#include "Vehicle.h"
#include "Contact.h"
#include "Walls.h"
#include "TrackHistory.h"

namespace shsim {
// Match the preview's 3 m barrier chords and straight pit wall panels.
// Three overlapping circles approximate the chassis at 240 Hz. At 100 m/s
// the car advances 0.42 m in a tick, well below the 1 m contact radius.
inline bool resolveWalls(const Circuit& track, Vehicle& car, double offset) {
    if(std::abs(offset)<5.0)return false;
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
                car.speed=(car.speed+closing*forward)*(1.-drag);
                car.lateralSpeed=(car.lateralSpeed+closing*right)*(1.-drag);
                car.yawRate*=0.55;
            }
            touched=true;
        }
    }
    return touched;
}

struct Drive {
    Circuit track;
    TrackHistory history;
    Vehicle car;
    Session run;
    Prologue prologue;
    Projection road{};
    DriverInput input{};
    double throttleDemand=0., brakeDemand=0.; // Before vehicle conditioning and immobilisation in the box.
    double remainder=0, spin=0;
    double kerbSound=0, looseSound=0;
    int paint=0;
    bool limiter=false, running=false;
    double wetness=0; // 0..1, preserved when restarting the same weather
    bool boost=false, drsRequest=false, drsAvailable=false;
    double wearMultiplier=1.; // Zero selects race-length scaling.
    int eventLaps=0;          // Practice / qualifying use real-time wear in auto.
    double wearRate() const {
        if(wearMultiplier>0.)return std::clamp(wearMultiplier,1.,5.);
        return !eventLaps?1.:eventLaps<=5?5.:eventLaps<=10?3.:eventLaps<=14?2.:1.;
    }
    int keyResponse=1; // 0 fine, 1 progressive, 2 quick. Persists across sessions.
    int pedalMode=1;  // Keyboard pedal slew only: direct, standard, soft.
    bool manualShift=false;
    bool keyAssist=true; // Grip-aware digital metering, independent of rate, ABS and TC.
    int brakeAssist=0, tractionAssist=0; // Explicitly opt in, 1 low / 2 high.

    // The command is a discrete edge, not a level sampled by every substep.
    // Selecting a direction never resets position, speed, tyres or lap state.
    bool shift(int delta) {
        if(!manualShift || run.servicing() || prologue.waiting())return false;
        const double shaft=(std::max)(car.shaftSpeed(),car.speed/WheelState::radius);
        return car.gearbox.paddle(car.gear,delta,shaft,car.setup.finalTrim);
    }
    bool toggleReverse() {
        if(run.servicing() || prologue.waiting() ||
           std::hypot(car.speed,car.lateralSpeed)>.5 || std::abs(car.yawRate)>.5)return false;
        car.gear=car.gear<0?1:-1;
        car.gearbox={};
        return true;
    }

    double keyHoldSeconds() const { return keyTime_; }
    void releaseSteering() {
        clearHold();
        // Remove the command, never teleport the steering rack.
        if(input.steeringSource==SteeringSource::Keys)input.steer=0.;
        input.counterKey=false;
    }

    // Authored time-trial zones for the back straight and main straight.
    // The latter straddles the control line. No opponent gap is required.
    static bool drsZone(double s) {
        return (s>=3710. && s<4630.) || s>=5280. || s<355.;
    }

    void place(double station, double right=0, double speed=0) {
        history.disconnect();
        auto a=track.at(station);
        car=Vehicle{};
        car.wearMultiplier=wearRate();
        car.fitTyres(run.compound);
        drsAvailable=false;
        // Three example setups. No real-world team telemetry is implied.
        auto& cfg=car.setup;
        if(paint==0) { // Responsive turn-in
            cfg.yawInertia=1070; cfg.frontAeroShare=.432;
            cfg.pitchInertia=1080.; cfg.rollInertia=179.;
            cfg.rearRate=1.065; cfg.pitchBypass=.32; cfg.rollBypass=.22;
            cfg.reboundBias=.12;
            cfg.frontRollShare=.50; cfg.rackResponse=.040;
            cfg.steeringGain=1.035; cfg.diffDrive=.145; cfg.diffCoast=.042;
        } else if(paint==1) { // Low drag and steady on centre
            cfg.finalTrim=.985; cfg.wheelPower=722000.;
            cfg.aeroDrag=.83; cfg.aeroLift=2.32;
            cfg.yawInertia=1180; cfg.frontAeroShare=.410;
            cfg.pitchInertia=1180.; cfg.rollInertia=198.;
            cfg.spring=224000.; cfg.damper=8570.; cfg.rearRate=1.035;
            cfg.pitchBypass=.25; cfg.rollBypass=.18; cfg.reboundBias=.16;
            cfg.frontBar=41000.; cfg.rearBar=27000.;
            cfg.frontRollShare=.54; cfg.rackResponse=.052;
            cfg.steeringGain=.955; cfg.frontBrakeShare=.586;
            cfg.diffDrive=.165; cfg.diffCoast=.058; cfg.diffViscosity=31.;
        } else { // Larger aero load, less front brake bias
            cfg.finalTrim=1.014; cfg.wheelPower=729000.;
            cfg.aeroLift=2.72; cfg.aeroDrag=.93;
            cfg.yawInertia=1110; cfg.frontAeroShare=.425;
            cfg.pitchInertia=1130.; cfg.rollInertia=188.;
            cfg.spring=244000.; cfg.damper=8360.; cfg.rearRate=1.085;
            cfg.pitchBypass=.29; cfg.rollBypass=.20;
            cfg.frontBar=35500.; cfg.rearBar=33700.;
            cfg.frontBrakeShare=.574; cfg.diffDrive=.128; cfg.diffCoast=.051;
        }
        // Match the axle reactions before the first driving tick. Parked
        // cars have no slip or aero load. The first solve owns all history.
        const double halfWeight=.5*cfg.mass*9.81;
        for(int i=0;i<4;++i)
            car.wheels[i].load=halfWeight*(i<2?cfg.rearArm:cfg.frontArm)/(cfg.frontArm+cfg.rearArm);
        car.x=a.x-right*std::sin(a.yaw);
        car.y=a.y+right*std::cos(a.yaw);
        car.yaw=a.yaw;
        car.speed=speed;
        car.selectAtSpeed();
        road=track.project(car.x,car.y);
        input={};
        throttleDemand=brakeDemand=0.;
        clearHold();
        remainder=0;
        kerbSound=looseSound=0;
    }
    bool confirmRadio() { return prologue.confirm(run); }
    // 0 time trial, 1 T13 approach, 2 box practice, 5 interactive opening.
    // RaceControl owns modes 3 and 4 and uses a fresh time-trial drive.
    void reset(int start=0, int setup=0) {
        eventLaps=0;
        history.reset();
        run=Session{};
        prologue=Prologue{};
        boost=drsRequest=false;
        paint=std::clamp(setup,0,2);
        spin=0; running=(start==1); limiter=start==2 || start==5;
        if(start==5){
            prologue.begin(run);
            place(Session::boxS,Session::boxOffset);
            return;
        }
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
        const auto previousWheels=car.wheels;
        const double charge=car.ersCharge;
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
        // Recovery changes pose and cancels motion. It cannot refill the
        // battery, restore worn tyres or cool hot brakes.
        car.ersCharge=charge;
        for(int i=0;i<4;++i) {
            auto& now=car.wheels[i];
            const auto& old=previousWheels[i];
            now.tyreTemp=old.tyreTemp;
            now.gasTemp=old.gasTemp;
            now.pressure=old.pressure;
            now.brakeTemp=old.brakeTemp;
            now.wear=old.wear;
            now.reserve=old.reserve;
            now.pierced=old.pierced;
            now.breach=old.breach;
            now.collapse=old.collapse;
            now.supportLoad=old.supportLoad;
            static_cast<TreadHistory&>(now)=old;
            now.rollingAngle=old.rollingAngle;
        }
        run.valid=false;
        limiter=pit;
    }
    bool lane() const {
        return (road.s>=5050 || road.s<=230) && road.offset>8 && road.offset<=18;
    }
private:
    double keyTime_=0., keyTravel_=0.;
    int keySide_=0;

    void clearHold() { keyTime_=keyTravel_=0.; keySide_=0; }

    double keyDemand(double direction) {
        const int side=(direction>0.)-(direction<0.);
        if(!side || side!=keySide_)clearHold();
        if(!side)return 0.;
        keySide_=side;
        keyTime_+=Vehicle::dt;
        // Integrate a speed-dependent clock, not the previous steering lock.
        // A change in road speed cannot skip ahead on the hold curve.
        const double speed2=car.speed*car.speed;
        const double duration=.365+.43*speed2/(speed2+800.);
        constexpr double scales[]={1.21,1.,.79};
        const double full=duration*scales[std::clamp(keyResponse,0,2)];
        // Reduce additional wind-on at front saturation. When the player
        // steers into a rear slide, shorten only the remaining hold ramp.
        const auto feel=keyAssist?CornerResponse::read(car,direction):CornerResponse{1.,1.};
        keyTravel_=(std::min)(1.,keyTravel_+Vehicle::dt*feel.wind*feel.catchRate/full);
        const double t=keyTravel_;
        // A small linear term gives feedback from the first physics tick.
        // The quintic ramps up gently, then settles near full lock.
        const double ease=t*t*t*(10.+t*(6.*t-15.));
        // Reduce very short taps by up to one third. Restore the original
        // linear contribution smoothly before sustained lock or a long turn.
        const double linear=.10+.05*paving::smooth(t/.38);
        // Attenuate only the beginning of a key press. The same hold still
        // reaches full rack. Stick and wheel requests bypass this curve.
        const double correction=paving::smooth((car.speed-11.)/39.)*(1.-paving::smooth(t/.47));
        return side*(linear*t+(1.-linear)*ease)*(1.-correction*(.18+.14*wetness));
    }

    bool wingAllowed(double brake) const {
        return drsZone(road.s) && !car.limpMode() && !limiter && !run.servicing() && !lane()
            && wetness<=.10 && brake<.001 && input.brake<.001 && car.speed>=20.
            && std::abs(road.offset)<=surfaceAt(road.s).halfWidth
            && std::cos(car.yaw-track.at(road.s).yaw)>.5;
    }
    void aimAtBox() {
        const auto box=track.at(Session::boxS);
        car.yaw=std::atan2(box.y+Session::boxOffset*std::cos(box.yaw)-car.y,
                           box.x-Session::boxOffset*std::sin(box.yaw)-car.x);
    }
    // A binary pedal cannot ease off as aero load falls. Estimate one
    // common straight-line pressure from the preceding axle reactions and
    // the fitted tyres, using the less grippy strip currently under each
    // axle. Do not inspect wheel slip or sample grip ahead.
    // A wet kerb or an unloaded inside tyre can still lock independently.
    double keyBrakeCeiling(const GroundForces& ground) const {
        const auto& setup=car.setup;
        const auto& tread=TyreSpec::get(car.compound);
        double pressure=1.;
        for(int axle=0;axle<2;++axle) {
            const double bias=axle ? 1.-setup.frontBrakeShare : setup.frontBrakeShare;
            double capacity=0.;
            for(int i=2*axle;i<2*axle+2;++i) {
                const auto& w=car.wheels[i];
                // Previous contact forces already include tyre relaxation.
                // Keep some braking authority even at saturated cornering,
                // then restore pressure as the outside tyre unwinds.
                const double lateral=w.capacity>1. ?
                    std::clamp(std::abs(w.lateralForce)/w.capacity,0.,.95) : 0.;
                capacity+=w.load*w.loadSensitivity()*w.tyreGrip(car.compound)
                         *std::sqrt(1.-lateral*lateral);
            }
            const auto available=[&](int i){
                return ground.friction[i]*tread.waterScale(ground.film(i),car.speed);
            };
            const double surface=(std::min)(available(2*axle),available(2*axle+1));
            const double peak=capacity*setup.peakMu*surface;
            // With local grip in the estimate, keep a 1.5 percent reserve.
            pressure=(std::min)(pressure,.985*peak/(setup.maxBrakeForce*bias));
        }
        // Keep positive holding pressure at walking pace. Release the
        // estimator below the slip solver's regularisation speed.
        return 1.-(1.-pressure)*std::clamp((car.speed-1.)/2.5,0.,1.);
    }

    void conditionInput(const DriverInput& demand,const GroundForces& ground) {
        auto slew=[](double current,double target,double rate){
            return current+std::clamp(target-current,-rate*Vehicle::dt,rate*Vehicle::dt);
        };
        // Keep the active pedal source until fully released. A lifted
        // analogue trigger must not inherit keyboard filtering at zero.
        input.manualShift=manualShift;
        input.freePower=!keyAssist && demand.digitalThrottle;
        input.brakeAssist=std::clamp(brakeAssist,0,2);
        input.tractionAssist=std::clamp(tractionAssist,0,2);
        const double keyRate=pedalMode==0?2.45:pedalMode==2?.65:1.;
        if (demand.throttle>0.) {
            input.axisThrottle=demand.axisThrottle;
            input.digitalThrottle=demand.digitalThrottle;
        }
        if (demand.brake>0.) {
            input.axisBrake=demand.axisBrake;
            input.digitalBrake=demand.digitalBrake;
        }
        const double corner=std::clamp(std::abs(input.steer)/.15,0.,1.);
        const bool keyboard=keyAssist && (input.steeringSource==SteeringSource::Keys ||
                            demand.steeringSource==SteeringSource::Keys);
        // With binary keys the player cannot feather the pedals. Meter the
        // throttle on corner exit and ease pressure as steering winds on.
        // Analogue pedals keep full travel even when used with keyboard steering.
        // Meter the digital pedal as the loaded rear contact loses its
        // longitudinal reserve. No throttle ceiling or wheel speed rewrite.
        const double rearFilm=.5*(ground.film(2)+ground.film(3));
        const double used=.5*(car.wheels[2].utilization+car.wheels[3].utilization);
        const double feather=keyboard?corner*(.62*rearFilm+.35*paving::smooth((used-.6)/.4)):0.;
        double rise=demand.throttle>input.throttle?3.1-(keyboard?1.15*corner:0.)-feather:11.;
        if(keyAssist && demand.digitalThrottle && demand.throttle>input.throttle && car.speed>2.) {
            // Only feather additional W-key travel. Ignore negative slip
            // under braking and an unloaded inside wheel crossing a kerb.
            const auto excess=[](const WheelState& wheel){
                return paving::smooth((wheel.relaxedRatio-.047)/.113)
                     * paving::smooth((wheel.load-300.)/1100.);
            };
            const double powerSlip=(std::max)(excess(car.wheels[2]),excess(car.wheels[3]));
            rise*=1.-(.32+.19*rearFilm)*powerSlip*paving::smooth((car.speed-2.)/5.);
        }
        // A held key can only add to a simultaneous pedal. The portion
        // already requested by the wheel or trigger retains its axis rate.
        if(input.digitalThrottle)rise*=keyRate;
        const double metered=slew(input.throttle,demand.throttle,input.axisThrottle?19.:rise);
        if(demand.digitalThrottle && demand.throttleFloor>input.throttle) {
            const double pedalValue=slew(input.throttle,demand.throttleFloor,19.);
            input.axisThrottle=pedalValue>=metered;
            input.throttle=(std::max)(pedalValue,metered);
        }else input.throttle=metered;
        double targetBrake=keyAssist && demand.digitalBrake && car.wheels[0].spinPrimed
            ? (std::min)(demand.brake,keyBrakeCeiling(ground)) : demand.brake;
        if(keyboard && !input.axisBrake && car.speed>1. && corner>0.) {
            const double air=std::clamp(car.speed*car.speed/4900.,0.,1.);
            const double traction=TyreSpec::get(car.compound).waterScale(wetness,car.speed);
            const double ramp=corner*corner*(3.-2.*corner);
            targetBrake=(std::min)(targetBrake,1.-ramp*(1.-(.145+.20*air)*traction));
        }
        // A simultaneous analogue command must not lose authority because
        // S is held. Keep the physical release rate until that axis lets go.
        if(demand.pedalFloor>0. && demand.pedalFloor>=targetBrake) {
            targetBrake=demand.pedalFloor;
            input.axisBrake=true;
            input.digitalBrake=false;
        }
        // Binary release bleeds pressure at the same pace as application.
        // Keep the faster unload when a held pedal must follow lost grip.
        const bool release=input.digitalBrake && demand.brake==0.;
        const double press=targetBrake>input.brake || release ?
            6.8*(input.digitalBrake?keyRate:1.) : 10.;
        input.brake=slew(input.brake,targetBrake,input.axisBrake?23.:press);
        const auto source=demand.steeringSource;
        input.counterKey=source==SteeringSource::Keys && demand.steer*car.steering<0.;
        if(source!=SteeringSource::Keys)clearHold();
        if(source!=SteeringSource::Neutral && source!=input.steeringSource) {
            // Do not reinterpret keyboard lock as full mechanical lock
            // when the wheel starts reporting a nonzero axis.
            input.steer=std::clamp(car.steering/car.steeringRange(source),-1.,1.);
            input.steeringSource=source;
        }
        if(input.steeringSource==SteeringSource::Keys) {
            const double requested=keyDemand(demand.steer);
            // Trail braking with keys: use delivered pedal pressure, not the
            // S key edge. A tap no longer dumps steering, and releasing S
            // restores steering as braking actually fades. The progressive
            // clock and the physical rack still bound the driver's demand.
            const double rampBrake=paving::smooth(input.brake/.28);
            const double braking=rampBrake*std::clamp(car.speed/14.,0.,1.);
            const double lean=std::clamp((car.speed-18.)/27.,0.,1.);
            const double reserve=(.42-.17*lean)*TyreSpec::get(car.compound).waterScale(wetness,car.speed);
            const double limit=(!keyAssist || input.axisBrake) ? 1. : 1.-braking*(1.-reserve);
            const double target=std::clamp(requested,-limit,limit);
            // Shed old lock quickly. Reverse through centre before applying
            // the other direction; a brake release cannot dump full lock.
            const bool reversing=input.steer*target<0.;
            const bool unload=reversing || std::abs(target)<std::abs(input.steer);
            // Drop the pending old-side command as well as the hold clock.
            // Otherwise a short countersteer followed by release can add
            // the old lock back while the rack is still returning.
            input.steer=reversing ? 0. : slew(input.steer,target,unload?10.5:5.8);
        } else if(input.steeringSource==SteeringSource::Rim) {
            input.steer=demand.steer;
        } else {
            const double rate=input.steeringSource==SteeringSource::Stick?12.:(demand.steer==0.?6.:3.5);
            input.steer=slew(input.steer,demand.steer,rate);
        }
    }

public:
    void tick(DriverInput demand) {
        if(prologue.waiting())return;
        throttleDemand=std::clamp(demand.throttle,0.,1.);
        brakeDemand=std::clamp(demand.brake,0.,1.);
        const bool moving=running || demand.throttle>.01;
        auto patches=moving && !run.servicing() ? contactAt(track,car,wetness) : Contact{};
        if(moving && !run.servicing())history.apply(patches);
        conditionInput(demand,patches.forces);
        if(!moving) {
            // Parked steering is visible before launch; lap clock and
            // wheel temperatures remain untouched until the car moves.
            car.advanceRack(input);
            if(car.gearbox.remaining>0)--car.gearbox.remaining;
            return;
        }
        running=true;
        car.wearMultiplier=wearRate();
        input.limiter=limiter;
        input.boost=boost && !limiter && !lane() && demand.brake<.001;
        input.drs=drsRequest && wingAllowed(demand.brake);
        const int previousStops=run.stops;
        const double oldX=car.x,oldY=car.y,oldYaw=car.yaw;
        if(run.servicing()) {
            input={};clearHold();car.speed=car.lateralSpeed=car.yawRate=0;
            GroundForces pit;
            pit.wetness=wetness;
            car.step(input,1.,pit);
        }else{
            // Catch short contacts between audio blocks at low render rates.
            kerbSound=(std::max)(patches.onKerb,kerbSound*.91);
            looseSound=(std::max)(patches.loose,looseSound*.93);
            car.step(input,1.,patches.forces);
        }
        history.record(patches,car,oldX,oldY,oldYaw,!run.servicing(),&track);
        looseSound=(std::max)(looseSound,.58*history.fragments.impact);
        road=track.project(car.x,car.y);
        if(resolveWalls(track,car,road.offset)){
            road=track.project(car.x,car.y);
            run.valid=false;
        }
        run.step(road.s,road.offset,car.speed,surfaceAt(road.s).halfWidth);
        if(run.stops!=previousStops) {
            car.fitTyres(run.compound);
            car.gearbox={};
            car.gear=1; // A driver reversing onto the marks leaves facing forwards.
        }
        // Keep the legacy HUD in sync. The per-wheel contact model already
        // accounts for temperature and wear, so never multiply by run.grip().
        run.temperature=run.wear=0.;
        for(const auto& wheel:car.wheels) {
            run.temperature+=.25*wheel.tyreTemp;
            run.wear=(std::max)(run.wear,wheel.wear);
        }
        prologue.update(run,road.s);
        drsAvailable=wingAllowed(demand.brake);
        if(!drsAvailable)car.drsOpen=false;
        spin=std::fmod(spin+car.speed*Vehicle::dt/.355,6.283185307);
        // Last-resort reset for gaps between barriers and ambiguous projections.
        if(std::abs(road.offset)>24)recover();
    }
    void advance(double frameSeconds, DriverInput demand, double wetTarget=-1.) {
        if(prologue.waiting())return;
        remainder+=std::clamp(frameSeconds,0.,.125);
        while(remainder+1e-12>=Vehicle::dt) {
            remainder-=Vehicle::dt;
            if (wetTarget>=0.) {
                constexpr double step=.09*Vehicle::dt;
                wetness+=std::clamp(std::min(1.,wetTarget)-wetness,-step,step);
            }
            tick(demand);
        }
    }
};
} // namespace shsim
