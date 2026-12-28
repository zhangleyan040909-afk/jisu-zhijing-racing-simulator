// Execute the actual static venue generators without a renderer or UE SDK.
// Coordinates are in metres until Quad(), just as in ShanghaiGeometry.cpp.
#include "../Source/Shanghai/Private/ShanghaiRoadFinish.h"
#include "../Source/Shanghai/Sim/RaceControl.h"
#include "../Source/Shanghai/Sim/BankViews.h"
#include "../Source/Shanghai/Sim/Walls.h"
#include "../Source/Shanghai/Sim/GrassSection.h"
#include "../Source/Shanghai/Sim/Canopy.h"
#include "../Source/Shanghai/Sim/VenuePlan.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace {
using int32 = int;
constexpr double UE_DOUBLE_PI=3.141592653589793;
struct FVector {
    double X=0.,Y=0.,Z=0.;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    static const FVector UpVector;
    FVector operator+(FVector b) const {return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b) const {return {X-b.X,Y-b.Y,Z-b.Z};}
    FVector operator-() const {return {-X,-Y,-Z};}
    FVector operator*(double k) const {return {X*k,Y*k,Z*k};}
    FVector operator/(double k) const {return *this*(1./k);}
    static FVector CrossProduct(FVector a,FVector b) {
        return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
    }
    double Size() const {return std::sqrt(X*X+Y*Y+Z*Z);}
    FVector GetSafeNormal() const {const double n=Size();return n>1.e-9 ? *this/n : FVector();}
};
const FVector FVector::UpVector(0.,0.,1.);
namespace FMath {
    double Sin(double x){return std::sin(x);}
    double Cos(double x){return std::cos(x);}
    double Abs(double x){return std::abs(x);}
    double Sqrt(double x){return std::sqrt(x);}
    double Atan2(double y,double x){return std::atan2(y,x);}
    int Min(int a,int b){return std::min(a,b);}
    double Min(double a,double b){return std::min(a,b);}
    double Max(double a,double b){return std::max(a,b);}
    double SmoothStep(double a,double b,double x){
        const double t=std::clamp((x-a)/(b-a),0.,1.);
        return t*t*(3.-2.*t);
    }
}
void require(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"Venue check failed: %s\n",why);std::exit(1);}
}
// Match FRandomStream's unsigned wrap and 23-bit fraction, so the same
// station seeds select the same deposits in the renderer and in this test.
struct FRandomStream {
    std::uint32_t seed;
    explicit FRandomStream(int value){Initialize(value);}
    void Initialize(int value){seed=static_cast<std::uint32_t>(value);}
    float FRand(){
        seed=seed*196314165u+907633515u;
        return float(seed>>9)/8388608.f;
    }
    int RandRange(int low,int high){return low+int(FRand()*float(high-low+1));}
};
struct PavingStats {
    int cells=0,stones=0,marbles=0,repairs=0,sections=0;
} pavingStats;
enum class ECollisionEnabled { NoCollision };
struct UProceduralMeshComponent {
    int sections=0,triangles=0;
    bool attached=false,collision=true,nav=true,shadow=true;
    float cull=0;
    UProceduralMeshComponent* GetOwner(){return this;}
    void SetupAttachment(UProceduralMeshComponent* road){attached=road && road!=this;}
    void SetCollisionEnabled(ECollisionEnabled e){collision=e!=ECollisionEnabled::NoCollision;}
    void SetCanEverAffectNavigation(bool value){nav=value;}
    void SetCastShadow(bool value){shadow=value;}
    void SetCullDistance(float value){cull=value;}
    void RegisterComponent(){
        require(attached && !collision && !nav && !shadow,"paving cell setup");
        require(cull>=9000.f && cull<=15000.f,"paving cell culling distance in cm");
        require(sections>0 && sections<=3 && triangles>0 && triangles<10000,"paving cell budget");
        ++pavingStats.cells;
        pavingStats.sections+=sections;
    }
};
template<typename T> T* NewObject(UProceduralMeshComponent* owner){
    // The production generator registers each cell before creating the next.
    require(owner!=nullptr,"paving owner");
    static T cell;
    cell=T{};
    return &cell;
}
struct UMaterialInterface {};
struct FLinearColor {float r,g,b,a=1.f;};
struct VecList : std::vector<FVector> {
    void Add(FVector v){push_back(v);}
    int Num()const{return static_cast<int>(size());}
    bool IsEmpty()const{return empty();}
};
struct IndexList : std::vector<int> {
    void Append(std::initializer_list<int> x){insert(end(),x);}
};
int quads=0;
int sharedStandVertices=0,sharedStandTriangles=0;
int uploaded[35]={};
struct FSurface {
    struct FacadeTints : std::vector<FLinearColor>{
        int Num()const{return int(size());}
        void Add(FLinearColor c){push_back(c);}
    } Swatches;
    VecList Positions,Normals;
    IndexList Indices;
    int emittedQuads=0;
    std::vector<int> quadStarts;
    int swatches=0;
    struct CrowdUV:std::vector<std::pair<double,double>>{
        void Emplace(double x,double y){emplace_back(x,y);}
    } LineUV;
    void Dress(FSurface& part,FVector waist,int style,FLinearColor tone,const FVector* =nullptr) {
        require(tone.a>.15f && tone.a<.96f && style>=0,"invalid spectator colour");
        const int base=Positions.Num();
        for(auto p:part.Positions) {
            require((p-waist*100.).Size()<153.,"crowd motion envelope");
            Positions.Add(p);
            ++swatches;
        }
        for(auto n:part.Normals)Normals.Add(n);
        for(int i:part.Indices)Indices.push_back(base+i);
        for(int i:part.quadStarts)quadStarts.push_back(base+i);
        part.quadStarts.clear();
        emittedQuads+=part.emittedQuads;
        part.Indices.clear();part.Normals.clear();part.Positions.clear();part.emittedQuads=0;
    }
    void Quad(FVector a,FVector b,FVector c,FVector d,FVector outward) {
        ++quads;
        ++emittedQuads;
        quadStarts.push_back(Positions.Num());
        for(auto v:{a,b,c,d}){
            require(std::isfinite(v.Size()) && v.Size()<6000.,"invalid vertex");
            Positions.push_back(v*100.);
            Normals.push_back(outward.GetSafeNormal());
        }
    }
    void Box(FVector p,FVector half,double yaw=0.){
        require(half.X>0 && half.Y>0 && half.Z>0,"nonpositive box");
        const FVector x=FVector(std::cos(yaw),std::sin(yaw),0.)*half.X;
        const FVector y=FVector(-std::sin(yaw),std::cos(yaw),0.)*half.Y;
        const FVector z(0.,0.,half.Z);
        for(double s:{-1.,1.}){
            auto n=p+x*s;
            Quad(n-y-z,n+y-z,n+y+z,n-y+z,x*s);
            n=p+y*s;
            Quad(n-x-z,n+x-z,n+x+z,n-x+z,y*s);
            n=p+z*s;
            Quad(n-x-y,n+x-y,n+x+y,n-x+y,z*s);
        }
    }
    void CheckPavingQuads()const {
        for(int i:quadStarts){
            auto a=Positions[i],b=Positions[i+1],c=Positions[i+2],d=Positions[i+3];
            const double first=FVector::CrossProduct(c-a,b-a).Z,second=FVector::CrossProduct(d-a,c-a).Z;
            require(std::abs(first)>1.e-4 && std::abs(second)>1.e-4 && first*second>0.,
                    "degenerate or folded pavement quad");
        }
    }
    void Consume(UProceduralMeshComponent* cell,int slot,UMaterialInterface* paint,FLinearColor,
                 float layer,float rough){
        require(cell && paint && slot==cell->sections && (layer==1.f || layer==5.f) &&
                rough>=.65f && rough<=1.f,"paving section or material");
        require(Positions.size()==Normals.size(),"paving vertex normals");
        CheckPavingQuads();
        const int extra=Positions.Num()-4*emittedQuads;
        require(extra>=0 && extra%5==0 && int(Indices.size())==12*(extra/5),"paving cap topology");
        for(auto n:Normals)require(std::abs(n.Size()-1.)<1.e-6,"paving normal");
        for(auto p:Positions)require(p.Size()<600000.,"invalid paving vertex");
        for(int i:Indices)require(i>=0 && i<Positions.Num(),"paving vertex index");
        for(size_t i=0;i<Indices.size();i+=3){
            auto a=Positions[Indices[i]],b=Positions[Indices[i+1]],c=Positions[Indices[i+2]];
            require(FVector::CrossProduct(c-a,b-a).Z>1.e-4,"degenerate or inverted paving cap");
        }
        if(layer==5.f)pavingStats.stones+=extra/5;
        else pavingStats.marbles+=extra/5;
        pavingStats.repairs+=emittedQuads;
        cell->triangles+=2*emittedQuads+int(Indices.size()/3);
        ++cell->sections;
        *this=FSurface{};
    }
    void Upload(UProceduralMeshComponent*,int slot,UMaterialInterface*,FLinearColor,
                float=0.f,float=.56f,float=0.f) const {
        require(((slot>=18 && slot<32)||slot==34) && !uploaded[slot],"venue material slot");
        if(slot==19 || slot==28 || slot==30){
            require(Swatches.Num()==Positions.Num(),"missing facade attributes");
            int covered=0,plain=0;
            for(const auto& colour:Swatches){
                require(colour.r>=.349f && colour.r<=1.f && colour.g>=0.f && colour.g<=1.f &&
                         colour.b>=0.f && colour.b<=1.f && colour.a==1.f,"invalid building exposure");
                covered+=colour.b<.51;
                plain+=colour.b==1.f;
            }
            require(covered>400 && plain>400,"shelter and open sky masks");
        }
        if(slot==34){
            require(swatches>120000 && swatches==Positions.Num(),"spectator materials");
            require(LineUV.size()==Positions.size(),"crowd motion stream alignment");
            int head=0,phone=0,clap=0,wave=0;
            for(const auto& pair:LineUV){
                const double x=std::abs(pair.first),y=pair.second;
                if(x<32.){
                    const double radius=std::hypot(x,y);
                    require(radius<21.0001,"head rotation radius");
                    if(radius>.1)++head;
                }else{
                    require(y>=0. && y<=1.,"gesture weight");
                    if(y>.8){phone+=x==64.;clap+=x==128.;wave+=x==192.;}
                }
            }
            require(head>40000 && phone>100 && clap>100 && wave>100,"missing crowd motion channels");
            std::printf("Crowd tagged vertices: heads %d phones %d claps %d waves %d\n",head,phone,clap,wave);
        }
        const int extra=Positions.Num()-emittedQuads*4;
        require(extra%6==0 && Indices.size()%3==0 && static_cast<int>(Indices.size())>=2*extra,"crowd topology");
        for(int index:Indices)require(index>=0 && index<Positions.Num(),"crowd index");
        for(size_t k=0;k<Indices.size();k+=3){
            auto a=Positions[Indices[k]],b=Positions[Indices[k+1]],c=Positions[Indices[k+2]];
            auto n=FVector::CrossProduct(c-a,b-a),front=Normals[Indices[k]];
            require(n.X*front.X+n.Y*front.Y+n.Z*front.Z>0.,"crowd back facing track");
        }
        sharedStandVertices+=extra;
        sharedStandTriangles+=static_cast<int>(Indices.size()/3);
        uploaded[slot]=Positions.Num()/4;
    }
};
FVector At(const shsim::TrackPoint& p,double d,double h){
    return {p.x-std::sin(p.yaw)*d,p.y+std::cos(p.yaw)*d,shsim::surfaceAt(p.station,d).z+h};
}
#include "../Source/Shanghai/Private/ShanghaiLandmarks.inl"
#define TEXT(x) x
#define UE_LOG(category,level,format,...) std::printf(format "\n",__VA_ARGS__)
#include "../Source/Shanghai/Private/ShanghaiSurface.inl"
#undef UE_LOG
#undef TEXT
#include "../Source/Shanghai/Private/ShanghaiVenue.inl"
#include "TrackDetailChecks.inl"
#include "TribuneChecks.inl"
#include "ArchitectureChecks.inl"
#include "ControlDeckChecks.inl"
#include "StartLineChecks.inl"
#include "LotusChecks.inl"
}

int main(){
    const shsim::Circuit circuit;
    CheckTrackDetail(circuit);
    CheckTribune(circuit);
    CheckPitArchitecture(circuit);
    CheckControlDeck(circuit);
    CheckStartLine(circuit);
    CheckLotus(circuit);
    CheckMarshals();
    // Gate all thirteen head turns and both stand orientations independently
    // of the seat occupancy hash in AddVenue.
    {
        for (int style=0;style<13;++style) for(double sign:{-1.,1.}) {
            FSurface person;
            ShanghaiSpectators::Person(person,person,person,{0,0,0},{0,.05*sign,.41},
                {0,.05*sign,.474},{0,.07*sign,.673},{.2*sign,0,0},{0,sign,0},style);
            require(person.Indices.size()==156,"three spectator shells and crown cap");
            require(person.Positions.Num()==42+4*(style%5!=0),"near head and cap");
            for(auto n:person.Normals)require(std::abs(n.Size()-1.)<1.e-6,"spectator normals");
            for(auto v:person.Positions)require(v.Z>=0. && v.Z<85. && std::abs(v.X)<26.,"spectator limits");
            for(int index:person.Indices)require(index>=0 && index<42,"spectator index");
        }
    }
    // Exercise every pose and orientation separately. These probes are
    // outside the emitted venue and must not consume its mesh budget.
    {
        const int before=quads;
        for(int style=0;style<613;++style)for(double side:{-1.,1.}){
            FSurface m;
            const double rise=style%13==3 || style%11==5?.327:0.;
            ShanghaiSpectators::Fan(m,m,m,m,m,{0,0,0},{0,0,rise},{0,0,.40+rise},
                {0,.065*side,.464+rise},{0,.07*side,.671+rise},{.22*side,0,0},{0,side,0},style);
            require(m.emittedQuads>=16 && m.emittedQuads<=27 && m.Indices.size()==(style%3==1?612u:576u),"fan detail budget");
            for(int index:m.Indices)require(index>=0 && index<m.Positions.Num(),"sleeve index");
            for(auto v:m.Positions) require(v.Z> -55. && v.Z<156. && std::abs(v.X)<38.,
                "arm or foot beyond seat envelope");
            for(auto n:m.Normals)require(std::abs(n.Size()-1.)<1.e-6,"invalid fan face");
        }
        std::printf("Checked 1226 spectator poses, %d probe quads\n",quads-before);
        quads=before;
    }
    // Inspect all gantry and marshal stand triangles, including interpolated
    // centres. Low structures stay behind barriers and cross-track beams clear cars.
    {
        FSurface mat;
        Trackside::Facilities(circuit,mat,mat,mat,mat,mat,mat,mat,mat);
        auto clear=[&](FVector v){
            const auto probe=circuit.project(v.X,v.Y);
            const double dz=v.Z-shsim::surfaceAt(probe.s,probe.offset).z;
            if(std::abs(probe.offset)<19. && dz<5.5){
                std::fprintf(stderr,"Clearance failure near %.2f, lateral %.2f, above %.2f\n",probe.s,probe.offset,dz);
                std::exit(1);
            }
        };
        for(int i=0;i<mat.Positions.Num();i+=4){
            FVector avg;
            for(int j=0;j<4;++j){
                auto v=mat.Positions[i+j]*.01;
                clear(v);
                avg=avg+v*.25;
            }
            clear(avg);
        }
        require(mat.Positions.Num()>30000,"missing service buildings or camera platforms");
        std::printf("Checked %d venue points for clearance\n",mat.Positions.Num()*5/4);
    }
    {
        FSurface water,garden,detail;
        ShanghaiPavilions::Garden(water,garden,garden,garden,garden,garden,garden);
        ShanghaiGalleries::Detail(circuit,detail,detail,detail,detail,detail,detail);
        require(water.emittedQuads==24 && garden.emittedQuads>3100,"garden decks and lake");
        require(detail.emittedQuads>3800,"missing bridge mullions and tower details");
        int waterChecks=0,bridgeChecks=0;
        for(const auto* group:{&water,&garden,&detail}) {
            for(int i=0;i<group->Positions.Num();i+=4){
                FVector avg;
                for(int j=0;j<=4;++j){
                    auto v=j==4?avg:group->Positions[i+j]*.01;
                    if(j<4) avg=avg+v*.25;
                    const auto probe=circuit.project(v.X,v.Y);
                    const double dz=v.Z-shsim::surfaceAt(probe.s,probe.offset).z;
                    if(group==&detail) {
                        require(std::abs(probe.offset)>19. || dz>23.,"gallery clearance");
                        ++bridgeChecks;
                    } else {
                        require(std::abs(probe.offset)>55.,"villa setback");
                        if(group==&water)require(std::abs(v.Z-3.36)<1.e-5,"water level");
                        ++waterChecks;
                    }
                }
            }
        }
        std::printf("Checked %d garden and %d gallery samples for clearance\n",waterChecks,bridgeChecks);
    }
    {
        const int before=quads;
        for(const auto& pole:ShanghaiOperations::Cameras){
            FSurface mast;
            ShanghaiOperations::FBatches rig{mast,mast,mast,mast,mast,mast};
            rig.CameraPole(circuit,pole.S,pole.Side);
            require(mast.Positions.Num()>600,"incomplete camera mast");
            for(const auto p:mast.Positions)
                require(std::abs(circuit.project(p.X*.01,p.Y*.01).offset)>19.8,"mast crosses barrier");
        }
        std::printf("Checked camera masts, %d vertices\n",(quads-before)*4);
        require((quads-before)*4<=16000,"mast budget");
        {
            FSurface tyre;
            ShanghaiOperations::FBatches rig{tyre,tyre,tyre,tyre,tyre,tyre};
            rig.Tyre({0,0,.39},{1,0,0},{0,1,0});
            int arc[4]={};
            double bottom=1.,top=0.;
            for(const auto v:tyre.Positions){
                bottom=std::min(bottom,v.Z*.01);top=std::max(top,v.Z*.01);
                if(std::abs(v.X)>8. && std::abs(v.Z-39.)>8.)
                    ++arc[(v.X<0.?2:0)+(v.Z<39.?1:0)];
            }
            for(int n:arc)require(n>30,"incomplete service tyre");
            require(std::abs(bottom)<1.e-6 && std::abs(top-.78)<1.e-6,"service tyre contact");
        }
        const int pads=quads;
        int stations=0,cranes=0;
        for(const auto& site:ShanghaiOperations::Sites){
            FSurface chassis,body,stripe,alloy,glasswork,yellow;
            ShanghaiOperations::FBatches rig{chassis,body,stripe,alloy,glasswork,yellow};
            rig.Compound(circuit,site);
            double clearance=999.,height=-1.;
            const auto base=At(circuit.at(site.S),25.9*site.Side,.53);
            for(auto* layer:{&chassis,&body,&stripe,&alloy,&glasswork,&yellow}){
                require(!layer->Positions.empty(),"missing service equipment");
                for(const auto p:layer->Positions){
                    clearance=std::min(clearance,std::abs(circuit.project(p.X*.01,p.Y*.01).offset));
                    height=std::max(height,p.Z*.01-base.Z);
                }
            }
            std::printf("Compound %.0f setback %.2f m, height %.2f m\n",site.S,clearance,height);
            require(clearance>19.7,"roadside recovery pad crosses barrier");
            require(std::abs(height-(site.bHoist?15.01:3.71))<.01,"hoist or awning incomplete");
            ++stations;cranes+=int(site.bHoist);
        }
        std::printf("Checked %d rescue pads and %d hoists, %d vertices\n",stations,cranes,(quads-pads)*4);
        require(stations==7 && cranes==3 && (quads-pads)*4<86000,"recovery stations budget");
    }
    quads=0;
    FSurface grass,road,white,red,teal,steel,glass,foliage,shade,light;
    FTrackLayers layers;
    UProceduralMeshComponent pavement;
    UMaterialInterface paint;
    AddTrackBed(circuit,grass,road,white,red,teal,layers,&pavement,&paint);
    // Turf is tessellated outwards from the existing kerb. The ten-metre
    // break in camber and run-off geometry must survive the soil mask.
    {
        double minimum=99.,maximum=0.,soil=0.;
        int last=-1;
        for(const auto& quad:layers.Soil){
            require(quad.First>last && quad.First+3<grass.Positions.Num(),"soil packet offset");
            last=quad.First;
            const auto* v=grass.Positions.data()+last;
            const auto a=FVector::CrossProduct(v[2]-v[0],v[1]-v[0]);
            const auto b=FVector::CrossProduct(v[3]-v[0],v[2]-v[0]);
            require(a.Z*b.Z>0.,"folded verge");
            for(int k=0;k<4;++k){
                const auto m=v[k]*.01;
                const auto q=circuit.project(m.X,m.Y);
                const auto bed=shsim::surfaceAt(q.s,q.offset);
                minimum=std::min(minimum,std::abs(q.offset)-bed.halfWidth);
                maximum=std::max(maximum,std::abs(m.Z-bed.z));
                if(q.s>863. && q.s<869. && q.offset< -15.){
                    const auto n=grass.Normals[last+k];
                    require(std::abs(n.Size()-1.)<1.e-6 && n.Z>.85 && n.Z<.9999,
                            "T3 wall-toe grass normal");
                }
                const float value=quad.Coverage[k];
                require(value>=0.f && value<=1.f,"turf mask range");
                soil=std::max(soil,double(value));
            }
        }
        std::printf("Verge %zu quads, setback %.4f m, peak vertex error %.3f mm, peak soil %.3f\n",
                    layers.Soil.size(),minimum,maximum*1000.,soil);
        require(layers.Soil.size()>11000 && layers.Soil.size()<20000 && soil>.7,"full lap soil coverage");
        require(minimum>1.08 && maximum<.004,"earth crosses kerb or separates from support");

        const int before=quads;
        FSurface sample;
        for(int s=294;s<714;s+=6)
            ShanghaiVergeRelief::Berm(circuit,sample,sample,s,294,714,-1);
        sample.CheckPavingQuads();
        double setback=99.,crest=0.;
        for(int i=0;i<sample.Positions.Num();i+=4){
            const auto* v=sample.Positions.data()+i;
            for(int k=0;k<5;++k) {
                const auto p=k==4?(v[0]+v[1]+v[2]+v[3])*.0025:v[k]*.01;
                const auto q=circuit.project(p.X,p.Y);
                setback=std::min(setback,std::abs(q.offset));
                crest=std::max(crest,p.Z-shsim::surfaceAt(q.s,q.offset).z);
            }
        }
        std::printf("T1 bank %d quads, setback %.3f m, max rise %.3f m\n",sample.emittedQuads,setback,crest);
        require(setback>18.7 && crest>4. && crest<6.5,"bank cropped or obstructs road");
        // Long 6 m berm chords can project a little inside the wall in
        // plan view. Check that they remain buried under the runoff there.
        FSurface slopes;
        AddBanks(circuit,slopes,slopes);
        slopes.CheckPavingQuads();
        for(int j=0;j<slopes.Positions.Num();j+=4){
            const auto* v=slopes.Positions.data()+j;
            for(int u=0;u<=8;++u)for(int t=0;t<=8;++t){
                const double x=u*.125,y=t*.125;
                const auto p=(x>y?v[0]*(1.-x)+v[1]*(x-y)+v[2]*y:
                                      v[0]*(1.-y)+v[2]*x+v[3]*(y-x))*.01;
                const auto q=circuit.project(p.X,p.Y);
                const double d=std::abs(q.offset);
                require(d>=18. && (d>=18.85 || p.Z<shsim::surfaceAt(q.s,q.offset).z-.10),
                        "berm above run-off apron");
            }
        }
        quads=before;
    }
    layers.Gravel.CheckPavingQuads();
    layers.Apron.CheckPavingQuads();
    require(layers.Gravel.emittedQuads>=16000 && layers.Gravel.emittedQuads<18000,"gravel bed budget");
    require(pavingStats.cells==76 && pavingStats.sections<=130,"paving cell count or section budget");
    require(pavingStats.stones>=20000 && pavingStats.stones<=23000,"physical gravel clast count");
    require(pavingStats.marbles>=6000 && pavingStats.marbles<=7500,"off-line rubber cap count");
    require(pavingStats.repairs>=420 && pavingStats.repairs<=500,"transverse repair strips");
    // Check actual mesh positions of pressure-related debris on a flat
    // control surface. The start straight must stay clear. Repartitioning
    // the lateral ribbon must never duplicate candidates or move their yaw.
    {
        PavingDetail::FBatch joined,split,grid;
        auto scatter=[&](PavingDetail::FBatch& layer,int metre,double a,double b){
            const double lo=metre,hi=metre+3.;
            const PavingDetail::FPatch strip{{lo,a,0.},{lo,b,0.},{hi,b,0.},{hi,a,0.}};
            layer.BrakeScatter(strip,metre,3,1,a,b,a,b);
        };
        for(int i=0;i<210;i+=3){
            scatter(joined,4587+i,1.6,7.4);
            scatter(split,4587+i,1.6,4.6);
            scatter(split,4587+i,4.6,7.4);
            scatter(grid,i,1.6,7.4);
        }
        require(grid.Marbles==0 && joined.Marbles>70 && split.Marbles==joined.Marbles,
                "debris placement or T14 coverage");
        for(int i=0;i<joined.Dark.Positions.Num();++i){
            const auto p=joined.Dark.Positions[i]*.01;
            require((joined.Dark.Positions[i]-split.Dark.Positions[i]).Size()<1.e-6,
                    "shard moved on lateral split");
            require(p.Y>2.04 && p.Y<3.19 && p.Z>=-.002 && p.Z<.01,"shard outside debris band");
        }
        std::printf("T14 pressure scatter on reference strip: %d shards, no grid debris\n",joined.Marbles);
    }
    const int pavingCaps=pavingStats.stones+pavingStats.marbles;
    {
        // Run the optional short-range tier separately from the static
        // track accounting. The pool must never exceed nine 3-m cells.
        const auto original=pavingStats;
        PavingDetail::FBatch detail;
        FSurface bed;
        const auto a=circuit.at(4734.),b=circuit.at(4737.);
        const PavingDetail::FPatch patch{At(a,-14.,0.),At(a,-19.,0.),At(b,-19.,0.),At(b,-14.,0.)};
        detail.Trap(bed,patch,4734,3,-1,true);
        require(bed.Positions.IsEmpty() && detail.Stones==1860,"near-field cap density without double bed");
        detail.Flush(&pavement,&paint);
        require(pavingStats.stones-original.stones==1860 && detail.Stones*9*4<=67000,"near gravel pool");
        pavingStats=original;
    }
    // The sink records A,B,C,D before the renderer flips the winding.
    // Recover the settlement term of each emitted corner, interpolate
    // on the A-C diagonal and compare to the exact four-wheel surface.
    double maxDifference=0.;
    int probes=0;
    for(const auto& r:layers.Ribbons){
        const double d[]={r.A0,r.A1,r.B1,r.B0};
        require((d[1]-d[0])*(d[2]-d[3])>0. && std::abs(d[1]-d[0])>.009,
                "folded or empty road band");
        double dz[4];
        for(int j=0;j<4;++j){
            const double s=r.S+(j>=2?r.Span:0.);
            dz[j]=r.Layer->Positions[r.First+j].Z*.01-shsim::surfaceAt(s,d[j]).z;
        }
        for(int k=0;k<=8;++k)for(int h=0;h<=12;++h){
            const double u=k/8.,v=h/12.;
            const auto blend=[&](const double* a){
                return u<v ? a[0]*(1.-v)+a[1]*(v-u)+a[2]*u :
                             a[0]*(1.-u)+a[2]*v+a[3]*(u-v);
            };
            const double error=std::abs(blend(dz)-shsim::paving::ripple(r.S+u*r.Span,blend(d)));
            require(std::isfinite(error),"invalid pavement height");
            maxDifference=(std::max)(maxDifference,error);
            ++probes;
        }
    }
    std::printf("Pavement %d triangle samples, maximum settlement error %.4f mm\n",probes,maxDifference*1000.);
    require(probes>1900000 && maxDifference<.00024,"mesh does not follow settlement");
    // Before trees and banks are added the field grid is shared between
    // the two grass layers. Every corner near the ribbons must be below grade.
    int groundCorners=0,groundVertices=0,groundTriangles=0;
    bool occupied[96][96]={};
    for(const auto* layer:{&grass,&layers.Turf}){
        groundVertices+=layer->Positions.Num()-4*layer->emittedQuads;
        groundTriangles+=static_cast<int>(layer->Indices.size()/3);
        require(layer->Indices.size()%6==0,"ground packet");
        for(size_t i=0;i<layer->Indices.size();i+=6){
            const auto& p=layer->Positions;
            const auto& q=layer->Indices;
            for(int j=0;j<6;++j)require(q[i+j]>=0 && q[i+j]<layer->Positions.Num(),"ground index");
            auto a=p[q[i]]*.01, d=p[q[i+1]]*.01, c=p[q[i+2]]*.01,b=p[q[i+5]]*.01;
            require(q[i]==q[i+3] && q[i+2]==q[i+4] && std::abs(b.X-a.X-24.)<1.e-7 &&
                std::abs(d.Y-a.Y-24.)<1.e-7 && std::abs(b.Y-a.Y)<1.e-7 && std::abs(d.X-a.X)<1.e-7 &&
                std::abs(c.X-b.X)<1.e-7 && std::abs(c.Y-d.Y)<1.e-7,"ground tile bounds or winding");
            const int x=int(std::lround(a.X/24.))+48,y=int(std::lround(a.Y/24.))+38;
            require(x>=0 && x<96 && y>=0 && y<96 && !occupied[y][x],"duplicate ground tile");
            occupied[y][x]=true;
        }
        for(auto v:layer->Positions){
            v=v*.01;
            if(std::abs(v.X)>1152. || v.Y < -912. || v.Y>1392. ||
               std::abs(std::remainder(v.X,24.))>1.e-7 || std::abs(std::remainder(v.Y,24.))>1.e-7)
                continue;
            const auto nearest=circuit.project(v.X,v.Y);
            if(std::abs(nearest.offset)<54.)require(v.Z< -7.,"terrain penetrates a road corridor");
            ++groundCorners;
        }
    }
    require(groundCorners>=97*97 && groundTriangles==96*96*2,"incomplete distant ground");
    int ribsLeft=0,ribsRight=0;
    for(const auto& rib:layers.Shoulders){
        require((rib.Layer==&white || rib.Layer==&red) && rib.First>=0 &&
                rib.First+3<rib.Layer->Positions.Num(),"kerb material and vertex range");
        require((rib.Side==1 || rib.Side==-1) && rib.S%3+rib.Step<=3 &&
                rib.Rib>=0 && rib.Rib<4,"kerb metadata");
        for(int k=0;k<4;++k){
            const auto v=rib.Layer->Positions[rib.First+k]*.01;
            const int station=rib.S+(k>=2?rib.Step:0);
            const int edge=rib.Rib+(k==1 || k==2?1:0);
            const double d=rib.Side*(shsim::surfaceAt(station).halfWidth+.275*edge);
            require((At(circuit.at(station),d,0.)-v).Size()<1.e-6,"kerb colour floats over surface");
        }
        (rib.Side<0?ribsLeft:ribsRight)++;
    }
    require(ribsLeft>1200 && ribsRight>1200,"painted kerb coverage");
    std::printf("Kerb shading: %d left, %d right, four corners checked per quad\n",ribsLeft,ribsRight);
    const int priorScuff=layers.Scuff.Positions.Num();
    AddTyreMarks(circuit,layers.Rubber,layers.Scuff);
    require(layers.Scuff.Positions.Num()-priorScuff>6000,"missing drains or tyre scuffs");
    FSurface net;
    const auto firstWhite=white.quadStarts.size(),firstRed=red.quadStarts.size();
    AddTrackWalls(circuit,white,red,steel,layers.Rail,net);
    int expectedPanels=0;
    for(const auto& wall:shsim::wallsFor(circuit))
        if(wall.kind==shsim::WallKind::Outer)expectedPanels+=2;
    require(net.emittedQuads==expectedPanels && expectedPanels>6500,"missing catch fence span");
    for(int i=0;i<net.Positions.Num();i+=8){
        const auto& p=net.Positions;
        require((p[i+3]-p[i+4]).Size()<1.e-6 && (p[i+2]-p[i+5]).Size()<1.e-6,"fence cant gap");
        require(std::abs((p[i+3]-p[i]).Size()-250.)<.001,"fence height");
        require((p[i+7]-p[i+4]).Size()>60. && (p[i+7]-p[i+4]).Size()<63.,"fence lip");
    }
    std::printf("Safety net: %d linked fence panels\n",expectedPanels);
    const auto lastWhite=white.quadStarts.size(),lastRed=red.quadStarts.size();
    AddDistanceBoards(circuit,white,red,steel);
    // Ray-test the actual opaque wall and sign geometry from representative
    // seated driver and roll-hoop heights. The mesh fence is alpha masked.
    FSurface referenceOccluders;
    for(const auto* batch:{&white,&red,&steel,&layers.Rail})for(int start:batch->quadStarts)
        for(int j=0;j<4;++j)referenceOccluders.Positions.Add(batch->Positions[start+j]);
    auto clearApproach=[&](double s,double offset,double metres,FVector centre){
        for(double h:{.985,1.23}){
            const auto eye=At(circuit.at(s-metres),offset,h);
            const auto direction=(eye-centre).GetSafeNormal();
            require(!IntersectsTribune(referenceOccluders,eye,centre+direction*.28),
                    "opaque barrier or marker between approach camera and sign");
        }
    };
    // The four numeral contours must be convex quads at every join.
    for(int digit:{0,1,2,5}){
        const int before=quads;
        FSurface strokes;
        ShanghaiBoards::FFace{{0.,0.,0.},{0.,1.,0.},{-1.,0.,0.}}.Numeral(strokes,digit,0.);
        require(strokes.emittedQuads>=3 && strokes.emittedQuads<=17,"braking numeral budget");
        for(int i:strokes.quadStarts){
            const auto* v=strokes.Positions.data()+i;
            for(int j=0;j<4;++j){
                auto a=FVector::CrossProduct(v[(j+1)%4]-v[j],v[(j+2)%4]-v[j]);
                auto b=FVector::CrossProduct(v[(j+2)%4]-v[j],v[(j+3)%4]-v[j]);
                if(a.X*b.X<=1.e-9)std::printf("Folded digit %d at quad %d\n",digit,i/4);
                require(a.X*b.X>1.e-9,"folded DIN numeral");
                require(std::abs(v[j].Y)<46. && std::abs(v[j].Z)<89.,"digit outside enamel");
            }
        }
        quads=before;
    }
    // Verify the generated enamel batches rather than a duplicate sign list.
    // Only the distance boards have a 3.56 m wide enamel box at this height.
    int boardCount=0;
    for(int turn:{1,6,11,14})for(int distance:{50,100,150,200}){
        const auto p=circuit.at(shsim::Circuit::TurnS[turn-1]-distance);
        const auto centre=At(p,turn==11?19.45:-19.45,4.96);
        int faces=0;
        for(size_t k=lastWhite;k<white.quadStarts.size();++k){
            const auto* v=white.Positions.data()+white.quadStarts[k];
            const auto q=(v[0]+v[1]+v[2]+v[3])*.0025;
            if((q-centre).Size()<2.1)++faces;
        }
        clearApproach(p.station,0.,55.,centre);
        require(faces==6,"missing or duplicate distance board");
        ++boardCount;
    }
    for(double s:{5022.,5160.,150.}){
        const auto p=circuit.at(s);
        const auto centre=At(p,s==5022.?19.52:18.76,s==5022.?5.02:2.43);
        int faces=0;
        for(size_t k=lastWhite;k<white.quadStarts.size();++k){
            const auto* v=white.Positions.data()+white.quadStarts[k];
            if((v[0]*.01-centre).Size()>2.)continue;
            ++faces;
            for(int j=0;j<4;++j){
                const auto a=v[j]*.01;
                require(circuit.project(a.X,a.Y).offset>17.4,"pit sign enters driving lane");
            }
        }
        clearApproach(s,s==5022.?4.:14.,s==5022.?55.:30.,centre);
        require(faces==(s==5022.?7:12),"missing or duplicate PIT / limiter face");
    }
    std::printf("Driver references: %d braking boards, 3 pit signs and 38 clear approach rays\n",boardCount);
    const int first=grass.Positions.Num();
    AddInfield(circuit,grass);
    const int infield=grass.Positions.Num()-first;
    double setback=1.e6;
    for(int i=first;i<grass.Positions.Num();++i){
        const auto p=grass.Positions[i]*.01;
        setback=std::min(setback,std::abs(circuit.project(p.X,p.Y).offset));
    }
    std::printf("Infield %d vertices, min offset %.2f m\n",infield,setback);
    require(infield<32000 && setback>=19.1,"landscape crosses course");
    // The triangle interior, not just the vertex, must clear the other
    // ribbon of the hairpin. Sample both sides of the same diagonal as UE.
    double clear=100.,area=0.;
    for(int i=first;i<grass.Positions.Num();i+=4){
        const auto a=grass.Positions[i]*.01,b=grass.Positions[i+1]*.01,
                   c=grass.Positions[i+2]*.01,d=grass.Positions[i+3]*.01;
        area+=.5*(std::abs(FVector::CrossProduct(b-a,c-a).Z)+std::abs(FVector::CrossProduct(c-a,d-a).Z));
        const auto p=(a+b+c+d)*.25;
        const auto q=circuit.project(p.X,p.Y);
        if(q.s<260. || q.s>5205.)continue;
        require(FVector::CrossProduct(b-a,c-a).Z*FVector::CrossProduct(c-a,d-a).Z>0.,
                "folded infield strip");
        for(int u=0;u<=8;++u)for(int t=0;t<=8;++t){
            const double x=u*.125,y=t*.125;
            const auto v=x>y?a*(1.-x)+b*(x-y)+c*y:a*(1.-y)+c*x+d*(y-x);
            const auto at=circuit.project(v.X,v.Y);
            if(at.s>=282. && at.s<5181.)clear=std::min(clear,std::abs(at.offset));
        }
    }
    // Measure coverage in square metres when straight stretches share two
    // 3 m spans. A vertex count alone no longer detects a missing slope.
    std::printf("Infield projected area %.0f sq m\n",area);
    require(area>330000. && area<360000.,"missing landscape coverage");
    require(clear>=19.1 && clear<19.25,"Infield intrudes through retaining wall");
    AddBanks(circuit,grass,layers.Turf);
    {
        // Quad() in the test retains corners only. Add the two triangles
        // before querying the same top surface used by the tree generator.
        for(auto* skin:{&grass,&layers.Turf})for(int i:skin->quadStarts)
            skin->Indices.Append({i,i+1,i+2,i,i+2,i+3});
        shsim::PlantGround<FSurface> ground(grass,layers.Turf);
        for(const auto& camera:{shsim::views::bank,shsim::views::park}){
            const double clearance=camera.z-ground.Height(camera.x,camera.y);
            require(clearance>.55 && clearance<1.1,"low landscape lens below grass or too far off bank");
            std::printf("Bank lens clearance %.3f m\n",clearance);
        }
        // Follow the exposed face between T2 and the T3 exit. The original
        // oversized cells were culled here, cutting the bank off vertically.
        double lastZ=0.;
        for(int i=0;i<=160;++i){
            const auto p=At(circuit.at(1040.+i*.25),-24.5,0.);
            const double z=ground.Height(p.X,p.Y);
            require(z>1. && (!i || std::abs(z-lastZ)<.3),"abrupt T2 bank edge");
            lastZ=z;
        }
        double seat=100.,overlap=0.;
        int panels=0;
        auto check=[&](const FSurface& skin,size_t start,size_t end){
            for(size_t j=start;j<end;++j){
                const auto *p=skin.Positions.data()+skin.quadStarts[j];
                if(std::abs(p[3].Z-p[0].Z-117.)>.0001)continue;
                ++panels;
                for(int k=0;k<=30;++k){
                    const auto v=(p[0]+(p[1]-p[0])*(k/30.))*.01;
                    const double soil=ground.Height(v.X,v.Y)-v.Z;
                    seat=std::min(seat,soil);
                    overlap=std::max(overlap,soil);
                }
            }
        };
        check(white,firstWhite,lastWhite);check(red,firstRed,lastRed);
        std::printf("All turns clear %.4f m, %d panels, turf over wall base %.1f to %.1f mm\n",
                    clear,panels,seat*1000.,overlap*1000.);
        require(panels==2679 && seat>.01 && overlap<.14,"soil gap or buried retaining wall");
    }
    AddLandmarks(circuit,white,red,teal,steel,glass);
    FSurface bark;
    AddTrees(circuit,steel,foliage,shade,light,bark);
    require(bark.emittedQuads>12000 && bark.emittedQuads<24000,"missing woody branches");
    AddVenue(circuit,nullptr,nullptr);
    require(uploaded[34]>30000,"articulated crowd");
    for(int slot=18;slot<=31;++slot)require(uploaded[slot]>0,"missing material or start lamp");
    int foliageVertices=0, foliageTriangles=0;
    for(const auto* layer:{&foliage,&light,&shade}){
        require(layer->Positions.size()==layer->Normals.size(),"normal count");
        const auto& triangles=layer->Indices;
        require(triangles.size()%3==0 && !triangles.empty(),"missing leaf triangles");
        for(int index:triangles)require(index>=0 && index<layer->Positions.Num(),"foliage index");
        for(size_t i=0;i<triangles.size();i+=3){
            const auto& p=layer->Positions;
            auto a=p[triangles[i]], b=p[triangles[i+1]], c=p[triangles[i+2]];
            require(FVector::CrossProduct(c-a,b-a).Size()>1.e-4,"invalid foliage triangle");
        }
        for(auto n:layer->Normals)require(std::abs(n.Size()-1.)<1.e-6,"foliage normal");
        foliageVertices+=layer->Positions.Num()-layer->emittedQuads*4;
        foliageTriangles+=static_cast<int>(triangles.size()/3);
    }
    const int vertices=quads*4+foliageVertices+groundVertices+sharedStandVertices+pavingCaps*5;
    require(foliageVertices>145000 && sharedStandVertices>80000,"missing leaf sprays or crowd");
    const int triangles=quads*2+foliageTriangles+groundTriangles+sharedStandTriangles+pavingCaps*4;
    std::printf("Venue geometry: %d vertices, %d triangles, %d shared vegetation vertices, %d ground vertices, %d rail quads\n",
        vertices,triangles,foliageVertices,groundVertices,layers.Rail.Positions.Num()/4);
    // 3.4/3.7 add the garden, gallery and near-field spectator shells.
    // No added per-guest draw calls. The lake has its own material.
    // 4.4/4.7 add 51,668 vertices and 25,834 triangles in existing batches.
    // 5.2 adds 16 staircases, 14 recessed portals and folded lantern curbs.
    // 5.6 adds PTFE surface meshes, radial steelwork and return aisles.
    // Rear concourse, curtain wall and stair footings, at most 28k vertices.
    // Front-row spectator anatomy uses indexed limbs in the stand batches.
    // Budget the extra twelve-sided shoulders, jaw, head, cuffs and thumbs.
    // Additional 51 front-row heads and hands. SurveyTests budgets the
    // separately loaded Blender site without charging it to the static stands.
    // 10.0 adds folded clothing, welded palms and layered faces to the
    // nearest 51 spectators only. Measured delta +113622 V / +158274 T.
    constexpr int portraitVertices=231000+58000+116000,portraitTriangles=342000+91000+160000;
    constexpr int detailedFans=216000;
    // Recessed workshops, spatial trusses, lantern collars and tower crowns.
    // Six instanced Blender profiles add 156572 vertices and 78286 faces.
    constexpr int architecture=80000+162000;
    constexpr int branches=63600,secondaryStands=52000;
    constexpr int seatPans=31*7*19*4;
    constexpr int netting=6842*4, nearCrowd=25000, accessAndWorkshop=76000, service=86000+16000, banking=53000;
    constexpr int hardscape=architecture+branches+secondaryStands+seatPans+
        netting+nearCrowd+accessAndWorkshop+service+banking;
    // Charge both the independently culled caps and the raked bed, chipped
    // kerbs and sealing strips. Repair quads were already counted by Quad().
    constexpr int capBudget=30500,addedQuads=19000;
    require(vertices<1812434+detailedFans+portraitVertices+hardscape+capBudget*5+addedQuads*4 &&
            triangles<1306722+183000+portraitTriangles+hardscape/2+capBudget*4+addedQuads*2,"venue geometry budget exceeded");
    require(road.Positions.Num()>15000 && layers.Scuff.Positions.Num()>600,"track or brake patches missing");
    std::puts("PASS: venue generation, material slots, trackside clearance and budget");
}
