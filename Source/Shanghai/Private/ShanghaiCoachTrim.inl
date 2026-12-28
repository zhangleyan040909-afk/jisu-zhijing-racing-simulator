// Inside ShanghaiCoachwork. The outer fairing is integral to the carbon
// rail. Lettering and bands follow the same arc and camera visibility.
void RailFinish(FSurface& Halo,FSurface& Line,FSurface& Ink,int32 Variant,double Side)
{
    namespace Trim=shsim::coachwork::trim;
    const int32 Number=shsim::coachwork::profiles[Variant].number;
    auto Guide=[&](double T)
    {
        const auto A=shsim::coachwork::HaloPoint::at(T);
        return FVector(A.x,Side*A.y,A.z);
    };
    // Project onto the curved upper-inboard face of the tube. The two
    // half rails use opposite lettering directions when seen from behind.
    auto Point=[&](double T,double Angle,double Lift)
    {
        const FVector C=Guide(T);
        const FVector Axis=(Guide(T+.0001)-Guide(T-.0001)).GetSafeNormal();
        const FVector Across=FVector::CrossProduct({-.93,-Side*.20,.54},Axis).GetSafeNormal();
        const FVector Up=FVector::CrossProduct(Axis,Across);
        return C+(Up*std::cos(Angle)+Across*(Side*std::sin(Angle)))*(Trim::radius(T)+Lift);
    };
    const FVector View(-.93,-Side*.20,.54);
    TeamWord(Ink,Variant,[&](double U,double V){
        return Point(.666+Side*(.5-U)*.223,.58-.116*V,.00105);
    },View);
    // Recessed end marks at the root and a short diagonal flash towards
    // the centre. Subdivide the wrap to avoid cutting chords through the rail.
    for(int32 Mark=0;Mark<4;++Mark)
    {
        const double Start=Mark==0?.519:.794+.027*(Mark-1);
        const double Width=Mark==0?.009:.016-.002*(Mark-1);
        for(int32 K=0;K<7;++K)
        {
            auto P=[&](int32 J,double D){
                const double A=J*.186-.65;
                return Point(Start+.014*A+D,A,.001);
            };
            (Mark==3?Ink:Line).Quad(P(K,0.),P(K,Width),P(K+1,Width),P(K+1,0.),View);
        }
    }
    // Slender fairing rising out of the aft half of the tube.
    for(int32 I=0;I<24;++I)
    {
        auto Edge=[&](int32 J,double A,double Scale){
            const double U=J/24.;
            return Point(.511+.353*U,A,-.0014+Scale*Trim::fairing(Number,U));
        };
        const auto A=Edge(I,1.26,0.),B=Edge(I+1,1.26,0.);
        const auto C=Edge(I+1,1.39,1.),D=Edge(I,1.39,1.);
        const auto E=Edge(I+1,1.54,0.),F=Edge(I,1.54,0.);
        Halo.Quad(A,B,C,D,View);
        Halo.Quad(D,C,E,F,-View);
        Line.Quad(Point(.511+.353*I/24.,.89,.0008),Point(.511+.353*(I+1)/24.,.89,.0008),
                  Point(.511+.353*(I+1)/24.,1.038,.0008),Point(.511+.353*I/24.,1.038,.0008),View);
    }
}

// A thin, slotted bridge curls back into the ends of each mirror shell.
// The outboard root lands on the pod and the diagonal arm on the cockpit.
void MirrorBridge(FSurface& Shell,FSurface& Carbon,FSurface& Edge,
                  FSurface& Alloy,FSurface& Dark,const FPod& Pod,double Side)
{
    const auto Cap=shsim::coachwork::trim::mirror(Pod.number);
    constexpr int32 Steps=40;
    auto Rail=[&](int32 K){return Cap.point(2.*K/Steps-1.);};
    auto Position=[&](int32 K){
        const auto P=Rail(K);
        return FVector(P.x,Side*P.y,P.z);
    };
    // A moving section frame carries thickness around both folded ends.
    // Positive offset is outward, including where the surface turns down.
    auto Point=[&](int32 K,double U,double V){
        const auto R=Rail(K);
        const FVector Tangent=Position(FMath::Min(K+1,Steps))-Position(FMath::Max(0,K-1));
        const FVector N=FVector::CrossProduct(FVector::ForwardVector,Tangent).GetSafeNormal()*Side;
        return Position(K)+FVector(U*R.chord,0.,0.)+N*((V-.4*U)*R.thickness);
    };
    for(int32 K=0;K<Steps;++K)
    {
        const FVector N=Point(K,0.,1.)-Point(K,0.,0.);
        auto Skin=[&](FSurface& Mat,double U,double V,double X,double Z,FVector Normal){
            Mat.Quad(Point(K,U,V),Point(K+1,U,V),Point(K+1,X,Z),Point(K,X,Z),Normal);
        };
        Skin(Shell,-.79,.8,.65,1.,N);
        Skin(Carbon,.65,1.,1.,.29,N);
        Skin(Carbon,1.,.29,.68,-.88,{1.,0.,0.});
        Skin(Carbon,.68,-.88,-1.,-.22,-N);
        Skin(Edge,-1.,-.22,-.79,.8,{-1.,0.,0.});
    }
    // The lower strut and upper bridge form a narrow V in elevation.
    const FVector Root(.144,Side*Cap.reach,.649),Tip=Point(6,.0,-.5);
    SculptLink(Carbon,Dark,Root,Tip,.026,.0054);
    RingBolt(Alloy,Carbon,Point(6,.0,1.12),{0.,0.,1.},.0044);
    RingBolt(Alloy,Carbon,Point(Steps-6,.0,1.12),{0.,0.,1.},.0044);
    if(Pod.number!=44)
        SculptLink(Carbon,Dark,{.225,Side*.605,.752},Point(26,0.,0.),.008,.0035);
}

// Raised splitter cheeks mate with the curved mouth rather than crossing
// the opening as one round bar. Leave the inner throat dark at depth.
void RollDuct(FSurface& Carbon,FSurface& Shell,FSurface& Trim,FSurface& Alloy,
              const FRing& Mouth,int32 Number)
{
    for(double Side:{-1.,1.})
    {
        const double Base=Number==1?.047:Number==44?.067:.013;
        const double Apex=Number==1?.064:Number==44?.079:.008;
        const FVector A(Mouth.X-.003,Side*Base,Mouth.Z-Mouth.Height*.86);
        const FVector B(Mouth.X-.003,Side*Apex,Mouth.Z+Mouth.Height*.86);
        const FVector U(0,Side*.004,0),D(-.054,0,0.);
        Carbon.Quad(A-U,A+U,B+U,B-U,{1,0,0});
        Carbon.Quad(A+U,A+D+U,B+D+U,B+U,{0,Side,0});
        Carbon.Quad(A-U,A+D-U,B+D-U,B-U,{0,-Side,0});
        Tube(Trim,A,B,.0027);
        // An exposed aramid return on the outer collar and two fixing pins.
        auto Bead=[&](int32 J,double X,double R){
            const auto P=Mouth.Point(Side<0.?40-J:J);
            return P+FVector(X,R*P.Y,R*(P.Z-Mouth.Z));
        };
        for(int32 J=0;J<20;++J)
        {
            const FVector Out=Bead(J,0.,0.)-FVector(Mouth.X,0.,Mouth.Z);
            Carbon.Quad(Bead(J,0.,0.),Bead(J+1,0.,0.),Bead(J+1,-.018,.074),Bead(J,-.018,.074),Out);
            Trim.Quad(Bead(J,-.018,.074),Bead(J+1,-.018,.074),Bead(J+1,-.023,.077),Bead(J,-.023,.077),Out);
            Shell.Quad(Bead(J,-.023,.077),Bead(J+1,-.023,.077),Bead(J+1,-.042,.02),Bead(J,-.042,.02),Out);
        }
        for(int32 J:{8,12})RingBolt(Alloy,Carbon,Bead(J,-.014,.064),{0,Side,0},.004);
    }
}

// Guard coordinates are in the non-spinning hub frame. The outer lip
// never falls inside the swept tyre radius, even at the two closed ends.
void SculptDeflector(FSurface& Carbon,FSurface& Line,int32 Number,double Side)
{
    namespace Trim=shsim::coachwork::trim;
    constexpr int32 Steps=Trim::Shield::steps;
    const double Y=.008-FTyreSection::fitted(true).inner();
    constexpr int32 Columns=10;
    using FRib=std::array<FVector,Columns>;
    std::array<FRib,Steps+1> Nodes;
    for(int32 I=0;I<=Steps;++I)
    {
        const auto R=Trim::deflector(Number,double(I)/Steps);
        const FVector Radial(std::sin(R.angle),0.,std::cos(R.angle));
        auto At=[&](double U,double H){
            return FVector(0,Side*(Y+U),0)+Radial*(R.radius+H);
        };
        Nodes[I]={{
            At(R.inside,-R.skirt), At(R.inside,-.004), At(R.inside+.004,0.),
            At(R.inside+.010,.0006), At(R.outside-.016,.0007), At(R.outside-.008,.0003),
            At(R.outside,-.001), At(R.outside-.001,-.004), At(R.inside+.006,-.006),
            At(R.inside+.004,-R.skirt)
        }};
    }
    for(int32 I=0;I<Steps;++I)
    {
        for(int32 J=0;J<Columns;++J)
        {
            const int32 K=(J+1)%Columns;
            const auto& A=Nodes[I][J];const auto& B=Nodes[I+1][J];
            const auto& C=Nodes[I+1][K];const auto& D=Nodes[I][K];
            auto& Skin=J==4 || (J==3 && I>=5 && I<7)?Line:Carbon;
            Skin.Quad(A,B,C,D,FVector::CrossProduct(B-A,D-A)*Side);
            // Keep the crosswise creases, blend highlights along the arch.
            const int32 Start=Skin.Normals.Num()-4;
            auto Normal=[&](int32 U){
                const auto Along=Nodes[FMath::Min(U+1,Steps)][J]-Nodes[FMath::Max(U-1,0)][J];
                const auto Across=Nodes[U][K]-Nodes[U][J];
                return FVector::CrossProduct(Along,Across).GetSafeNormal(1.e-18)*Side;
            };
            Skin.Normals[Start]=Normal(I);
            Skin.Normals[Start+1]=Normal(I+(Side>0.?0:1));
            Skin.Normals[Start+2]=Normal(I+1);
            Skin.Normals[Start+3]=Normal(I+(Side>0.?1:0));
        }
    }
    for(int32 I:{0,Steps})
    {
        const auto& Edge=Nodes[I];
        const auto Facing=Edge[0]-Nodes[I?I-1:1][0];
        Carbon.Quad(Edge[0],Edge[1],Edge[8],Edge[9],Facing);
        Carbon.Quad(Edge[1],Edge[2],Edge[3],Edge[8],Facing);
        Carbon.Quad(Edge[3],Edge[4],Edge[5],Edge[8],Facing);
        Carbon.Quad(Edge[5],Edge[6],Edge[7],Edge[8],Facing);
    }
    const FVector Seat(-.017,Side*(Y-.009),.109);
    SculptLink(Carbon,Carbon,Seat,Nodes[14][0],.019,.006);
    SculptLink(Carbon,Carbon,Seat,Nodes[23][0],.012,.004);
}

// Short endplate canard with a drooping outboard lip. Share the fence's
// sampled flange at each X so the return remains seated on all three cars.
void EndTurn(FSurface& Carbon,FSurface& Edge,const BodyProfile& Style,double Side)
{
    const auto G=shsim::coachwork::trim::edgeGuide(Style.number);
    auto Point=[&](int32 K,double U,double Offset){
        const double T=K/18.,B=4.*T*(1.-T);
        const double X=G.x+G.leading*T-U*.017*B;
        const double Y=Style.front.flange(X)+.008+G.span*U*(.13+.87*B);
        return FVector(X,Side*Y,G.z-.028*T+.022*B-.013*B*U*U+Offset);
    };
    for(int32 K=0;K<18;++K)
    {
        for(double Height:{.002,-.002})for(int32 J=0;J<4;++J)
        {
            auto& Face=Height>0. && J==3?Edge:Carbon;
            Face.Quad(Point(K,.25*J,Height),Point(K+1,.25*J,Height),
                Point(K+1,.25*(J+1),Height),Point(K,.25*(J+1),Height),{0,0,Height});
        }
        Carbon.Quad(Point(K,1.,.002),Point(K+1,1.,.002),
            Point(K+1,1.,-.002),Point(K,1.,-.002),{0,Side,0});
    }
    for(int32 K:{0,18})
        Carbon.Quad(Point(K,0.,.002),Point(K,1.,.002),Point(K,1.,-.002),
            Point(K,0.,-.002),{K?1.:-1.,0.,0.});
}

// Replace the single padded cheek with a rounded insert, rear latch and
// welt. Keep all of these on the car when the suited driver gets out.
void HeadBolster(FSurface& Foam,FSurface& Carbon,FSurface& Edge,FSurface& Alloy,
                 const BodyProfile& Style,double Side)
{
    const bool Silver=Style.number==44,Red=Style.number==16;
    auto At=[&](int32 K,int32 J)
    {
        const double T=K/16.,B=4.*T*(1.-T);
        const double A=J*UE_DOUBLE_PI/12.;
        auto Round=[](double U){return std::copysign(std::pow(std::abs(U),.68),U);};
        const double W=.043-.025*T+.009*B;
        const double H=.073-.051*T*T+(Red?.012:Silver?.002:.007)*B;
        const double Centre=.760-.066*T*T+(Silver?-.011:Red?.007:.002)*B;
        return FVector(-.730+(Red?.324:Silver?.298:.309)*T,
            Side*(.190+.008*B+W*Round(FMath::Sin(A))),Centre+H*Round(FMath::Cos(A)));
    };
    ReturnSkin<17,24>(Side,Foam,Carbon,15,Carbon,At,true);
    // The piping lies on an actual skin edge, avoiding a floating seam.
    for(int32 K=0;K<16;++K)
    {
        const FVector A=At(K,2),B=At(K+1,2);
        const auto In=FVector(0.,Side*.0005,.0009);
        const auto U=(At(K,3)-A)*.29,V=(At(K+1,3)-B)*.29;
        Edge.Quad(A+In,B+In,B+V+In,A+U+In,{0.,Side*.44,1.});
        if(K==3 || K==12)
            RingBolt(Alloy,Carbon,At(K,1),{0.,0.,1.},.0055);
    }
}

// One tapered carbon edge wing in place of the intersecting rod, loft
// and strip. The tip curls outward above the fences, with five stays
// seated in the floor. Sample the same contour for the simplified car.
template<int32 Step>
void BlueFloorEdge(FSurface& Carbon,FSurface& Key,FSurface& Alloy,double Side)
{
    auto At=[&](int32 K,int32 J)
    {
        const double T=K*Step/48.,B=4.*T*(1.-T);
        const double Angle=J*Step*UE_DOUBLE_PI/12.;
        auto Round=[](double A){return std::copysign(std::pow(std::abs(A),.65),A);};
        const double U=Round(std::sin(Angle)),V=Round(std::cos(Angle));
        const double Rise=T*T*T*T;
        const double Y=.756+.066*T+.051*B+U*(.016+.024*B);
        const double Z=.120+.009*T+.039*B+.036*Rise
            +U*(.003+.010*B+.018*Rise)+V*(.003+.002*B);
        return FVector(-1.014+1.358*T,Side*Y,Z);
    };
    ReturnSkin<48/Step+1,24/Step>(Side,Carbon,Carbon,48/Step,Carbon,At,true,
                                 {1.,0.,0.},&Key,4/Step,6/Step);
    for(int32 I:{4,14,24,34,44})
    {
        const auto Seat=At(I/Step,0);
        const auto Anchor=(Seat+At(I/Step,12/Step))*.5;
        FVector Foot(Seat.X-.026,Seat.Y-Side*.092,.082);
        if(I>=34)
        {
            // The forward stays land in the outer fence, not through it.
            const int32 Row=I==34?4:10;
            const auto Wall=FenceNode(1,Side,3,Row,4);
            const auto Inner=FenceNode(1,Side,3,Row,12);
            Foot=Wall*.73+Inner*.27;
        }
        if constexpr(Step==1)
        {
            SculptLink(Carbon,Carbon,Foot,Anchor,.014,.0026);
            const auto Axis=FVector::CrossProduct(At(I+1,0)-At(I-1,0),At(I,1)-At(I,23))
                .GetSafeNormal(1.e-18)*Side;
            RingBolt(Alloy,Carbon,Seat,Axis,.0042);
        }
        else
        {
            const FVector W(.010,0.,0.);
            Carbon.Quad(Foot-W,Foot+W,Anchor+W,Anchor-W,{0.,-Side,1.});
        }
    }
}

// Rolled outer floor fence above the leading stays. The low rear blade
// tapers before reaching the rear tyre, leaving a visible slot underneath.
void FloorScroll(FSurface& Carbon,FSurface& Key,FSurface& Alloy,
                 const BodyProfile& Style,double Side)
{
    const bool Silver=Style.number==44;
    auto Point=[&](int32 I,double Across,double Offset){
        const double U=I/36.,B=4.*U*(1.-U);
        const double X=-.938+U*(Silver?1.198:1.282);
        const double Y=.765+.072*U+.033*B+Across*(.016+.018*B);
        const double Fold=(Silver?.031:.052)*B;
        const double Z=.114+.013*U+Fold+Across*(.019*B+.006)-.009*Across*Across;
        return FVector(X,Side*Y,Z+Offset);
    };
    for(int32 I=0;I<36;++I)
    {
        for(int32 J=0;J<4;++J)
        {
            auto& Top=J==3 && I>=6 && I<31?Key:Carbon;
            auto Band=[&](FSurface& Skin,double H){
                const double A=.25*J,B=A+.25;
                Skin.Quad(Point(I,A,H),Point(I+1,A,H),Point(I+1,B,H),
                    Point(I,B,H),{0.,0.,H});
            };
            Band(Top,.0021);
            Band(Carbon,-.0021);
        }
        for(double U:{0.,1.})
            Carbon.Quad(Point(I,U,.0021),Point(I+1,U,.0021),Point(I+1,U,-.0021),
                        Point(I,U,-.0021),{0.,U>0.?Side:-Side,0.});
        if(I>0 && I%6==0)
        {
            const auto A=Point(I,0.,0.);
            SculptLink(Carbon,Carbon,A-FVector(0.,Side*.059,A.Z-.085),A,.011,.003);
            RingBolt(Alloy,Carbon,Point(I,.34,.0021),{0.,0.,1.},.0045);
        }
    }
    for(int32 I:{0,36})
        Carbon.Quad(Point(I,0.,.0021),Point(I,1.,.0021),
                    Point(I,1.,-.0021),Point(I,0.,-.0021),{I?1.:-1.,0.,0.});
}
