// Local metres. Both sides use the same inboard-to-outboard section
// coordinates. Keep the same winding, seam normals and vertex ordering as
// SculptPod across section boundaries, including changes of material.
template<int32 Rows,int32 Count,class Section>
void ReturnSkin(double Side,FSurface& Outside,FSurface& Inside,int32 Reveal,
                FSurface& Back,Section At,bool CloseRoot,FVector Axis=FVector(1,0,0),
                FSurface* Stripe=nullptr,int32 First=0,int32 End=0)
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
        auto& Base=K<Reveal?Outside:Inside;
        for(int32 J=0;J<Count;++J)
        {
            // Split a band on the actual skin, with shared shading and UVs.
            auto& Skin=Stripe && J>=First && J<End?*Stripe:Base;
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

// The last mould ring is shared with the return. Step 2 is the rival
// contour, including its coarser seam tangent. Dimensions are visual fits.
template<int32 Step=1>
void SculptInlet(FSurface& Lip,FSurface& Carbon,FSurface& Dark,const FPod& Pod,double Side)
{
    constexpr int32 Last=8*FPod::divisions;
    const auto& D=Pod.rings.back();
    const bool Blue=Pod.number==1,Silver=Pod.number==44;
    const double Depth=Blue?.103:Silver?.098:.114;
    std::array<FVector,FPod::around/Step> Seam;
    for(int32 J=0;J<FPod::around/Step;++J)Seam[J]=PodNode(Pod,Last,J*Step,1.);
    auto At=[&](int32 Row,int32 J)
    {
        if(Row<0)return PodNode(Pod,Last-Step,J*Step,Side);
        const int32 K=Row*Step;
        const double Y=Seam[J].Y-D.y,Z=Seam[J].Z-D.z;
        const double V=Z/D.height,U=Y/(D.width*(1.+D.taper*V));
        const double A=UE_DOUBLE_PI*std::min(K,8)/8.;
        const double Blend=.5-.5*std::cos(A);
        constexpr double Stations[]={0.,.093,.254,.564,1.};
        const double T=Stations[std::max(0,K-8)];
        const double Neck=T*T*(3.-2.*T);
        // On the RB20, carry the crown forward into a single swept visor.
        // The underside folds into the carbon tunnel. There is no separate
        // sheet crossing the cooler or overlapping the leading edge.
        const double Edge=(Silver?.014:.020)+(Silver?-.004:-.008)*V;
        const double Sweep=Blue?shsim::coachwork::AeroLip::visor(U,V):Edge*(1.-.28*U*U);
        const double X=D.x+Sweep*std::sin(A)-Depth*T;
        const double Width=1.-(Blue?.048:Silver?.073:.062)*Blend-.117*Neck;
        const double Height=1.-(Blue?.377:Silver?.131:.125)*Blend-(Blue?.062:.101)*Neck;
        return FVector(X,Side*(D.y+Y*Width-.006*Neck),D.z+Z*Height-.001*Neck);
    };
    ReturnSkin<12/Step+1,FPod::around/Step>(Side,Lip,Carbon,6/Step,Dark,At,false);
}

// Separate chassis-side passage. A single surface runs from the root
// down to the swept foot, round the bead and back into a recessed throat.
// Keep the top of the internal passage below the descending pod floor.
template<int32 Step>
void BlueUpright(FSurface& Paint,FSurface& Carbon,FSurface& Shade,double Side)
{
    struct FStation {double X,Y,Z,Width,Height,Lean;};
    constexpr FStation Body[]={
        {-.134,.331,.333,.082,.157,.012},{-.023,.338,.339,.076,.151,.014},
        {.106,.346,.345,.067,.142,.016},{.216,.353,.344,.057,.134,.016},
        {.298,.357,.332,.049,.117,.015},{.352,.360,.329,.043,.116,.014},
        {.391,.362,.328,.039,.115,.013},{.414,.363,.327,.036,.116,.012},
        {.429,.363,.325,.035,.115,.012}};
    auto At=[&](int32 Row,int32 J)
    {
        const int32 K=Row*Step;
        const double Theta=J*Step*UE_DOUBLE_PI/20.;
        auto Power=[](double A){return std::copysign(std::pow(std::abs(A),.53),A);};
        const double U=Power(std::sin(Theta)),V=Power(std::cos(Theta));
        const auto& B=Body[std::clamp(K,0,8)];
        const double A=std::clamp(K-8,0,6)*UE_DOUBLE_PI/6.;
        const double Roll=.5-.5*std::cos(A);
        const double T=std::max(0,K-14)*.5;
        const double Width=B.Width-.006*Roll-.005*T;
        const double Height=B.Height-.015*Roll-.012*T;
        const double X=B.X+.010*std::sin(A)-.062*T+.011*V-.007*(1.-V*V)*(1.-T);
        const double Y=B.Y+B.Lean*V+.003*T+Width*(1.+.12*V)*U;
        return FVector(X-(Row<0?.10:0.),Side*Y,B.Z+Height*V-.006*T);
    };
    ReturnSkin<16/Step+1,40/Step>(Side,Paint,Carbon,10/Step,Shade,At,true);
}

template<int32 Step>
void BlueDucts(FSurface& Paint,FSurface& Carbon,FSurface& Shade,const FPod& Pod,double Side)
{
    SculptInlet<Step>(Paint,Carbon,Shade,Pod,Side);
    BlueUpright<Step>(Paint,Carbon,Shade,Side);
    if constexpr(Step==1)
    {
        // Seat both sets of vanes into their backing plates. The upright
        // back plane is X=.367+.125*(Z-.319), before mirroring.
        for(int32 I=-5;I<=5;++I)
        {
            const double V=I*.155,Z=.319+.088*V;
            const double Y=.366+.012*V,W=.021*(1.+.12*V)-.004*V*V*V*V;
            const FVector A(.385+.011*V,Side*(Y-W),Z),B(A.X,Side*(Y+W),Z);
            const FVector D(-.01835,0.,.004),H(0.,0.,.0014);
            Carbon.Quad(A,B,B+D,A+D,{.004,0.,.012});
            Carbon.Quad(A,A-H,B-H,B,{1.,0.,0.});
            Shade.Quad(A-H,A+D-H,B+D-H,B-H,{-.004,0.,-.012});
        }
        const auto& M=Pod.rings.back();
        for(int32 I=-14;I<=14;++I)
        {
            const double U=I/14.;
            const double Y=M.y-.004+.159*U,H=.0195-.005*U*U*U*U;
            const FVector A(M.x-.059,Side*(Y-.0009),M.z-.001-H);
            const FVector B=A+FVector(0.,Side*.0018,0.),V(0.,0.,2.*H),D(-.0445,0.,0.);
            Carbon.Quad(A,B,B+V,A+V,{1.,0.,0.});
            Shade.Quad(A,A+V,A+V+D,A+D,{0.,-Side,0.});
            Shade.Quad(B,B+V,B+V+D,B+D,{0.,Side,0.});
        }
    }
}

// Four swooping floor-entry fences. Each is a closed two-sided moulding.
// Stagger the throats, rake the top towards the flank and narrow the
// trailing edges. Sink their roots into the upper skin of the floor.
FVector FenceNode(int32 Number,double Side,int32 Index,int32 K,int32 J)
{
    const bool Blue=Number==1,Silver=Number==44;
    const double Front=(Blue?.626:Silver?.599:.644)-Index*(Blue?.056:Silver?.049:.061);
    const double Aft=-.122-.019*Index;
    const double Span=.467+.093*Index;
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
}

template<int32 Step=1>
void FloorFences(FSurface& Carbon,const FPod& Pod,double Side)
{
    for(int32 Index=0;Index<4;++Index)
    {
        auto At=[&](int32 K,int32 J){return FenceNode(Pod.number,Side,Index,K*Step,J*Step);};
        ReturnSkin<16/Step+1,16/Step>(Side,Carbon,Carbon,16/Step,Carbon,At,true);
    }
}
