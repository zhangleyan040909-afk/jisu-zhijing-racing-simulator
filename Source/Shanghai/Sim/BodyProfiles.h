#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "StudioSurface.h"

// Original body surfaces for the three Drive setups. Local +X forward, +Y right,
// +Z upward. Dimensions are in metres and do not override the vehicle dynamics.
namespace shsim::coachwork {

struct FrontWing {
    int blades;
    double sweep, rise, spacing, step, chord, camber;

    struct Point { double x, z; };
    // The fence converges towards its leading edge. Land the tip just
    // inside its mid-plane at both ends of every flap, instead of running
    // straight through the thin shell at a constant half-span.
    // Flat vertical faces, with a rounded shoulder only in the last
    // few millimetres next to the edge. Keep the existing XZ silhouette.
    static double panelWidth(double width,double height,double v){
        const double radius=width*.84;
        const double drop=std::clamp(1.-height*(1.-std::abs(v))/radius,0.,1.);
        return width*std::sqrt(1.-drop*drop);
    }
    double flange(double x) const {
        const double root=sample(1.,blades-1,true).x+.035;
        const double tip=sample(1.,0,false).x;
        if(x<2.418)return .969+.003*std::clamp((x-root)/(2.418-root),0.,1.);
        if(x<2.548)return .972-.005*(x-2.418)/.130;
        return .967-.013*std::clamp((x-2.548)/(tip-2.548),0.,1.);
    }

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
    {{2.612,.046,.185,.041,.143}, {.367,.558,.467,.198,.064,.49,.15},
     {4,.092,.049,.091,.051,.132,.015}, {.528,.945,.033,.283,23.}, 11,.470,.468,44,.208,.740},
    // SF-24: wide nose, projecting lower edge, long gently falling flank.
    {{2.706,.103,.145,.052,.184}, {.503,.573,.456,.238,.074,.64,.217},
     {4,.087,.079,.097,.056,.125,.029}, {.557,.981,.079,.321,20.}, 10,.492,.278,16,.163,.762}
}};

// Each cross-section is mirrored about the chassis centre. Piecewise cubic
// interpolation follows the shoulder and rolled tip without kinking the top line.
struct NoseLoft {
    struct Ring { double x,z,width,height,round; };
    static constexpr int count=33;
    std::array<Ring,count> rings{};
    explicit NoseLoft(const BodyProfile& style) {
        const bool blue=style.number==1, silver=style.number==44;
        const auto n=style.nose;
        const double h=blue?.398:(silver?.421:.386);
        const double r=blue?.84:silver?.71:.48;
        const std::array<Ring,9> keys{{
            {1.702,h-.007,n.waist+.022,.112,.40},
            {1.875,h-(silver?.018:.026),n.waist+.004,.103,silver?.46:.39},
            {2.069,n.height+(blue?.167:silver?.162:.151),n.halfWidth+(blue?.087:silver?.083:.063),.09,.46},
            {2.247,n.height+(silver?.117:.106),n.halfWidth+(blue?.047:.033),.075,.52},
            {n.tip-.202,n.height+(blue?.054:silver?.069:.043),n.halfWidth+.018,.067,.53},
            {n.tip-.064,n.height+.009,n.halfWidth+.007,n.halfDepth+.006,r*.84},
            {n.tip,n.height,n.halfWidth,n.halfDepth,r},
            {n.tip+.023,n.height-.002,n.halfWidth*.65,n.halfDepth*.71,r},
            {n.tip+.031,n.height-.003,n.halfWidth*.24,n.halfDepth*.29,r}
        }};
        for(int i=0;i<8;++i)for(int j=0;j<4;++j){
            const double t=j*.25, dx=keys[i+1].x-keys[i].x;
            auto interpolate=[&](double Ring::*member) {
                auto derivative=[&](int k){
                    return (keys[k+1].*member-keys[k].*member)/(keys[k+1].x-keys[k].x);
                };
                auto blend=[](double a,double b) {return a*b<=0.?0.:2.*a*b/(a+b);};
                const double slope=derivative(i);
                const double left=i?blend(derivative(i-1),slope):slope;
                const double right=i<7?blend(slope,derivative(i+1)):slope;
                return keys[i].*member+dx*t*(slope*t*(3.-2.*t)+(1.-t)*((1.-t)*left-t*right));
            };
            rings[4*i+j]={keys[i].x+t*dx,interpolate(&Ring::z),interpolate(&Ring::width),
                           interpolate(&Ring::height),interpolate(&Ring::round)};
        }
        rings.back()=keys.back();
    }
};

// Two cubic spans meet with a shared tangent at the shoulder. The final
// tangent runs transversely so both halves of the halo meet without a kink.
struct HaloPoint {
    double x,y,z;
    static HaloPoint at(double t) {
        constexpr HaloPoint guide[]={{-.744,.296,.688},{-.619,.308,.902},{-.637,.304,.994},
            {-.464,.291,.994},{-.118,.265,.994},{.163,.201,.922},{.163,0.,.922}};
        const auto* p=guide+(t<.5?0:3);
        const double u=t<.5?2.*t:2.*t-1.,v=1.-u;
        auto cubic=[&](double HaloPoint::*m) {
            return v*v*v*(p[0].*m)+3.*v*v*u*(p[1].*m)+3.*v*u*u*(p[2].*m)+u*u*u*(p[3].*m);
        };
        return {cubic(&HaloPoint::x),cubic(&HaloPoint::y),cubic(&HaloPoint::z)};
    }
};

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
    return front ? BrakePack{.164,-.027,.175,.084} : BrakePack{.140,-.054,.187,.073};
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
        {-1.172,.368,h-drop-.105,.175,.105,.65,.13},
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
// exactly the same 49 rings; longitudinal coordinates run from 0 to 8.
struct PodLoft {
    static constexpr int divisions=6;
    std::array<PodSection,8*divisions+1> rings{};
    double channel;
    int number;
    explicit PodLoft(const BodyProfile& style):channel(style.number==1?.030:style.number==44?.023:.006),
                                               number(style.number){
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
        double y=p.y+s*(p.width*(1.+p.taper*v)+offset);
        double z=p.z+(p.height+offset)*v-inset;
        const double envelope=std::clamp((f-2.)*.46,0.,1.)*std::clamp((8.-f)*.8,0.,1.);
        const double lower=std::max(0.,-v);
        if(number==1) {
            // Fold back the floor-side surface under a high outer shoulder.
            // The last section meets the duct unchanged. Keep the heel swept
            // well inboard of the inner edge of the fitted rear tyre.
            const double throat=envelope*std::exp(-std::pow((f-6.16)*.52,2));
            y-=throat*(.031+.060*std::max(0.,s))*lower*lower;
            z+=throat*.057*lower*lower;
            const double crown=std::max(0.,v)*std::exp(-std::pow((s-.64)*3.42,2));
            z+=.018*envelope*crown;
            y+=.011*envelope*crown;
        } else {
            // The W15 contracts over a longer distance. On the red car a
            // tighter scallop opens beneath the flat deck at the lower lip.
            const bool silver=number==44;
            const double throat=envelope*std::exp(-std::pow((f-6.2)*(silver?.43:.69),2));
            y-=throat*((silver?.025:.027)+(silver?.037:.065)*std::max(0.,s))*lower*lower;
            z+=throat*(silver?.033:.052)*lower*lower;
            const double fold=std::max(0.,v)*std::exp(-std::pow((s-(silver?.55:.77))*4.,2));
            z+=envelope*fold*(silver?.015:.006);
            y+=envelope*fold*(silver?.005:.011);
        }
        return {p.x,y,z};
    }
    static constexpr int around=80;
    Point cageVertex(int i,int j,double offset=0.) const {
        if((j%2)!=0 && i+1==static_cast<int>(rings.size())){
            const auto a=sample(i,(j-1)*.5,offset),b=sample(i,(j+1)*.5,offset);
            return {a.x,(a.y+b.y)*.5,(a.z+b.z)*.5};
        }
        return sample(i,j*.5,offset);
    }

    // The Blender mould preserves the first 11 rings and the intake ring.
    // Use the very same carrier for the distant mesh and transfer clipping.
    Point vertex(int i,int j,double offset=0.) const {
        auto p=cageVertex(i,j,offset);
        if(i>10 && i<48) {
            static_assert(around==80 && divisions==6 && sizeof(studio::RB20)/sizeof(studio::Offset)==37*around);
            static_assert(sizeof(studio::RB20)==sizeof(studio::W15) && sizeof(studio::W15)==sizeof(studio::SF24));
            const auto* skin=number==1?studio::RB20:(number==44?studio::W15:studio::SF24);
            const auto& d=skin[(i-11)*around+((j%around+around)%around)];
            p.y+=d.y*.00001;
            p.z+=d.z*.00001;
        }
        return p;
    }
};

} // namespace shsim::coachwork
