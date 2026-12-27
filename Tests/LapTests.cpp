#include "../Source/Shanghai/Sim/Drive.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using namespace shsim;

void require(bool ok, const char* issue, const Drive& d) {
    if (ok) return;
    std::fprintf(stderr, "FAIL: %s at %.3fs s=%.2f m offset=%.2f m speed=%.1f km/h steer=%.2f\n",
                 issue, d.run.clock, d.road.s, d.road.offset, d.car.speed * 3.6, d.input.steer);
    std::exit(1);
}

// Conservative centreline follower. It only observes track and car, and
// supplies the same normalised controls as the player at each physics tick.
class TestDriver {
    static constexpr int count = static_cast<int>(Circuit::Length);
    std::vector<double> limits;

public:
    explicit TestDriver(const Circuit& track) : limits(count, 0) {
        // Estimate corner speed from local curvature. Sweep backwards twice
        // so braking for bends after the timing line propagates across it.
        for (int s = 0; s < count; ++s) {
            const double angle = track.at(s + 4).yaw - track.at(s - 4).yaw;
            const double curvature = std::abs(std::atan2(std::sin(angle), std::cos(angle))) / 8;
            limits[s] = std::sqrt(10.0 / (std::max)(curvature, 0.0018));
        }
        for (int s = 2 * count - 1; s >= 0; --s) {
            const double next = limits[(s + 1) % count];
            limits[s % count] = (std::min)(limits[s % count], std::sqrt(next * next + 2 * 9.0));
        }
    }

    DriverInput drive(const Drive& d, bool pitLane = false) const {
        const auto& c = d.car;
        const double look = 4.0 + c.speed * 0.52;
        auto aim = d.track.at(d.road.s + look);
        if (pitLane) {
            const double t=std::fmod(d.road.s+look,Circuit::Length);
            auto smooth=[](double x) {
                x=std::clamp(x,0.,1.);
                return x*x*(3.-2.*x);
            };
            const double lateral=t>5000 ? 14.*smooth((t-5030.)/145.) :
                                 14.*(1.-smooth((t-130.)/98.));
            aim.x-=lateral*std::sin(aim.yaw);
            aim.y+=lateral*std::cos(aim.yaw);
        }
        const double dx = aim.x - c.x, dy = aim.y - c.y;
        // Aim from the chassis heading. Chasing the sliding velocity vector overcorrects on exit.
        const double curvature = 2.0 * (dy * std::cos(c.yaw) - dx * std::sin(c.yaw))
                               / (std::max)(dx * dx + dy * dy, 1.0);
        // Invert the preview speed-sensitive steering ratio for a normalised demand.
        const double steeringRange = 0.010 + 0.479 / (1.0 + c.speed * c.speed / 360.0);
        const double roadAngle = std::atan((c.setup.frontArm + c.setup.rearArm) * curvature);
        const int station = static_cast<int>(d.road.s + 0.32 * c.speed) % count;
        double limit=limits[station];
        if (pitLane) {
            if (d.road.s>4600 || d.road.s<235)
                limit=(std::min)(limit, d.road.s>4600 && d.road.s<5020 ?
                      std::sqrt(18.*18.+15.*(5020.-d.road.s)) : 18.);
            if (d.run.requested && d.road.s>5150) {
                const double toBox=Session::boxS-d.road.s;
                limit=(std::min)(limit,std::sqrt(8.*(std::max)(0.,toBox)));
                if (toBox < .7) return {0.,1.,0.};
            }
        }
        const double delta = limit - c.speed;
        return {std::clamp(0.08 + 0.18 * delta, 0., 1.),
                std::clamp(-0.10 * delta, 0., 0.55),
                std::clamp(roadAngle / steeringRange, -1., 1.)};
    }
};

void lap(int setup) {
    Drive d;
    d.reset(0, setup);
    const TestDriver driver(d.track);
    double distance = 0, maxOffset = 0, topSpeed = 0;
    int gates = 0;
    constexpr auto zones=sizeof(paving::settlements)/sizeof(paving::settlements[0]);
    std::size_t crossed=0;
    double peakHeave=0., peakRoll=0., peakPitch=0.;
    for (int tick = 0; tick < 240 * 300 && d.run.lap == 1; ++tick) {
        const double oldX = d.car.x, oldY = d.car.y, oldS = d.road.s;
        d.tick(driver.drive(d));
        const double ds = std::hypot(d.car.x - oldX, d.car.y - oldY);
        require(ds < 0.46 && std::isfinite(d.car.yaw), "position discontinuity", d);
        const double progress = d.road.s - oldS + (d.run.lap == 2 ? Circuit::Length : 0.0);
        require(progress >= 0 && progress < 0.55, "projection jumped or went backwards", d);
        require(d.car.speed >= 0 && d.car.speed < 100, "speed outside envelope", d);
        require(d.run.valid && !d.run.inPit(), "invalid or pit lap", d);
        require(std::abs(d.road.offset) <= surfaceAt(d.road.s).halfWidth, "outside track limits", d);
        const auto& v=d.car;
        require(v.frontDownforce>=0. && v.frontDownforce<=v.downforce,
                "aerodynamic load allocation",d);
        require(std::abs(v.body.heave)<.055 && std::abs(v.body.lean)<.048 &&
                std::abs(v.body.dive)<.025,"body reached solver limits",d);
        if(crossed<zones && d.road.s>=paving::settlements[crossed].centre) {
            bool excited=false;
            for(const auto& wheel:v.wheels)excited|=std::abs(wheel.lastBump)>.0004;
            require(excited,"missing settlement at the wheels",d);
            ++crossed;
        }
        peakHeave=(std::max)(peakHeave,std::abs(v.body.heave));
        peakRoll=(std::max)(peakRoll,std::abs(v.body.lean));
        peakPitch=(std::max)(peakPitch,std::abs(v.body.dive));
        distance += ds;
        maxOffset = (std::max)(maxOffset, std::abs(d.road.offset));
        topSpeed = (std::max)(topSpeed, d.car.speed);
        if (d.run.lap == 1 && d.run.completedSectors != gates) {
            const double gate = gates == 0 ? 1430.0 : 2999.0;
            require(gates < 2 && oldS < gate && d.road.s >= gate &&
                    d.run.completedSectors == gates + 1, "incorrect split gate", d);
            require(d.run.sector[gates] > 10, "unrealistic split duration", d);
            ++gates;
        }
    }
    require(crossed==zones,"missed pavement locations",d);
    std::printf("setup %d crossed %zu repairs, peak absolute heave %.2f mm pitch %.4f deg roll %.4f deg\n",
                setup,crossed,peakHeave*1000.,peakPitch*57.295779513,peakRoll*57.295779513);
    const auto& r = d.run;
    require(r.lap == 2 && gates == 2 && r.lastValid && r.bestLap == r.lastLap,
            "no complete valid timed lap", d);
    require(r.clock >= r.lastLap && r.clock - r.lastLap < Vehicle::dt,
            "timing line outside the final tick", d);
    require(r.sector[2] > 20 && std::abs(r.sector[0] + r.sector[1] + r.sector[2] - r.lastLap) < 1e-7,
            "sector total", d);
    require(distance > 5350 && distance < 5550 && topSpeed > 50, "lap distance/speed", d);
    std::printf("setup %d  S1 %.3f  S2 %.3f  S3 %.3f  valid lap %.3fs  distance %.1f m"
                "  max offset %.2f m  top %.1f km/h\n", setup, r.sector[0], r.sector[1],
                r.sector[2], r.lastLap, distance, maxOffset, topSpeed * 3.6);
}
void interactiveOpening() {
    Drive d;
    d.reset(5);
    const TestDriver driver(d.track);
    const double x=d.car.x, y=d.car.y, clock=d.run.clock;
    d.run.requestPit();
    require(!d.run.requested,"no instant service on the start marks",d);
    for (int i=0;i<240*4;++i) d.tick({1,0,0});
    require(d.prologue.waiting() && d.run.inPit() && d.car.x==x && d.car.y==y &&
            d.run.clock==clock && d.run.compound==0,"radio gate",d);
    require(d.confirmRadio() && !d.confirmRadio(),"radio acknowledged exactly once",d);
    bool warmed=false, timed=false, requested=false, serviced=false, released=false;
    double begin=0., previousBest=0.;
    int serviceSteps=0;
    for(int i=0;i<240*900 && d.prologue.phase!=Phase::Complete;++i) {
        const Phase phase=d.prologue.phase;
        if (phase==Phase::WarmUp) {
            warmed=true;
            require(!d.run.pitRequestEnabled,"do not serve on the out lap",d);
            require(d.run.outLap && !d.run.valid && !d.run.bestLap,"warming lap excluded",d);
            if (!d.run.inLimitZone()) d.limiter=false;
        }
        if (phase==Phase::Timed) {
            timed=true;
            require(warmed && d.run.lap==2 && !d.run.outLap && !d.run.bestLap,
                    "timing started after out lap",d);
        }
        if (phase==Phase::Box && !requested) {
            require(timed && d.run.bestLap>100. && d.run.lap==3 &&
                    d.run.wear<.20 && d.prologue.timedLaps==1,"first timed lap invites stop",d);
            require(!d.run.requested && d.run.compound==0,"no forced pit stop",d);
            previousBest=d.run.bestLap;
            d.run.cycleTyre();
            d.run.requestPit();
            requested=true;
        }
        if (phase==Phase::Service) {
            require(requested && d.run.servicing() && d.run.selected==1,"medium service",d);
            if(!serviced) begin=d.run.clock;
            serviced=true;
            ++serviceSteps;
        }
        if (phase==Phase::Exit && !released) {
            require(serviced && d.run.stops==1 && d.run.compound==1 && !d.run.requested &&
                    d.car.compound==1 && d.car.wheels[0].tyreTemp==72 && !d.car.wheels[0].wear && d.run.bestLap==previousBest,
                    "medium fit and timing preserved",d);
            require(std::abs((d.run.clock-begin)-599./240.)<.0001,"service time",d);
            released=true;
        }
        if (phase==Phase::Box && d.road.s>5010.) d.limiter=true;
        const bool lane=phase==Phase::Release || phase==Phase::Exit ||
                    (phase==Phase::Box && d.road.s>4600.);
        d.tick(d.run.servicing() ? DriverInput{0,1,0} : driver.drive(d,lane));
        require(!d.run.missedBox && !d.run.speeding,"clean pit transit",d);
    }
    require(released && serviceSteps==599 && d.prologue.phase==Phase::Complete &&
            !d.run.inPit() && d.run.stops==1,"opening complete on rejoining track",d);
    std::printf("PASS: continuous interactive opening %.2fs, timed lap %.3fs, %d medium stop, rejoin s=%.2f m\n",
                d.run.clock,d.run.bestLap,d.run.stops,d.road.s);
}
} // namespace

int main() {
    for (int i = 0; i < 3; ++i) lap(i);
    interactiveOpening();
    std::puts("PASS: full laps driven using ordinary controls");
}
