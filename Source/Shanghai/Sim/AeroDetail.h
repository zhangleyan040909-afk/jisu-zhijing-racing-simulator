#pragma once
#include "BodyProfiles.h"

namespace shsim::coachwork {
// Local aero surfaces in metres. The outboard stations roll back from the
// maximum projection, retaining the model's original intake as the root.
struct AeroLip {
    struct Point { double x,y,z; };
    static constexpr int span=20;
    static constexpr int sections=8;
    // Used by both the high-detail and distant rolled RB20 intake.
    static double visor(double u,double v) {
        const double upper=.5+.5*v;
        return (.009+.073*upper*upper)*(1.-.65*u*u);
    }
    static Point lowerShelf(const BodyProfile& style,double u,int section) {
        const auto& d=style.side;
        const double roll=u*u,tip=roll*roll;
        // W15 has a short, raised lower shelf. The SF-24 extends a
        // second tapered projection forward and lower at the inside.
        const bool narrow=style.number==44;
        constexpr double length[]={-.133,-.079,-.019,.044,.074,.066,.011,-.054,-.133};
        constexpr double lift[]={.019,.012,.010,.009,.004,-.002,-.011,-.028,-.054};
        const double t=(length[section]+.133)/.207;
        const double sweep=narrow?.048*roll:.058*tip+.013*u;
        const double projection=narrow?.071:.101;
        return {d.x-.133+t*(.133+projection-sweep),
            d.y-.008+u*(d.halfWidth+.013-.019*t),
            d.z-d.halfHeight+lift[section]*(1.-.35*tip)+(narrow?.021*tip:.012*roll+.005*u)};
    }
};

// The last flap can lose chord toward the nose or just ahead of
// the tip. Neither the leading edge nor the endplate root is displaced.
inline FrontWing::Point frontFlap(const BodyProfile& style,double span,int blade,bool trailing) {
    auto p=style.front.sample(span,blade,trailing);
    if(!trailing || blade!=3)return p;
    const double start=std::clamp((span-.10)/.20,0.,1.);
    const double nose=1.-start*start*(3.-2.*start);
    const double out=std::sin(3.141592653589793*span);
    const double shoulder=out*std::exp(-std::pow((span-.76)/.13,2.));
    const double relief=style.number==44?.78*nose+.31*shoulder:
                        style.number==1?.11*nose+.53*shoulder:.19*nose+.16*shoulder;
    const auto root=style.front.sample(span,blade,false);
    return {p.x+relief*(root.x-p.x),p.z-relief*(p.z-root.z)};
}

struct WheelCover {
    static constexpr int teeth=12, steps=teeth*4;
    static double radius(int k) {return (k%4==0||k%4==1)?.0325:.029;}
    static constexpr double height=.007;
    static constexpr double paint=.00065;
    // Cover follows the fixed conical disc. Positive is outboard.
    static double face(double r) {return -.022+.012*(r-.084)/.117;}
};
} // namespace shsim::coachwork
