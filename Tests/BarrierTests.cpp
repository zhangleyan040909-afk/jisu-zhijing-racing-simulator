#include "../Source/Shanghai/Sim/Drive.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;

void check(bool ok, const char* error, const Drive& d) {
    if (ok) return;
    std::fprintf(stderr, "FAIL: %s at s=%.3f offset=%.3f v=%.3f\n",
                 error, d.road.s, d.road.offset, d.car.speed);
    std::exit(1);
}

Drive approach(double s, double y, double speed, double heading) {
    Drive d;
    d.reset();
    d.place(s, y, speed);
    d.car.yaw += heading;
    d.running = true;
    return d;
}

void tick(Drive& d) {
    const double x = d.car.x, y = d.car.y;
    d.tick({});
    check(std::hypot(d.car.x - x, d.car.y - y) < 0.52, "contact teleported car", d);
}
} // namespace

int main() {
    // A clean standing-session state starts near the pit wall, still inside
    // the 8 m track limit. The wall contact itself must invalidate the lap.
    Drive race = approach(0, 5.8, 62, 0.13);
    tick(race);
    check(race.run.valid, "clean approach invalidated", race);
    double peak = 0;
    for (int i = 0; i < 90; ++i) {
        tick(race);
        peak = (std::max)(peak, race.road.offset);
        check(race.road.offset < 7.35 && !race.lane(), "crossed divider from track", race);
    }
    check(peak > 6.7 && !race.run.valid && race.car.speed > 42, "glancing impact", race);

    Drive pit = approach(5290, 11.8, 22, -0.35);
    Drive garage = approach(5290, 15, 22, 0.35);
    for (int i = 0; i < 180; ++i) {
        tick(pit);
        tick(garage);
        check(pit.road.offset > 9.9, "crossed divider from lane", pit);
        check(garage.road.offset < 17.6, "entered garage", garage);
    }
    check(pit.road.offset < 11 && garage.road.offset > 16, "failed to reach barriers", pit);

    // The approach and merge openings on either end remain traversable.
    Drive entering = approach(5180, 6, 21, 0.15);
    Drive exiting = approach(126, 14, 21, -0.20);
    for (int i = 0; i < 420; ++i) {
        tick(entering);
        tick(exiting);
    }
    check(entering.lane() && entering.road.s > 5210 && entering.car.speed > 17,
          "pit entrance blocked", entering);
    check(!exiting.lane() && exiting.road.offset < 8 && exiting.car.speed > 17,
          "pit exit blocked", exiting);

    Drive nose = approach(5195, 8.65, 65, 0);
    for (int i = 0; i < 120; ++i) tick(nose);
    check(nose.road.s < 5206 && nose.car.speed < 5, "pit divider nose", nose);

    for (int sign : {-1, 1}) {
        Drive outer = approach(4200, 14 * sign, 84, 0.5 * sign);
        for (int i = 0; i < 100; ++i) {
            tick(outer);
            check(std::abs(outer.road.offset) < 18.1, "outside runoff barrier", outer);
        }
        check(outer.car.speed < 70 && std::abs(outer.road.offset) > 15, "outer impact", outer);
    }
    std::puts("PASS: pit divider both sides, end cap, garage, outer barriers and lap invalidation");
}
