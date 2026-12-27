#pragma once
#include "BodyProfiles.h"
#include "TyreProfile.h"

namespace shsim::coachwork::wheelstudy {

// Rim cross section from radial shoulder toward the bead. The flat middle
// land supports the existing sidewall artwork. All offsets are metres.
struct Band { double radius, recess; };
inline constexpr Band sidewall[]={
    {.321,0.}, {.3194,.00013}, {.3186,.00072}, {.3178,.00075}, {.3171,.00012},
    {.3159,0.}, {.2574,0.}, {.2565,.00066}, {.2558,.00082}, {.2551,.00016},
    {.2528,.00024}, {.2487,.00138}, {.2458,.00175}, {.2441,.00143},
    {.242,.00274}, {.240,.00420}, {.235,.0085}, {.231,.011}
};

// Last land on the flexible shoulder. Its edge and the rigid lower
// sidewall share one radius at all wheel angles.
inline constexpr int flexibleBands=3;

inline constexpr double pi=3.14159265358979323846;
struct Point { double x, y, z; };
struct Vent {
    // One moulded cell on the cylindrical outside edge of the disc.
    std::array<Point,4> rim;
    std::array<Point,8> lip;
    Point recess;
};
struct Rotor {
    BrakePack pack;
    int columns;
    static constexpr int rows=5;
    static constexpr double holeRadius=.00165, depth=.0036;
    double longitudinalPitch() const { return 2.*pack.halfDepth/rows; }
    double pitch() const { return 2.*pi/columns; }
    Vent cell(int i,int row) const {
        const double a=i*pitch(), b=(i+1)*pitch(), mid=(a+b)*.5;
        const double low=row*longitudinalPitch()-pack.halfDepth;
        const double high=(row+1)*longitudinalPitch()-pack.halfDepth;
        const double axis=(low+high)*.5, r=pack.discRadius;
        const auto point=[&](double angle,double y,double radius) {
            return Point{radius*std::cos(angle),pack.center+y,radius*std::sin(angle)};
        };
        Vent v;
        v.rim={point(b,high,r),point(a,high,r),point(a,low,r),point(b,low,r)};
        // Tangential offsets are expressed as arc lengths so every bore
        // mouth stays on the configured rotor diameter.
        constexpr double k=.7071067811865475;
        constexpr double xy[8][2]={{1,0},{k,k},{0,1},{-k,k},{-1,0},{-k,-k},{0,-1},{k,-k}};
        for(int n=0;n<8;++n)
            v.lip[n]=point(mid+xy[n][0]*holeRadius/r,axis+xy[n][1]*holeRadius,r);
        v.recess=point(mid,axis,r-depth);
        return v;
    }
};
inline constexpr Rotor rotor(bool front) { return {brakes(front),front?208:180}; }

struct Inlet {
    double x, lateral, height, halfWidth, halfHeight, round, taper;
};
// Coordinates are relative to the upright. Inlet dimensions and tapers
// are a visual reconstruction, not measured team-specific drawings.
inline constexpr Inlet inlet(bool front) {
    const double axle=.008-TyreProfile::fitted(front).inner();
    return front ? Inlet{.146,axle-.023,.022,.029,.075,.59,.155}
                 : Inlet{.137,axle-.028,.018,.027,.067,.64,-.134};
}

} // namespace shsim::coachwork::wheelstudy
