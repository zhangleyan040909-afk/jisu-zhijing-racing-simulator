#pragma once
#include "BodyProfiles.h"

namespace shsim::coachwork {
// Local aero surfaces in metres. The outboard stations roll back from the
// maximum projection, retaining the model's original intake as the root.
struct AeroLip {
    struct Point { double x,y,z; };
    static constexpr int span=20;
    static constexpr int sections=8;
    static Point rb20(const BodyProfile::Inlet& d, double u, int section) {
        constexpr double chord[]={-.146,-.064,.008,.048,.067,.061,.019,-.07,-.146};
        constexpr double offset[]={.031,.026,.020,.013,.006,.001,-.004,-.012,-.026};
        const double roll=u*u,tip=roll*roll;
        return {d.x+chord[section]-(.018*roll+.038*tip)*(chord[section]+.146)/.213,
            d.y-.014+u*(d.halfWidth+.023-.005*roll),
            d.z+d.halfHeight+offset[section]*(1.-.54*tip)-.014*tip+.004*u};
    }
};

struct WheelCover {
    static constexpr int teeth=12, steps=teeth*4;
    static double radius(int k) {return (k%4==0||k%4==1)?.0325:.029;}
    static constexpr double height=.007;
    static constexpr double paint=.00065;
    // Cover follows the fixed conical disc. Positive is outboard.
    static double face(double r) {return -.022+.012*(r-.084)/.117;}
};
} // namespace shsim::coachwork
