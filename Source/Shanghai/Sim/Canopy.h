#pragma once
#include <cmath>

// The outer branches use independent azimuth, rake, blade silhouette and colour.
// Dimensions in metres, wind amplitude in cm. Shared by the UE mesh and QA.
namespace shsim {
struct Spray {
    double x,y,z, azimuth, halfWidth, lift, reach, tilt;
    double brightness,phase,flex;
    int tile;
};
template<class Add> void foliage(double height,double spread,double seed,double distance, Add add) {
    const double pi=3.14159265358979323846;
    const bool slender=spread/height<.237;
    const int count=distance<72.?34:distance<101.?24:15;
    for(int j=0;j<count;++j) {
        const double angle=j*2.39996322972865+seed;
        const double v=(j+.5)/count;
        const double bias=std::sin(j*7.03+seed*3.31);
        const double taper=std::sqrt(1.-(v-.43)*(v-.43)*2.85);
        const double w=spread*(.729+.09*bias)*taper;
        const double z=height*(.39+.508*v+.038*bias);
        const double bend=std::cos(j*1.57+seed*.73);
        const double radius=spread*(.44+.13*bend)*taper;
        const double hue=.61+.28*v+.085*std::sin(angle*1.23);
        add(Spray{radius*std::cos(angle),radius*std::sin(angle),z,angle+.63*bend,
            w*(1.086+.206*bend),height*(.163+.127*v+.039*bend),
            w*(1.27-.79*v),.24*bias,hue,
            std::fmod(seed*.61+j*.423,2.*pi),3.1+2.46*v,slender?2:j%3});
    }
    // Separate skirts sit below the crown, hiding the geometric transition
    // into the grassy banks. The root always extends below the surface.
    for(int j=0;j<8 && distance<85.;++j) {
        const double angle=seed+j*2.399963;
        add(Spray{spread*.97*std::cos(angle),spread*.97*std::sin(angle),-.56,
            angle,spread*.84,3.06+.84*std::sin(angle),.62*spread,.19*std::sin(2.*angle),
            .54+.11*std::sin(angle),std::fmod(angle,2.*pi),1.46,j%2});
    }
}
}
