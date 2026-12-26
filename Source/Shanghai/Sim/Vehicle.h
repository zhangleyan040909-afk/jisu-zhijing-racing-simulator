#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace shsim {

// SI throughout. Body X is forward, Y is right, yaw increases clockwise.
struct DriverInput {
    double throttle = 0;
    double brake = 0;
    double steer = 0;
    bool limiter = false;
};

struct WheelState {
    double load = 0;               // N
    double slipAngle = 0;          // rad, velocity relative to wheel heading
    double slip = 0;               // normalized feedback signal, not slip ratio
    double brakeLock = 0;          // 0..1 from individual wheel speed deficit
    double omega = 0;              // rad/s
    double slipRatio = 0;          // negative under braking
    double longitudinalForce = 0;  // N, in wheel axes
    double lateralForce = 0;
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
};

struct GroundForces {
    std::array<double,4> friction{{1.,1.,1.,1.}};
    double uphill = 0., riseRight = 0., resistance = 0.;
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

    // One fixed physics tick. grip is relative to warm tyres on clean dry tarmac.
    void step(const DriverInput& input, double grip = 1.0, const GroundForces& ground = {}) {
        const auto& cfg = setup;
        const double throttle = std::clamp(input.throttle, 0.0, 1.0);
        const double brake = std::clamp(input.brake, 0.0, 1.0);
        grip = std::clamp(grip, 0.05, 2.0);
        const double v2 = speed * speed;
        const double maxSteer = 0.010 + 0.479 / (1.0 + v2 / 360.0);
        const double target = std::clamp(input.steer, -1.0, 1.0) * maxSteer;
        steering += std::clamp((target - steering) * (dt / 0.064), -2.4 * dt, 2.4 * dt);

        // Rear drive. Limit torque at pit speed; entering too fast still requires braking.
        const double torqueScale = input.limiter
            ? std::clamp((pitSpeed - speed) * 4.0, 0.0, 1.0) : 1.0;
        const double drive = throttle * torqueScale * (1.0 - brake)
            * (std::min)(cfg.maxDriveForce, cfg.wheelPower / (std::max)(speed, 1.0));
        const double decelRequest = cfg.maxBrakeForce * brake;
        downforce = cfg.aeroLift * v2;

        // Quasi-static pitch and roll with filtered acceleration to avoid a force loop.
        const double weight = cfg.mass * 9.81 / std::sqrt(1. + ground.uphill*ground.uphill
            + ground.riseRight*ground.riseRight);
        const double wheelbase = cfg.frontArm + cfg.rearArm;
        const double totalLoad = weight + downforce;
        const double frontLoad = std::clamp(weight * cfg.rearArm / wheelbase
            + downforce * cfg.frontAeroShare
            - cfg.mass * longitudinalAccel * cfg.cgHeight / wheelbase, 0.0, totalLoad);
        const double transfer = cfg.mass * lateralAccel * cfg.cgHeight / cfg.track;
        const double drag = cfg.aeroDrag * v2;
        const double coast = (140.0 + (1.0 - throttle) * 440.0) * std::clamp(speed, 0.0, 1.0);
        double forceX = -drag - coast - cfg.mass*speed*ground.resistance;
        // Side force acts behind the CG and damps high-speed yaw.
        double forceY = -1.5 * lateralSpeed * std::hypot(speed, lateralSpeed);
        double yawMoment = -0.82 * forceY, peakSlip = 0;
        for (int i = 0; i < 4; ++i) {
            const bool front = i < 2;
            const double side = (i % 2 == 0) ? -1.0 : 1.0;
            const double offsetX = front ? cfg.frontArm : -cfg.rearArm;
            const double offsetY = side * cfg.track * 0.5;
            const double axleLoad = front ? frontLoad : totalLoad - frontLoad;
            const double rollShare = front ? cfg.frontRollShare : 1.0 - cfg.frontRollShare;
            WheelState& wheel = wheels[i];
            const double lastOmega = wheel.omega;
            const bool grounded = wheel.load > 1.;
            wheel = WheelState{};
            wheel.omega = lastOmega;
            wheel.load = std::clamp(axleLoad * 0.5 - side * transfer * rollShare, 0.0, axleLoad);
            if (wheel.load < 1.0) continue;

            const double angle = front ? steering : 0.0;
            const double c = std::cos(angle), s = std::sin(angle);
            const double vx = speed - offsetY * yawRate;
            const double vy = lateralSpeed + offsetX * yawRate;
            const double forward = vx * c + vy * s;
            const double across = vy * c - vx * s;
            // The velocity floor regularizes slip and damping when leaving a standstill.
            wheel.slipAngle = std::atan2(across, (std::max)(std::abs(forward), 4.5));
            const double loadFactor = std::pow((std::max)(wheel.load, 250.0) / 2000.0, -0.075);
            const double budget = cfg.peakMu * grip * ground.friction[i] * loadFactor * wheel.load;
            const double bias = front ? cfg.frontBrakeShare : 1.0 - cfg.frontBrakeShare;
            const double brakeForce = decelRequest * bias * 0.5 * std::clamp(forward / 0.5, -1.0, 1.0);
            const double demandX = (front ? 0.0 : drive * 0.5) - brakeForce;
            const double demandY = -cfg.stiffness * wheel.load * wheel.slipAngle;

            // Combined slip: allocate a single traction budget to both tyre forces.
            const double ratio = std::hypot(demandX, demandY) / budget;
            const double excess = std::clamp((ratio - 0.82) * 1.5, 0.0, 1.0);
            // Integrate unbalanced hub torque about each axle. Reattach to
            // the rolling speed only when the available contact patch torque
            // can absorb the mismatch. Projected wheel speed includes yaw.
            constexpr double radius = .355;
            const double inertia = front ? 1.45 : 1.75;
            const double rolling = (std::max)(forward,0.) / radius;
            const double initial = grounded ? lastOmega : rolling;
            const double neutral = initial + dt * demandX * radius / inertia;
            const double recovery = dt * budget * radius / inertia;
            const double next = neutral + std::clamp(rolling-neutral,-recovery,recovery);
            wheel.omega = std::clamp(next,0.,rolling+80.);
            wheel.slipRatio = (wheel.omega*radius-(std::max)(forward,0.)) /
                (std::max)(std::abs(forward),3.);
            wheel.brakeLock = brake > .001 ? std::clamp(-wheel.slipRatio,0.,1.) : 0.;
            wheel.slip = (std::max)(excess, wheel.brakeLock) *
                std::clamp((speed + std::abs(lateralSpeed)) / 3.0, 0.0, 1.0);
            peakSlip = (std::max)(peakSlip, wheel.slip);
            const double scale = (1.0 - 0.12 * wheel.brakeLock) / (std::max)(1.0, ratio);
            wheel.longitudinalForce = demandX * scale;
            wheel.lateralForce = demandY * scale;
            const double fx = wheel.longitudinalForce * c - wheel.lateralForce * s;
            const double fy = wheel.longitudinalForce * s + wheel.lateralForce * c;
            forceX += fx;
            forceY += fy;
            yawMoment += offsetX * fy - offsetY * fx;
        }

        // Gravity acts through the mass centre. Only the non-gravitational
        // acceleration contributes to the quasi-static load transfer.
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
