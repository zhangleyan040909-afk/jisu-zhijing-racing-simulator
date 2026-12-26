#include "../Source/Shanghai/Sim/Vehicle.h"
#include <cstdlib>
#include <iostream>

namespace {
using shsim::DriverInput;
using shsim::Vehicle;

void check(bool predicate, const char* message) {
    if (!predicate) {
        std::cerr << "Vehicle test failed: " << message << '\n';
        std::exit(1);
    }
}

void advance(Vehicle& car, int ticks, DriverInput input, double grip = 1.0) {
    for (int k = 0; k < ticks; ++k) car.step(input, grip);
}

void testDriveAndLimit() {
    Vehicle car;
    advance(car, 720, {1, 0, 0});
    check(car.speed > 25 && car.speed < 40, "0-3s acceleration envelope");
    check(car.gear >= 2 && car.rpm > 6000, "upshift");
    advance(car, 7200, {1, 0, 0});
    check(car.speed > 85 && car.speed < 100 && car.gear == 8, "top speed and gears");
    check(car.y == 0 && car.yaw == 0, "straight-line symmetry");
    std::cout << "Terminal speed " << car.speed * 3.6 << " km/h\n";

    car = Vehicle{};
    for (int k = 0; k < 2400; ++k) {
        car.step({1, 0, 0, true});
        check(car.speed <= Vehicle::pitSpeed, "pit lane overspeed under power");
    }
    check(car.speed > Vehicle::pitSpeed - 0.1, "pit limiter settling");
    advance(car, 80, {1, 0, 0, false});
    check(car.speed > Vehicle::pitSpeed + 1, "limiter releases");
    car.step({1, 0, 0, true});
    check(car.speed > Vehicle::pitSpeed, "limiter must not teleport speed on entry");
}

void testBrakeAndGrip() {
    Vehicle dry, wet;
    dry.speed = wet.speed = 64;
    dry.step({0, 1, 0});
    check(dry.wheels[0].brakeLock > 0, "front lock under hard braking");
    advance(dry, 120, {0, 1, 0});
    check(dry.wheels[0].load > dry.wheels[2].load, "load transfers forward");
    check(dry.slip > 0.1, "lock feedback");
    advance(dry, 2400, {0, 1, 0});
    advance(wet, 2521, {0, 1, 0}, 0.45);
    check(dry.speed == 0 && wet.speed == 0 && dry.gear == 1, "brake to rest");
    check(dry.x > 55 && dry.x < 120 && wet.x > dry.x * 1.4, "braking distance versus grip");
    std::cout << "64 m/s braking " << dry.x << " m dry, " << wet.x << " m reduced grip\n";
    const double stopped = dry.x;
    advance(dry, 480, {0, 1, 1});
    check(stopped == dry.x && dry.y == 0 && dry.yaw == 0, "stationary steering stability");
}

void testIndependentLockAndRelease() {
    Vehicle car;
    car.speed=58.;
    shsim::GroundForces contact;
    contact.friction[0]=.25;
    for(int i=0;i<50;++i) car.step({0,.56,0},1.,contact);
    check(car.wheels[0].brakeLock>.95 && car.wheels[0].omega<.5,
          "low-grip left front reduces to a stopped tyre");
    check(car.wheels[1].brakeLock<.15 && car.wheels[1].omega>90.,
          "opposite wheel keeps rolling");
    check(car.wheels[0].slipRatio<-.95,"negative braking slip");
    advance(car,80,{});
    check(car.wheels[0].brakeLock==0 && car.wheels[0].omega>90. &&
          std::abs(car.wheels[0].slipRatio)<.01,"wheel recovers after brake release");
    std::cout << "PASS: individual wheel lock, opposite wheel rolling and release\n";
}

void testSteeringAndLoads() {
    Vehicle right, left;
    right.speed = left.speed = 30;
    advance(right, 240, {0.1, 0, 0.32});
    advance(left, 240, {0.1, 0, -0.32});
    check(right.y > 1.0 && right.yaw > 0.15, "right turn");
    check(std::abs(right.y + left.y) < 1e-7, "mirrored steering");
    check(right.wheels[0].load > right.wheels[1].load, "left front loaded turning right");
    double vertical = 0;
    for (const auto& wheel : right.wheels) vertical += wheel.load;
    check(std::abs(vertical - right.setup.mass * 9.81 - right.downforce) < 1e-6,
          "vertical load conservation");
    Vehicle fast;
    fast.speed = 84;
    advance(fast, 240, {1, 0, 1});
    advance(fast, 240, {0, 0, 0});
    check(fast.speed > 50 && std::abs(fast.yawRate) < 0.05, "high-speed steering recovery");

    Vehicle corner;
    corner.speed = 32;
    for (int tick = 0; tick < 120; ++tick) {
        corner.step({0, 0.65, 0.58});
        for (const auto& wheel : corner.wheels) {
            const double budget = corner.setup.peakMu * wheel.load
                * std::pow((std::max)(wheel.load, 250.0) / 2000.0, -0.075);
            check(std::hypot(wheel.longitudinalForce, wheel.lateralForce) <= budget + 1e-6,
                  "combined tyre force exceeds budget");
        }
    }
}

Vehicle replay(int fps) {
    Vehicle car;
    int tick = 0;
    for (int frame = 0; frame < 90 * fps; ++frame) {
        for (int k = 0; k < 240 / fps; ++k, ++tick) {
            const double steer = std::sin(0.011 * tick) * 0.54;
            const bool braking = (tick % 2200) >= 1980;
            car.step({braking ? 0.0 : 0.78, braking ? 0.72 : 0.0, steer},
                     (tick % 1600) < 120 ? 0.55 : 1.0);
            check(std::isfinite(car.x + car.y + car.yaw + car.rpm + car.yawRate),
                  "non-finite state");
            check(car.speed >= 0 && car.speed < 105 && car.slip >= 0 && car.slip <= 1,
                  "speed or slip range violation");
        }
    }
    return car;
}
} // namespace

int main() {
    testDriveAndLimit();
    testBrakeAndGrip();
    testIndependentLockAndRelease();
    testSteeringAndLoads();
    const Vehicle a = replay(30), b = replay(60), c = replay(120);
    check(a.x == b.x && b.x == c.x && a.y == b.y && b.y == c.y
              && a.yaw == b.yaw && b.yaw == c.yaw, "replay mismatch");
    std::cout << "Vehicle tests passed (240 Hz, 30/60/120 render tick groups)\n";
}
