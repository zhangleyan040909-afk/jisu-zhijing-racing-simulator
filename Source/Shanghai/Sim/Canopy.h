#pragma once
#include <cmath>

// Dimensions in metres, wind amplitude in cm. Shared by the UE mesh and QA.
namespace shsim {
struct Spray {
    double x,y,z, azimuth, halfWidth, lift, reach, tilt;
    double brightness,phase,flex;
    int tile;
    double warmth;
    bool crossed;
};
enum class CrownShape { Spire, Fork, Fan };
inline CrownShape crownShape(double height,double spread,double seed){
    return spread/height<.237 ? CrownShape::Spire :
        std::cos(seed*1.739)>.12 ? CrownShape::Fork : CrownShape::Fan;
}
template<class Add> void foliage(double height,double spread,double seed,double distance, Add add) {
    const double pi=3.14159265358979323846;
    const auto shape=crownShape(height,spread,seed);
    const bool slender=shape==CrownShape::Spire;
    const bool forked=shape==CrownShape::Fork;
    const double tone=.36*std::sin(seed*3.16)+(slender?-.45:forked?.17:.42);
    const double gust=std::fmod(seed*.61,2.*pi);
    const int count=distance<72.?34:distance<101.?24:15;
    for(int j=0;j<count;++j) {
        const double angle=j*2.39996322972865+seed;
        const double v=(j+.5)/count;
        const double bias=std::sin(j*7.03+seed*3.31);
        const double bend=std::cos(j*1.57+seed*.73);
        const double taper=std::sqrt(1.-(v-.43)*(v-.43)*2.85);
        // Open two lobes along the opaque tree's actual fork. The other
        // broad crowns carry an off-centre fan with shorter upper branches.
        const double lobe=std::cos(2.*(angle-seed));
        const double skew=std::sin(angle-seed*.74);
        const double profile=slender ? 1.03-.46*v :
            forked ? .95+(.08+.31*v)*lobe : .86+.29*v+.11*skew;
        const double radius=spread*(.43+.117*bend)*taper;
        const double w=spread*(.661+.108*bias)*taper*profile;
        const double z=height*(.383+.491*v+.034*bias);
        const double rise=slender ? .193+.161*v :
            forked ? .161+.104*v+.058*v*lobe : .167+.066*v+.032*v*skew;
        const double reach=w*(slender ? 1.07-.68*v : 1.27-.52*v);
        const double hue=.572+.301*v+.079*std::sin(angle*1.23);
        add(Spray{radius*std::cos(angle),radius*std::sin(angle),z,angle+.51*bend,
            w*(1.03+.195*bend),height*(rise+.034*bend),reach,.262*bias,hue,
            gust+.32*skew+.26*v,2.69+2.75*v,slender?2:j%3,tone+.14*v,
            distance<93. && (v<.19 || v>.678)});
    }
    // Stagger the understory rather than surrounding every trunk with a
    // hedge of constant height. Keep all skirt roots buried on the banks.
    for(int j=0;j<8 && distance<85.;++j) {
        const double angle=seed+j*2.399963;
        const double out=spread*(.83+.174*std::sin(angle*1.39));
        const double bush=.5+.5*std::cos(angle-seed*.53);
        const double rise=1.49+bush*(1.63+.67*std::sin(seed*2.17));
        add(Spray{out*std::cos(angle),out*std::sin(angle),-.56,
            angle,spread*(.51+.253*bush),rise,.49*spread,.149*std::sin(2.*angle),
            .52+.119*std::sin(angle),gust+.57*std::sin(angle),1.46,j%2,
            -.26+.16*bush,j%2==0});
    }
}
}
