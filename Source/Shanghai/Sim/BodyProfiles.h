#pragma once
#include <algorithm>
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
    struct RearWing {
        double halfSpan, height, bowl, depth, angle;
        static constexpr double pivotX=-2.557;
        static constexpr double skin=.008;
        static constexpr int chordSteps=6;
        using Point=FrontWing::Point;
        Point edge(double u, bool flap, bool trailing) const {
            const double c=depth*(1.-.22*u*u);
            return {-2.583+.026*u*u+(flap?0.:.56*c)+(trailing?0.:.716*c),
                height-bowl*(1.-u*u)-(flap?0.:.131)-(trailing?0.:.139)};
        }
        static double loft(double t,double face,double thickness) {
            const double bulge=std::sin(3.141592653589793*t);
            return thickness*(face*(.15+.85*bulge)-1.1*bulge);
        }
        Point posed(Point p,double opening) const {
            const double a=opening*angle*3.141592653589793/180.;
            return {pivotX+(p.x-pivotX)*std::cos(a)-(p.z-height)*std::sin(a),
                    height+(p.x-pivotX)*std::sin(a)+(p.z-height)*std::cos(a)};
        }
    } tail;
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
     {4,.113,.074,.095,.058,.119,.022}, {.548,.960,.051,.310,21.}, 14,.291,.480,1,.256,.804},
    // W15: raised narrow nose, conventional elongated intake, high lower lip.
    {{2.612,.046,.185,.041,.143}, {.367,.558,.467,.198,.064,.58,.09},
     {4,.092,.049,.091,.051,.132,.015}, {.528,.945,.033,.283,23.}, 11,.470,.468,44,.208,.740},
    // SF-24: wide nose, projecting lower edge, long gently falling flank.
    {{2.706,.103,.145,.052,.184}, {.503,.573,.456,.238,.074,.46,.104},
     {4,.087,.079,.097,.056,.125,.029}, {.557,.981,.079,.321,20.}, 10,.492,.278,16,.163,.762}
}};

// Visual actuator only. The car state, including all DRS inhibits, is authoritative.
inline double flapTravel(double previous,double seconds,bool open) {
    if(seconds<0. || !std::isfinite(seconds))return 0.;
    return std::clamp(previous+seconds*(open?1./.18:-1./.07),0.,1.);
}

struct BrakePack {
    double discRadius, center, outer, bore;
    static constexpr double halfDepth=.016;
    static constexpr double barrel=.214;
    static constexpr double caliperExtra=.028;
    static constexpr double shoeDepth=.044;
};
inline constexpr BrakePack brakes(bool front) {
    return front ? BrakePack{.164,-.027,.153,.084} : BrakePack{.140,-.054,.192,.073};
}

// Positive-X leading edge, dropping aft. Both body mesh and clearance tests
// sample the same contour. Width shrinks below the shoulder to feed the floor.
struct PodSection {
    double x, y, z, width, height, roundness, taper;
};
inline std::array<PodSection,9> pod(const BodyProfile& p) {
    const auto& d=p.side;
    const double h=d.z+d.halfHeight+.037;
    const double drop=p.sideRamp;
    const bool high=p.number==1, narrow=p.number==44;
    return {{
        {-1.753,.235,.323,.074,.074,.76,.05},
        {-1.410,.322,.298,.138,.107,.66,.08},
        {-1.172,.382,h-drop-.105,.175,.105,.65,.13},
        {-.941,.449,h-.61*drop-.133,high?.207:(narrow?.217:.239),.133,.68,high?.18:.12},
        {-.693,.509,h-.32*drop-.166,narrow?.243:.267,.166,high?.71:.59,high?.21:.16},
        {-.342,.534,h-.12*drop-.176,narrow?.261:.286,.176,high?.68:.57,high?.28:.21},
        {-.012,.536,h-.165,narrow?.259:.284,.165,high?.63:.49,high?.39:(narrow?.31:.26)},
        {d.x-.138,d.y-.031,h-.102,d.halfWidth+.045,.099,.47,.29},
        {d.x,d.y,d.z,d.halfWidth,d.halfHeight,d.rounding,d.taper}
    }};
}

// Preserve the direction of each station interval, avoiding the overshoot of
// a uniform Catmull-Rom fit near the intake. Sample both paint and mesh from
// exactly the same 25 rings; longitudinal coordinates run from 0 to 8.
struct PodLoft {
    static constexpr int divisions=3;
    std::array<PodSection,8*divisions+1> rings{};
    double channel;
    explicit PodLoft(const BodyProfile& style):channel(style.number==1?.017:style.number==44?.026:.041){
        const auto p=pod(style);
        for(int i=0;i<8;++i)for(int k=0;k<divisions;++k){
            const double t=double(k)/divisions;
            auto sample=[&](double PodSection::*m) {
                const double a=p[i].*m,b=p[i+1].*m;
                const auto slope=[](double x,double y){return x*y<=0.?0.:2.*x*y/(x+y);};
                const double l=i==0?b-a:slope(a-p[i-1].*m,b-a);
                const double r=i==7?b-a:slope(b-a,p[i+2].*m-b);
                return a+(b-a)*t*t*(3.-2.*t)+t*(1.-t)*((1.-t)*l-t*r);
            };
            rings[i*divisions+k]={sample(&PodSection::x),sample(&PodSection::y),sample(&PodSection::z),
                sample(&PodSection::width),sample(&PodSection::height),
                sample(&PodSection::roundness),sample(&PodSection::taper)};
        }
        rings.back()=p.back();
    }
    struct Point{double x,y,z;};
    Point sample(int i,double arc,double offset=0.) const {
        const auto& p=rings[i];
        const double t=arc*3.141592653589793/20.;
        const auto power=[&](double a){return std::copysign(std::pow(std::abs(a),p.roundness),a);};
        const double v=power(std::cos(t)),s=power(std::sin(t));
        const double f=double(i)/divisions;
        const double center=(s+.14)/.51;
        const double depth=channel*std::clamp((f-2.)*.45,0.,1.)*std::clamp((8.-f)*.63,0.,1.);
        const double inset=v>0.?depth*std::exp(-center*center)*v:0.;
        return {p.x,p.y+s*(p.width*(1.+p.taper*v)+offset),p.z+(p.height+offset)*v-inset};
    }
};

} // namespace shsim::coachwork
