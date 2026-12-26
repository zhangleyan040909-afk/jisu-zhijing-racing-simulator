#pragma once

#include "WheelDynamics.h"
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
};

// First-pass generic single-seater calibration, not team data.
struct VehicleSetup {
    double mass = 800;             // kg
    double yawInertia = 1120;      // kg m^2
    double frontArm = 1.84;        // CG to front axle, m
    double rearArm = 1.56;
    double track = 1.61;           // wheel centre to wheel centre
    double cgHeight = 0.30;
    double frontRollShare = 0.52;
    double frontBrakeShare = 0.58;
    double frontAeroShare = 0.420;
    double aeroLift = 2.50;        // downforce = coefficient * speed^2, SI
    double aeroDrag = 0.87;
    double peakMu = 1.78;
    double stiffness = 15.5;       // cornering stiffness / vertical load, rad^-1
    double maxDriveForce = 11900;
    double wheelPower = 725000;    // W
    double maxBrakeForce = 42200;
    double spring = 235000;        // N/m per corner
    double damper = 8300;          // N s/m
    double staticFloor = .044;     // m
    double battery = 4.e6;         // J
    double motorPower = 120000;    // W, maximum at the rear wheels
    double rackResponse = .044;    // s, filtered keyboard and gamepad response
    double steeringGain = 1.;      // speed-sensitive rack only
    double ackermann = .58;        // fraction of ideal kinematic correction
};

struct GroundForces {
    std::array<double,4> friction{{1.,1.,1.,1.}};
    double uphill = 0., riseRight = 0., resistance = 0.;
    std::array<double,4> bump{};    // local kerb relief above the road bed, m
    double wetness = 0.;
};

struct Vehicle {
    static constexpr double dt = 1.0 / 240.0;
    static constexpr double pitSpeed = 80.0 / 3.6;

    double x = 0, y = 0, yaw = 0;
    double speed = 0, rpm = 4100, slip = 0;
    int gear = 1;
    double lateralSpeed = 0, yawRate = 0, steering = 0;
    double longitudinalAccel = 0, lateralAccel = 0, downforce = 0;
    std::array<WheelState, 4> wheels{};   // FL, FR, RL, RR
    VehicleSetup setup{};
    int compound = 1;
    double ersCharge = .70;         // 0..1
    double ersPower = 0;            // kW at the axle, negative on regeneration
    double floorHeight = .044;      // m
    bool drsOpen = false;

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
        return (wheels[0].aligningMoment+wheels[1].aligningMoment)*std::clamp(speed/4.,0.,1.);
    }

    void fitTyres(int type) {
        compound = std::clamp(type, 0, 2);
        for (auto& wheel : wheels) wheel.fitTyre();
    }

    void advanceRack(const DriverInput& input) {
        const bool wheelInput = input.steeringSource==SteeringSource::Rim;
        const double target = std::clamp(input.steer, -1., 1.) * steeringRange(input.steeringSource);
        const double response = wheelInput ? .016 : setup.rackResponse;
        const double rate = wheelInput ? 4.8 : 3.2;
        steering += std::clamp((target-steering)*(dt/response), -rate*dt, rate*dt);
    }

    // One fixed physics tick. grip is relative to warm tyres on clean dry tarmac.
    void step(const DriverInput& input, double grip = 1.0, const GroundForces& ground = {}) {
        const auto& cfg = setup;
        const double throttle = std::clamp(input.throttle, 0.0, 1.0);
        const double brake = std::clamp(input.brake, 0.0, 1.0);
        grip = std::clamp(grip, 0.05, 2.0);
        const double v2 = speed * speed;
        advanceRack(input);

        // Rear drive. Limit torque at pit speed; entering too fast still requires braking.
        const double torqueScale = input.limiter
            ? std::clamp((pitSpeed - speed) * 4.0, 0.0, 1.0) : 1.0;
        const double engine = throttle * torqueScale * (1.0 - brake)
            * (std::min)(cfg.maxDriveForce, cfg.wheelPower / (std::max)(speed, 1.0));
        const double decelRequest = cfg.maxBrakeForce * brake;
        constexpr double motorEfficiency = .92, chargeEfficiency = .73;
        const double available = (std::min)(cfg.motorPower, ersCharge*cfg.battery*motorEfficiency/dt);
        const double assist = input.boost && !input.limiter && brake < .001 && speed > 10.
            ? throttle * (std::min)(2200., available / speed) : 0.;
        const double recoveryLimit = (std::min)(cfg.motorPower, (1.-ersCharge)*cfg.battery/(chargeEfficiency*dt));
        double motorWatts = 0.;
        const double water = std::clamp(ground.wetness, 0., 1.);
        const double wetGrip = 1. - water*(.33 + .18*std::clamp((speed-32.)/48., 0., 1.));

        // The floor gains suction as the car settles. Choking the inlet
        // below the operating window costs downforce rather than adding it.
        double drop = 0.;
        for (const auto& wheel : wheels) drop += .25*wheel.compression;
        floorHeight = (std::max)(0., cfg.staticFloor - drop);
        const double floorFactor = 1. + .075*std::clamp((.035-floorHeight)/.018, -1., 1.)
            - .34*std::clamp((.015-floorHeight)/.012, 0., 1.);
        drsOpen = input.drs && !input.limiter && brake < .001 && water <= .10;
        const double closedLift = cfg.aeroLift * v2 * floorFactor;
        downforce = closedLift * (drsOpen ? .90 : 1.);
        const double weight = cfg.mass * 9.81 / std::sqrt(1. + ground.uphill*ground.uphill
            + ground.riseRight*ground.riseRight);
        const double wheelbase = cfg.frontArm + cfg.rearArm;
        const double totalLoad = weight + downforce;
        const double frontLoad = std::clamp(weight * cfg.rearArm / wheelbase
            + closedLift * cfg.frontAeroShare
            - cfg.mass * longitudinalAccel * cfg.cgHeight / wheelbase, 0.0, totalLoad);
        const double transfer = cfg.mass * lateralAccel * cfg.cgHeight / cfg.track;
        double totalReaction = 0.;
        for (int i = 0; i < 4; ++i) {
            const bool front = i < 2;
            const double side = (i % 2 == 0) ? -1.0 : 1.0;
            const double axleLoad = front ? frontLoad : totalLoad - frontLoad;
            const double rollShare = front ? cfg.frontRollShare : 1.0 - cfg.frontRollShare;
            const double targetLoad = std::clamp(axleLoad*.5 - side*transfer*rollShare, 0., axleLoad);
            const double share = .5 * (front ? cfg.rearArm : cfg.frontArm) / wheelbase;
            wheels[i].suspend(weight*share, targetLoad, ground.bump[i], cfg.mass*share,
                              cfg.spring, cfg.damper, dt);
            totalReaction += wheels[i].load;
        }

        // Constrain the four transient reactions to the available normal
        // force. Vertical motion is visual, there is no ballistic chassis DOF.
        const double drag = cfg.aeroDrag * v2 * (drsOpen ? .83 : 1.);
        const double wetDrag = water * v2 * .027;
        const double coast = (140.0 + (1.0 - throttle) * 440.0) * std::clamp(speed, 0.0, 1.0);
        double forceX = -drag - wetDrag - coast - cfg.mass*speed*ground.resistance;
        // Side force acts behind the CG and damps high-speed yaw.
        double forceY = -1.5 * lateralSpeed * std::hypot(speed, lateralSpeed);
        double yawMoment = -0.82 * forceY, peakSlip = 0;
        for (int i = 0; i < 4; ++i) {
            const bool front = i < 2;
            const double side = (i % 2 == 0) ? -1.0 : 1.0;
            const double offsetX = front ? cfg.frontArm : -cfg.rearArm;
            const double offsetY = side * cfg.track * 0.5;
            WheelState& wheel = wheels[i];
            wheel.load = totalReaction > 1. ? wheel.load * totalLoad / totalReaction : .25*totalLoad;
            if (wheel.load < 1.) {
                wheel.heat(0., 0., speed, water, compound, dt);
                continue;
            }

            const double angle = roadWheelAngle(i);
            const double c = std::cos(angle), s = std::sin(angle);
            const double vx = speed - offsetY * yawRate;
            const double vy = lateralSpeed + offsetX * yawRate;
            const double forward = vx * c + vy * s;
            const double across = vy * c - vx * s;
            // The velocity floor regularizes slip and damping when leaving a standstill.
            wheel.slipAngle = std::atan2(across, (std::max)(std::abs(forward), 4.5));
            const double loadFactor = std::pow((std::max)(wheel.load, 250.0) / 2000.0, -0.075);
            const double mu = cfg.peakMu * grip * wheel.tyreGrip(compound) * wetGrip;
            const double budget = mu * (std::max)(.01,ground.friction[i]) * loadFactor * wheel.load;
            const double bias = front ? cfg.frontBrakeShare : 1.0 - cfg.frontBrakeShare;
            const double brakeForce = decelRequest * wheel.brakeEfficiency() * bias * 0.5 * std::clamp(forward / 0.5, -1.0, 1.0);
            const double demandX = (front ? 0.0 : (engine + assist) * 0.5) - brakeForce;
            const double demandY = -cfg.stiffness * wheel.load * wheel.slipAngle;

            // Combined slip: round the knee of the friction circle. A
            // sliding tyre sheds lateral grip progressively beyond the peak.
            const double ratio = std::hypot(demandX, demandY) / budget;
            const double excess = std::clamp((ratio - 0.82) * 1.5, 0.0, 1.0);
            wheel.brakeLock = std::clamp((std::abs(brakeForce) / budget - 1.0) * 1.4, 0.0, 1.0)
                * std::clamp(std::abs(forward) / 3.0, 0.0, 1.0);
            wheel.slip = excess * std::clamp((speed + std::abs(lateralSpeed)) / 3.0, 0.0, 1.0);
            peakSlip = (std::max)(peakSlip, wheel.slip);
            wheel.roll(forward,dt);
            const double lateralDemand=std::abs(demandY)/budget;
            const double scale=WheelState::forceScale(ratio,lateralDemand)*(1.-.12*wheel.brakeLock);
            wheel.longitudinalForce = demandX * scale;
            wheel.lateralForce = demandY * scale * (1.-.24*wheel.brakeLock);
            // Mechanical trail remains after the pneumatic trail falls
            // away at saturation, before a locked tyre loses side force.
            const double trailFalloff=std::clamp((ratio-.45)/1.05,0.,1.);
            const double trail=.012+.041*(1.-trailFalloff*trailFalloff*(3.-2.*trailFalloff));
            wheel.aligningMoment=-wheel.lateralForce*trail;
            // Blend regeneration into the requested rear braking. Only
            // delivered work is booked, never pedal demand or locked slip.
            const double scrub = .01 + .11*wheel.slip + .88*wheel.brakeLock;
            double frictionWatts = std::abs(brakeForce * scale * forward) * (1.-scrub);
            if (!front && forward > 0.) {
                if (assist > 0.) {
                    const double delivered = std::clamp(wheel.longitudinalForce - engine*.5, 0., assist*.5);
                    motorWatts += delivered * speed;
                } else if (brake > 0.) {
                    const double recovered = (std::min)(frictionWatts, recoveryLimit*.5);
                    motorWatts -= recovered;
                    frictionWatts -= recovered;
                }
            }
            const double slipWatts = std::abs(wheel.lateralForce * across)
                                   + std::abs(wheel.longitudinalForce * forward) * scrub;
            wheel.heat(frictionWatts, slipWatts, speed, water, compound, dt);
            const double fx = wheel.longitudinalForce * c - wheel.lateralForce * s;
            const double fy = wheel.longitudinalForce * s + wheel.lateralForce * c;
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
        speed = (std::max)(0.0, vx * std::cos(delta) + vy * std::sin(delta));
        lateralSpeed = vy * std::cos(delta) - vx * std::sin(delta);
        if (speed < 0.04 && std::abs(lateralSpeed) < 0.08 && throttle < 0.01) {
            speed = lateralSpeed = yawRate = 0;
        } else {
            x += (c * (std::max)(0.0, vx) - s * vy) * dt;
            y += (s * (std::max)(0.0, vx) + c * vy) * dt;
        }

        // Speed thresholds in km/h at upshift, with hysteresis on downshifts.
        constexpr double upshift[] = {95, 137, 173, 208, 241, 272, 304, 342};
        const double kph = speed * 3.6;
        while (gear < 8 && kph >= upshift[gear - 1]) ++gear;
        while (gear > 1 && kph < upshift[gear - 2] * 0.90) --gear;
        rpm = std::clamp(kph / upshift[gear - 1] * 12100.0, 4100.0 + throttle * 1500.0, 14500.0);
    }
};

} // namespace shsim
