#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
#include "Surface.h"
#include "GrassSection.h"
#include <optional>

// Dimensions in metres, wind amplitude in cm. Shared by the UE mesh and QA.
namespace shsim {
// Sample the final grass and turf triangles, including the crest of each
// bank and the overlapping infield strips. Metres in, metres out. Index
// references only live until BuildRoad finishes planting, never per frame.
template<class Mesh>
struct PlantGround {
    static constexpr int Cells=96;
    const Mesh& Grass;
    const Mesh& Turf;
    // Positive indices address grass, negative ones address turf. Store
    // only the first index of each triangle in every 24 m bin it touches.
    std::vector<std::vector<int>> Bins;
    static int Cell(double P,int Offset){
        return std::clamp(int(std::floor(P/24.))+Offset,0,Cells-1);
    }
    PlantGround(const Mesh& Main,const Mesh& Secondary)
        : Grass(Main),Turf(Secondary),Bins(Cells*Cells)
    {
        for(const auto* Layer:{&Grass,&Turf}){
            const auto& Positions=Layer->Positions;
            const auto& Index=Layer->Indices;
            int N=0;
            for(int Entry:Index){
                ++N;
                if(N%3)continue;
                const auto A=Positions[Index[N-3]]*.01,B=Positions[Index[N-2]]*.01,C=Positions[Entry]*.01;
                // The background plane is the constant fallback below all
                // field triangles. Don't insert it into 9216 separate bins.
                if(A.Z<=-7.6 && B.Z<=-7.6 && C.Z<=-7.6)continue;
                const int L=Cell(std::min({A.X,B.X,C.X}),48),R=Cell(std::max({A.X,B.X,C.X}),48);
                const int T=Cell(std::min({A.Y,B.Y,C.Y}),38),D=Cell(std::max({A.Y,B.Y,C.Y}),38);
                const int Ref=(Layer==&Grass?1:-1)*(N-2);
                for(int Y=T;Y<=D;++Y)for(int X=L;X<=R;++X)
                    Bins[Y*Cells+X].push_back(Ref);
            }
        }
    }
    double Height(double X,double Y,double Floor=-7.6)const{
        double Z=Floor;
        for(int Ref:Bins[Cell(Y,38)*Cells+Cell(X,48)]){
            const Mesh& Layer=Ref>0?Grass:Turf;
            const int J=std::abs(Ref)-1;
            const auto& I=Layer.Indices;
            const auto& V=Layer.Positions;
            const auto A=V[I[J]],B=V[I[J+1]]-A,C=V[I[J+2]]-A;
            const double Det=B.X*C.Y-B.Y*C.X;
            if(std::abs(Det)<1.e-8)continue;
            const double U=((X*100.-A.X)*C.Y-(Y*100.-A.Y)*C.X)/Det;
            if(U<-.000001 || U>1.000001)continue;
            const double W=(B.X*(Y*100.-A.Y)-B.Y*(X*100.-A.X))/Det;
            if(W<-.000001 || U+W>1.000001)continue;
            Z=std::max(Z,(A.Z+U*B.Z+W*C.Z)*.01);
        }
        return Z;
    }
};

// Structural limbs for close street trees. The fork nodes are shared by
// the tapering wood and the leaf sprays, so gaps reveal connected branches.
struct TreeJoint {
    double x,y,z;
};
struct ArborFork {
    TreeJoint stem,elbow,outside,inside;
    double direction,light;
    int tile;
};
inline TreeJoint leader(double height,double radius,double phase,double fraction){
    const double reach=radius*(.105*fraction+.039*std::sin(fraction*8.2)*fraction);
    return {reach*std::cos(phase),reach*std::sin(phase),height*fraction};
}
#include "CanopyFrames.inl"
enum class CrownShape { Spire, Fork, Fan };
inline CrownShape crownShape(double height,double spread,double seed){
    return spread/height<.237 ? CrownShape::Spire :
        std::cos(seed*1.739)>.12 ? CrownShape::Fork : CrownShape::Fan;
}
template<class Emit> void avenueForks(double height,double radius,double phase,Emit emit){
    // Each guide comes from the fork centres in the editable Blender study.
    // Rotate inside the stem frame so root collars follow the live leader.
    const auto shape=crownShape(height,radius,phase);
    const int variant=std::sin(phase*1.47)>.03?1:0;
    const int count=10+variant;
    const auto& arms=scaffold[2*int(shape)+variant];
    for(int j=0;j<count;++j){
        const double layer=(j+.61)/count;
        const double angle=phase+.082*std::sin(j+phase*1.64);
        const double c=std::cos(angle),s=std::sin(angle);
        const double q=std::cos(phase*3.16+j*1.77);
        const double reach=radius*(.971+.059*q);
        const double h=height*(1.+.022*std::sin(angle*1.71+j));
        const auto stem=leader(height,radius,phase,.251+.312*layer);
        auto joint=[&](TreeJoint p){
            return TreeJoint{stem.x+reach*(p.x*c-p.y*s),
                             stem.y+reach*(p.x*s+p.y*c),h*p.z};
        };
        const auto out=joint(arms[3*j+1]);
        const double a=std::atan2(out.y-stem.y,out.x-stem.x);
        const int tile=(shape==CrownShape::Fan)^(j%3==1);
        emit(ArborFork{stem,joint(arms[3*j]),out,joint(arms[3*j+2]),
                       a,.64+.252*layer+.062*q,tile});
    }
}

struct Spray {
    double x,y,z, azimuth, halfWidth, lift, reach, tilt;
    double brightness,phase,flex;
    int tile;
    double warmth;
    bool crossed;
};
template<class Add> void foliage(double height,double spread,double seed,double distance, Add add) {
    const double pi=3.14159265358979323846;
    const auto shape=crownShape(height,spread,seed);
    const bool slender=shape==CrownShape::Spire;
    const bool forked=shape==CrownShape::Fork;
    const double tone=.36*std::sin(seed*3.16)+(slender?-.45:forked?.17:.42);
    const double gust=std::fmod(seed*.61,2.*pi);
    const int count=distance<72.?34:distance<101.?24:15;
    for(int j=0;j<count;++j) {
        // Small changes in phyllotaxis open local gaps in the crown.
        // The long axis still matches the woody fork at this tree's seed.
        const double angle=j*2.39996322972865+seed+.245*std::sin(j*3.73+seed*.642);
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
        const double exposure=std::cos(angle-seed*.513);
        const double radius=spread*(.416+.115*bend+.062*exposure)*taper;
        const double w=spread*(.586+.119*bias+.035*exposure)*taper*profile;
        // Lift the lower scaffold on some trees, keeping the top growth
        // and the axial length of the spire unchanged.
        const double opening=.071*std::sin(seed*.483);
        const double z=height*(.399+.475*v+.034*bias+opening*(1.-v));
        const double rise=slender ? .193+.161*v :
            forked ? .161+.104*v+.058*v*lobe : .167+.066*v+.032*v*skew;
        const double reach=w*(slender ? 1.07-.68*v : 1.27-.52*v);
        const double hue=.539+.266*v+.096*std::sin(angle*1.23)+.037*exposure;
        add(Spray{radius*std::cos(angle),radius*std::sin(angle),z,angle+.51*bend,
            w*(1.03+.195*bend),height*(rise+.034*bend),reach,.262*bias,hue,
            gust+.32*skew+.26*v,2.69+2.75*v,slender?2:j%3,tone+.14*v,
            distance<93. && (v<.19 || v>.678)});
    }
    // Stagger the understory rather than surrounding every trunk with a
    // hedge of constant height. Keep all skirt roots buried on the banks.
    for(int j=0;j<8 && distance<85.;++j) {
        // Small thickets occupy arcs rather than encircling the trunk.
        const double angle=seed+.56*(j%4)+(j/4)*(2.04+.85*std::cos(seed*.33));
        const double out=spread*(.69+.32*std::sin(angle*1.39));
        const double bush=.5+.5*std::cos(angle-seed*.53);
        const double rise=.903+bush*(.93+.35*std::sin(seed*2.17));
        add(Spray{out*std::cos(angle),out*std::sin(angle),-.191,
            angle,.492+spread*(.142+.122*bush),rise,.19*spread,.149*std::sin(2.*angle),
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
        add(Spray{r*std::cos(a),r*std::sin(a),-.176,a+.42*std::sin(seed),.63+.65*bush,
            .729+.94*bush,.34+.44*bush,.22*std::sin(a),.56+.14*bush,
            phase+.31*bush,1.02+.67*bush,j%2,.72-.65*bush,false});
    }
}

// Atlas tile 3 carries cut grass rather than tree sprays. The two rows
// break the mowing boundary, with taller tufts further from the apron.
struct GrassCluster {
    double station,offset,along,lateral,height,tone,phase,warmth;
};
inline double vergeEdge(double s,int side){
    // Three-metre strips share their kerb choice at the centre sample.
    // At either end leave grass behind any coloured runoff in that strip.
    const bool kerb=kerbZone(s,side)>0. || kerbZone(s-1.5,side)>0. || kerbZone(s+1.5,side)>0.;
    return kerb?10.:surfaceAt(s).halfWidth+1.10;
}
inline bool vergeFill(const GrassCluster& c,GrassCluster& fill){
    if(c.phase<=-.33)return false;
    const double side=c.offset<0.?-1.:1.;
    const double width=.10+.083*std::sin(c.phase*1.82);
    const double centre=c.offset+side*(.24+.09*std::sin(c.phase));
    if(std::abs(centre)+width+.21*c.height+.01>=13.)return false;
    fill={c.station,centre,c.along*.67,width,.89*c.height,c.tone*.95,c.phase+.17,c.warmth-.13};
    return true;
}
template<class Add> void vergeClusters(Add add,int begin=0,int end=int(Circuit::Length)) {
    // Cluster centres stay inside the metre that seeded them. A streaming
    // section therefore never needs to enumerate the rest of the circuit.
    for(int i=std::max(0,begin);i<std::min(int(Circuit::Length),end);++i)for(int side:{-1,1}){
        if((side>0 && pitPavement(i)) || hasRunoff(i,side))continue;
        for(int row=0;row<2;++row){
            const double t=i*1.751+side*3.89+row*5.23;
            const double noise=std::sin(t*2.147+.64*std::sin(t*.762));
            const double patch=.51+.29*std::sin(.217*i+side)+.17*std::cos(.847*i-row);
            const double s=i+.5+.065*noise+(row?.069:-.069);
            const double edge=vergeEdge(s,side);
            // Angle each tuft across the sightline of a car looking down
            // the verge. Offset the root by its lateral reach so even the
            // inner corner leaves room for the full wind and lean envelope.
            const double across=(row?.228:.148)*std::sin(t*.916);
            const double distance=row?.62+1.93*patch:.164+.085*std::cos(t*.689)+std::abs(across);
            const double span=(row?.204:.294)+.056*noise;
            const double rise=.056+.031*patch+(row?.041:.0)+.009*noise;
            add(GrassCluster{s,side*(edge+distance),span,across,rise,
                .68+.22*patch+.076*noise,3.14*std::sin(t*.41),.21+.55*std::cos(t*.217)});
        }
    }
}
}
