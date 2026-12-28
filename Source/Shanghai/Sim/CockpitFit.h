#pragma once
#include <algorithm>
#include <cmath>

namespace shsim::cockpit {

// Fixed driver fit in metres. Move the spindle down and away from the eye
// line without reducing steering lock or scaling the rendered driver's arms.
// The quick-release sequence and seated pose share this datum.
inline constexpr double spindleX=-.070,spindleZ=.765;

// Blend the elbow bend direction as the hand passes the wheel centre.
// Tuck the elbow in on its own side, retaining reach at opposite lock.
// Wrist offset in centimetres, positive towards the same-side rail.
inline double elbowPole(double wristCM) {
    const double t=std::clamp((wristCM+1.5)/14.5,0.,1.);
    return .85-.40*t*t*(3.-2.*t);
}

// The shell is lofted in metres. Six samples on either side of the upper
// arc turn back down into the survival cell, leaving the flank unchanged.
struct Section { double y,z; };
inline constexpr Section well[]={{0.,.179},{.107,.185},{.157,.238},
                                   {.190,.396},{.208,.587},{.231,.648}};

// The spline is shared by the insert, harness, textile edging and adjusters.
// Width is the half width. Web locates the centre of a 44 mm shoulder belt.
struct Rib { double x,z,width,web; };
inline constexpr Rib seat[]={
    {-.703,.799,.114,.074},{-.683,.807,.146,.075},{-.659,.773,.159,.078},
    {-.632,.701,.181,.085},{-.598,.625,.183,.093},{-.567,.569,.181,.102},
    {-.532,.516,.172,.110},{-.492,.452,.167,.113},{-.450,.390,.159,.111},
    {-.412,.345,.149,.099},{-.369,.314,.146,.080},{-.328,.298,.142,.058},
    {-.278,.295,.141,.030},{-.220,.304,.138,.026},{-.166,.330,.140,.026},
    {-.094,.389,.151,.026},{-.008,.446,.157,.026},{.082,.478,.156,.026},
    {.155,.487,.148,.026}
};
inline constexpr int buckle=12;
inline double surface(const Rib& r,double y) {
    const double t=y/r.width;
    const double lift=.017+.041*std::clamp((.760-r.z)*4.,0.,1.);
    return r.z+lift*t*t*t*t;
}

// Distances in centimetres relative to each grip in steering-wheel space.
// Move each hand up beside the rim, then close in from the outside. All
// offsets converge to exactly zero so the racing pose stays registered.
struct Approach { double forward,across,rise,roll; };
inline Approach reach(double seconds, int hand) {
    // Avoid a residual rotation from (1 - .42) / .58 rounding above one.
    if(seconds >= (hand==0 ? 31.50 : 31.67)) return {};
    const double u=std::clamp((seconds-30.55-hand*.17)/.95,0.,1.);
    auto ease=[](double v){return v*v*(3.-2.*v);};
    const double lift=ease(std::min(1.,u/.76)), close=ease(std::clamp((u-.42)/.58,0.,1.));
    const double side=hand==0?-1.:1.;
    return {-7.5*(1.-close),side*(7.3*(1.-close)+2.*lift*(1.-lift)),
            -10.6*(1.-lift)+1.6*lift*(1.-close),side*15.*(1.-close)};
}

// The palm reaches the rail first. Curl and release precede any lift
// away from it. Values depend solely on scene time, including on replay.
struct Brace { double out,curl; };
inline Brace brace(double t) {
    auto ease=[t](double a,double b) {
        const double u=std::clamp((t-a)/(b-a),0.,1.);
        return u*u*(3.-2.*u);
    };
    return {1.-ease(26.90,27.65)+ease(28.86,29.77),
            ease(27.50,27.78)*(1.-ease(28.74,29.04))};
}
} // namespace shsim::cockpit
