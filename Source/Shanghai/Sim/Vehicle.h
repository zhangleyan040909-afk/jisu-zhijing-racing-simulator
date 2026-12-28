#pragma once

#include "WheelDynamics.h"
#include "CornerResponse.h"
#include "Transaxle.h"
#include "TyreProfile.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace shsim {

// Generic covers existing fixed-step replays. Neutral preserves the last
// active device while the steering unwinds, including a wheel crossing zero.
enum class SteeringSource { Generic, Keys, Stick, Rim, Neutral };

// SI throughout. Body X is forward, Y is right, yaw increases clockwise.
struct DriverInput {
    double throttle = 0;
    double brake = 0;
    double steer = 0;
    bool limiter = false;
    bool boost = false, drs = false;
    SteeringSource steeringSource = SteeringSource::Generic;
    bool axisThrottle = false, axisBrake = false;
    bool digitalBrake = false; // True only when a held key supplies brake pressure.
    double pedalFloor = 0.;     // Keep simultaneous analogue pressure available.
    bool digitalThrottle = false;
    double throttleFloor = 0.; // Analogue demand also present under the key.
    bool counterKey = false;   // An opposing key is physically down while winding off.
    int brakeAssist=0, tractionAssist=0;
    bool manualShift=false, freePower=false;
};

// First-pass generic single-seater calibration, not team data.
struct VehicleSetup {
    double mass = 800;             // kg
    double yawInertia = 1120;      // kg m^2
    double frontArm = 1.84;        // CG to front axle, m
    double rearArm = 1.56;
    double track = 1.61;           // hub mounting centres in the mesh frame
    constexpr double contactTrack(bool front) const {
        return track-2.*coachwork::TyreProfile::fitted(front).dish;
    }
    double cgHeight = 0.30;
    double pitchInertia = 1120.;  // kg m^2 about body Y
    double rollInertia = 186.;    // kg m^2 about body X
    double pitchBypass = .26;     // geometric part of braking/drive transfer
    double rollBypass = .21;      // geometric part of lateral transfer
    double frontRollShare = 0.52; // front share of geometric roll transfer
    double frontBrakeShare = 0.58;
    double frontAeroShare = 0.420;
    double aeroLift = 2.50;        // downforce = coefficient * speed^2, SI
    double aeroDrag = 0.87;
    double peakMu = 1.78;
    double stiffness = 15.5;       // cornering stiffness / vertical load, rad^-1
    double maxDriveForce = 11900;
    double wheelPower = 725000;    // W
    double finalTrim = 1.;        // final-drive multiplier
    double maxBrakeForce = 42200;
    double spring = 235000;        // N/m per corner
    double damper = 8300;          // N s/m, near zero speed
    double rearRate = 1.;          // rear-to-front wheel spring rate
    double reboundBias = .14;      // damper force asymmetry on extension
    double damping(double rate) const {
        // A digressive valve keeps the damper dissipative in both
        // directions without giving sharp kerb edges a linear impulse.
        const double fast=rate/.24;
        const double valve=.64+.36/(1.+fast*fast);
        const double direction=rate/std::sqrt(rate*rate+.03*.03);
        return damper*rate*valve*(1.-reboundBias*direction);
    }
    double frontInertia = 1.06, rearInertia = 1.29; // kg m^2 rotating mass
    double staticFloor = .044;     // m
    double battery = 4.e6;         // J
    double motorPower = 120000;    // W, maximum at the rear wheels
    double rackResponse = .044;    // s, filtered keyboard and gamepad response
    double steeringGain = 1.;      // speed-sensitive rack only
    double scrubRadius = .009; // signed ground offset at front steering pivots, m
    double frontBar = 37000., rearBar = 29000.; // N/m against wheel travel difference
    double ackermann = .58;        // fraction of ideal kinematic correction
    double diffPreload = 20.;      // baseline clutch torque capacity, N m
    double diffDrive = .14;        // fraction of commanded shaft torque
    double diffCoast = .049;       // fraction of applied rear brake torque
    double diffViscosity = 26.;    // N m per rad/s of rear shaft difference
};

struct GroundForces {
    std::array<double,4> friction{{1.,1.,1.,1.}};
    double uphill = 0., riseRight = 0., resistance = 0.;
    std::array<double,4> bump{};    // local kerb relief above the road bed, m
    double wetness = 0.;
    std::array<double,4> filmCorrection{};
    double film(int i) const {return std::clamp(wetness+filmCorrection[i],0.,1.);}
    std::array<double,4> gravelCover{}, grassCover{};
    static constexpr std::array<double,3> skidStations{{.68,-.295,-1.27}}; // m along plank
    std::array<double,3> skidRise{}; // m above the bed plane at the sliders
    bool hasSkidSamples=false;
    double normalAccel = 0.; // upward road-bed acceleration, m/s^2
    std::array<double,4> gravelYield{}; // fractional change in bulldozing resistance
    std::array<double,4> rollingLoss{}; // localized drag coefficients, s^-1
};

// Small-angle sprung motion relative to the local road plane. Each corner
// sees the SAME mass, pitch and roll state. No diagonal twist mode exists.
struct BodyMotion {
    double heave=0., dive=0., lean=0.;       // m down, rad nose down, rad right down
    double heaveRate=0., diveRate=0., leanRate=0.;
    double travel(double x,double y) const {return heave+x*dive+y*lean;}
    double velocity(double x,double y) const {return heaveRate+x*diveRate+y*leanRate;}
};

struct Vehicle {
    static constexpr double dt = 1.0 / 240.0;
    static constexpr double pitSpeed = 80.0 / 3.6;

    double x = 0, y = 0, yaw = 0;
    double speed = 0, rpm = 4100, slip = 0;
    int gear = 1;
    Transaxle gearbox{};
    double lateralSpeed = 0, yawRate = 0, steering = 0;
    double longitudinalAccel = 0, lateralAccel = 0, downforce = 0;
    double frontDownforce = 0.; // N, rear contribution is downforce-frontDownforce
    double contactAccel = 0.; // longitudinal force below CG divided by mass
    std::array<WheelState, 4> wheels{};   // FL, FR, RL, RR
    VehicleSetup setup{};
    BodyMotion body{};
    int compound = 1;
    double wearMultiplier=1.;
    // Actual valve and engine command fractions, distinct from pedal travel.
    std::array<double,4> brakeValve{{1.,1.,1.,1.}};
    double tractionValve=1.;
    double ersCharge = .70;         // 0..1
    double ersPower = 0;            // kW at the axle, negative on regeneration
    double floorHeight = .044;      // m
    double floorContact = 0., floorDrag = 0.; // 0..1 skid block compression, N
    double skidWatts=0., skidX=0.; // dissipated W, dominant slider x (m)
    double skidLoad=0., skidPitch=0., skidSide=0., skidYaw=0.; // N, Nm, N, Nm
    bool drsOpen = false;
    double diffTorque = 0.;        // N m, positive when RR transfers to RL

    static constexpr double rackLock = .489; // radians at centre of axle
    double steeringRange(SteeringSource source) const {
        if (source==SteeringSource::Rim) return rackLock;
        return (std::min)(rackLock,setup.steeringGain*(.010+.479/(1.+speed*speed/360.)));
    }

    // Inner front wheel steers farther than the outer one. Use the same
    // geometry for visual steering and for both tyre-patch velocities.
    double roadWheelAngle(int index) const {
        if (index!=0 && index!=1) return 0.;
        const double hubOffset=(index==0 ? -.5 : .5)*setup.track;
        const double t=std::tan(steering);
        return std::atan2(t,1.-hubOffset*setup.ackermann*t/(setup.frontArm+setup.rearArm));
    }

    // Estimated axle moment (N m), before any steering rack or hardware
    // gain. Positive rightward cornering force tends to unwind to the left.
    double frontTrailTorque() const {
        return (wheels[0].aligningMoment+wheels[1].aligningMoment)*std::clamp(std::abs(speed)/4.,0.,1.);
    }

    void fitTyres(int type) {
        compound = std::clamp(type, 0, TyreSpec::count-1);
        for (auto& wheel : wheels) wheel.fitTyre();
        brakeValve.fill(1.);
        tractionValve=1.;
        diffTorque=0.;
    }

    double shaftSpeed() const {
        return wheels[2].spinPrimed && wheels[3].spinPrimed
            ? .5*(wheels[2].angularSpeed+wheels[3].angularSpeed) : speed/WheelState::radius;
    }

    void selectAtSpeed() {
        const double shaft=speed/WheelState::radius;
        gearbox={};
        gear=Transaxle::select(shaft,setup.finalTrim);
        rpm=std::clamp(shaft*Transaxle::toRpm*Transaxle::ratio(gear,setup.finalTrim),Transaxle::idle,14500.);
    }

    bool limpMode() const {
        return wheels[0].failed() || wheels[1].failed() || wheels[2].failed() || wheels[3].failed();
    }

    void advanceRack(const DriverInput& input) {
        const bool wheelInput = input.steeringSource==SteeringSource::Rim;
        const double target = std::clamp(input.steer, -1., 1.) * steeringRange(input.steeringSource);
        const bool returning = input.steeringSource==SteeringSource::Keys && input.counterKey;
        // A key change cancels the old direction immediately. Keep both
        // the rack rate limit and the normal progressive wind-on after centre.
        const double response = wheelInput ? .016 : setup.rackResponse*(returning?.62:1.);
        const double rate = wheelInput ? 4.8 : 3.2;
        steering += std::clamp((target-steering)*(dt/response), -rate*dt, rate*dt);
    }

    // Split off the internal rear clutch impulse before the four tyre solves.
    // For equal rear inertias, implicit viscous coupling reduces the speed
    // difference by 1/(1+2*c*dt/I). Capacity limits the impulse further.
    // This cannot add axle momentum, make an unpowered axle speed up or
    // reverse the shaft speed ordering. It is not part of electrical regen.
    double rearTransfer(double driveDemand,double brakeDemand) const {
        const auto& left=wheels[2];
        const auto& right=wheels[3];
        if(!left.spinPrimed || !right.spinPrimed)return 0.;
        const double capacity=setup.diffPreload+WheelState::radius*
            (driveDemand*setup.diffDrive+brakeDemand*setup.diffCoast);
        if(capacity<=0. || setup.diffViscosity<=0.)return 0.;
        const double delta=right.angularSpeed-left.angularSpeed;
        const double gain=setup.diffViscosity/(1.+2.*setup.diffViscosity*dt/setup.rearInertia);
        return std::clamp(gain*delta,-capacity,capacity);
    }

    // Rigid sprung platform plus four independent high-frequency wheel
    // responses. Quasi-static weight includes each upright, exactly once.
    void suspension(double weight,double totalLoad,double frontLoad,const GroundForces& road,
                    double aeroMoment=0.) {
        const auto& cfg=setup;
        const double length=cfg.frontArm+cfg.rearArm;
        const double brakeTransfer=-cfg.mass*contactAccel*cfg.cgHeight/length;
        const double overturn=-cfg.mass*lateralAccel*cfg.cgHeight;
        double vertical=totalLoad, pitch=frontLoad*length-totalLoad*cfg.rearArm, roll=overturn+aeroMoment;
        auto bump=road.bump;
        for(int i=0;i<4;++i) {
            auto& w=wheels[i];
            bump[i]=w.wheelRelief(road.bump[i],speed,dt);
            bump[i]-=.0014*w.flatAt(w.rollingAngle)+w.collapse;
            // The bed itself yields under the loaded tyre. Feeding each 4 ms
            // cut straight into the damper as a rigid step unloads the wheel,
            // followed by a rebound on the next step. Let the tyre and loose
            // layer follow that relief over a finite settling time. No delay
            // is applied here to hard pavement or kerb samples.
            if(road.gravelCover[i]>0.) {
                const double response=dt/(dt+.024*road.gravelCover[i]);
                bump[i]=w.lastBump+response*(bump[i]-w.lastBump);
            }
        }
        double sum=0.;
        for(int axle=0;axle<2;++axle) {
            const bool front=axle==0;
            const double offsetX=front?cfg.frontArm:-cfg.rearArm;
            const double half=.5*cfg.contactTrack(front);
            const double staticLoad=.5*weight*(front?cfg.rearArm:cfg.frontArm)/length;
            const double directPitch=.5*brakeTransfer*cfg.pitchBypass*(front?1.:-1.);
            const double directRoll=overturn*cfg.rollBypass*
                (front?cfg.frontRollShare:1.-cfg.frontRollShare)/(2.*half);
            const int left=2*axle;
            const double twist=bump[left]-bump[left+1]-2.*half*body.lean;
            const double bar=twist*(front?cfg.frontBar:cfg.rearBar);
            for(int k=0;k<2;++k) {
                const int i=left+k;
                const double side=k==0?-1.:1., offsetY=side*half;
                auto& wheel=wheels[i];
                // Vertical geometry transfers a fraction of the moment
                // directly at the hub. The rest passes through the springs.
                const double base=staticLoad+directPitch+side*(directRoll-bar);
                const double travel=body.travel(offsetX,offsetY)+bump[i];
                const double slew=(bump[i]-wheel.lastBump)/dt;
                const double rate=body.velocity(offsetX,offsetY)+std::clamp(slew,-.85,.85);
                const double stop=(std::max)(0.,travel-.032);
                const double spring=cfg.spring*(front?1.:cfg.rearRate)*(travel+66.*stop*stop);
                wheel.load=(std::max)(0.,base+spring+cfg.damping(rate));
                wheel.lastBump=bump[i];
            }
            const double axleLoad=wheels[left].load+wheels[left+1].load;
            sum+=axleLoad;
            vertical-=axleLoad;
            pitch-=offsetX*axleLoad;
            roll-=half*(wheels[left+1].load-wheels[left].load);
        }
        // Semi-implicit Euler. Mechanical limits bound motion even if terrain
        // is reset while unloaded. Preserve the rebound velocity at a stop.
        const auto integrate=[](double& position,double& rate,double force,double inertia,double limit) {
            rate+=dt*force/inertia;
            position+=dt*rate;
            if(std::abs(position)>limit) {
                if(rate*position>0.)rate=0.;
                position=std::clamp(position,-limit,limit);
            }
        };
        integrate(body.heave,body.heaveRate,vertical,cfg.mass,.055);
        integrate(body.dive,body.diveRate,pitch,cfg.pitchInertia,.025);
        integrate(body.lean,body.leanRate,roll,cfg.rollInertia,.048);
        for(int i=0;i<4;++i) {
            const double offsetX=i<2?cfg.frontArm:-cfg.rearArm;
            const double offsetY=(i%2==0?-.5:.5)*cfg.contactTrack(i<2);
            auto& wheel=wheels[i];
            wheel.bodyRate=body.velocity(offsetX,offsetY);
            wheel.compression=std::clamp(body.travel(offsetX,offsetY)+bump[i],-.023,.042);
            // Distribute the slowly varying suspension demand first.
            // The planar solver receives the instantaneous contact force.
            wheel.load=sum>1. ? wheel.load*totalLoad/sum :
                .5*(i<2?frontLoad:totalLoad-frontLoad);
            wheel.resolveHop(road.bump[i],i<2,dt);
        }
    }

    // Four effective pressure samples. Downforce is apportioned to front
    // and rear axle equivalents. Their left/right imbalance acts in roll.
    // Heights use the body state at the start of this tick, not last tick's
    // compressed wheel travel. DRS removes load only from the rear.
    double groundEffect(const GroundForces& road,double support=7848.) {
        // Short, one-sided kerbs rarely pass under the central skid strip.
        // Use the full mean for mild paired resurfacing and taper a split
        // kerb's influence as the across-track height difference increases.
        const auto roadCentre=[](double a,double b) {
            const double split=std::clamp((std::abs(a-b)-.004)/.020,0.,1.);
            return .5*(a+b)*(1.-.85*split*split*(3.-2.*split));
        };
        const double frontRise=roadCentre(road.bump[0],road.bump[1]);
        const double rearRise=roadCentre(road.bump[2],road.bump[3]);
        const auto centreGap=[&](double station) {
            const double t=(station+setup.rearArm)/(setup.frontArm+setup.rearArm);
            return setup.staticFloor-body.travel(station,0.)-(rearRise+t*(frontRise-rearRise));
        };
        const double nose=centreGap(1.26),tail=centreGap(-1.07);
        floorHeight=(std::max)(0.,.5*(nose+tail));

        // Extra suction as the gap closes. Below 15 mm flow restriction
        // reduces suction. Map values are design parameters, not team CFD.
        const auto factor=[](double gap) {
            return 1.+.075*std::clamp((.035-gap)/.018,-1.,1.)
                     -.34*std::clamp((.015-gap)/.012,0.,1.);
        };
        constexpr double arm=.49;
        const double base=setup.aeroLift*speed*speed;
        double torque=0.;
        const auto pair=[&](double height,double split) {
            // Equal gaps share one pressure value. Subtract pressure
            // factors before scaling to avoid a one-sided contracted
            // multiply leaking a fictitious roll moment into a straight.
            const double halfLoad=.5*base*split;
            const double left=factor(height+arm*body.lean);
            if(body.lean==0.)return 2.*halfLoad*left;
            const double right=factor(height-arm*body.lean);
            torque+=arm*halfLoad*(right-left);
            return halfLoad*(left+right);
        };
        frontDownforce=pair(nose,setup.frontAeroShare);
        const double rear=pair(tail,1.-setup.frontAeroShare);
        downforce=frontDownforce+rear-(drsOpen?.10*base:0.);
        // Three compliant skid blocks project 11 mm below the reference
        // plane. Additional loaded-radius loss is relative to static sag.
        // Synthetic flat rigs can omit the explicit centreline samples.
        const double squash=std::clamp(downforce/4200000.,0.,.007);
        const double available=(std::max)(0.,support+downforce);
        const double mu=.32-.14*std::clamp(road.wetness,0.,1.);
        skidWatts=skidX=skidLoad=skidPitch=skidSide=skidYaw=floorContact=floorDrag=0.;
        double strongest=0.;
        for(int i=0;i<3;++i) {
            const double station=GroundForces::skidStations[i];
            const double gap=road.hasSkidSamples ?
                setup.staticFloor-body.travel(station,0.)-road.skidRise[i] : centreGap(station);
            const double depth=.011+squash-gap;
            if(depth<=0. || available<=0.)continue;
            const double reaction=std::clamp(310000.*depth+1250.*body.velocity(station,0.),
                                              0.,available*.14);
            if(reaction<=0.)continue;
            floorContact=(std::max)(floorContact,(std::min)(1.,depth/.006));
            skidLoad+=reaction;
            skidPitch+=reaction*station;
            const double vy=lateralSpeed+station*yawRate;
            const double drag=mu*reaction/(std::max)(1.,std::hypot(speed,vy));
            floorDrag+=drag*speed;
            skidSide-=drag*vy;
            skidYaw-=drag*vy*station;
            const double work=drag*(speed*speed+vy*vy);
            skidWatts+=work;
            if(work>strongest){strongest=work;skidX=station;}
        }
        return torque;
    }

    // The last measured slip drives torque reduction at the next fixed
    // tick. Keep steering, wheel speeds and the driver's pedal unchanged.
    // Ignore unloaded tyres: wheelspin above a kerb is not lost road grip.
    void meterDrive(const DriverInput& request) {
        if(!request.tractionAssist || request.throttle<=0. || request.brake>0. || std::abs(speed)<1.) {
            tractionValve=1.;
            return;
        }
        const bool high=request.tractionAssist>=2;
        double spin=0.;
        for(int i=2;i<4;++i) {
            const auto& w=wheels[i];
            if(w.spinPrimed)spin=(std::max)(spin,(gear<0?-w.slipRatio:w.slipRatio)*std::clamp((w.load-150.)/700.,0.,1.));
        }
        const double target=high?.062:.093;
        if(spin>target) {
            const double excess=std::clamp((spin-target)/.05,0.,1.);
            tractionValve=(std::max)(high?.09:.30,tractionValve-dt*(high?6.:4.)*excess);
        } else if(spin<target-.008) {
            tractionValve=(std::min)(1.,tractionValve+dt*(high?1.45:2.4));
        }
    }

    // Independent caliper release uses negative longitudinal slip, with
    // hysteresis and slower reapplication. Preserve full parking pressure.
    double meterBrake(int id,int level,double request,double forward,double capacity) {
        auto& valve=brakeValve[id];
        const auto& w=wheels[id];
        if(!level || request<=0. || std::abs(forward)<2.5 || !w.spinPrimed) {
            valve=1.;
            return request;
        }
        const bool high=level>=2;
        const double brakeSlip=forward<0.?w.slipRatio:-w.slipRatio, target=high?.092:.155;
        if(brakeSlip>target) {
            // Pressure dump starts at the estimated friction limit so
            // fully locked tyres still release within a handful of ticks.
            const double hold=(std::min)(1.,capacity/request);
            valve=(std::max)(0.,(std::min)(valve,hold)-dt*(high?12.:7.));
        } else if(brakeSlip<target-.023) {
            valve=(std::min)(1.,valve+dt*(high?1.8:3.));
        }
        return request*valve;
    }

    // One fixed physics tick. grip is relative to warm tyres on clean dry tarmac.
    void step(const DriverInput& input, double grip = 1.0, const GroundForces& ground = {}) {
        const auto& cfg = setup;
        // Recovery map after loss of a tyre. Cut engine torque above pit
        // speed; do not brake or rewrite the vehicle's existing momentum.
        const bool emergency=limpMode();
        meterDrive(input);
        const double throttle = std::clamp(input.throttle, 0.0, 1.0)*tractionValve*
            (emergency?.32*std::clamp((pitSpeed-speed)/2.,0.,1.):1.);
        const double brake = std::clamp(input.brake, 0.0, 1.0);
        grip = std::clamp(grip, 0.05, 2.0);
        advanceRack(input);

        // Rear drive. Limit torque at pit speed; entering too fast still requires braking.
        const double torqueScale = input.limiter
            ? std::clamp((pitSpeed - speed) * 4.0, 0.0, 1.0) : 1.0;
        if(!input.manualShift && gear>0) {
            if(!wheels[2].spinPrimed)selectAtSpeed();
            else gearbox.automatic(gear,(std::max)(0.,speed/WheelState::radius),shaftSpeed(),cfg.finalTrim);
        }
        gearbox.couple(gear,rpm,shaftSpeed(),speed,throttle*torqueScale,brake,
                       cfg.finalTrim,cfg.maxDriveForce,cfg.wheelPower,WheelState::radius);
        const double engine=gearbox.pull;
        const double decelRequest = cfg.maxBrakeForce * brake;
        constexpr double motorEfficiency = .92, chargeEfficiency = .73;
        const double available = (std::min)(cfg.motorPower, ersCharge*cfg.battery*motorEfficiency/dt);
        const double assist = input.boost && gear>0 && !emergency && !input.limiter && brake < .001 && speed > 10.
            ? throttle * (std::min)(2200., available / speed) : 0.;
        const double recoveryLimit = (std::min)(cfg.motorPower, (1.-ersCharge)*cfg.battery/(chargeEfficiency*dt));
        double motorWatts = 0.;
        const double water = std::clamp(ground.wetness, 0., 1.);
        const auto& treadSpec=TyreSpec::get(compound);

        drsOpen = input.drs && gear>0 && !emergency && !input.limiter && brake < .001 && water <= .10;
        const double weight = cfg.mass * 9.81 / std::sqrt(1. + ground.uphill*ground.uphill
            + ground.riseRight*ground.riseRight);
        const double wheelbase = cfg.frontArm + cfg.rearArm;
        const double support=weight+cfg.mass*ground.normalAccel;
        const double aeroMoment=groundEffect(ground,support);
        // Remove the plank support and its pitch moment from the spring
        // reactions. Only the remaining normal load can generate tyre grip.
        const double totalLoad = (std::max)(0.,support+downforce-skidLoad);
        const double frontLoad = std::clamp(support * cfg.rearArm / wheelbase
            + frontDownforce - (skidPitch+skidLoad*cfg.rearArm)/wheelbase
            - cfg.mass * contactAccel * cfg.cgHeight / wheelbase, 0.0, totalLoad);
        suspension(weight,totalLoad,frontLoad,ground,aeroMoment);

        const double drag = cfg.aeroDrag * speed*std::abs(speed) * (drsOpen ? .83 : 1.);
        const double wetDrag = water * speed*std::abs(speed) * .027;
        // Retain drivetrain losses here. Rolling loss now follows each
        // contact, including the extra normal force at high downforce.
        const double coast = 52.*std::clamp(speed, -1.0, 1.0);
        // The off-track force is applied at each contact. A legacy uniform
        // resistance remains available for isolated straight-line tests.
        const bool localLoss=ground.rollingLoss[0]+ground.rollingLoss[1]+
            ground.rollingLoss[2]+ground.rollingLoss[3]>0.;
        double forceX = -drag - floorDrag - wetDrag - coast;
        if(!localLoss)forceX-=cfg.mass*speed*ground.resistance;
        // Side force acts behind the CG and damps high-speed yaw.
        const auto wind=Crossflow::at(speed,lateralSpeed,yawRate);
        double forceY = wind.lateral;
        double yawMoment = wind.moment, peakSlip = 0;
        forceY+=skidSide;
        yawMoment+=skidYaw;
        const double dragAtRear=totalLoad>1.?gearbox.overrun:0.;
        // Reduce rear brake pressure more in short gears where rpm
        // multiplication otherwise locks a wheel on a downshift.
        const double natural=gear<2?.38:gear==2?.53:.90;
        const auto blended=[natural](double dragN,double brakesN) {
            return (std::max)(dragN,brakesN+natural*dragN);
        };
        diffTorque=rearTransfer(std::abs(engine+assist),blended(dragAtRear,decelRequest*(1.-cfg.frontBrakeShare)));
        for (int i = 0; i < 4; ++i) {
            const bool front = i < 2;
            const double side = (i % 2 == 0) ? -1.0 : 1.0;
            const double offsetX = front ? cfg.frontArm : -cfg.rearArm;
            const double offsetY = side * cfg.contactTrack(front) * 0.5;
            WheelState& wheel = wheels[i];

            const double angle = roadWheelAngle(i);
            const double c = std::cos(angle), s = std::sin(angle);
            const double vx = speed - offsetY * yawRate;
            const double vy = lateralSpeed + offsetX * yawRate;
            const double forward = vx * c + vy * s;
            const double across = vy * c - vx * s;
            if (speed==0. && lateralSpeed==0. && yawRate==0. && throttle==0.)
                wheel.angularSpeed=0.;
            const double loadFactor = wheel.loadSensitivity();
            // Only this footprint's water enters compound loss and cooling.
            const double localWater=ground.film(i);
            wheel.waterFilm=localWater;
            wheel.gravelCover=std::clamp(ground.gravelCover[i],0.,1.);
            wheel.grassCover=std::clamp(ground.grassCover[i],0.,1.);
            const double wetGrip=treadSpec.waterScale(localWater,std::abs(forward));
            const double mu = cfg.peakMu * grip * wheel.tyreGrip(compound) * wetGrip;
            wheel.roadGrip=(std::max)(.01,ground.friction[i]);
            const double budget = mu * wheel.roadGrip * loadFactor * wheel.load;
            const double bias = front ? cfg.frontBrakeShare : 1.0 - cfg.frontBrakeShare;
            // A rear brake-by-wire map blends overrun into commanded
            // deceleration. Do not also charge or heat the discs for it.
            const double engineBrake=front?0.:.5*dragAtRear;
            const double rearOrFront=blended(engineBrake,decelRequest*wheel.brakeEfficiency()*bias*.5);
            const double brakeForce=meterBrake(i,input.brakeAssist,rearOrFront,forward,budget);
            const double driveScale=wheel.resolveSpin(forward,across,front?0.:(engine+assist)*.5,
                brakeForce,budget,cfg.stiffness,front?cfg.frontInertia:cfg.rearInertia,dt,
                coachwork::TyreProfile::fitted(front).halfTread,front?0.:-side*diffTorque,!input.freePower);
            peakSlip=(std::max)(peakSlip,wheel.slip);
            const double tread=wheel.angularSpeed*wheel.rollingRadius();
            // Blend regeneration into the requested rear braking. Only
            // delivered work is booked, never pedal demand or locked slip.
            double frictionWatts=(std::max)(0.,brakeForce-engineBrake)*std::abs(tread);
            if (!front && forward > 0.) {
                if (assist > 0.) {
                    motorWatts += assist*.5*speed*driveScale;
                } else if (brake > 0.) {
                    const double recovered = (std::min)(frictionWatts, recoveryLimit*.5);
                    motorWatts -= recovered;
                    frictionWatts -= recovered;
                }
            }
            const double rolling=wheel.rollingDrag(forward,front);
            wheel.heat(frictionWatts,wheel.scrubWatts,std::hypot(forward,across),localWater,compound,dt,side,
                       rolling*forward,wearMultiplier);
            // Material displacement resists travel on the loose verge.
            // Scale with the wheel's share of normal load and cap it on
            // deep gravel. Applying it at the hub gives a split-surface yaw.
            const double resistance=ground.rollingLoss[i];
            const double cap=.40*wheel.load*(1.+std::clamp(ground.gravelYield[i],-.30,.18));
            const double loss=resistance>0. && totalLoad>1. ?
                cap*std::tanh(cfg.mass*vx*resistance/(.40*totalLoad)) : 0.;
            // Split braking and soft shoulders pull on the steering pivots.
            // This output goes to the wheel, not back into the yaw integrator.
            if(front)wheel.aligningMoment-=side*cfg.scrubRadius*(wheel.longitudinalForce-rolling-loss*c);
            const double fx = (wheel.longitudinalForce-rolling) * c - wheel.lateralForce * s - loss;
            const double fy = (wheel.longitudinalForce-rolling) * s + wheel.lateralForce * c;
            forceX += fx;
            forceY += fy;
            yawMoment += offsetX * fy - offsetY * fx;
        }

        ersPower = motorWatts * .001;
        const double batteryWatts = motorWatts > 0. ? motorWatts / motorEfficiency : motorWatts * chargeEfficiency;
        ersCharge = std::clamp(ersCharge - batteryWatts*dt/cfg.battery, 0., 1.);

        // Gravity acts through the mass centre. Only the non-gravitational
        // acceleration contributes to the suspension load targets.
        const double ax = forceX / cfg.mass, ay = forceY / cfg.mass;
        // Assume aerodynamic drag passes through the CG. It decelerates
        // the car without the nose-down couple of braking at road level.
        contactAccel += ((forceX+drag)/cfg.mass-contactAccel) * (dt/.055);
        longitudinalAccel += (ax - longitudinalAccel) * (dt / 0.055);
        lateralAccel += (ay - lateralAccel) * (dt / 0.055);
        slip += (peakSlip - slip) * (dt / 0.035);

        // Integrate in the old body frame, then rotate velocity into the new one.
        const double vx = speed + (ax - weight*ground.uphill/cfg.mass) * dt;
        const double vy = lateralSpeed + (ay - weight*ground.riseRight/cfg.mass) * dt;
        const double c = std::cos(yaw), s = std::sin(yaw);
        yawRate += yawMoment / cfg.yawInertia * dt;
        const double delta = yawRate * dt;
        yaw += delta;
        speed = vx * std::cos(delta) + vy * std::sin(delta);
        lateralSpeed = vy * std::cos(delta) - vx * std::sin(delta);
        if (std::abs(speed) < 0.04 && std::abs(lateralSpeed) < 0.08 && (throttle < 0.01 || brake>.5)) {
            speed = lateralSpeed = yawRate = 0;
        } else {
            x += (c * vx - s * vy) * dt;
            y += (s * vx + c * vy) * dt;
        }
    }
};

} // namespace shsim
