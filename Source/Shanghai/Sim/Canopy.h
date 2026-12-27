#pragma once
#include <cmath>
#include "Surface.h"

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

// A few scaffold tips grow outwards before turning up. Group them in
// neighbouring pairs, so holes between the groups stay open to the sky.
// Offsets use the same fork axis as the woody skeleton in AddTrees.
template<class Add> void crownEdge(double height,double spread,double seed,double distance,Add add) {
    const auto shape=crownShape(height,spread,seed);
    const bool spire=shape==CrownShape::Spire, fork=shape==CrownShape::Fork;
    const double phase=std::fmod(seed*.61,6.28318530718);
    const double hue=.32*std::sin(seed*3.16)+(spire?-.51:fork?.12:.41);
    const int sets=distance<72.?6:distance<101.?4:2;
    for(int j=0;j<sets;++j){
        const double phi=seed+2.399963*j;
        const double a=phi+.36*std::sin(seed*1.38+j*.77);
        const double band=(j+.75)/sets;
        const double lobe=std::cos(2.*(a-seed));
        const double z=height*(.346+.38*band+.049*std::cos(phi*3.7));
        const double r=spread*(.35+.074*lobe);
        const double arm=spread*(spire?.85-.45*band:fork?.89+.27*lobe:1.01+.23*band);
        for(int k=0;k<2;++k){
            const double f=k==0?1.:-1.;
            const double reach=arm*(.78+.18*std::sin(phi*2.17+f));
            const double rise=height*((spire?.18:.099)+.026*f+.038*band);
            const double width=spread*(.28+.085*std::cos(phi+f))*(spire?.86:1.);
            const double value=.53+.29*band+.095*std::sin(1.75*a+f);
            add(Spray{r*std::cos(a),r*std::sin(a),z,a+f*.28,width,rise,reach,
                .32*f,value,phase+.29*std::sin(a)+.23*band,2.28+2.67*band,
                spire?2:(j+k)%3,hue+.127*f,false});
        }
    }
    // A broken shrub layer spills beyond the opaque hedge base. Keep
    // roots below the soil plane, with irregular gaps between colonies.
    if(distance>=82. || std::cos(seed*1.95)<-.61) return;
    for(int j=0;j<3;++j){
        const double a=seed*.53+.67*j;
        const double r=spread*(.68+.9*std::abs(std::sin(a*.86)));
        const double bush=.5+.5*std::cos(a*2.4);
        add(Spray{r*std::cos(a),r*std::sin(a),-.36,a+.42*std::sin(seed),.74+.68*bush,
            1.31+1.21*bush,.46+.51*bush,.22*std::sin(a),.67+.14*bush,
            phase+.31*bush,1.02+.67*bush,j%2,.72-.65*bush,false});
    }
}

// Atlas tile 3 carries cut grass rather than tree sprays. The two rows
// break the mowing boundary, with taller tufts further from the apron.
struct GrassCluster {
    double station,offset,along,lateral,height,tone,phase,warmth;
};
template<class Add> void vergeClusters(Add add) {
    for(int i=0;i<int(Circuit::Length);++i)for(int side:{-1,1}){
        if((side>0 && pitPavement(i)) || hasRunoff(i,side))continue;
        for(int row=0;row<2;++row){
            const double t=i*1.751+side*3.89+row*5.23;
            const double noise=std::sin(t*2.147+.64*std::sin(t*.762));
            const double patch=.51+.29*std::sin(.217*i+side)+.17*std::cos(.847*i-row);
            const double s=i+.5+.075*noise+(row?.069:-.069);
            const bool kerb=kerbZone(s,side)>.0;
            const double edge=kerb?10.:surfaceAt(s).halfWidth+1.10;
            // Angle each tuft across the sightline of a car looking down
            // the verge. Offset the root by its lateral reach so even the
            // inner corner leaves room for the full wind and lean envelope.
            const double across=(row?.228:.148)*std::sin(t*.916);
            const double distance=row?.62+1.93*patch:.164+.085*std::cos(t*.689)+std::abs(across);
            const double span=(row?.155:.263)+.062*noise;
            const double rise=.057+.038*patch+(row?.049:.0)+.009*noise;
            add(GrassCluster{s,side*(edge+distance),span,across,rise,
                .68+.22*patch+.076*noise,3.14*std::sin(t*.41),.21+.55*std::cos(t*.217)});
        }
    }
}
}
