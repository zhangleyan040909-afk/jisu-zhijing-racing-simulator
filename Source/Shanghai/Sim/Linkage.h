#pragma once
#include "BodyProfiles.h"
#include "TyreProfile.h"

// Visual hardpoints in metres. The carrier is expressed in the steered hub
// frame, so tyre roll never rotates the outboard joints. The physics solver
// owns wheel travel, steer and camber. These are fitted coordinates only.
namespace shsim::coachwork::linkage {
struct Point { double x,y,z; };
struct Arm {
    Point root;       // sprung car frame
    Point joint;      // relative to non-spinning upright
    double width, height;
};
struct Assembly {
    std::array<Arm,7> arms;
    int count;
};
inline constexpr Assembly corners(const BodyProfile& style,bool front,double axle,double side) {
    const double offset=style.number==1?.484:style.number==44?.460:.542;
    const double y=side*(.008-TyreProfile::fitted(front).inner());
    const double pickup=front?style.frontPickup:style.rearPickup;
    const Point lower{0.,y,-.129},upper{0.,y,.091};
    return {{{
        {{axle-offset,side*.084,.327},lower,.046,.012},
        {{axle+.184,side*.065,front?.294:.268},lower,.039,.013},
        {{axle-offset*.86,side*.075,front?.473:.421},upper,.051,.013},
        {{axle+.193,side*.065,front?.393:.413},upper,.035,.011},
        {{axle-.352,side*.079,pickup},{-.017,y-side*.009,pickup>.4?-.118:.108},.024,.014},
        {{axle+.075,side*.089,.357},{.082,y-side*.023,-.009},.025,.009},
        {{axle,side*.183,.36},{0.,y,0.},.033,.033}
    }},front?6:7};
}

// Rounded leading edge, taper and a raised sealing collar at the outer eye.
// Coordinates, normals and arc length are sampled once per model change.
struct Section { double span,x,z,nx,nz; };
inline constexpr int stations=9, sides=12;
inline Section sample(const Arm& arm,int station,int j,bool shaft) {
    struct Shape { double span,width,height; };
    constexpr Shape rings[]={
        {0.,1.19,1.26},{.18,1.13,1.18},{.49,1.,1.},{.76,.88,.91},
        {.865,.81,.94},{.914,.76,1.09},{.934,.715,1.11},{.944,.69,1.02},{1.,.72,1.16}
    };
    constexpr double sleeve[]={1.16,1.,.91,.91,.97,1.14,1.11,1.,1.16};
    const Shape& r=rings[station];
    const double angle=(j%sides)*(6.283185307179586/sides);
    const double c=std::cos(angle),s=std::sin(angle);
    const double w=arm.width*(shaft?sleeve[station]:r.width);
    const double h=arm.height*(shaft?sleeve[station]:r.height);
    const double a=shaft?0.:.48-.34*r.span*r.span;
    const double nx=h*(c+a*(c*c-s*s)),nz=w*s;
    const double inv=1./std::sqrt(nx*nx+nz*nz);
    return {r.span,w*c,h*s*(1.+a*c),nx*inv,nz*inv};
}
} // namespace shsim::coachwork::linkage
