#pragma once
#include "TyreSpec.h"
#include "TyreFootprint.h"
#include "TyreProfile.h"
#include "TreadHistory.h"
#include <algorithm>
#include <cmath>

namespace shsim {

// Tunable single-seater approximations. Each contact carries its history
// across physics ticks, including airborne ticks and stationary pit stops.
struct WheelState : TreadHistory {
    double load = 0;               // N
    double slipAngle = 0;          // rad, velocity relative to wheel heading
    double slip = 0;               // normalized feedback signal, not slip ratio
    double brakeLock = 0;          // 0..1 incipient through fully locked
    double angularSpeed = 0.;      // rad/s, positive when rolling forwards
    double slipRatio = 0.;         // signed longitudinal slip, regularized near rest
    double relaxedAngle = 0.;      // carcass deflection in equivalent radians
    double relaxedRatio = 0.;      // longitudinal carcass deflection, in slip units
    bool spinPrimed = false;       // first tick after placement matches local road speed
    static constexpr double radius = .355;
    double longitudinalForce = 0;  // N, in wheel axes
    double lateralForce = 0;
    double roadGrip = 1.;          // wet or dry pavement multiplier, excludes compound
    double capacity = 0.;          // available combined contact force, N
    double utilization = 0.;       // magnitude of delivered force / capacity
    double scrubWatts = 0.;        // frictional heating at this contact, W
    double aligningMoment = 0;     // N m at contact, positive clockwise
    double rollingAngle = 0.;      // rad, integrated wheel phase
    double compression = 0;        // m from static ride height, positive in bump
    double bodyRate = 0;           // m/s relative to the road bed, positive down
    double lastBump = 0;           // m above the road bed
    // Local unsprung mode. Positive Z is up, relative to the smooth bed.
    // lift excludes the unloaded tyre's recovered radial compression.
    double hubRise=0., hubVelocity=0., lift=0., landingPulse=0.;
    bool hopping=false;
    double brakeTemp = 160;        // deg C
    double tyreTemp = 72, gasTemp = 72; // deg C, blanket start
    double pressure = 22;          // gauge psi
    double gravelCover=0., grassCover=0., waterFilm=0.; // instantaneous footprint fractions
    double sweptAngle=0., patchAngle=.15; // rad, last spin solve / footprint half angle
    double wear = 0;               // 0..1
    footprint::CasingDynamics casing;
    // Remaining excess gas, a permanent puncture flag and loaded loss of
    // radius. All coefficients here are game calibration in SI units.
    double reserve=1., collapse=0., breach=0., supportLoad=0.;
    bool pierced=false;
    bool failed() const {return wear>=1.-1.e-9 || reserve<=.18;}
    bool leaking() const {return pierced && !failed();}
    double deflation() const {return 1.-reserve;}
    double rollingRadius() const {return radius-collapse;}
    int wearPercent() const {
        return failed()?100:std::clamp(static_cast<int>(wear*100.+.5),0,99);
    }
    void updateSeal(double speed,double dt) {
        // A saturated ring converges to one with rounding error. Near the
        // end of life, a sustained overheated slide or a deeply gouged spot
        // can also open a slow leak. No random probability per rendered frame.
        if(!pierced && wear>.85 && load>1.) {
            const double damage=std::clamp((tyreTemp-135.)/40.,0.,1.)+
                                std::clamp((flatSpot-.80)*5.,0.,1.);
            breach+=dt*damage*std::clamp(speed/25.,0.,1.)*std::clamp(load/3800.,0.,2.);
            if(breach>=2.)pierced=true;
        }
        if(!failed() && !pierced)return;
        if(failed())wear=1.;
        const double rate=failed()?6.5:.033;
        reserve/=(1.+rate*dt);
        if(reserve<=.18)wear=1.;
        if(reserve<.001)reserve=0.;
        // Lost gauge pressure cannot be restored by a temperature change.
        pressure*=reserve;
        // The failed corner unloads through its spring. Lag the crush to
        // prevent alternating unloaded/fully collapsed damper impulses.
        supportLoad+=(load-supportLoad)*dt/(.035+dt);
        // Leave the rigid lower sidewall at 317.8 mm clear even when the
        // nominal rolling radius is 5 mm smaller than the free tyre mesh.
        // The remaining flex comes from the pneumatic casing below.
        const double target=(std::min)(.0335,.053*deflation()*supportLoad/(supportLoad+1050.));
        collapse+=(target-collapse)*dt/(.16+dt);
    }

    // Return hub travel for the suspension. Slowly varying pavement is
    // already in the sprung model. A rapid edge, e.g. the exit of T14,
    // excites the wheel and upright relative to that quasi-static pose.
    double wheelRelief(double surface,double speed,double dt) {
        if(!spinPrimed || std::abs(speed)<.5) {
            hubRise=surface;
            hubVelocity=lift=landingPulse=0.;
            hopping=false;
            return surface;
        }
        if(!hopping && std::abs(surface-hubRise)>.15*dt)hopping=true;
        if(!hopping)hubRise=surface;
        return hubRise;
    }

    // Backward Euler radial spring/damper on a preloaded contact. For
    // suspension demand B, m dv/dt = Fz - B and Fz = B + k(zroad - z)
    // - c v. If Fz would go negative, separate and fall under suspension
    // force. Never share this loss or the impact impulse with other tyres.
    void resolveHop(double surface,bool front,double dt) {
        if(landingPulse>0.) {
            landingPulse*=1.-dt/.052;
            if(landingPulse<.001)landingPulse=0.;
        }
        if(!hopping)return;
        const double mass=front?21.:24.;
        const double stiffness=(front?435000.:485000.)*
            std::clamp(pressure/24.,.54,1.28);
        const double damper=front?1760.:1920.;
        const double gap=surface-hubRise;
        const double next=(mass*hubVelocity+stiffness*dt*gap)/
            (mass+dt*(damper+dt*stiffness));
        const double impulse=mass*(next-hubVelocity)/dt;
        const double reaction=load+impulse;
        // A damper approaching the road cannot produce a force across
        // a gap. In droop the upright still has its own weight.
        const double falling=hubVelocity-dt*(std::max)(9.81,load/mass);
        const double clearance=hubRise+dt*falling-surface-load/stiffness;
        if(reaction<=0. || clearance>0.) {
            hubVelocity=falling;
            hubRise+=dt*hubVelocity;
            lift=(std::max)(0.,clearance);
            load=0.;
        } else {
            if(lift>0. || impulse>1000.) {
                const double pulse=std::clamp(impulse/8500.,0.,1.);
                landingPulse=(std::max)(landingPulse,pulse);
            }
            load=reaction;
            hubVelocity=next;
            hubRise+=dt*hubVelocity;
            lift=0.;
        }
        if(std::abs(hubVelocity)<.0002 && std::abs(hubRise-surface)<.000005) {
            hopping=false;
            hubRise=surface;
            hubVelocity=lift=0.;
        }
    }

    void fitTyre() {
        hubRise=hubVelocity=lift=landingPulse=0.;
        hopping=false;
        static_cast<TreadHistory&>(*this)=TreadHistory{};
        casing={};
        rollingAngle=sweptAngle=0.;
        patchAngle=.15;
        angularSpeed = slipRatio = relaxedAngle = relaxedRatio = brakeLock = 0.;
        slipAngle = slip = longitudinalForce = lateralForce = aligningMoment = 0.;
        capacity = utilization = scrubWatts = 0.;
        roadGrip = 1.;
        spinPrimed = false;
        tyreTemp = gasTemp = 72;
        pressure = 22;
        reserve=1.;collapse=breach=supportLoad=0.;pierced=false;
        gravelCover=grassCover=waterFilm=0.;
        wear = 0;
    }

    void roll(double forward, double dt) {
        // Kinematic helper for a presentation-only pose.
        rollingAngle = std::fmod(rollingAngle + forward*(1.-brakeLock)*dt/rollingRadius(),6.283185307179586);
    }

    double radialDeflectionM(bool front) const {
        const double crush=casing.sampled(load,front)?casing.radial:footprint::deflectionM(load,pressure,front);
        // Up to 4.61 mm extra local tread loss is applied by the renderer.
        return load>0.?(std::min)(.037,crush+collapse):0.;
    }
    double patchHalfLength(double halfTread) const {
        const double half=casing.sourceLoad==load && casing.sourceWidth==halfTread?
            casing.half:footprint::halfLengthM(load,pressure,halfTread);
        return half*(1.+.28*deflation());
    }

    // Load-controlled test stand. Normal driving advances both halves
    // around the contact solve in resolveSpin, exactly once per wheel.
    void advanceCasing(double dt,bool front) {
        if(dt<=0.)return;
        const double half=coachwork::TyreProfile::fitted(front).halfTread;
        casing.compress(load,pressure,half,angularSpeed*rollingRadius(),dt);
        casing.shear(longitudinalForce,lateralForce,angularSpeed*rollingRadius(),dt);
    }

    // Dissipative hub force, along the rolling direction. A sliding, locked
    // contact already dissipates slip work, while airborne rubber flexes none.
    double rollingDrag(double forward,bool front) const {
        if(load<=0.)return 0.;
        const double crush=radialDeflectionM(front);
        const double cold=std::clamp((85.-tyreTemp)/65.,0.,1.);
        const double drag=.0084+.31*crush+.0016*cold+.0012*waterFilm+.16*deflation();
        return load*drag*(1.-brakeLock)*std::clamp(forward,-1.,1.);
    }

    // Solve the longitudinal spring implicitly, then project the combined
    // contact demands onto the friction circle. Effective mass is I/r^2.
    // Drive, brake and contact are forces at the tread, not hub torques.
    double resolveSpin(double forward,double across,double drive,double brake,
                       double budget,double stiffness,double inertia,double dt,double halfTread,
                       double shaftTorque=0.,bool launchAid=true) {
        const double speed=std::abs(forward);
        const double reference=(std::max)(speed,3.5);
        const double r=rollingRadius();
        const double h=dt*r*r/inertia;
        const double old=spinPrimed ? angularSpeed*r : forward;
        stiffness*=1.-.88*deflation();
        spinPrimed=true;
        const double direction=std::clamp(forward/.5,-1.,1.);
        const double rolling=std::clamp(speed/4.,0.,1.);
        const double blend=rolling*rolling*(3.-2.*rolling);
        slipAngle=std::atan2(across,(std::max)(speed,4.5));
        // The shell flexes over a base travel plus an amount proportional
        // to the footprint. An unloaded contact has no stored ground shear.
        casing.compress(load,pressure,halfTread,old,dt);
        const double patch=patchHalfLength(halfTread);
        const double lateralLength=.156+2.20*patch;
        const double longitudinalLength=.047+1.25*patch;
        const double length=(std::max)(speed,5.)*dt;
        const bool touching=load>1. && budget>0.;
        if(!touching || (speed<.04 && std::abs(across)<.04 && std::abs(old)<.04))
            relaxedRatio=relaxedAngle=0.;
        // At rest there is no distance to advect old tread deflection.
        // Transition to a viscous lateral constraint instead of retaining
        // a cornering moment through the last few centimetres of a stop.
        const double beforeAngle=relaxedAngle, beforeRatio=relaxedRatio;
        const double memoryY=lateralLength/length*blend;
        if(touching)relaxedAngle=(memoryY*relaxedAngle+slipAngle)/(1.+memoryY);
        const double y=-stiffness*load*relaxedAngle;
        const double limit=(std::max)(1.e-6,budget);
        // Launch/exit torque aid preserves a lateral reserve when the driver
        // applies power before the steering has unwound. Wheel inertia still
        // carries spin through sudden changes in surface grip or normal load.
        const double turn=std::clamp(std::abs(y)/limit,0.,.96);
        const double margin=std::sqrt(1.-turn*turn);
        // Apply the internal differential impulse without rewriting the
        // previous spin. A braked shaft held at zero must not rotate visually.
        const double coupled=old+shaftTorque*dt*r/inertia;
        const double requested=0.11*reference*margin;
        const double slipInGear=drive<0.?forward-coupled:coupled-forward;
        const double available=budget*margin+std::clamp((requested-slipInGear)*.24/h,-budget,.3*budget);
        const double driveScale=launchAid && drive!=0. ? std::clamp(available/std::abs(drive),0.,1.) : 1.;
        const double free=coupled+drive*driveScale*h;
        // Backward Euler on both wheel speed and contact shear. If
        // k'=(m*k + (free-forward-h*(braking+Fx))/reference)/(1+m)
        // and Fx=C*k', eliminate k' before applying the combined-slip cap.
        // Fade stored shear at walking speed to avoid judder near a stop.
        const double memory=longitudinalLength/length*blend;
        const double stiffnessX=19.*(1.-.82*deflation())*(std::max)(load,1.);
        const double oldSlip=(old-forward)/reference;
        const double slide=std::clamp((std::abs(oldSlip)-.12)/.70,0.,1.);
        const double sliding=1.-.12*slide*slide*(3.-2.*slide);
        // Static brake constraint. Solve the reaction at zero shaft speed
        // first. A held wheel must not pull a parked car backwards or let
        // small drive torques through. If the brake cannot hold, use its
        // full opposing torque and let the contact determine shaft speed.
        const double compliance=reference*(1.+memory)/stiffnessX;
        const double shear=reference*memory*relaxedRatio-forward;
        const double held=shear/compliance;
        double braking=0.;
        bool locked=false;
        if(brake>0.) {
            const double reaction=touching ? held*forceScale(std::hypot(held,y)/limit,
                                                             std::abs(y)/limit)*sliding : 0.;
            const double balance=free/h-reaction;
            locked=std::abs(balance)<=brake;
            braking=std::clamp(balance,-brake,brake);
        }
        const double x=locked ? held : (free-h*braking+shear)/(h+compliance);
        const double ratio=std::hypot(x,y)/limit;
        const double scale=touching ? forceScale(ratio,std::abs(y)/limit)*sliding : 0.;
        longitudinalForce=x*scale;
        lateralForce=y*scale;
        // A clamped brake can hold the wheel at zero but cannot drive it backwards.
        const double unbraked=free-h*longitudinalForce;
        const double next=locked ? 0. : unbraked-std::clamp(unbraked,-h*brake,h*brake);
        angularSpeed=next/r;
        slipRatio=(next-forward)/reference;
        // Preserve only elastic deflection. Sliding rubber cannot store a
        // full locked-wheel slip that would hold the brake after release.
        // A patch already supporting lateral load cannot retain a second
        // full budget of longitudinal spring force on the next tick.
        const double yieldRatio=std::sqrt((std::max)(0.,limit*limit-lateralForce*lateralForce))/stiffnessX;
        relaxedRatio=touching ? std::clamp((memory*relaxedRatio+slipRatio)/(1.+memory),
                                          -yieldRatio,yieldRatio) : 0.;
        sweptAngle=.5*(old+next)*dt/r;
        patchAngle=patch/r;
        rollingAngle=std::fmod(rollingAngle+sweptAngle,6.283185307179586);
        brakeLock=brake>0. ? std::clamp((-slipRatio*direction-.025)/.89,0.,1.) : 0.;
        lateralForce*=1.-.24*brakeLock;
        casing.shear(longitudinalForce,lateralForce,next,dt);
        capacity=touching?budget:0.;
        utilization=touching?std::hypot(longitudinalForce,lateralForce)/limit:0.;
        // For each relaxation length L and stiffness C, the equivalent
        // spring energy is C*L*slip^2/2. Evaluate old and new states at the
        // same load so suspension work cannot heat a stationary contact.
        // Sliding deflection is capped at yield, and low-speed memory fades.
        const auto stored=[&](double k,double a) {
            const double fx=k*stiffnessX, fy=a*stiffness*load;
            const double demand=std::hypot(fx,fy);
            const double cap=demand>limit ? limit/demand : 1.;
            return .5*blend*cap*cap*(fx*k*longitudinalLength+fy*a*lateralLength);
        };
        const double storage=(stored(relaxedRatio,relaxedAngle)-stored(beforeRatio,beforeAngle))/dt;
        // The clutch impulse is already in coupled. Using mean tread speed
        // here matches angular kinetic work over a constant-force tick.
        const double work=longitudinalForce*(.5*(coupled+next)-forward)-lateralForce*across;
        scrubWatts=touching ? (std::max)(0.,work-storage) : 0.;
        const double motion=std::clamp((speed+std::abs(across))/3.,0.,1.);
        slip=std::clamp((std::max)((ratio-.82)*1.5,(std::abs(slipRatio)-.08)*5.),0.,1.)*motion;
        const double falloff=std::clamp((ratio-.45)/1.05,0.,1.);
        // Mechanical trail stays fixed. The pneumatic part lengthens
        // with contact and recedes when the tyre starts to slide.
        const double trail=.012+(.031+.32*patch)*(1.-falloff*falloff*(3.-2.*falloff));
        aligningMoment=-lateralForce*trail;
        return driveScale;
    }

    // Ratio and lateral demand are measured relative to the same tyre
    // budget. Join the linear and capped responses with matching slopes.
    static double forceScale(double ratio, double lateralDemand) {
        // Preserve the longitudinal driveline response at zero slip
        // angle. Blend in a wider shoulder as side force is requested.
        const double width=.28*std::clamp(lateralDemand/.35,0.,1.);
        if (ratio<=1.-width) return 1.;
        double peak=1.;
        if (ratio<1.+width && width>0.) {
            const double u=(ratio-1.+width)/(2.*width);
            peak=1.-width+2.*width*u*(1.-.5*u);
        }
        const double slide=std::clamp((lateralDemand-1.28)/1.7,0.,1.);
        return (peak/ratio)*(1.-.13*slide*slide*(3.-2.*slide));
    }

    double loadSensitivity() const {
        return std::pow((std::max)(load,250.)/2000.,-.075);
    }

    double tyreGrip(int compound) const {
        const double inflation = std::clamp((std::abs(pressure - 24.) - 1.) / 7., 0., 1.);
        const double worst=(std::max)({wearBand[0],wearBand[1],wearBand[2]});
        const double uneven=(std::max)(0.,worst-wear);
        const double damage=.13*pickup+.065*graining+.055*flatAt(rollingAngle)+.11*uneven
                          +.062*heatAge+.084*blisterAt(rollingAngle);
        const double cliff=std::clamp((wear-.75)*4.,0.,1.);
        const double support=(failed()?.46:1.)*(1.-.64*deflation());
        return TyreSpec::get(compound).grip(tyreTemp,wear)
                              * (1. - .13*inflation*inflation)*(1.-damage)
                              * (1.-.29*cliff*cliff)*support;
    }

    double brakeEfficiency() const {
        const double cold = std::clamp((110. - brakeTemp) / 90., 0., 1.);
        const double fade = std::clamp((brakeTemp - 850.) / 350., 0., 1.);
        return 1. - .10*cold - .36*fade;
    }

    // Wheel work is split between friction brakes, the motor-generator
    // and contact heating using the independently integrated surface speeds.
    void heat(double rollingPower, double slipPower, double speed, double water,
              int compound, double dt, double side=1., double flexWatts=0., double wearRate=1.) {
        const auto& spec=TyreSpec::get(compound);
        const double air = 28. - water*6.;
        const double cooling = (1. + .021*speed + water*.45) / 31.;
        const double conduction = (brakeTemp - tyreTemp) * 3.5;
        const double dissipated=load>1. ? (std::max)(0.,slipPower) : 0.;
        brakeTemp += dt*((rollingPower - conduction) / 1150. - (brakeTemp - air)*cooling);
        brakeTemp = std::clamp(brakeTemp, air, 1300.);
        const double motion = std::clamp(speed / 55., 0., 1.);
        const double dryPenalty=spec.dryScrub*std::clamp(1.-water*2.,0.,1.);
        const double target = air + (70. - 18.*water + 6.*dryPenalty - 3.8*water*spec.dryScrub) * motion;
        tyreTemp += dt*((target - tyreTemp) / 21. + (dissipated + conduction + .42*flexWatts) / 13000.);
        tyreTemp = std::clamp(tyreTemp, air, 185.);
        cycle(tyreTemp,spec.lowerTemp,spec.upperTemp,dt);
        // At fixed volume absolute pressure follows absolute gas temperature.
        // The gas lags a sudden spike in tread temperature.
        gasTemp += (tyreTemp - gasTemp) * dt / 9.;
        pressure = (22. + 14.7) * (gasTemp + 273.15) / (72. + 273.15) - 14.7;
        // Negative camber preloads the inner shoulder. Lateral force
        // transfers pressure across the tread; overinflation favours the
        // crown. Unit mean keeps an equal wear budget on either side.
        const double corner=std::clamp(-side*lateralForce/(1.7*(std::max)(load,1.)),-1.,1.);
        const double shift=.28*corner-.055;
        const double crown=std::clamp(.042*(pressure-24.),-.14,.22);
        const std::array<double,3> share{{1.-shift-.5*crown,1.+crown,1.+shift-.5*crown}};
        const double work=dissipated*dt;
        std::array<double,3> blisterDose{};
        for(int i=0;i<3;++i) {
            auto& skin=tempBand[i];
            skin=std::clamp(skin+dt*(tyreTemp-skin)*(.9+water)+work*share[i]/3900.,air,220.);
            // A brief temperature spike alone does not blister a tyre.
            // Tearing needs hot rubber and shear work on hard paving.
            const double hotSkin=std::clamp((skin-spec.upperTemp-10.)/43.,0.,1.);
            const double paving=std::clamp(1.-gravelCover-grassCover,0.,1.);
            blisterDose[i]=work*share[i]*hotSkin*hotSkin*paving*(1.-.8*water)/2250000.;
        }
        if(load<=1.){updateSeal(speed,dt);return;}
        const double distance=std::abs(speed)*dt;
        const double travel=(std::max)(distance,std::abs(sweptAngle)*rollingRadius());
        const double loose=std::clamp(gravelCover+.64*grassCover,0.,1.);
        pickup=std::clamp(pickup+travel*(.085*loose*(1.-pickup)-(.018+.012*water)*(1.-loose)*pickup),0.,1.);
        const double skin=(tempBand[0]+tempBand[1]+tempBand[2])/3.;
        const double cold=std::clamp((spec.lowerTemp-skin)/28.,0.,1.);
        const double hot=std::clamp((skin-spec.upperTemp)/50.,0.,1.);
        // Cold sliding tears rubber. Running in the window gradually
        // scrubs the grains away. A lifted or parked tyre cannot self-clean.
        graining=std::clamp(graining+work/165000.*cold*(1.-graining)*(1.-.5*water)
                                -travel*.003*(1.-cold)*graining,0.,1.);
        const double stress=std::clamp(load/3500.,0.,2.);
        // Rolling fatigue is distance-based. Adhesive abrasion consumes
        // dissipated work even during a burnout at zero chassis speed.
        const double dose=(distance*(.65+.28*stress)+work*.0019)*(1.+1.5*hot)
                         *(1.+dryPenalty)*(1.-.52*loose)
                         *(1.+.23*heatAge+.31*blisterAt(rollingAngle))/(5451.*spec.nominalLaps);
        if(dose>0. && !failed()) {
            const double lock=std::clamp((brakeLock-.76)/.24,0.,1.);
            const double gouge=work*lock*(1.-loose)*(1.-.6*water)/69000.;
            wear=(std::min)(1.,wear+abrade(rollingAngle,sweptAngle,patchAngle,dose*wearRate,gouge,share,blisterDose));
        }
        updateSeal(speed,dt);
    }
};

} // namespace shsim
