#pragma once
#include "Session.h"

namespace shsim {

enum class Phase { Off, Radio, Release, WarmUp, Timed, Box, Service, Exit, Complete };

// The story observes rules and telemetry. It never moves the car, changes
// brake input or fabricates a lock when a player clears the braking zone.
struct Prologue {
    Phase phase = Phase::Off;
    double phaseStart = 0.;
    int timedLaps = 0, firstTimedLap = 0;
    bool active() const { return phase != Phase::Off; }
    bool waiting() const { return phase == Phase::Radio; }
    void begin(Session& run) {
        phase = Phase::Radio;
        run.compound = run.selected = 0;
        run.valid = false;
        run.outLap = true;
        // The prologue starts on the actual service marks. Prevent a stop
        // on the starting grid or during the untimed installation lap.
        run.pitRequestEnabled = false;
    }
    void enter(Phase next, const Session& run) {
        phase = next;
        phaseStart = run.clock;
    }
    bool confirm(const Session& run) {
        if (!waiting()) return false;
        enter(Phase::Release, run);
        return true;
    }
    void update(Session& run, double s) {
        if (!active() || waiting() || phase == Phase::Complete) return;
        if (run.servicing()) {
            if (phase != Phase::Service) enter(Phase::Service, run);
            return;
        }
        if (phase == Phase::Service) {
            if (run.compound == 1 && run.stops > 0) {
                enter(Phase::Exit, run);
            } else enter(Phase::Box, run);
            return;
        }
        if (phase == Phase::Exit || phase == Phase::Release) {
            if (s > 125. && s < 1000. && !run.inPit())
                enter(phase == Phase::Exit ? Phase::Complete : Phase::WarmUp, run);
            return;
        }
        if (phase == Phase::WarmUp && !run.outLap && !run.inPit()) {
            firstTimedLap = run.lap;
            run.pitRequestEnabled = true;
            enter(Phase::Timed, run);
        }
        if (phase == Phase::Timed || phase == Phase::Box)
            timedLaps = (std::max)(0, run.lap - firstTimedLap);
        if (phase == Phase::Timed) {
            if (run.wear >= .575 || timedLaps >= 1 || run.requested)
                enter(Phase::Box, run);
        }
    }
};
} // namespace shsim
