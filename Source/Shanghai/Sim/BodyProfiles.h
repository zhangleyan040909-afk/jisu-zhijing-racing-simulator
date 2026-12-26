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
        // A nearly flat centre section, arched outer shoulder and unloaded tips.
        const double outer = flare * flare;
        const double load = rise * (1.5*flare - .5*outer);
        return {2.748 - sweep*flare - blade*spacing - (trailing ? chord : 0.0)
                     - .016*bow + .010*blade*outer,
                .076 + blade*step + load - camber*bow + (trailing ? .84*step : 0.0)
                     + blade*(.019*bow - .007*outer)};
    }
};

struct BodyProfile {
    struct Nose { double tip, halfWidth, height, halfDepth, waist; } nose;
    struct Inlet { double x, y, z, halfWidth, halfHeight, rounding, taper; } side;
    FrontWing front;
    struct RearWing { double halfSpan, height, bowl, depth; } tail;
    int vents;
    double frontPickup, rearPickup;
    int number;
    double sideRamp, shoulder;
};

// Geometry study based on 2024 launch photographs. These stations are fitted
// to the simulation's fixed axles, not engineering measurements.
inline constexpr std::array<BodyProfile,3> profiles{{
    // RB20: thin horizontal lip over deep undercut plus upright inner inlet.
    {{2.676,.058,.152,.049,.155}, {.454,.581,.494,.206,.038,.43,.055},
     {4,.113,.074,.095,.058,.119,.022}, {.548,.960,.051,.310}, 14,.291,.480,1,.256,.804},
    // W15: raised narrow nose, conventional elongated intake, high lower lip.
    {{2.612,.046,.185,.041,.143}, {.367,.558,.467,.198,.064,.58,.09},
     {4,.092,.049,.091,.051,.132,.015}, {.528,.945,.033,.283}, 11,.470,.468,44,.208,.740},
    // SF-24: wide nose, projecting lower edge, long gently falling flank.
    {{2.706,.103,.145,.052,.184}, {.503,.573,.456,.238,.074,.46,.104},
     {4,.087,.079,.097,.056,.125,.029}, {.557,.981,.079,.321}, 10,.492,.278,16,.163,.762}
}};

// Positive-X leading edge, dropping aft. Both body mesh and clearance tests
// sample the same contour. Width shrinks below the shoulder to feed the floor.
struct PodSection {
    double x, y, z, width, height, roundness, taper;
};
inline std::array<PodSection,9> pod(const BodyProfile& p) {
    const auto& d=p.side;
    const double h=d.z+d.halfHeight+.037;
    const double drop=p.sideRamp;
    return {{
        {-1.753,.235,.323,.074,.074,.76,.05},
        {-1.410,.322,.298,.138,.107,.66,.08},
        {-1.172,.382,h-drop-.105,.175,.105,.65,.13},
        {-.941,.449,h-.61*drop-.133,.231,.133,.68,.13},
        {-.693,.509,h-.32*drop-.166,.267,.166,.66,.16},
        {-.342,.534,h-.12*drop-.176,.286,.176,.59,.21},
        {-.012,.536,h-.165,.284,.165,.49,.31},
        {d.x-.138,d.y-.031,h-.102,d.halfWidth+.045,.099,.47,.29},
        {d.x,d.y,d.z,d.halfWidth,d.halfHeight,d.rounding,d.taper}
    }};
}

} // namespace shsim::coachwork
