#include "../Source/Shanghai/Sim/Circuit.h"
#include <cstdio>
#include <cstdlib>

using shsim::Circuit;
using shsim::TrackPoint;

namespace {
void check(bool pass, const char* label, double s) {
    if (!pass) {
        std::fprintf(stderr, "Circuit test failed: %s at %.6f m\n", label, s);
        std::exit(1);
    }
}
double angle(double a) {
    return std::atan2(std::sin(a), std::cos(a));
}
double separation(TrackPoint a, TrackPoint b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}
}

int main() {
    const Circuit circuit;
    const auto origin = circuit.at(0);
    check(origin.x == 0 && origin.y == 0 && std::abs(origin.yaw) < 1e-10,
          "timing origin and +X departure", 0);
    check(Circuit::Length == 5451.0, "official length", 0);
    check(std::abs(circuit.project(0, 5).offset - 5) < 1e-6, "right offset", 0);
    check(std::abs(circuit.project(0, -5).offset + 5) < 1e-6, "left offset", 0);
    for (double s : {-42.5, -0.001, 0.0, 0.001, 7.1, 1430.0, 2999.0, 5451.0}) {
        const auto a = circuit.at(s), b = circuit.at(s + 11 * Circuit::Length);
        check(separation(a, b) < 1e-7 && std::abs(angle(a.yaw - b.yaw)) < 1e-8,
              "wrapping position and tangent", s);
    }

    double length = 0.0, yawChange = 0.0, worst = 0.0;
    TrackPoint prev = origin;
    for (int i = 1; i <= 5451 * 4; ++i) {
        const double s = i * 0.25;
        const auto p = circuit.at(s);
        const double segment = separation(prev, p);
        check(segment > 0.245 && segment < 0.255, "arc-length spacing", s);
        const double delta = angle(p.yaw - prev.yaw);
        check(std::abs(delta) < 0.03, "turn continuity", s);
        length += segment;
        yawChange += delta;
        prev = p;
        if (i % 4 == 1) {
            for (double offset : {-7.0, 0.0, 7.0}) {
                const auto result = circuit.project(p.x - std::sin(p.yaw) * offset,
                                                    p.y + std::cos(p.yaw) * offset);
                const double ds = std::abs(std::remainder(result.s - s, Circuit::Length));
                if (ds > worst) worst = ds;
                check(result.s >= 0 && result.s < Circuit::Length, "projection range", s);
                check(ds < 0.01 && std::abs(result.offset - offset) < 0.001,
                      "center/edge projection round trip", s);
            }
        }
    }
    check(std::abs(length - 5451.0) < 0.1, "measured loop length", 0.0);
    check(std::abs(yawChange - 6.283185307179586) < 0.0001, "clockwise winding", 0.0);
    const auto headingChange = [&circuit](double s, double span) {
        return angle(circuit.at(s + span).yaw - circuit.at(s - span).yaw);
    };
    check(headingChange(1430 + 150, 15) > 0.75, "T6 right apex after S1", 1580);
    check(headingChange(2999 + 145, 15) < -0.75, "T11 left apex after S2", 3144);
    check(headingChange(4796, 15) > 1.0, "T14 right hairpin", 4796);
    check(separation(circuit.at(3580), circuit.at(4730)) > 1147, "back straight", 3580);
    std::printf("Circuit OK: lap %.4f m, yaw %.6f rad, 16353 projections, max ds %.8f m\n",
                length, yawChange, worst);
}
