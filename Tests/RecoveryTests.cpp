#include "../Source/Shanghai/Sim/Drive.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;

void check(bool ok, const char* issue, const Drive& d) {
    if (ok) return;
    std::fprintf(stderr, "FAIL: %s at station %.3f offset %.3f\n", issue, d.road.s, d.road.offset);
    std::exit(1);
}

void standingAndService() {
    Drive d;
    d.reset();
    d.recover();
    d.advance(0.1, {});
    check(d.run.clock == 0 && d.run.valid && !d.running, "pre-launch reset", d);
    d.reset(2);
    const double initialTime = d.run.clock;
    d.recover();
    d.advance(0.1, {});
    check(d.lane() && d.run.inPit() && d.limiter && !d.running && d.run.clock == initialTime,
          "stationary pit recovery", d);
    d.run.cycleTyre();
    d.run.cycleTyre();
    d.advance(0.1, {1,0,0});
    d.limiter = false;
    d.recover();
    check(d.lane() && d.limiter && d.run.requested && d.run.selected == 2 && !d.run.valid,
          "pit recovery preserves request and re-arms limiter", d);
    while (d.road.s < 5334 && d.run.clock < 15) d.tick({1,0,0});
    for (int i = 0; i < 900 && !d.run.servicing(); ++i) d.tick({0,1,0});
    check(d.run.servicing(), "reach service after recovery", d);
    const double x = d.car.x, y = d.car.y, remaining = d.run.serviceLeft;
    d.recover();
    check(d.car.x == x && d.car.y == y && d.run.serviceLeft == remaining,
          "recovery interrupted service", d);
    DriverInput pedal{0,.43,0};
    pedal.axisBrake = true;
    d.tick(pedal);
    check(d.brakeDemand == .43 && !d.input.brake && d.run.servicing(), "pedal survives pit interlock", d);
    d.tick({});
    check(!d.brakeDemand && d.run.servicing() && d.run.serviceLeft < remaining, "release under automatic hold", d);
    DriverInput key{0,1,0};
    key.digitalBrake = true;
    d.tick(key);
    check(d.brakeDemand == 1 && !d.input.brake && d.run.servicing(), "key survives pit interlock", d);
    for (int i = 0; i < Session::serviceTicks; ++i) d.tick({0,1,0});
    check(d.run.stops == 1 && d.run.compound == 2 && !d.run.requested, "finish service once", d);
}

void boundaries() {
    Drive d;
    for (double s : {5205.9, 5206.1, 5450.98, 0.02, 124.9, 125.15, 150.05, 229.98}) {
        d.reset(2);
        d.place(s, 14, 15);
        d.running = true;
        d.recover();
        const double x = d.car.x, y = d.car.y;
        d.tick({});
        check(d.run.inPit() && d.lane() && d.limiter, "crossed divider on recovery", d);
        check(std::hypot(d.car.x-x,d.car.y-y) < 1e-5, "spawn overlaps end cap", d);
    }
    for (double s : {5049.9, 230.1, 231.01, 4200.0}) {
        d.reset();
        d.place(s, 11.0, 10);
        d.running = true;
        d.recover();
        d.tick({});
        check(!d.run.inPit() && !d.limiter && std::abs(d.road.offset) < 1e-5,
              "runoff outside pit range must return to track", d);
    }
    d.reset(2);
    d.place(5300, 20, 15);
    d.running = true;
    d.recover();
    d.tick({});
    check(d.run.inPit() && d.lane() && d.limiter, "garage side returned across divider", d);
    d.place(Session::boxS, 14, 20);
    d.recover();
    for (int i = 0; i < Session::serviceTicks + 2; ++i) d.tick({});
    check(d.run.stops == 0 && !d.run.servicing() && d.run.requested &&
          d.road.s < Session::boxS - 4, "instant reset must not earn tyre change", d);
}
} // namespace

int main() {
    standingAndService();
    boundaries();
    std::puts("PASS: standing, pit-side recovery, wall ends and tyre service");
}
