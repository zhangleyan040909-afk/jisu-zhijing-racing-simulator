#pragma once

#include "Circuit.h"
#include "Surface.h"
#include <cmath>
#include <vector>

namespace shsim {

// Wall endpoints use the same XY metre coordinates as Circuit. Ordinary walls
// define a contact face. Only the two-sided pit divider uses its centreline.
struct WallPoint { double x, y; };
enum class WallKind { Outer, PitOuter, PitDivider, EndCap };
struct WallSegment {
    WallPoint a, b;
    double radius;  // 1 m chassis circle + divider half-width when applicable.
    WallKind kind;
    int station;    // Start of chord, or centre station of a divider panel.
    int side;       // Negative left, positive right.
};

// All Circuit instances currently share the same immutable Shanghai layout.
// Preserve segment order: the iterative collision response depends on it.
inline const std::vector<WallSegment>& wallsFor(const Circuit& track) {
    static const auto walls = [&track] {
        std::vector<WallSegment> result;
        result.reserve(3675);
        auto at = [&track](double station, double lateral, double along = 0.) {
            const auto p = track.at(station);
            const double c = std::cos(p.yaw), s = std::sin(p.yaw);
            return WallPoint{p.x-lateral*s+along*c, p.y+lateral*c+along*s};
        };
        for (int i = 0; i < 5451; i += 3) for (int side : {-1, 1}) {
            const bool pit = side == 1 && pitPavement(i);
            const double offset = pit ? 18.5 : side * ((i > 5180 || i < 281) ? 13. : 19.);
            const auto a = at(i,offset), b = at(i+3,offset);
            // Inside hairpins can fold a wide verge back onto the road.
            if (!pit && (std::abs(track.project(a.x,a.y).offset) < 11.9 ||
                         std::abs(track.project(b.x,b.y).offset) < 11.9)) continue;
            result.push_back({a,b,1.,pit ? WallKind::PitOuter : WallKind::Outer,i,side});
        }
        for (int i = -24; i <= 12; ++i)
            result.push_back({at(i*10,8.65,-5.04),at(i*10,8.65,5.04),1.34,
                              WallKind::PitDivider,i < 0 ? i*10+5451 : i*10,1});
        // Close width transitions, including the taper back to the home straight.
        for (int s : {5181, 282})
            result.push_back({at(s,-13),at(s,-19),1.,WallKind::EndCap,s,-1});
        result.push_back({at(231,13),at(231,18.5),1.,WallKind::EndCap,231,1});
        result.push_back({at(282,13),at(282,19),1.,WallKind::EndCap,282,1});
        return result;
    }();
    return walls;
}

} // namespace shsim
