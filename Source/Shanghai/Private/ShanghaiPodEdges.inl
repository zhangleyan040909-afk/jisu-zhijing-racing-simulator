// Local metres. Both sides use the same inboard-to-outboard section
// coordinates. Keep the same winding, seam normals and vertex ordering as
// SculptPod across section boundaries, including changes of material.
template<int32 Rows,int32 Count,class Section>
void ReturnSkin(double Side,FSurface& Outside,FSurface& Inside,int32 Reveal,
                FSurface& Back,Section At,bool CloseRoot,FVector Axis=FVector(1,0,0))
{
    using FLoop=std::array<FVector,Count>;
    std::array<FLoop,Rows> Points,Normals;
    for(int32 K=0;K<Rows;++K)for(int32 J=0;J<Count;++J)
        Points[K][J]=At(K,J);
    for(int32 K=0;K<Rows;++K)for(int32 J=0;J<Count;++J)
    {
        const auto U=K==0?Points[0][J]-At(-1,J):
            Points[K==Rows-1?K:K+1][J]-Points[K-1][J];
        const auto V=Points[K][(J+1)%Count]-Points[K][(J+Count-1)%Count];
        Normals[K][J]=FVector::CrossProduct(U,V).GetSafeNormal(1.e-20)*Side;
    }
    const ShanghaiPanel::FChart Chart(Outside.Layout.Enabled,Rows,Count,Points);
    for(int32 K=0;K<Rows-1;++K)
    {
        auto& Skin=K<Reveal?Outside:Inside;
        for(int32 J=0;J<Count;++J)
        {
            const int32 Next=(J+1)%Count,A=Side>0.?J:Next,B=Side>0.?Next:J;
            const auto P=Points[K][A],Q=Points[K][B],R=Points[K+1][B],T=Points[K+1][A];
            Skin.Quad(P,Q,R,T,FVector::CrossProduct(T-P,Q-P));
            Chart.Record(Skin,K,A,B);
            const int32 N=Skin.Normals.Num()-4;
            Skin.Normals[N]=Normals[K][A]; Skin.Normals[N+1]=Normals[K][B];
            Skin.Normals[N+2]=Normals[K+1][B]; Skin.Normals[N+3]=Normals[K+1][A];
        }
    }
    auto Close=[&](int32 K,double Direction)
    {
        const auto& Ring=Points[K];
        const auto Centre=(Ring[0]+Ring[Count/2])*.5;
        for(int32 J=0;J<Count;J+=2)
            Back.Quad(Centre,Ring[J],Ring[J+1],Ring[(J+2)%Count],Axis*Direction);
    };
    if(CloseRoot)Close(0,-1.);
    Close(Rows-1,1.);
}

// Fold the actual last mould ring into the intake. The upper edge advances
// under the RB20 visor. The other cars favour the projecting lower shelf.
// These returns are visual fits to the existing body studies, in metres.
void SculptInlet(FSurface& Lip,FSurface& Carbon,FSurface& Dark,const FPod& Pod,double Side)
{
    constexpr int32 Last=8*FPod::divisions;
    const auto& D=Pod.rings.back();
    const bool Blue=Pod.number==1,Silver=Pod.number==44;
    const double Depth=Blue?.103:Silver?.098:.114;
    std::array<FVector,FPod::around> Seam;
    for(int32 J=0;J<FPod::around;++J)Seam[J]=PodNode(Pod,Last,J,1.);
    auto At=[&](int32 K,int32 J)
    {
        if(K<0)return PodNode(Pod,Last-1,J,Side);
        const double Y=Seam[J].Y-D.y,Z=Seam[J].Z-D.z;
        const double V=Z/D.height,U=Y/(D.width*(1.+D.taper*V));
        const double Edge=(Blue?.017:Silver?.014:.020)+(Blue?.007:Silver?-.004:-.008)*V;
        const double Sweep=Edge*(1.-.28*U*U);
        const double A=UE_DOUBLE_PI*std::min(K,8)/8.;
        const double Blend=.5-.5*std::cos(A);
        // Roll into a rounded throat before easing towards the recessed
        // cooler. A shallow shoulder keeps the opening clear of the vanes.
        constexpr double Stations[]={0.,.093,.254,.564,1.};
        const double T=Stations[std::max(0,K-8)];
        const double Neck=T*T*(3.-2.*T);
        const double X=D.x+Sweep*std::sin(A)-Depth*T;
        const double Width=1.-(Blue?.064:Silver?.073:.062)*Blend-.117*Neck;
        const double Height=1.-(Blue?.174:Silver?.131:.125)*Blend-.101*Neck;
        return FVector(X,Side*(D.y+Y*Width-.006*Neck),D.z+Z*Height-.001*Neck);
    };
    ReturnSkin<13,FPod::around>(Side,Lip,Carbon,6,Dark,At,false);
}

// Four swooping floor-entry fences. Each is a closed two-sided moulding.
// Stagger the throats, rake the top towards the flank and narrow the
// trailing edges. Sink their roots into the upper skin of the floor.
void FloorFences(FSurface& Carbon,const FPod& Pod,double Side)
{
    const bool Blue=Pod.number==1,Silver=Pod.number==44;
    for(int32 Index=0;Index<4;++Index)
    {
        const double Front=(Blue?.626:Silver?.599:.644)-Index*(Blue?.056:Silver?.049:.061);
        const double Aft=-.122-.019*Index;
        const double Span=.467+.093*Index;
        auto At=[&](int32 K,int32 J)
        {
            const double T=K/16.,Arc=UE_DOUBLE_PI*J/8.;
            const double U=std::copysign(std::pow(std::abs(std::sin(Arc)),.54),std::sin(Arc));
            const double V=std::copysign(std::pow(std::abs(std::cos(Arc)),.54),std::cos(Arc));
            const double Curve=4.*T*(1.-T);
            const double H=.074+.035*(1.-T)+(.086-.008*Index)*Curve*(.69+.65*T);
            const double Root=.076+.006*T;
            const double Rake=(Blue?.019:Silver?.012:.022)*(.32+.68*Curve);
            const double Centre=Span+.047*(1.-T)+(Blue?.014:Silver?.009:.020)*Curve;
            const double Thickness=.0014+.001*T+.004*Curve;
            return FVector(Aft+(Front-Aft)*T,Side*(Centre+.5*(1.+V)*Rake+U*Thickness),
                           Root+.5*(1.+V)*H);
        };
        ReturnSkin<17,16>(Side,Carbon,Carbon,16,Carbon,At,true);
    }
}
