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

void Jacket(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
{
    FSurface Suit,Edge,Trim,Name;
    // Shared rings let leather, ribbing and cloth meet without floating
    // strips. Each row is height, fore/aft, width and depth in metres.
    struct FRow {double Z,Y,W,D;};
    static constexpr FRow Tailor[]={
        {.476,.050,.166,.119},{.533,.05,.181,.134},{.561,.047,.173,.136},
        {.575,.042,.179,.141},{.611,.027,.179,.145},{.617,.022,.172,.139},
        {.643,.01,.177,.144},{.666,-.002,.174,.143},{.682,-.012,.181,.149},
        {.694,-.019,.176,.143},{.744,-.041,.180,.148},{.818,-.075,.204,.149},
        {.888,-.101,.211,.141},{.926,-.11,.218,.137},{.959,-.121,.184,.126},
        {.979,-.13,.121,.105},{.991,-.136,.106,.094},{1.022,-.14,.097,.092}};
    ShanghaiCoachwork::ClosedRings(UE_ARRAY_COUNT(Tailor)-1,36,true,
        [](int32 K,int32 J) {
            const auto& R=Tailor[K];
            const double A=J*UE_DOUBLE_PI/18.;
            return shsim::coachwork::SkinPoint{R.W*FMath::Sin(A),R.Y-R.D*FMath::Cos(A),R.Z};
        },
        [&](int32 K,int32 J)->FSurface&{
            if(K==3||K==16)return Trim;
            if(K==15 || (K==13&&J>3&&J<32) || (K==12&&J>=15&&J<=20))return Edge;
            if(K==12 && J>4 && J<31)return Name;
            return Suit;
        });
    for(double S:{-1.,1.})
    {
        Round(Suit,{.183*S,-.107,.91},{.086,.089,.087},16);
        Tube(Edge,{.158*S,-.191,.955},{.083*S,-.231,.92},.008);
        Tube(Trim,{.042*S,-.239,.866},{.139*S,-.197,.86},.019);
        for(int32 J=0;J<3;++J)
            Tube(Name,{(.064+.022*J)*S,-.244+.009*J,.854},{(.073+.022*J)*S,-.242+.009*J,.872},.004);
    }
    for(int32 K=4;K<15;++K) {
        auto Pin=[](int32 I){const auto& R=Tailor[I];return FVector(0.,R.Y-R.D,R.Z);};
        Tube(Trim,Pin(K),Pin(K+1),.006);
    }
    Trim.Box({0,-.116,.596},{.06,.015,.029});
    Name.Box({0,-.134,.596},{.035,.005,.016});
    Suit.Upload(Mesh,0,Paint,{.02f,.032f,.062f},3.f,.65f);
    Edge.Upload(Mesh,1,Paint,{.82f,.091f,.014f},0.f,.37f,.16f);
    Trim.Upload(Mesh,2,Paint,{.008f,.015f,.024f},3.f,.51f);
    Name.Upload(Mesh,3,Paint,{.76f,.78f,.809f},0.f,.38f,.24f);
}

void Helmet(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
{
    FSurface Shell,Edge,Lens,Radio;
    // The same swept shell and curved lens as the driver, turned to -Y.
    ShanghaiCoachwork::DriverHelmet(2,Shell,Lens,Edge,Radio,false);
    for(FSurface* Surface:{&Shell,&Edge,&Lens,&Radio})
    {
        for(FVector& P:Surface->Positions) P=FVector(P.Y,-P.X-48.6,P.Z-87.6);
        for(FVector& N:Surface->Normals) N=FVector(N.Y,-N.X,N.Z);
    }
    for(double S:{-1.,1.})
    {
        Round(Radio,{.132*S,.032,-.023},{.031,.054,.061},18);
        Round(Edge,{.154*S,.033,-.022},{.012,.042,.046},16);
        Round(Radio,{.165*S,.033,-.022},{.005,.023,.023},12);
    }
    Tube(Radio,{-.15,.042,-.031},{-.137,.123,-.008},.006);
    Tube(Radio,{-.137,.123,-.008},{-.13,.13,.105},.004);
    Shell.Upload(Mesh,0,Paint,{.019f,.037f,.075f},0.f,.28f,.31f);
    Edge.Upload(Mesh,1,Paint,{.92f,.103f,.015f},0.f,.26f,.18f);
    Lens.Upload(Mesh,2,Paint,{.012f,.029f,.046f},0.f,.13f,.72f);
    Radio.Upload(Mesh,3,Paint,{.004f,.007f,.012f},0.f,.41f);
}

void Sleeve(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,bool bForearm)
{
    FSurface Suit,Edge,Trim;
    constexpr int32 Rings=26;
    const double L=bForearm?Forearm:UpperArm;
    ShanghaiCoachwork::ClosedRings(Rings,20,false,
        [&](int32 K,int32 J){
            const double F=double(K)/Rings, A=J*UE_DOUBLE_PI*.1;
            const double R=(bForearm?.068-.020*F:.077-.011*F)
                +.007*FMath::Sin(UE_DOUBLE_PI*F)
                +.0034*FMath::Cos(46.*F+.8*FMath::Cos(A));
            return shsim::coachwork::SkinPoint{F*L,R*FMath::Sin(A),R*FMath::Cos(A)};
        },
        [&](int32 K,int32 J)->FSurface& {
            if((bForearm && (K==17||K==21)) || (!bForearm && (K==7||K==8||K==11))) return Edge;
            if((bForearm && K>17)||(!bForearm && K>22)) return Trim;
            return Suit;
        });
    if(!bForearm)Round(Trim,{L,0.,0.},{.071,.072,.072},16);
    Suit.Upload(Mesh,0,Paint,{.02f,.032f,.062f},3.f,.62f);
    Edge.Upload(Mesh,1,Paint,{.82f,.091f,.014f},0.f,.39f,.11f);
    Trim.Upload(Mesh,2,Paint,{.011f,.013f,.016f},3.f,.61f);
}

void Glove(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,double S)
{
    FSurface Grip,Edge,Leather;
    Round(Leather,{.011*S,.067,.033},{.045,.054,.035},16);
    Round(Grip,{0,.017,.035},{.052,.043,.027},18);
    Tube(Edge,{-.039,.05,.059},{.036,.05,.059},.005);
    const FVector Thumb(-.053*S,.018,.014);
    Tube(Leather,{-.02*S,.058,.019},Thumb,.015);
    Tube(Grip,Thumb,{-.042*S,.009,-.014},.013);
    Round(Leather,Thumb,{.015,.016,.016},10);
    Grip.Upload(Mesh,0,Paint,{.013f,.018f,.029f},3.f,.65f);
    Edge.Upload(Mesh,1,Paint,{.72f,.083f,.021f},0.f,.44f);
    Leather.Upload(Mesh,2,Paint,{.048f,.06f,.077f},0.f,.51f);
}

const FVector KnucklePivot(0.,-.004,.036);

void Fingers(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,double S)
{
    FSurface Grip,Edge,Leather;
    for(int32 I=0;I<4;++I)
    {
        const double X=(I-1.5)*.023*S;
        const double Z=.041-.005*FMath::Abs(I-1.);
        const FVector Knuckle(X,-.004,Z), Bend(X,-.028,Z-.017);
        const FVector Pad(X,-.027,-.008),Tip(X,-.008,-.025+.002*I);
        Round(Leather,Knuckle,{.011,.025,.016},10);
        Tube(Grip,Knuckle,Bend,.011);
        Round(Grip,Bend,{.011,.012,.011},10);
        Tube(Leather,Bend,Pad,.011);
        Round(Leather,Pad,{.011,.012,.012},10);
        Tube(Grip,Pad,Tip,.010);
        Round(Grip,Tip,{.010,.011,.011},10);
        Tube(Edge,Knuckle+FVector(0,.012,.014),Knuckle+FVector(0,-.009,.012),.002);
    }
    Grip.Upload(Mesh,0,Paint,{.013f,.018f,.029f},3.f,.65f);
    Edge.Upload(Mesh,1,Paint,{.72f,.083f,.021f},0.f,.44f);
    Leather.Upload(Mesh,2,Paint,{.048f,.06f,.077f},0.f,.51f);
}

void PullBars(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
{
    FSurface Webbing,Edge,Buckles;
    for(double S:{-1.,1.})
    {
        const FVector Centre(S*FRemoval::handle,FRemoval::depth,FRemoval::top);
        Tube(Webbing,Centre-FVector(.072,0,0),Centre+FVector(.072,0,0),.012);
        for(double Side:{-1.,1.})
        {
            const FVector Knot=Centre+FVector(.064*Side,0,0);
            const FVector Base(Knot.X,.055,FMath::Sqrt(.378*.378-Knot.X*Knot.X)-.005);
            for(double Shift:{-.009,0.,.009})
                Tube(Edge,Base+FVector(0,Shift,0),Knot+FVector(0,Shift,0),.006);
            Tube(Buckles,Knot-FVector(.009,0,0),Knot+FVector(.009,0,0),.014);
            Buckles.Box(Base+FVector(0,0,.019),{.009,.022,.012});
            Edge.Box(Base+FVector(.01*S,0,.018),{.003,.011,.004});
        }
    }
    Webbing.Upload(Mesh,0,Paint,{.009f,.016f,.027f},3.f,.72f);
    Edge.Upload(Mesh,1,Paint,{.927f,.112f,.033f},3.f,.49f);
    Buckles.Upload(Mesh,2,Paint,{.27f,.29f,.31f},0.f,.31f,.72f);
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
        const int32 Count=K==0 ? (Lanes-2)*Arcs : K==1 ? Arcs*2 : Lanes*Arcs+2*(Lanes+Arcs);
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
    const FVector Bias(.83*Side,.35,-.65-.26*Cue.fold);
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
    static const FLinearColor Cloth[]={{.014f,.025f,.059f},{.017f,.023f,.032f},{.394f,.009f,.014f}};
    static const FLinearColor Trim[]={{.934f,.124f,.016f},{.016f,.69f,.5f},{.98f,.535f,.032f}};
    for(int32 K=bUniform?0:1;K<=1;++K)
        if(auto* Material=Cast<UMaterialInstanceDynamic>(PartMesh->GetMaterial(K)))
            Material->SetVectorParameterValue(TEXT("Color"),K?Trim[Team]:Cloth[Team]);
}
