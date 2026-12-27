#pragma once
#include "TyreSpec.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace shsim {

// Time trial rules. Position is centreline chainage in metres; right is positive.
// Control line and split lengths are from the 2026 FIA Shanghai circuit map.
// Pit geometry, tyre life and thermal model are provisional tuning values.
struct Session {
    static constexpr double length = 5451.0;
    static constexpr double hz = 240.0;
    static constexpr double pitLimit = 80.0 / 3.6;
    static constexpr double boxS = 5350.0;
    static constexpr double boxOffset = 14.0;
    static constexpr int serviceTicks = 600;

    double clock = 0, lapTime = 0, lastLap = 0, bestLap = 0;
    double lapDelta = 0; // Last valid crossing relative to the best before that crossing.
    bool hasLapDelta = false;
    double sector[3] = {};  // Latest completed split at each gate, in seconds.
    int lap = 1, completedSectors = 0;
    int compound = 1, selected = 1, stops = 0; // soft, medium, hard, intermediate, wet
    bool valid = true, lastValid = false, outLap = false;
    bool requested = false, speeding = false, missedBox = false;
    bool pitRequestEnabled = true;
    double temperature = 72, wear = 0, serviceLeft = 0;

    bool awaitingLine() const { return syncAtLine_; }
    bool servicing() const { return heldTicks_ > 0; }
    bool inPit() const { return pit_; }
    bool inLimitZone() const { return pit_ && (previousS_ >= 5160 || previousS_ <= 150); }

    // Initialise a fresh session on the marks without a synthetic step.
    // Crossing the line on the way out synchronises the timing clock.
    void startFromBox() {
        previousS_ = boxS;
        pit_ = pitBeforeLine_ = syncAtLine_ = outLap = true;
        valid = false;
    }

    void requestPit() {
        if (servicing() || !pitRequestEnabled) return;
        requested = !requested;
        missedBox = false;
    }

    void cycleTyre(bool allWeather=false) {
        // The original standalone preview only has three tyre slots.
        if (!servicing()) selected = (selected + 1) % (allWeather ? TyreSpec::count : 3);
    }

    double grip() const {
        return TyreSpec::get(compound).grip(temperature,wear);
    }

    // Call once every fixed step, starting from a stationary car at s=0.
    void step(double s, double offset, double speed, double halfWidth = 8.) {
        clock = static_cast<double>(++ticks_) / hz;
        lapTime = clock - lapStart_;
        if (!std::isfinite(s) || !std::isfinite(offset) || !std::isfinite(speed)
            || s < 0 || s >= length) {
            loseTiming();
            pit_ = false;
            resetHold();
            return;
        }

        const double oldS = previousS_;
        previousS_ = s;
        double ds = s - oldS;
        if (ds < -length / 2) ds += length;
        if (ds >  length / 2) ds -= length;

        // Allow projection stretch on the inside of tight bends, but reject
        // discontinuities before evaluating gates, even across the control line.
        const double velocity = std::fabs(speed);
        const double maxStep = std::clamp(2.0 * velocity + 1.5, 1.5, 240.0) / hz;
        const bool jump = std::fabs(ds) > maxStep;
        if (jump || ds < -0.001) loseTiming();

        const bool wasInPit = pit_;
        pit_ = (s >= 5050 || s <= 230) && offset > 8 && offset <= 18;
        if (pit_ && !wasInPit) speeding = false;
        if (inLimitZone() && velocity > pitLimit + 0.01) speeding = true;
        if (pit_ && s >= 5050) pitBeforeLine_ = true;
        if (std::fabs(offset) > halfWidth) valid = false;

        advanceTyres(velocity);
        if (jump) {
            resetHold();
            return;
        }
        updateBox(oldS, s, offset, velocity);
        if (ds <= 0) return;

        if (s < oldS) {
            // Reverse and forward rocking at the start cannot count as a lap.
            if (!syncAtLine_ && completedSectors != 2) return;
            const double lineTime = clock - s / (ds * hz);
            if (!syncAtLine_) {
                sector[2] = lineTime - splitStart_;
                lastLap = lineTime - lapStart_;
                lastValid = valid;
                hasLapDelta = valid && bestLap > 0;
                lapDelta = hasLapDelta ? lastLap - bestLap : 0;
                if (valid && (bestLap == 0 || lastLap < bestLap)) bestLap = lastLap;
                ++lap;
            }
            lapStart_ = splitStart_ = lineTime;
            lapTime = clock - lineTime;
            completedSectors = 0;
            outLap = pitBeforeLine_ || pit_;
            valid = !outLap && std::fabs(offset) <= halfWidth;
            pitBeforeLine_ = syncAtLine_ = false;
            return;
        }
        if (syncAtLine_ || completedSectors >= 2) return;

        const double gate = completedSectors == 0 ? 1430.0 : 2999.0;
        if (oldS < gate && s >= gate) {
            const double crossing = clock - (s - gate) / (ds * hz);
            sector[completedSectors++] = crossing - splitStart_;
            splitStart_ = crossing;
        }
    }

private:
    std::uint64_t ticks_ = 0;
    int heldTicks_ = 0;
    double previousS_ = 0, lapStart_ = 0, splitStart_ = 0;
    bool pit_ = false, pitBeforeLine_ = false, syncAtLine_ = false;

    void loseTiming() {
        valid = false;
        syncAtLine_ = true;
        completedSectors = 0;
    }

    void advanceTyres(double velocity) {
        const double target = 28 + 70 * std::clamp(velocity / 55.0, 0.0, 1.0);
        temperature += (target - temperature) / (18 * hz);
        wear = std::clamp(wear + velocity / (hz * length * TyreSpec::get(compound).nominalLaps), 0.0, 1.0);
    }

    void resetHold() {
        heldTicks_ = 0;
        serviceLeft = 0;
    }

    void updateBox(double oldS, double s, double offset, double velocity) {
        if (!requested) return;
        if (oldS <= boxS + 4 && s > boxS + 4) {
            missedBox = true;
            requested = false;
        }
        if (!requested || !pit_ || std::fabs(s - boxS) > 4
            || std::fabs(offset - boxOffset) > 1.75 || velocity > 0.2) {
            resetHold();
            return;
        }
        ++heldTicks_;
        serviceLeft = (serviceTicks - heldTicks_) / hz;
        if (heldTicks_ == serviceTicks) {
            compound = selected;
            temperature = 72;
            wear = 0;
            ++stops;
            requested = false;
            resetHold();
        }
    }
};

} // namespace shsim
