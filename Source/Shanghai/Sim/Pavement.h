#pragma once
#include "Surface.h"

namespace shsim::paving {
// The same signed offset is used for the strip meshes and the contact patch.
// A visual guide only, never an input to steering or to a qualifying lap.
inline double lineFraction(double Station)
{
    Station=profile::station(Station);
    struct FKnot { double S, Lateral; };
    static constexpr FKnot Line[] = {
        {0.,0.},{365.,-.63},{463.,-.67},{569.,.58},{690.,-.33},
        {794.,.69},{894.,-.68},{975.,-.32},{1020.,-.52},{1165.,.52},
        {1350.,.37},{1460.,-.66},{1530.,-.69},{1581.,.70},{1648.,-.57},
        {1770.,.35},{2023.,-.62},{2180.,.23},{2338.,.55},{2480.,.66},
        {2548.,-.68},{2600.,.28},{2655.,-.60},{2820.,.48},{3096.,.65},
        {3142.,-.70},{3214.,.65},{3310.,.17},{3455.,.61},{3580.,-.60},
        {3920.,-.20},{4515.,-.62},{4748.,-.68},{4795.,.70},{4838.,-.43},
        {4874.,.30},{4970.,.55},{5118.,.60},{5164.,-.64},{5285.,.36},
        {5451.,0.}
    };
    const FKnot* Last = &Line[0];
    for (const FKnot& Key : Line)
    {
        if (Station < Key.S)
        {
            const double T = (Station-Last->S)/(Key.S-Last->S);
            return Last->Lateral+(Key.Lateral-Last->Lateral)*T*T*(3.-2.*T);
        }
        Last = &Key;
    }
    return 0.;
}

inline double smooth(double t) {
    t = std::clamp(t,0.,1.);
    return t*t*(3.-2.*t);
}

struct Zone {
    double centre, halfSpan, heave, phase;
};
// Geometry in metres. Authored settlements, not a survey. The main straight
// has one long shallow depression, then a pair of offset resurfacing crowns.
inline constexpr Zone settlements[]={
    {72.,18.,-.0017,.41},{129.,16.,.0021,-.35},{166.,13.,-.0013,-.21},
    {339.,22.,-.0015,.32},{414.,14.,.0016,-.25},{487.,19.,-.002,.17},
    {661.,15.,.0018,-.29},{722.,19.,-.0011,.36},{970.,20.,-.0017,-.45},
    {1120.,14.,.0017,.18},{1338.,24.,-.0022,.32},{1481.,19.,.0013,-.23},
    {1590.,18.,-.0016,.22},{1768.,23.,.0022,-.29},{2032.,26.,-.0014,.28},
    {2229.,14.,.0015,.28},{2358.,17.,-.0012,-.25},{2561.,20.,.0016,-.29},
    {2669.,19.,-.0019,.18},{2866.,17.,.002,-.35},{2994.,21.,-.0014,.29},
    {3039.,13.,.0011,-.31},{3153.,15.,-.0015,.26},{3446.,24.,.0022,-.4},
    {3576.,18.,-.0019,.31},{3670.,24.,.0014,-.35},{3980.,19.,-.0016,.24},
    {4031.,17.,.0012,.19},{4277.,21.,.0017,-.31},{4531.,26.,-.0021,.44},
    {4630.,18.,.0013,.29},{4736.,17.,-.0018,-.16},{4895.,24.,.0017,-.24},
    {4995.,15.,-.0013,.31},{5153.,15.,.0018,-.21},{5237.,22.,-.002,.36},
    {5330.,16.,.0015,.28},{5378.,14.,-.0014,-.37}
};
inline double ripple(double s,double d) {
    if(std::abs(d)>=7.)return 0.;
    s=profile::station(s);
    double height=0.;
    for (const auto& z:settlements){
        if(z.centre>s+30.)break;
        if(z.centre<s-30.)continue;
        const double a=(s-z.centre-z.phase*d)/z.halfSpan;
        if(std::abs(a)>=1.)continue;
        const double c=1.-a*a;
        height+=z.heave*c*c*c;
    }
    return height*smooth((7.-std::abs(d))*.5);
}

// Both sealant ribbons repeat after an integer number of mesh UV periods.
// The width here is physical. Only the view shader feathers their edges.
inline constexpr double sealHalf=.06, stripeWidth=.17;
inline double sealCentre(double s) {
    return 3.48+.075*std::sin(profile::station(s)*(90.*6.283185307179586/Circuit::Length));
}

inline bool edgePaint(double s,int side) {
    s=profile::station(s);
    const bool dashed=side>0 && pitPavement(s) && s>=150. && s<5160.;
    return !dashed || int(s/3.)%3==0;
}

struct State {
    double offset;    // signed metres from the line
    double rolling;   // two broad, pressure-weighted tyre paths
    double repair;    // local differences in binder coverage
    double grip;      // rubber-only multiplier before finite-width features
    double rubber;    // blended tyre path and broad band
    double seal;      // point sample, tyre solver integrates both ribbon edges
};
inline double gripAt(double rubber,double repair,double water) {
    const double film=smooth(std::clamp(water,0.,1.)*1.9);
    return 1.+rubber*(.013-film*(.061+.029*repair));
}
inline State sample(double s,double d,double width,double water) {
    s=profile::station(s);
    const double r=d-width*lineFraction(s);
    const double shoulder=smooth((width-.18-std::abs(d))*2.);
    const double rolling=smooth((.63-std::abs(std::abs(r)-.82))/.47)*shoulder;
    const double band=smooth((1.84-std::abs(r))/.88)*shoulder;
    // A long-wavelength binder variation. Integer harmonics close at the line.
    const double a=s*(6.283185307179586/Circuit::Length);
    const double repair=.5+.32*std::sin(a*49.+.26*d)+.18*std::cos(a*117.-.12*d);
    const double rubber=.47*band+.53*rolling;
    // Dry rubber increases adhesion slightly. In the wet it polishes over
    // before the more textured unused lanes. No change to the pit or verge.
    const double grip=gripAt(rubber,repair,water);
    const double seal=std::abs(std::abs(d)-sealCentre(s))<sealHalf ? 1. : 0.;
    return {r,rolling,repair,grip,rubber,seal};
}

// A dimensionless potential field shared by the road vertex shader inputs
// and individual contact patches. No out-of-band reference to the next corner.
// Negative is quick drainage, positive retains water. Inputs are model
// coefficients, not measured depths, and are continuous at timing control.
struct Drainage {
    double bias;
    double debris;
    double wet(double rain) const {
        rain=std::clamp(rain,0.,1.);
        return rain+rain*(1.-rain)*bias;
    }
};
inline double retentionBase(const Surface& bed,double rippleHeight){
    return .38*std::clamp(-rippleHeight/.0019,-1.,1.)-.23*smooth(std::abs(bed.grade)*23.)+.065;
}
inline Drainage drainage(double d,const Surface& bed,const State& road,double rippleHeight) {
    const double asphalt=smooth((bed.halfWidth-std::abs(d))/.78);
    if(asphalt==0.)return {};
    const double downhill=std::clamp(-d*bed.bank/.245,-1.,1.);
    const double bias=.23*downhill+retentionBase(bed,rippleHeight)-.10*road.rolling
        +.115*(road.repair-.5);
    // Rubber balls collect off line around prolonged cornering. Keep the
    // paved shoulder, kerbs, pit lane and straights out of this estimate.
    const double outside=smooth((std::abs(road.offset)-2.05)/1.2);
    const double debris=outside*asphalt*smooth((d*bed.bank-.012)/.064)*smooth((std::abs(bed.bank)-.012)/.029)
        *(.55+.45*road.repair);
    return {asphalt*std::clamp(bias,-.84,.84),debris};
}
} // namespace shsim::paving
