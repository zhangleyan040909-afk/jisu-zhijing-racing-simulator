// Cross-platform recorder for the actual paint and panel clipping functions.
// All visible geometry arrives through surface indices, including both mirrors.
#include "../Source/Shanghai/Sim/Livery.h"
#include "../Source/Shanghai/Sim/AeroDetail.h"
#include "../Source/Shanghai/Sim/CoachTrim.h"
#include "../Source/Shanghai/Sim/CockpitFit.h"
#include "../Source/Shanghai/Sim/Ingress.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace study {
using namespace shsim::coachwork;
using int32=int;
constexpr double UE_DOUBLE_PI=3.141592653589793;
struct FVector {
    double X,Y,Z;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    static const FVector ZeroVector,ForwardVector;
    FVector operator-()const{return {-X,-Y,-Z};}
    FVector operator*(double t)const{return {X*t,Y*t,Z*t};}
    FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
    FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
    static double DotProduct(FVector a,FVector b){return dot(a,b);}
    double Size()const{return size();}
    double size()const{return std::sqrt(X*X+Y*Y+Z*Z);}
    FVector GetSafeNormal(double eps=1.e-8)const{return size()*size()>eps?*this*(1./size()):ZeroVector;}
    static FVector CrossProduct(FVector a,FVector b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
    static double dot(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
};
const FVector FVector::ZeroVector(0,0,0);
const FVector FVector::ForwardVector(1,0,0);
struct FVector2D {
    double X,Y;
    FVector2D(double x,double y):X(x),Y(y){}
    FVector2D operator*(double t)const{return {X*t,Y*t};}
    FVector2D operator+(FVector2D p)const{return {X+p.X,Y+p.Y};}
    FVector2D operator-(FVector2D p)const{return {X-p.X,Y-p.Y};}
    double Size()const{return std::hypot(X,Y);}
    FVector2D GetSafeNormal()const{return *this*(1./Size());}
};
namespace FMath {
    double Cos(double t){return std::cos(t);}
    double Sin(double t){return std::sin(t);}
    double Lerp(double a,double b,double t){return a+(b-a)*t;}
    int Min(int a,int b){return std::min(a,b);}
    int Max(int a,int b){return std::max(a,b);}
    int CeilToInt(double p){return int(std::ceil(p));}
}
template<class T> void Swap(T& a,T& b){std::swap(a,b);}
template<class T> struct List:std::vector<T>{
    void Add(const T& value){this->push_back(value);}
    int Num()const{return static_cast<int>(this->size());}
    void Append(std::initializer_list<T> args){this->insert(this->end(),args);}
};
#include "../Source/Shanghai/Private/ShanghaiPanelMap.h"
struct FSurface {
    ShanghaiPanel::FLayout Layout;
    List<FVector> Positions,Normals;
    List<int> Indices;
    void Quad(FVector a,FVector b,FVector c,FVector d,FVector desired){
        auto n=FVector::CrossProduct(d-a,b-a).GetSafeNormal(1.e-24);
        if(FVector::dot(n,desired)<0.){Swap(b,d);n=n*(-1.);}
        const int i=Positions.Num();
        for(auto v:{a,b,c,d}){Positions.Add(v*100.);Normals.Add(n);}
        Indices.Append({i,i+1,i+2,i,i+2,i+3});
    }
};
#include "../Source/Shanghai/Private/ShanghaiCarRing.inl"
#include "../Source/Shanghai/Private/ShanghaiSurvivalCell.inl"
#include "../Source/Shanghai/Private/ShanghaiPodShell.inl"
#include "../Source/Shanghai/Private/ShanghaiPodEdges.inl"
#include "../Source/Shanghai/Private/ShanghaiSupports.inl"
template<class Sample,class Surface>
void ClosedRings(int n,int around,bool,Sample sample,Surface target){
    auto point=[&](int i,int j) {
        auto p=sample(i,j%around);return FVector(p.x,p.y,p.z);
    };
    for(int i=0;i<n;++i)for(int j=0;j<around;++j){
        auto a=point(i,j),b=point(i,j+1),c=point(i+1,j+1),d=point(i+1,j);
        target(i,j).Quad(a,b,c,d,FVector::CrossProduct(d-a,b-a));
    }
}
#include "../Source/Shanghai/Private/ShanghaiLettering.inl"
#include "../Source/Shanghai/Private/ShanghaiPaintwork.inl"

void require(bool ok,const char* message){
    if(!ok){std::fprintf(stderr,"Livery failed %s\n",message);std::exit(EXIT_FAILURE);}
}
// The test records the actual coachwork surfaces. The generic cylinders
// and fasteners are checked at their anchors only, outside the skin audit.
using FTyreSection=TyreProfile;
void Tube(FSurface&,FVector a,FVector b,double r){
    require((a-b).size()>r && r>0.,"tube anchors");
}
void RingBolt(FSurface&,FSurface&,FVector point,FVector axis,double r){
    require(point.size()>r && axis.size()>.99 && r>0.,"bolt mounting plane");
}
#include "../Source/Shanghai/Private/ShanghaiCoachTrim.inl"

void inspectTrim(){
    int count=0;
    for(int team=0;team<3;++team)for(double side:{-1.,1.}){
        FSurface halo,line,ink,shell,carbon,accent,metal,dark,shield,trim;
        const auto& style=profiles[team];
        const FPod pod(style);
        RailFinish(halo,line,ink,team,side);
        MirrorBridge(shell,carbon,accent,metal,dark,pod,side);
        SculptDeflector(shield,trim,style.number,side);
        EndTurn(carbon,accent,style,side);
        HeadBolster(dark,carbon,accent,metal,style,side);
        if(team==0){
            BlueFloorEdge<1>(carbon,accent,metal,side);
            BlueFloorEdge<2>(carbon,accent,metal,side);
        }else FloorScroll(carbon,accent,metal,style,side);
        const FRing intake{-.686,0.,1.043,team==0?.137:team==1?.165:.120,
            team==2?.105:.095,team==0?.86:team==1?.62:.72,team==2?-.46:-.09};
        RollDuct(carbon,shell,accent,metal,intake,style.number);
        for(const auto* s:{&halo,&line,&ink,&shell,&carbon,&accent,&dark,&shield,&trim}){
            require(s->Indices.Num()>0,"missing trim");
            for(int i=0;i<s->Indices.Num();i+=3){
                const auto a=s->Positions[s->Indices[i]],b=s->Positions[s->Indices[i+1]];
                const auto c=s->Positions[s->Indices[i+2]];
                const auto n=FVector::CrossProduct(c-a,b-a);
                require(n.size()>1.e-7,"collapsed trim triangle");
                for(int j=0;j<3;++j){
                    const auto p=s->Normals[s->Indices[i+j]];
                    require(std::abs(p.size()-1.)<1.e-8,"invalid trim normal");
                    if(FVector::dot(p,n)<=0.){
                        std::fprintf(stderr,"team=%d side=%.0f pos %.3f %.3f %.3f\n",team,side,a.X,a.Y,a.Z);
                        require(false,"inverted trim normal");
                    }
                }
                ++count;
            }
        }
    }
    std::printf("PASS: %d trim triangles, 3 cars, both sides\n",count);
}
double verify(const FCarPanel& panel,const FSurface& ink,double maxLift,int& count){
    require(ink.Positions.Num()==ink.Normals.Num() && ink.Indices.Num()>=9,"empty transfer");
    for(const auto& normal:ink.Normals)
        require(std::isfinite(normal.size()) && std::abs(normal.size()-1.)<1.e-8,"projected shading normal");
    double area=0.;
    for(int k=0;k<ink.Indices.Num();k+=3){
        const auto a=ink.Positions[ink.Indices[k]],b=ink.Positions[ink.Indices[k+1]],c=ink.Positions[ink.Indices[k+2]];
        const double projected=FVector::CrossProduct(c-a,b-a).Y*panel.Side;
        require(projected>1.e-8,"outward triangle winding");
        area+=projected*.5;
        const auto q=(a+b+c)*(1./3.);
        const FPrintPoint uv{q.X*.01,q.Z*.01};
        bool onSkin=false;
        for(const auto& f:panel.Faces){
            if(uv.x<f.MinX || uv.x>f.MaxX || uv.y<f.MinZ || uv.y>f.MaxZ)continue;
            auto w=f.Screen.locate(uv);
            if(std::min({w.a,w.b,w.c})< -1.e-8)continue;
            const double diff=(q.Y-w.a*f.P[0].Y-w.b*f.P[1].Y-w.c*f.P[2].Y)*panel.Side*10.;
            if(diff>.49 && diff<maxLift+.001){onSkin=true;break;}
        }
        require(onSkin,"paint pierced or floating above skin");
        ++count;
    }
    return area;
}
void inspectTop(){
    FSurface bridge,ink;
    bridge.Quad({1.,.2,.55},{1.6,.2,.47},{1.6,-.2,.49},{1.,-.2,.53},{0.,0.,1.});
    // The bridge and later details can share a section. A top transfer must
    // project only onto the specified index window, and must face upwards.
    const int end=bridge.Indices.Num();
    bridge.Quad({1.,.2,.7},{1.6,.2,.7},{1.6,-.2,.7},{1.,-.2,.7},{0.,0.,1.});
    FCarPanel panel(bridge,0,1.,true,end);
    FPanelInk paint{panel,ink,.95};
    paint.Quad({1.2,-.09},{1.5,-.09},{1.5,.09},{1.2,.09});
    double area=0.;
    for(int i=0;i<ink.Indices.Num();i+=3){
        const auto a=ink.Positions[ink.Indices[i]],b=ink.Positions[ink.Indices[i+1]],c=ink.Positions[ink.Indices[i+2]];
        const auto n=FVector::CrossProduct(c-a,b-a);
        require(n.Z>0. && a.Z<56. && b.Z<56. && c.Z<56.,"bridge number top winding and bounds");
        area+=n.Z*.5;
    }
    require(std::abs(area-540.)<1.e-7,"top transfer lost area or leaked to another component");
}
int checkMap(const FSurface& mesh){
    int covered=0;
    mesh.Layout.Apply(mesh.Positions,mesh.Normals,[&](int i,FVector2D uv,FVector tangent,bool){
        require(i>=0 && i<mesh.Positions.Num(),"mapped vertex index");
        require(std::isfinite(uv.X) && std::isfinite(uv.Y),"invalid panel coordinates");
        require(std::abs(tangent.size()-1.)<1.e-7 &&
                std::abs(FVector::dot(tangent,mesh.Normals[i]))<1.e-7,"invalid fibre basis");
        ++covered;
    });
    for(const auto& q:mesh.Layout.Patches){
        const auto a=mesh.Positions[q.First],b=mesh.Positions[q.First+1];
        const double pitch=(q.Corner[1]-q.Corner[0]).Size();
        require(std::abs(pitch-(a-b).size())<1.e-8,"transverse pitch drifted off mould");
        require(q.Corner[3].X>q.Corner[0].X,"reversed fibre run");
    }
    return covered;
}
void inspectElbows(){
    constexpr double radians=3.141592653589793/180.;
    using namespace shsim::cockpit;
    double maxLateral=0.,maxWrist=0.;
    // The shortest possible elbow distance and longest reach stay within the
    // two-bone solver for the complete approach, column latch and release.
    for(int step=0;step<=480;++step)for(int hand=0;hand<2;++hand) {
        const double time=30.+step/240.;
        const auto c=shsim::ingress::column(time);
        const auto pose=reach(time,hand);
        const double side=hand==0?-1.:1.,theta=pose.roll*radians;
        const double x=-.060+.01*pose.forward;
        const double y=side*(.14+.022*std::cos(theta))-.022*std::sin(theta)+.01*pose.across;
        const double z=-.022*std::cos(theta)-side*.022*std::sin(theta)+.01*pose.rise;
        const double a=c.roll*radians,b=(15.-c.pitch)*radians,h=z*std::cos(a)-y*std::sin(a);
        const FVector palm(spindleX+.01*c.x+x*std::cos(b)+h*std::sin(b),
            .01*c.y+y*std::cos(a)+z*std::sin(a),spindleZ+.01*c.z-x*std::sin(b)+h*std::cos(b));
        const double d=(palm-FVector(-.51,side*.185,.76)).size();
        require(d>.02 && d<.60,"hand out of reach during column coupling");
        if(time>=31.82)require(std::abs(palm.Y-side*.162)<1.e-7,"hand missed seated grip");
    }
    for(double side:{-1.,1.})for(int degree=-450;degree<=450;++degree){
        const double angle=degree*radians,h=-side*.162*std::sin(angle)-.022*std::cos(angle);
        const FVector wrist(spindleX-.06*std::cos(15.*radians)+h*std::sin(15.*radians),
            side*.162*std::cos(angle)-.022*std::sin(angle),spindleZ+.06*std::sin(15.*radians)+h*std::cos(15.*radians));
        const FVector shoulder(-.51,side*.185,.76);
        const auto axis=(wrist-shoulder).GetSafeNormal(1.e-18);
        const double distance=(wrist-shoulder).size(),reach=(distance*distance+.31*.31-.29*.29)/(2.*distance);
        const FVector pole(0.,side*shsim::cockpit::elbowPole(side*wrist.Y*100.),-1.);
        const auto out=(pole-axis*FVector::dot(axis,pole)).GetSafeNormal(1.e-18);
        const auto elbow=shoulder+axis*reach+out*std::sqrt(.31*.31-reach*reach);
        require(std::abs((elbow-wrist).size()-.29)<1.e-7,"grip stretch");
        maxLateral=std::max(maxLateral,std::abs(elbow.Y));
        maxWrist=std::max(maxWrist,wrist.Z);
    }
    require(maxWrist+.044<.985,"upper cuff crossed driver eye line");
    require(maxLateral<.274,"sleeve clearance at coaming");
    std::printf("PASS 1802 steering poses, max lateral elbow %.4f m\n",maxLateral);
}
void inspectCell(int team){
    const auto& car=profiles[team];
    const double z=team==0?.398:team==1?.421:.386;
    const FRing hood{1.056,0,z+.024,car.nose.waist+.061,.147,.39};
    const FRing end{1.702,0,z-.007,car.nose.waist+.022,.112,.40};
    const FCellGrid grid(car,hood,end);
    FSurface body,accent,lining,joint;
    for(auto* s:{&body,&accent,&lining})s->Layout.Enabled=true;
    FSurface piping;
    grid.Emit(body,accent,lining,joint,team==0?15:team==1?12:14,team?&piping:nullptr);
    require((piping.Indices.Num()>0)==(team>0),"team coaming trim");
    require(checkMap(body)+checkMap(accent)+checkMap(lining)==grid.Row.back()*FCellGrid::Count*4,
            "unmapped cell surface");
    for(int i=0;i<FCellGrid::Count;++i){
        const double arc=i<=25?grid.Arc(i):40.-grid.Arc(50-i);
        const int a=int(arc);
        const auto p=end.Point(a)*(1.-(arc-a))+end.Point(a+1)*(arc-a);
        require((p-grid.Skin.back()[i]).size()<1.e-10,"gap in nose seam");
        require(std::abs(grid.Normals.back()[i].size()-1.)<1.e-8,"invalid seam normal");
    }
    FSurface halo,seal;
    for(double side:{-1.,1.})RailSocket(halo,seal,side);
    HaloPillar(halo,seal);
    int triangles=0,bad=0;
    for(const auto* s:{&body,&accent,&lining,&joint,&halo,&seal}){
        require(s->Indices.Num()>0,"missing survival-cell section");
        for(int j=0;j<s->Indices.Num();j+=3){
            const auto a=s->Positions[s->Indices[j]],b=s->Positions[s->Indices[j+1]],c=s->Positions[s->Indices[j+2]];
            const auto n=FVector::CrossProduct(c-a,b-a);
            require(n.size()>1.e-7,"degenerate coaming triangle");
            for(int k=0;k<3;++k){
                const auto v=s->Normals[s->Indices[j+k]];
                require(std::abs(v.size()-1.)<1.e-8,"invalid coaming normal");
                const double dot=FVector::dot(n,v)/n.size();
                if(dot<.01 && bad++<12)
                    std::fprintf(stderr,"cell x=%f y=%f z=%f dot=%f\n",a.X,a.Y,a.Z,dot);
            }
            ++triangles;
        }
    }
    require(!bad,"back-facing coaming normal");
    for(int k=grid.Row[6];k<=grid.Row[10];++k)for(int i=0;i<=5;++i){
        const auto p=grid.Skin[k][i];
        const auto well=shsim::cockpit::well[i];
        require(std::hypot(p.Y-well.y,p.Z-well.z)<1.e-9,"seat opening changed");
    }
    std::printf("PASS %d survival cell and halo triangles, 50 nose joins\n",triangles);
}
template<int Step>
void inspectBlueDucts(const FPod& pod,double side){
    FSurface paint,carbon,dark;
    paint.Layout.Enabled=carbon.Layout.Enabled=Step==1;
    BlueDucts<Step>(paint,carbon,dark,pod,side);
    if(Step==1)require(checkMap(paint)+checkMap(carbon)==4*(12*80+16*40),"incomplete duct UVs");
    int count=0;
    for(const auto* s:{&paint,&carbon,&dark}){
        for(int i=0;i<s->Indices.Num();i+=3){
            const auto a=s->Positions[s->Indices[i]],b=s->Positions[s->Indices[i+1]],c=s->Positions[s->Indices[i+2]];
            const auto face=FVector::CrossProduct(c-a,b-a);
            require(face.size()>1.e-7,"collapsed duct triangle");
            for(int j=0;j<3;++j){
                const auto n=s->Normals[s->Indices[i+j]];
                require(std::abs(n.size()-1.)<1.e-8 && FVector::dot(n,face)>.03*face.size(),
                        "folded duct surface");
            }
            ++count;
        }
    }
    // Separate the two actual generated assemblies, in recorder centimetres.
    FSurface upper,liner,blank,lower,throat,back;
    SculptInlet<Step>(upper,liner,blank,pod,side);
    BlueUpright<Step>(lower,throat,back,side);
    double bottom=100.,top=0.,nose=0.,lip=0.;
    for(auto* s:{&upper,&liner,&blank})for(auto p:s->Positions){
        bottom=std::min(bottom,p.Z);
        nose=std::max(nose,p.X);
    }
    for(auto* s:{&lower,&throat,&back})for(auto p:s->Positions){
        // The aft fairing is bedded into the pod. Check the exposed
        // lip and the complete passage against the horizontal duct.
        if(s==&throat || p.X>=35.1)top=std::max(top,p.Z);
        lip=std::max(lip,p.X);
    }
    require(bottom-top>.8 && bottom-top<2.,"vertical inlet intrudes into main duct or sits too low");
    require(nose-lip>7.5 && nose<54.,"visor overhang");
    if constexpr(Step==1){
        // All three faces of each fin must reach a backing plate. Check
        // actual recorded roots against the two planes, not the front view.
        const int start=liner.Positions.Num()+throat.Positions.Num();
        const int shadow=blank.Positions.Num()+back.Positions.Num();
        require(carbon.Positions.Num()==start+11*8+29*4 && dark.Positions.Num()==shadow+11*4+29*8,
                "incomplete vane set");
        // Quad reverses winding on one side. Locate the two rear corners
        // by depth instead of relying on the recorder's vertex order.
        auto seated=[](const FSurface& mesh,int first,bool upright){
            int roots=0;
            for(int j=0;j<4;++j){
                const auto p=mesh.Positions[first+j];
                const double plane=upright?36.7+.125*(p.Z-31.9):35.1;
                if(plane-p.X>.01 && plane-p.X<.12)++roots;
            }
            require(roots==2,"fin root is not seated on back plate");
        };
        for(int i=0;i<11;++i){
            seated(carbon,start+8*i,true);
            seated(dark,shadow+4*i,true);
        }
        for(int i=0;i<58;++i)seated(dark,shadow+44+4*i,false);
    }
    require(count<(Step==1?3800:1000),"duct mesh budget");
    std::printf("RB20 step %d side %.0f: %d triangles, vertical separation %.2f mm, overhang %.2f mm\n",
                Step,side,count,(bottom-top)*10.,(nose-lip)*10.);
}
void inspectPodEdges(const FPod& pod,double side,const FSurface& skin){
    FSurface lip,inner,back,fences,mirror,cap,stalk,seal,arm,socket;
    for(auto* s:{&lip,&inner,&fences,&mirror,&cap,&stalk,&seal,&arm,&socket})s->Layout.Enabled=true;
    if(pod.number==1){
        inspectBlueDucts<1>(pod,side);
        inspectBlueDucts<2>(pod,side);
    }
    SculptInlet(lip,inner,back,pod,side);
    FloorFences(fences,pod,side);
    SculptMirror(mirror,cap,stalk,seal,pod,side);
    const FVector axle(1.8,.660*side,.231),pickup(1.316,.084*side,.327);
    SculptLink(arm,socket,pickup,axle,.046,.012);
    double minDot=1.;
    int triangles=0;
    for(const auto* s:{&lip,&inner,&back,&fences,&mirror,&cap,&stalk,&seal,&arm,&socket}){
        require(s->Indices.Num()>0,"empty return mesh");
        if(s!=&back)require(checkMap(*s)>0,"missing part coordinate stream");
        for(int j=0;j<s->Indices.Num();j+=3){
            const auto a=s->Positions[s->Indices[j]],b=s->Positions[s->Indices[j+1]],c=s->Positions[s->Indices[j+2]];
            const auto face=FVector::CrossProduct(c-a,b-a);
            require(face.size()>1.e-7,"collapsed return triangle");
            for(int k=0;k<3;++k){
                const auto n=s->Normals[s->Indices[j+k]];
                require(std::abs(n.size()-1.)<1.e-8,"invalid return normal");
                const auto align=FVector::dot(face,n)/face.size();
                if(align<=.03)std::fprintf(stderr,"body %d side %.0f tri %d dot %.4f\n",
                    pod.number,side,triangles,align);
                require(align>.03,"inverted face against shared normal");
                minDot=std::min(minDot,align);
            }
            ++triangles;
        }
    }
    const int last=4*(8*FPod::divisions-1)*FPod::around;
    for(int j=0;j<FPod::around;++j){
        const int a=4*j,b=last+a+3;
        require((skin.Positions[b]-lip.Positions[a]).size()<1.e-8,"disconnected intake seam");
        require((skin.Normals[b]-lip.Normals[a]).size()<1.e-8,"hard crease at intake seam");
    }
    for(int j=0;j<48;++j){
        const auto angle=j*UE_DOUBLE_PI/24.;
        const FVector gasket(.191,side*(.569+.103*std::sin(angle)),.727+.043*std::cos(angle));
        require((mirror.Positions[j*4+(side<0.?1:0)]-gasket*100.).size()<1.e-8,"gap at mirror lens");
    }
    const int end=socket.Positions.Num()-4;
    require((socket.Positions[end]-axle*100.).size()<1.e-8,"link socket moved off its mount");
    const double mouth=100.*pod.rings.back().x;
    const int rolled=4*(4*FPod::around)+(side<0.?1:0);
    const double top=lip.Positions[rolled].X,base=lip.Positions[rolled+2*FPod::around].X;
    require(top>mouth && base>mouth && (pod.number==1 ? top>base+.9 : base>top+.6),
            "upper and lower lip projections must follow the team-specific brow");
    for(auto p:back.Positions)require(p.X<mouth-9.0,"inlet back must be behind cooler");
    for(auto p:fences.Positions)require(p.Z>7. && p.Z<29. && side*p.Y>45. && side*p.Y<82.,
                                        "fence left its floor envelope");
    std::printf("Body %d side %.0f: %d inlet, fence, mirror and link triangles, min dot %.3f\n",pod.number,side,triangles,minDot);
}
void inspectAnchors(){
    for(const auto& body:profiles)for(double side:{-1.,1.}){
        FPod pod(body);
        FSurface skin;
        skin.Layout.Enabled=true;
        SculptPod(skin,pod,side,false);
        require(checkMap(skin)==48*80*4,"not all mould chords unwrapped");
        inspectPodEdges(pod,side,skin);
        for(int i=0;i<8*FPod::divisions;++i)for(int j=0;j<FPod::around;++j){
            const int first=4*(i*FPod::around+j);
            const auto a=skin.Positions[first],b=skin.Positions[first+1],c=skin.Positions[first+2],d=skin.Positions[first+3];
            for(double v:{.15,.77}){
                const double u=.35;
                const auto expected=u<v?a*(1.-v)+b*(v-u)+c*u:a*(1.-u)+c*v+d*(u-v);
                const auto actual=PodAt(pod,(i+u)/FPod::divisions,(j+(side>0.?v:1.-v))*.5,side,0.);
                require((actual*100.-expected).size()<1.e-5,"vent anchor crossed panel diagonal");
            }
        }
    }
}
void run(){
    inspectElbows();
    inspectTrim();
    for(int i=0;i<3;++i)inspectCell(i);
    inspectTop();
    inspectAnchors();
    // Clip a square onto two triangles with opposite windings. The projected
    // area is invariant even for strokes exactly on an edge or shared vertex.
    using namespace transfer;
    for(double side:{-1.,1.}){
        const Triangle tri({0.,0.},{side,0.},{0.,1.});
        double total=0.;
        for(double d:{0.,.13,.4,1.}){
            auto emit=[&](Weight p,Weight q,Weight r){
                auto project=[&](Weight w){return tri.p[0]*w.a+tri.p[1]*w.b+tri.p[2]*w.c;};
                total+=std::abs(cross(project(q)-project(p),project(r)-project(p)))*.5;
            };
            total=0.;
            tri.clip({-side,-1.},{2.*side,-1.},{side*d,2.},emit);
            tri.clip({side*d,2.},{-side,2.},{-side,-1.},emit);
            require(std::abs(total-.5)<1.e-10,"clip coverage");
        }
    }
    int count=0;
    for(bool low:{false,true})for(double side:{-1.,1.}){
        const auto& body=profiles[0];
        FPod pod(body);
        FSurface shell,red,gold,ink,keel;
        SculptPod(shell,pod,side,low,&keel);
        require(keel.Indices.Num()>0,"blue car lower carbon");
        const FCarPanel flank(shell,0,side);
        BlueFlank(flank,gold,red,ink,low);
        const auto letters=verify(flank,ink,1.22,count);
        require(letters>190. && letters<620.,"name registration in square cm");
        verify(flank,gold,.8,count);
        verify(flank,red,.8,count);
        FSurface cowling,shade,sun,charge,metal,carbon;
        SplitCooler(cowling,carbon,shade,charge,sun,metal,side,low);
        const FCarPanel outer(cowling,0,side);
        const auto disk=verify(outer,sun,1.84,count);
        require(disk>425. && disk<468.,"sun registration");
        verify(outer,charge,1.54,count);
        std::printf("RB20 side %.0f low %d word %.1f gold %.1f cm2\n",side,int(low),letters,disk);
    }
    for(int team:{1,2})for(bool low:{false,true})for(double side:{-1.,1.}){
        const auto& body=profiles[team];
        FPod pod(body);
        FSurface shell,primary,secondary,base,ink,returns;
        SculptPod(shell,pod,side,low,&returns);
        require(returns.Indices.Num()>0,"silver crown and red car lower carbon");
        const FCarPanel flank(shell,0,side);
        if(team==1)W15Flank(flank,primary,secondary,base,ink,low);
        else SF24Flank(flank,primary,secondary,base,ink,low);
        const auto letters=verify(flank,ink,1.26,count);
        require(letters>180. && letters<620.,"team lettering coverage");
        verify(flank,primary,1.,count);
        verify(flank,secondary,1.,count);
        verify(flank,base,1.,count);
        EngineDeck deck(body);
        const int step=low?2:1;
        FSurface dome;
        ClosedRings((EngineDeck::count-1)/step,EngineDeck::around/step,false,
            [&](int i,int j){return deck.sample(i*step,j*step);},
            [&](int,int)->FSurface&{return dome;});
        FCarPanel cap(dome,0,side);
        FSurface paint,accent,other,metal;
        DeckMarkings(cap,paint,accent,other,metal,team==1,low);
        double coverage=verify(cap,team==1?paint:accent,1.,count);
        coverage+=verify(cap,team==1?metal:other,1.,count);
        std::printf("%s side %.0f low %d word %.1f deck %.1f cm2\n",team==1?"W15":"SF24",side,int(low),letters,coverage);
    }
    std::printf("PASS: %d clipped, outward-facing artwork triangles\n",count);
}
}
int main(){study::run();}
