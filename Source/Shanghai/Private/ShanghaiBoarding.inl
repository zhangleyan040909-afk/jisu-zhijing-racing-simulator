// Opening-only rig, included inside ShanghaiStage. A technician faces -Y.
// Legs plant on a rolling kneeboard. The spine rotates from the belt while
// the two hands target the pull bars independently of the elbow swivel.
using FRemoval=shsim::boarding::Removal;
constexpr double UpperArm=.314, Forearm=.292;
const FVector HipPivot(0.,.054,.532);

void Kneeboard(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
{
    FSurface Suit,Edge,Rubber,Alloy;
    Round(Suit,HipPivot,{.187,.152,.124},20);
    Rubber.Box({0.,-.021,.019},{.277,.270,.014});
    Alloy.Box({0.,-.021,.006},{.266,.258,.007});
    for(double S:{-1.,1.})
    {
        // Padded knees stay seated while the free ends of the boots trail.
        const FVector Hip(.095*S,.057,.508), Knee(.164*S,-.166,.116);
        const FVector Ankle(.202*S,.227,.124),Boot=Ankle+FVector(0.,.061,-.018);
        Tube(Suit,Hip,Knee,.094);
        Tube(Suit,Knee,Ankle,.077);
        Round(Suit,Knee,{.095,.094,.081});
        Round(Rubber,Knee+FVector(0.,-.05,-.008),{.086,.059,.072});
        Tube(Edge,Knee+FVector(.071*S,.008,.053),Hip+FVector(.088*S,.009,.001),.009);
        for(double T:{.22,.29,.36})
        {
            FVector P=FMath::Lerp(Knee,Ankle,T);
            Tube(Rubber,P,P+FVector(0,.009,.002),.078);
        }
        Round(Suit,Ankle,{.068,.085,.079});
        Round(Rubber,Boot,{.065,.099,.101},14);
        Round(Rubber,Boot+FVector(0.,.101,-.044),{.07,.107,.052},14);
        Tube(Edge,Boot+FVector(.064*S,-.015,.003),Boot+FVector(.057*S,.085,-.027),.008);
        for(double Y:{-.226,.18})
        {
            Round(Rubber,{.25*S,Y,-.002},{.027,.025,.016},12);
            Round(Alloy,{.275*S,Y,.004},{.006,.012,.012},8);
        }
    }
    Suit.Upload(Mesh,0,Paint,{.02f,.032f,.062f},3.f,.69f);
    Edge.Upload(Mesh,1,Paint,{.82f,.091f,.014f},0.f,.46f);
    Rubber.Upload(Mesh,2,Paint,{.006f,.009f,.013f},3.f,.56f);
    Alloy.Upload(Mesh,3,Paint,{.23f,.27f,.32f},0.f,.36f,.72f);
}

// Three subdivisions per pattern row support diagonal darts, a
// gathered waistband and shallow compression folds above both hip bones.
void Jacket(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
{
    FSurface Suit,Edge,Trim,Patch;
    struct FRow {double Z,Y,W,D;};
    static constexpr FRow Block[]={
        {.476,.050,.166,.116},{.533,.05,.179,.130},{.561,.047,.170,.134},
        {.575,.042,.175,.138},{.611,.027,.173,.142},{.617,.022,.167,.133},
        {.643,.01,.175,.141},{.666,-.002,.167,.138},{.682,-.012,.176,.143},
        {.694,-.019,.173,.135},{.744,-.041,.172,.140},{.818,-.075,.197,.141},
        {.888,-.101,.212,.133},{.926,-.11,.218,.128},{.959,-.121,.192,.12},
        {.979,-.13,.126,.103},{.991,-.136,.106,.094},{1.028,-.14,.097,.092}};
    constexpr int32 Steps=3,Count=48;
    auto Panel=[](double Row,double Theta,double Lift=0.)
    {
        const int32 K=FMath::Clamp(FMath::FloorToInt(Row),0,16);
        const double A=Row-K,C=FMath::Cos(Theta),S=FMath::Sin(Theta);
        const auto& L=Block[K];const auto& H=Block[K+1];
        const double Z=FMath::Lerp(L.Z,H.Z,A);
        const double Gather=SplineRamp(Row,4.,6.)*(1.-SplineRamp(Row,10.,13.));
        const double Dart=.007*FMath::Sin(Row*2.2+4.*S+1.6*C)+.0025*FMath::Sin(Row*5.3+Theta*3.);
        const double Pleat=.0026*FMath::Sin(8.*Theta+Row*.55)*(1.-SplineRamp(Row,13.,16.));
        const double Depth=Lift+Pleat+Gather*Dart;
        return FVector((FMath::Lerp(L.W,H.W,A)+Depth)*S,FMath::Lerp(L.Y,H.Y,A)-
                        (FMath::Lerp(L.D,H.D,A)+Depth)*C,Z+.004*Gather*FMath::Sin(Theta*3.));
    };
    ShanghaiCoachwork::ClosedRings((UE_ARRAY_COUNT(Block)-1)*Steps,Count,true,
        [&](int32 K,int32 J){
            const FVector P=Panel(K/double(Steps),J*2.*UE_DOUBLE_PI/Count);
            return shsim::coachwork::SkinPoint{P.X,P.Y,P.Z};
        },
        [&](int32 K,int32 J)->FSurface&{
            const int32 Row=K/Steps;
            const int32 Arc=FMath::Min(J,Count-J-1);
            if(Row==3 || Row==16 || (Arc>=10&&Arc<=14&&Row<12))return Trim;
            if(Row==15 || (K==40&&Arc>3) || (Arc==10&&Row>=6&&Row<11))return Edge;
            if(K==39&&Arc>=15)return Patch;
            return Suit;
        });
    for(double S:{-1.,1.})
    {
        // Set-in shoulder, tailored side panel and rear yoke piping.
        Round(Suit,{.180*S,-.107,.906},{.073,.076,.079},20);
        for(int32 K=0;K<11;++K)
        {
            auto Seam=[&](int32 I){
                const double F=I/11.;
                return Panel(4.7+8.4*F,S*(2.15+.31*FMath::Sin(4.*F)),.002);
            };
            Tube(Trim,Seam(K),Seam(K+1),.004);
        }
        // Breast and back patches conform to the cloth at every corner.
        auto Badge=[&](double L,double H,double A,double B,FSurface& Fabric,double Offset){
            for(int32 I=0;I<6;++I){
                const double U=FMath::Lerp(A,B,I/6.),V=FMath::Lerp(A,B,(I+1.)/6.);
                Fabric.Quad(Panel(L,U,Offset),Panel(L,V,Offset),Panel(H,V,Offset),Panel(H,U,Offset),
                    FVector(FMath::Sin(U),-FMath::Cos(U),0));
            }
        };
        Badge(11.13,11.83,.18*S,.71*S,Trim,.004);
        Badge(11.53,11.64,.25*S,.63*S,Patch,.006);
        Badge(11.29,11.39,.25*S,.51*S,Edge,.006);
        Badge(11.17,12.17,UE_DOUBLE_PI,UE_DOUBLE_PI+.49*S,Trim,.006);
        Badge(11.51,11.84,UE_DOUBLE_PI+.03*S,UE_DOUBLE_PI+.38*S,Patch,.008);
        // Belt keeper and low-profile transmitter with a sprung retaining tab.
        const FVector Keeper=Panel(3.6,1.36*S);
        Trim.Box(Keeper,{.014,.028,.026});
        Edge.Box(Keeper+FVector(S*.014,0,.005),{.003,.018,.003});
    }
    for(int32 K=12;K<47;++K)
        Tube(Trim,Panel(K/3.,0.,.002),Panel((K+1.)/3.,0.,.002),.0038);
    const FVector Buckle=Panel(3.5,0.);
    Trim.Box(Buckle,{.047,.013,.025});
    Patch.Box(Buckle+FVector(0,-.014,0),{.027,.003,.012});
    Trim.Box(Buckle+FVector(0,-.018,0),{.021,.002,.007});
    const FVector Pack=Panel(3.56,2.76);
    Trim.Box(Pack,{.043,.023,.065},-.33);
    Edge.Box(Pack+FVector(.005,.023,.023),{.03,.003,.005},-.33);
    Tube(Trim,Pack+FVector(.016,0,.058),Pack+FVector(.028,.012,.124),.005);
    Suit.Upload(Mesh,0,Paint,{.02f,.032f,.062f},3.f,.72f);
    Edge.Upload(Mesh,1,Paint,{.82f,.091f,.014f},0.f,.46f,.07f);
    Trim.Upload(Mesh,2,Paint,{.008f,.015f,.024f},3.f,.64f);
    Patch.Upload(Mesh,3,Paint,{.52f,.55f,.59f},0.f,.47f,.11f);
}

void Helmet(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
{
    FSurface Shell,Edge,Lens,Radio;
    // Recut the existing curved shell for the crew. Less crown height, a
    // wider unbroken lens, matte lower chin and a recessed sidetone headset.
    using FProfile=shsim::coachwork::HelmetShell;
    auto Point=[](double K,double J){
        const auto V=FProfile::sample(K,J);
        return FVector(.936*V.y,-.926*(V.x+.486),.92*(V.z-.876));
    };
    ShanghaiCoachwork::ClosedRings(FProfile::rows,FProfile::around,true,
        [&](int32 K,int32 J){
            const FVector P=Point(K,J);
            return shsim::coachwork::SkinPoint{P.X,P.Y,P.Z};
        },
        [&](int32 K,int32 J)->FSurface&{
            const int32 Arc=FMath::Min(J,FProfile::around-J-1);
            if(K<2|| (K==8&&Arc<16) || (K==15&&Arc<17))return Radio;
            if(K>=9 && K<15 && Arc<15)return Lens;
            if((K==16&&Arc<17) || (K==6&&Arc>5) || (K>17 && (Arc==10||Arc==11)))return Edge;
            if((K==14||K==10)&&Arc>=17)return Radio;
            return Shell;
        });
    for(double S:{-1.,1.})
    {
        const FVector Axis(S,0,0);
        for(int32 J=0;J<16;++J)
        {
            Tube(Radio,Point(15.55,S*J),Point(15.55,S*(J+1)),.0031);
            Tube(Radio,Point(8.62,S*J),Point(8.62,S*(J+1)),.0026);
        }
        // Slotted vents on the chin, visor pivot and wind tear-off studs.
        for(int32 J=0;J<4;++J)
            Tube(Radio,Point(3.3,S*(2.+1.4*J)),Point(5.6,S*(3.+1.4*J)),.0032);
        const FVector Seat=Point(12.,S*14.6);
        Tube(Radio,Seat-Axis*.006,Seat+Axis*.008,.017);
        Round(Edge,Seat+Axis*.009,{.006,.010,.010},12);
        Round(Radio,Seat+Axis*.014,{.002,.005,.005},10);
        Round(Shell,Point(11.,S*10.),{.005,.004,.005},10);
        Round(Radio,{.117*S,.051,-.024},{.027,.051,.055},16);
        Round(Shell,{.137*S,.051,-.023},{.014,.040,.045},16);
        Tube(Edge,{.139*S,.018,-.044},{.145*S,.079,-.004},.004);
        for(int32 J=0;J<4;++J)
            Tube(Radio,{.149*S,.042,-.044+.006*J},{.149*S,.066,-.044+.006*J},.0017);
        Tube(Shell,Point(18.,S*6.),Point(21.,S*9.),.009);
        Tube(Radio,Point(18.,S*6.),Point(19.,S*6.5),.007);
    }
    // Shield the connector and route the intercom down towards the collar.
    for(int32 K=0;K<12;++K){
        auto Cable=[](double F){return FVector(-.128+.049*F,.067+.045*F,-.051-.092*F+.006*FMath::Cos(F*15.));};
        Tube(Radio,Cable(K/12.),Cable((K+1)/12.),.0034);
    }
    // Local shell neutral is angled down to track the buckle under load.
    const FQuat Pitch(FVector::ForwardVector,.655);
    for(FSurface* Surface:{&Shell,&Edge,&Lens,&Radio}){
        for(FVector& P:Surface->Positions)P=Pitch.RotateVector(P);
        for(FVector& N:Surface->Normals)N=Pitch.RotateVector(N);
    }
    Shell.Upload(Mesh,0,Paint,{.019f,.037f,.075f},0.f,.29f,.24f);
    Edge.Upload(Mesh,1,Paint,{.92f,.103f,.015f},0.f,.32f,.15f);
    Lens.Upload(Mesh,2,Paint,{.018f,.042f,.061f},0.f,.14f,.65f);
    Radio.Upload(Mesh,3,Paint,{.004f,.007f,.012f},0.f,.46f);
}

void Sleeve(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,bool bForearm)
{
    FSurface Suit,Edge,Trim;
    constexpr int32 Rings=36, Panels=28;
    const double L=bForearm?Forearm:UpperArm;
    // Shape the deltoid, biceps, elbow and wrist independently. Folds die
    // out at the exterior seam and gather on the bent side of the elbow.
    ShanghaiCoachwork::ClosedRings(Rings,Panels,false,
        [&](int32 K,int32 J){
            const double F=double(K)/Rings,A=J*2.*UE_DOUBLE_PI/Panels;
            const double U=FMath::Sin(A),V=FMath::Cos(A);
            const double Near=bForearm?F:1.-F;
            const double Tuck=1.-SplineRamp(Near,.06,.54);
            const double Line=Near+.066*U-.025*V;
            auto Crease=[&](double Centre,double Width){
                const double B=(Line-Centre)/Width;
                return 1./(1.+B*B);
            };
            const double Wrinkle=(.007*Crease(.068,.032)-.005*Crease(.136,.027)
                +.007*Crease(.228,.041)-.004*Crease(.312,.030)
                +.005*Crease(.393,.049))*Tuck*(.68+.32*V);
            const double Shape=bForearm
                ?.053-.013*F+.015*FMath::Sin(UE_DOUBLE_PI*FMath::Sqrt(F))
                :.069-.014*F+.010*FMath::Sin(UE_DOUBLE_PI*F*.94);
            const double Radius=Shape+Wrinkle+.0013*FMath::Sin(5.*A+F*7.)
                + (bForearm && (K==27||K==30||K==33)?.002:0.);
            return shsim::coachwork::SkinPoint{F*L,Radius*U*.96,Radius*V};
        },
        [&](int32 K,int32 J)->FSurface& {
            const int32 Panel=FMath::Min(J,Panels-J-1);
            if(bForearm) {
                if(K==29 || (Panel==5&&K>9&&K<23))return Edge;
                if(K>=25 || Panel>=11 || (K<6&&Panel>=7))return Trim;
            }
            else {
                if((K==10||K==11||K==14)&&Panel<10)return Edge;
                if(Panel>=10 || K>=33 || (K==12 && Panel<10))return Trim;
            }
            return Suit;
        });
    if(!bForearm)
    {
        // The dark reinforced elbow gusset stays under both sleeve hems.
        Round(Trim,{L-.002,0.,0.},{.056,.055,.055},18);
        Round(Trim,{L-.024,0.,-.035},{.056,.045,.028},14);
    } else {
        // Fabric closure tag and cuff adjuster sunk into the raised band.
        Trim.Box({.249,0,.043},{.016,.022,.005});
        for(int32 I=0;I<3;++I)
            Edge.Box({.242+.007*I,0,.048},{.0018,.009,.0008});
    }
    Suit.Upload(Mesh,0,Paint,{.02f,.032f,.062f},3.f,.76f);
    Edge.Upload(Mesh,1,Paint,{.82f,.091f,.014f},0.f,.54f,.04f);
    Trim.Upload(Mesh,2,Paint,{.009f,.012f,.016f},3.f,.63f);
}

// The wrist runs from the bridge of the knuckles to the forearm cuff.
// Use a single dorsal surface over the tendons, with a reinforced heel.
void Glove(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,double S)
{
    FSurface Grip,Edge,Leather;
    struct FHandRow{double Y,W,Z,D;};
    static constexpr FHandRow Row[]={
        {-.014,.036,.037,.012},{-.004,.047,.039,.017},{.013,.051,.039,.022},
        {.026,.052,.039,.024},{.046,.049,.034,.029},{.066,.045,.032,.031},
        {.076,.042,.033,.032},{.086,.043,.034,.034},{.098,.04,.034,.032},
        {.116,.036,.034,.028}};
    ShanghaiCoachwork::ClosedRings(UE_ARRAY_COUNT(Row)-1,32,false,
        [S](int32 K,int32 J){
            const auto& R=Row[K];
            const double A=J*UE_DOUBLE_PI/16.;
            const double Span=-FMath::Sin(A);
            const double Height=FMath::Cos(A);
            const double Dart=.0023*FMath::Cos(Span*13.)*(1.-K/10.)*FMath::Max(0.,Height);
            return shsim::coachwork::SkinPoint{R.W*Span+.0012*K*S,R.Y,
                R.Z+R.D*Height+Dart};
        },
        [&](int32 K,int32 J)->FSurface&{
            if(K==6&& (J<8||J>23))return Edge;
            if(K>=5 || (J>=7&&J<=24))return Grip;
            return Leather;
        });
    for(int32 I=0;I<4;++I)
    {
        const double X=(I-1.5)*.0205*S;
        const double Fall=.004*FMath::Abs(I-1.5);
        Round(Grip,{X,.017,.061-Fall},{.009,.019,.006},12);
        Tube(Leather,{X-.006,.021,.064-Fall},{X+.006,.021,.064-Fall},.0017);
    }
    const FVector Thumb(-.054*S,.025,.016);
    Round(Grip,{-.039*S,.041,.025},{.021,.029,.024},14);
    Tube(Leather,{-.036*S,.055,.026},Thumb,.015);
    Tube(Grip,Thumb,{-.044*S,.021,-.013},.013);
    Round(Leather,Thumb,{.015,.016,.016},12);
    Round(Grip,{-.044*S,.021,-.013},{.013,.012,.012},12);
    Grip.Upload(Mesh,0,Paint,{.008f,.011f,.016f},3.f,.59f);
    Edge.Upload(Mesh,1,Paint,{.72f,.083f,.021f},0.f,.44f);
    Leather.Upload(Mesh,2,Paint,{.035f,.044f,.052f},3.f,.54f);
}

const FVector KnucklePivot(0.,-.004,.036);

void Fingers(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,double S)
{
    FSurface Grip,Edge,Leather;
    for(int32 I=0;I<4;++I)
    {
        // Index through pinky. Vary metacarpal offset, reach and pad
        // thickness; the crease between pads is cut into each sweep.
        constexpr double Length[]={1.,1.04,.99,.91};
        constexpr double Width[]={.0107,.011,.0105,.0095};
        const double X=(I-1.5)*.023*S;
        const double H=.039-.004*FMath::Abs(I-1.);
        const double End=-.014+.013*Length[I];
        const FVector A(X,.010,H),B(X,-.043,H),
                      C(X,-.037,-.022),D(X*.92,End,-.024);
        ShanghaiCoachwork::ClosedRings(20,12,false,
            [&](int32 K,int32 J){
                const double T=K/20.,U=1.-T,Angle=J*UE_DOUBLE_PI/6.;
                const FVector Axis=((B-A)*(U*U)+(C-B)*(2.*T*U)+(D-C)*(T*T)).GetSafeNormal();
                const FVector Radial=FVector::CrossProduct(Axis,FVector::ForwardVector).GetSafeNormal();
                const FVector Spine=A*(U*U*U)+B*(3.*T*U*U)+C*(3.*U*T*T)+D*(T*T*T);
                const double EndCap=1.-.69*SplineRamp(T,.86,1.);
                const double R=Width[I]*EndCap*(K==7||K==13?.87:1.);
                const FVector P=Spine+FVector::ForwardVector*(R*FMath::Sin(Angle))
                    +Radial*(R*FMath::Cos(Angle)*(1.14-.20*T));
                return shsim::coachwork::SkinPoint{P.X,P.Y,P.Z};
            },
            [&](int32 K,int32 J)->FSurface&{
                if(K==3&&(J<2||J>=10))return Edge;
                if((J<3||J>=9)&&K!=7&&K!=13&&K<17)return Leather;
                return Grip;
            });
    }
    Grip.Upload(Mesh,0,Paint,{.009f,.012f,.018f},3.f,.66f);
    Edge.Upload(Mesh,1,Paint,{.72f,.083f,.021f},0.f,.44f);
    Leather.Upload(Mesh,2,Paint,{.033f,.043f,.054f},3.f,.53f);
}

void PullBars(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
{
    FSurface Webbing,Edge,Buckles;
    for(double S:{-1.,1.})
    {
        const FVector Centre(S*FRemoval::handle,FRemoval::depth,FRemoval::top);
        Tube(Webbing,Centre-FVector(.071,0,0),Centre+FVector(.071,0,0),.011);
        for(double Side:{-1.,1.})
        {
            const FVector Knot=Centre+FVector(.064*Side,0,0);
            const FVector Base(Knot.X,.055,FMath::Sqrt(.379*.379-Knot.X*Knot.X)-.011);
            const double Rise=Knot.Z-Base.Z;
            // Doubled woven strap with narrow bound edges. A cam lock
            // straddles the webbing, instead of a solid block at its foot.
            Webbing.Box(Base+FVector(0,0,.5*Rise),{.004,.016,.5*Rise});
            for(double H:{-1.,1.})
            {
                Tube(Edge,Base+FVector(0,H*.016,0),Knot+FVector(0,H*.016,0),.0027);
                Buckles.Box(Base+FVector(0,H*.020,.032),{.008,.003,.014});
                Buckles.Box(Base+FVector(0,0,.032+H*.012),{.008,.021,.0025});
            }
            Buckles.Box(Base+FVector(Side*.006,0,.032),{.002,.017,.003});
            for(double X:{-.009,.009})
                Tube(Buckles,Knot+FVector(X-.0015,0,0),Knot+FVector(X+.0015,0,0),.0125);
            Round(Webbing,Knot+FVector(.008*Side,0,0),{.004,.011,.011},12);
            Round(Buckles,Knot+FVector(.012*Side,0,0),{.002,.005,.005},10);
            for(int32 Row=0;Row<3;++Row)
            {
                const FVector P=Knot+FVector(.004*Side,0,-.021-.005*Row);
                Tube(Edge,P-FVector(0,.010,0),P+FVector(0,.010,0),.001);
            }
        }
    }
    Webbing.Upload(Mesh,0,Paint,{.017f,.023f,.032f},3.f,.72f);
    Edge.Upload(Mesh,1,Paint,{.927f,.112f,.033f},3.f,.49f);
    Buckles.Upload(Mesh,2,Paint,{.21f,.25f,.29f},0.f,.29f,.76f);
}

// Keep a single grid topology and the material UVs from the rest pose.
// Only vertex streams change while the cover rolls over the two shoulders.
void Blanket(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,bool bFront,const FRemoval& Cue)
{
    constexpr int32 Arcs=FRemoval::arcs, Lanes=FRemoval::lanes;
    FVector P[Arcs+1][Lanes+1],N[Arcs+1][Lanes+1];
    for(int32 I=0;I<=Arcs;++I)
        for(int32 J=0;J<=Lanes;++J) {
            const auto V=Cue.sample(bFront,I,J);
            P[I][J]=FVector(V.x,V.y,V.z);
        }
    for(int32 I=0;I<=Arcs;++I)
        for(int32 J=0;J<=Lanes;++J) {
            const auto Tangent=P[FMath::Min(I+1,Arcs)][J]-P[FMath::Max(0,I-1)][J];
            const auto Weft=P[I][FMath::Min(J+1,Lanes)]-P[I][FMath::Max(0,J-1)];
            N[I][J]=FVector::CrossProduct(Tangent,Weft).GetSafeNormal(1.e-20);
        }
    FSurface Fabric[3];
    for(int32 K=0;K<3;++K) {
        const int32 Count=K==0 ? (Lanes-2)*Arcs : K==1 ? Arcs*2 : Lanes*Arcs+2*(Lanes+Arcs)
            +2*Arcs+Arcs/4*Lanes;
        Fabric[K].Positions.Reserve(4*Count);
        Fabric[K].Normals.Reserve(4*Count);
        Fabric[K].Indices.Reserve(6*Count);
    }
    auto Lining=[&](int32 I,int32 J){return P[I][J]-N[I][J]*.006;};
    for(int32 I=0;I<Arcs;++I)
        for(int32 J=0;J<Lanes;++J) {
            auto& Shell=Fabric[(J==0||J==Lanes-1)?1:0];
            const FVector A=P[I][J],B=P[I][J+1],C=P[I+1][J+1],D=P[I+1][J];
            Shell.Quad(A,B,C,D,FVector::CrossProduct(D-A,B-A));
            const int32 K=Shell.Normals.Num()-4;
            Shell.Normals[K]=N[I][J];Shell.Normals[K+1]=N[I][J+1];
            Shell.Normals[K+2]=N[I+1][J+1];Shell.Normals[K+3]=N[I+1][J];
            Fabric[2].Quad(Lining(I,J),Lining(I+1,J),Lining(I+1,J+1),Lining(I,J+1),FVector::ZeroVector);
        }
    for(int32 J:{0,Lanes})
        for(int32 I=0;I<Arcs;++I)
            if(!J)Fabric[2].Quad(P[I][J],P[I+1][J],Lining(I+1,J),Lining(I,J),FVector::ZeroVector);
            else Fabric[2].Quad(P[I][J],Lining(I,J),Lining(I+1,J),P[I+1][J],FVector::ZeroVector);
    for(int32 I:{0,Arcs})
        for(int32 J=0;J<Lanes;++J)
            if(!I)Fabric[2].Quad(P[I][J],Lining(I,J),Lining(I,J+1),P[I][J+1],FVector::ZeroVector);
            else Fabric[2].Quad(P[I][J],P[I][J+1],Lining(I,J+1),Lining(I,J),FVector::ZeroVector);
    // Raised piping follows the same displaced grid as the blanket.
    // Index order is fixed for UpdateMeshSection even on a folded panel.
    for(int32 I=0;I<Arcs;++I)
    {
        for(int32 J:{1,Lanes-1})
        {
            auto Thread=[&](int32 Row,double Side){
                const FVector Across=(P[Row][J+1]-P[Row][J-1]).GetSafeNormal();
                return P[Row][J]+N[Row][J]*.002+Across*(Side*.0024);
            };
            Fabric[2].Quad(Thread(I,-1.),Thread(I,1.),Thread(I+1,1.),Thread(I+1,-1.),FVector::ZeroVector);
        }
        if(I%4!=2)continue;
        for(int32 J=0;J<Lanes;++J)
        {
            auto Stitch=[&](int32 Lane,double Offset){
                return P[I][Lane]+N[I][Lane]*.0013+
                    (P[I+1][Lane]-P[I-1][Lane]).GetSafeNormal()*Offset;
            };
            Fabric[2].Quad(Stitch(J,-.0011),Stitch(J+1,-.0011),Stitch(J+1,.0011),Stitch(J,.0011),FVector::ZeroVector);
        }
    }
    for(int32 K=0;K<3;++K) {
        if(!Mesh->GetProcMeshSection(K)) {
            const FLinearColor Shades[]={{.026f,.039f,.066f},{.83f,.092f,.024f},{.007f,.011f,.017f}};
            Fabric[K].Upload(Mesh,K,Paint,Shades[K],3.f,.74f);
        }
        else Mesh->UpdateMeshSection(K,Fabric[K].Positions,Fabric[K].Normals,
                 TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
    }
}

// Solve from the moving shoulder to the cuff, keeping uniform sleeve scale.
// The glove rolls about the handle axis as it settles around the grip.
void Reach(UProceduralMeshComponent* Upper,UProceduralMeshComponent* Lower,
           UProceduralMeshComponent* Hand,UProceduralMeshComponent* Digits,
           const FTransform& Board,const FTransform& Spine,
           double Side,const FRemoval& Cue)
{
    const FQuat Roll(FVector::ForwardVector,Cue.roll());
    const auto Target=Cue.grasp(Side);
    const FVector Grab(Target.x,Target.y,Target.z);
    Hand->SetWorldLocationAndRotation(Board.TransformPosition(Grab*100.),Board.GetRotation()*Roll);
    const FQuat Curl(FVector::ForwardVector,Cue.curl(Side));
    const FVector Palm=Grab+Roll.RotateVector(KnucklePivot-Curl.RotateVector(KnucklePivot));
    Digits->SetWorldLocationAndRotation(Board.TransformPosition(Palm*100.),Board.GetRotation()*Roll*Curl);
    const FVector Wrist=Grab+Roll.RotateVector(FVector(.011*Side,.092,.034));
    const FVector Origin=Spine.TransformPosition(FVector(.183*Side,-.107,.91));
    const FVector D=Wrist-Origin;
    const FVector Axis=D.GetSafeNormal();
    const double Dist=FMath::Clamp(D.Size(),.19,UpperArm+Forearm-.0001);
    const double Along=(UpperArm*UpperArm-Forearm*Forearm+Dist*Dist)/(2.*Dist);
    const double Out=FMath::Sqrt(FMath::Max(0.,UpperArm*UpperArm-Along*Along));
    // The load tightens the elbows. One arm leads while approaching;
    // each grip remains anchored to its pull bar through the withdrawal.
    const double Brace=Cue.peel*(1.-Cue.back);
    const FVector Bias((.72-.17*Brace)*Side,.23+2.*Cue.lead(Side),
                       -.83-.23*Cue.fold+.17*Brace);
    const FVector Bend=(Bias-Axis*FVector::DotProduct(Bias,Axis)).GetSafeNormal();
    const FVector Elbow=Origin+Axis*Along+Bend*Out;
    auto Limb=[&](UProceduralMeshComponent* Mesh,FVector P,FVector Q)
    {
        const auto Look=(Q-P).Rotation().Quaternion();
        Mesh->SetWorldLocationAndRotation(Board.TransformPosition(P*100.),Board.GetRotation()*Look);
    };
    Limb(Upper,Origin,Elbow);
    Limb(Lower,Elbow,Wrist);
}

void TeamColours(UProceduralMeshComponent* PartMesh,int32 Team,bool bUniform)
{
    static const FLinearColor Cloth[]={{.009f,.016f,.036f},{.014f,.018f,.027f},{.345f,.009f,.014f}};
    static const FLinearColor Trim[]={{.68f,.073f,.012f},{.012f,.54f,.411f},{.862f,.452f,.024f}};
    for(int32 K=bUniform?0:1;K<=1;++K)
        if(auto* Material=Cast<UMaterialInstanceDynamic>(PartMesh->GetMaterial(K)))
            Material->SetVectorParameterValue(TEXT("Color"),K?Trim[Team]:Cloth[Team]);
}
