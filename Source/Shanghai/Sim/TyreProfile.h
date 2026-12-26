#pragma once
#include <cmath>

namespace shsim::coachwork {
// Distinguish the nominal slick tread from the inflated casing. Rear wheel dish
// keeps the outboard fastener just inside one metre on the project's common axle.
struct TyreProfile {
    double halfWidth, halfTread, dish;
    static constexpr double radius=.36, shoulder=.321;
    constexpr double inner() const { return halfWidth+dish; }
    constexpr double outer() const { return halfWidth-dish; }
    static constexpr TyreProfile fitted(bool front) {
        return front ? TyreProfile{.175,.1525,0.} : TyreProfile{.220,.2025,.033};
    }
    struct Point { double y,r; };
    Point corner(double t) const {
        const double a=1.5707963267948966*t;
        return {halfTread+(halfWidth-halfTread)*std::sin(a),
                shoulder+(radius-shoulder)*std::cos(a)};
    }
};

} // namespace shsim::coachwork
