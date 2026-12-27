#include "../Source/Shanghai/Sim/Session.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace {
using shsim::Session;
void check(bool result, const char* context) {
    if (!result) {
        std::fprintf(stderr, "FAIL: %s\n", context);
        std::exit(EXIT_FAILURE);
    }
}
bool near(double a, double b) { return std::fabs(a - b) < 1e-8; }

// May run through the control line. Last tick lands on the requested endpoint.
void drive(Session& state, double start, double end, double speed, double offset = 0) {
    const int count = static_cast<int>(std::ceil((end - start) * Session::hz / speed));
    for (int i = 1; i <= count; ++i) {
        const double distance = i == count ? end : start + i * speed / Session::hz;
        state.step(std::fmod(distance, Session::length), offset, speed);
    }
}

void splits() {
    Session state;
    // Deliberately non-integral tick counts at all gates. Keep the intermediate
    // samples uniform to ensure a partial last step is never used for a split.
    constexpr double speed = 79.0;
    drive(state, 0, 5452, speed);
    check(state.lap == 2 && state.lastValid && state.completedSectors == 0, "lap count");
    check(near(state.sector[0], 1430 / speed), "interpolate S1");
    check(near(state.sector[1], 1569 / speed), "interpolate S2");
    check(near(state.sector[2], 2452 / speed), "interpolate S3");
    check(near(state.lastLap, 5451 / speed) && near(state.bestLap, state.lastLap), "lap time");
    check(near(state.clock, state.lapTime + state.lastLap), "carry sub-tick remainder");
    check(!state.hasLapDelta, "first lap has no prior best");
    const double best = state.bestLap;
    drive(state, 1, 1700, 90);
    state.step(1700, -8.1, 0);
    drive(state, 1700, 5451, 90);
    check(state.lastLap < best && !state.lastValid && state.valid, "invalid fast lap");
    check(state.bestLap == best && !state.hasLapDelta, "invalid laps do not supply a comparison");
    drive(state, 0, 5451, 90);
    check(state.hasLapDelta && state.lapDelta < 0 && near(state.lapDelta, state.lastLap - best),
          "compare against best before improvement");
    const double improved = state.bestLap;
    drive(state, 0, 5451, 60);
    check(state.hasLapDelta && state.lapDelta > 0 && near(state.lapDelta, state.lastLap - improved),
          "compare slower lap against new best");
    drive(state, 0, 5451, 60, -9);
    check(!state.hasLapDelta && !state.lapDelta, "invalid lap clears stale delta");
}

void integrity() {
    Session state;
    state.step(5449.0, 0, 60);
    state.step(0.5, 0, 60);
    check(!state.valid && !state.lastValid && state.lap == 1, "jump across line");
    state.step(0, 0, 0);
    state.step(5450.9, 0, 24);
    state.step(0, 0, 24);
    check(state.lap == 1 && state.bestLap == 0, "reverse recross");
    drive(state, 0, 3200, 80);
    check(state.completedSectors == 2, "ordered gates");
    state.step(3199.8, 0, 48);
    drive(state, 3199.8, 5451, 80);
    check(state.lap == 1 && state.bestLap == 0 && state.valid, "wrong way recovery");
    drive(state, 0, 5451, 80);
    check(state.lap == 2 && state.lastValid, "clean lap after recovery");
    state.step(std::numeric_limits<double>::quiet_NaN(), 0, 0);
    check(!state.valid && std::isfinite(state.grip()), "bad telemetry disarms timing");
}

void pitVisit() {
    Session state;
    state.requestPit();
    state.requestPit();
    check(!state.requested, "cancel request");
    state.requestPit();
    state.cycleTyre();
    state.cycleTyre();
    check(state.selected == 0 && state.compound == 1, "queue soft tyres");
    drive(state, 0, 5050, 80);
    drive(state, 5050, 5159, 28, 14);
    check(state.inPit() && !state.inLimitZone() && !state.speeding, "entry before speed line");
    drive(state, 5159, 5350, Session::pitLimit, 14);
    check(state.inLimitZone() && !state.speeding && !state.servicing(), "moving in box");
    state.step(5350, 11, 0);
    check(!state.servicing(), "must align in box");
    state.step(5350, 14, 0);
    check(state.servicing() && state.serviceLeft > 2.49, "start service");
    state.step(5350.01, 14, 2.4);
    check(!state.servicing() && state.serviceLeft == 0, "rolling restarts hold");
    for (int i = 0; i < 599; ++i) state.step(5350.01, 14, 0);
    state.cycleTyre();
    state.requestPit();
    check(state.servicing() && state.compound == 1 && state.requested, "service locks selection");
    state.step(5350.01, 14, 0);
    check(!state.servicing() && !state.requested && state.stops == 1, "service completion");
    check(state.compound == 0 && state.wear == 0 && state.temperature == 72, "tyre reset");
    drive(state, 5350.01, 5451 + 100, 20, 14);
    check(state.outLap && state.inLimitZone() && state.lap == 2, "pit lane control line");
    drive(state, 100, 230, 20, 14);
    check(!state.inLimitZone() && !state.speeding && !state.valid, "out lap exclusion");
    drive(state, 230, 5451, 75);
    check(!state.inPit() && !state.outLap && state.valid && state.bestLap == 0, "back on track");
    check(state.stops == 1, "no duplicate stop");
}

void pitFaults() {
    Session state;
    state.requestPit();
    drive(state, 0, 5050, 75);
    drive(state, 5050, 5160, 30, 14);
    check(state.speeding, "speed trap");
    drive(state, 5160, 5355, 20, 14);
    check(state.speeding && state.missedBox && !state.requested && state.stops == 0, "missed box");
    state.requestPit();
    check(!state.missedBox && state.requested, "new request");
    Session straight;
    straight.requestPit();
    drive(straight, 0, 5451, 85);
    check(straight.missedBox && !straight.requested && straight.lastValid, "skip pit entrance");
}

void tyreLife() {
    Session soft, hard;
    soft.compound = 0;
    hard.compound = 2;
    const double coldGrip = soft.grip();
    drive(soft, 0, 5451, 65);
    drive(hard, 0, 5451, 65);
    check(soft.grip() > coldGrip && soft.temperature > 90, "warmup");
    check(soft.wear > hard.wear && soft.grip() > hard.grip(), "compound tradeoff");
    const double warmGrip = soft.grip();
    drive(soft, 0, 5451 * 14, 65);
    check(soft.wear == 1 && soft.grip() < warmGrip, "wear saturation");
}
} // namespace

int main() {
    splits();
    integrity();
    pitVisit();
    pitFaults();
    tyreLife();
    std::puts("PASS: 5 session scenarios (splits, integrity, service, pit faults, tyres)");
}
