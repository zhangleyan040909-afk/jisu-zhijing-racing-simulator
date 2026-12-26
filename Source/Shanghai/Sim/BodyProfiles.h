#pragma once
#include <array>
#include <cmath>

// Original body surfaces for the three Drive setups. Local +X forward, +Y right,
// +Z upward. Dimensions are in metres and do not override the vehicle dynamics.
namespace shsim::coachwork {

struct FrontWing {
    int blades;
    double sweep, rise, spacing, step, chord, camber;

    struct Point { double x, z; };

    Point sample(double span, int blade, bool trailing) const {
        const double flare = span * span;
        const double bow = std::sin(3.141592653589793 * span);
        return {2.748 - sweep*flare - blade*spacing - (trailing ? chord : 0.0),
                .073 + blade*step + rise*flare - camber*bow + (trailing ? .84*step : 0.0)};
    }
};

struct BodyProfile {
    struct Nose { double tip, halfWidth, height, halfDepth, waist; } nose;
    struct Inlet { double x, y, z, halfWidth, halfHeight, rounding, taper; } side;
    FrontWing front;
    struct RearWing { double halfSpan, height, bowl, depth; } tail;
    int spokes;
    bool split;
    double frontPickup, rearPickup;
};

inline constexpr std::array<BodyProfile,3> profiles{{
    // Indigo: oval ducts, swept wing, broad rounded beak.
    {{2.682,.071,.175,.049,.177}, {.375,.552,.428,.225,.111,.76,.08},
     {4,.106,.053,.084,.048,.109,.026}, {.532,.966,.066,.258}, 12,false,.45,.37},
    // Silver: narrow tips, tall compact inlets, shallow low-drag planes.
    {{2.566,.042,.255,.036,.122}, {.213,.467,.373,.113,.161,.61,-.13},
     {3,.049,.022,.101,.036,.142,.004}, {.482,.858,.016,.193}, 9,false,.347,.47},
    // Scarlet: low spade nose, undercut inlets, deep concave rear plane.
    {{2.718,.136,.151,.041,.213}, {.463,.541,.482,.272,.098,.54,.14},
     {5,.068,.088,.068,.043,.102,.042}, {.568,1.036,.117,.317}, 5,true,.48,.29}
}};

} // namespace shsim::coachwork
