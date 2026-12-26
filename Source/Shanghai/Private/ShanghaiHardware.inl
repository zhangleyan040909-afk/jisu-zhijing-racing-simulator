// Included in ShanghaiCoachwork. Axial positions relative to wheel centre.
// The annular disc and bell roll with the hub. The caliper and scoop steer
// with the upright and remain visible during tyre service.
void RingBolt(FSurface& Metal,FSurface& Core,FVector Base,FVector Axis,double Radius)
{
    const FVector A=FVector(1,0,0), B=FVector::CrossProduct(Axis,A);
    const FVector Top=Base+Axis*.002;
    for(int32 K=0;K<6;++K)
    {
        auto Offset=[&](int32 Index){
            const auto Angle=Index*UE_DOUBLE_PI/3.;
            return (A*FMath::Cos(Angle)+B*FMath::Sin(Angle))*Radius;
        };
        const auto P=Offset(K),Q=Offset(K+1);
        Metal.Quad(Top+P,Top+Q,Top+Q*.47,Top+P*.47,Axis);
        Metal.Quad(Base+P-Axis*.004,Base+Q-Axis*.004,Top+Q,Top+P,P+Q);
        if(K%2==0)Core.Quad(Top,Top+P*.47,Top+Q*.47,Top+Offset(K+2)*.47,Axis);
    }
}

void BuildBrakes(UProceduralMeshComponent* Caliper,UProceduralMeshComponent* Rotor,
                 UMaterialInterface* Paint,bool bFront,double Side,int32 Variant)
{
    const auto Pack=shsim::coachwork::brakes(bFront);
    const FVector Out(0,Side,0);
    FSurface Disc, Bell, Slots, Mount, Casting, Hardware;
    const double R=Pack.discRadius, Bore=Pack.bore, H=Pack.halfDepth;
    auto Ray=[](double A){return FVector(FMath::Cos(A),0,FMath::Sin(A));};
    auto AtHub=[&](double A,double Radius,double Z) {
        return Ray(A)*Radius+Out*(Z+Pack.center);
    };
    const bool Detailed=Variant==0;
    const int32 Slices=Detailed?WheelStudy::Study::rotor(bFront).columns:64;
    for(int32 I=0;I<Slices;++I)
    {
        const double A=I*2.*UE_DOUBLE_PI/Slices,B=(I+1)*2.*UE_DOUBLE_PI/Slices;
        auto Arc=[&](FSurface& L,double R0,double R1,double Z0,double Z1,FVector N) {
            L.Quad(AtHub(A,R0,Z0),AtHub(B,R0,Z0),AtHub(B,R1,Z1),AtHub(A,R1,Z1),N);
        };
        for(double Sign:{-1.,1.})
        {
            Arc(Disc,Bore,R,Sign*H,Sign*H,Out*Sign);
            Arc(Bell,.055,Bore,Sign*.027,Sign*H,Out*Sign);
            Arc(Bell,.027,.055,Sign*.027,Sign*.027,Out*Sign);
            Arc(Slots,.008,.027,Sign*.036,Sign*.027,Out*Sign);
        }
        if(!Detailed)
        {
            const auto Normal=Ray((A+B)*.5);
            Arc(Disc,R,R,-H,H,Normal);
            for(double Sign:{-1.,1.})
                Slots.Quad(AtHub(A,R+.00045,Sign*.002),AtHub(B-.024,R+.00045,Sign*.002),
                           AtHub(B-.024,R+.00045,Sign*.011),AtHub(A,R+.00045,Sign*.011),Normal);
        }
        if((I*16)%Slices<16)
            Arc(Slots,.062,Bore-.004,H+.008,H+.002,Out);
        if((I*8)%Slices<8)
        {
            const FVector Centre=AtHub(A,.052,.027);
            Tube(Bell,Centre,Centre+Out*.006,.0055);
            Slots.Box(Centre+Out*.006,{.003,.001,.003});
        }
    }
    if(Detailed)WheelStudy::VentWall(Disc,Slots,bFront,Side);
    // Two cheeks straddle the rotor, linked by three bridges above the OD.
    const double Center=bFront ? UE_DOUBLE_PI+.16 : -.26;
    const double Base=R*.635, Tip=R+Pack.caliperExtra;
    for(int32 K=0;K<12;++K)
    {
        const double A=Center-.615+K*.1025, B=A+.1025;
        const double Overhang=K==0 || K==11 ? .013 : 0.;
        const double Z=Pack.shoeDepth-Overhang;
        auto Plate=[&](FSurface& L,double R0,double R1,double Z0,double Z1,FVector Normal) {
            L.Quad(AtHub(A,R0,Z0),AtHub(B,R0,Z0),AtHub(B,R1,Z1),AtHub(A,R1,Z1),Normal);
        };
        const auto Normal=Ray(.5*(A+B));
        for(double S:{-1.,1.})
        {
            Plate(Casting,Base,Tip,S*Z,S*Z,Out*S);
            Plate(Casting,Base,Base,S*.019,S*Z,-Normal);
            Plate(Casting,Tip,Tip,S*.019,S*Z,Normal);
            Plate(Mount,Base,R-.006,S*.017,S*.017,Out*S);
            if(K==1 || K==5 || K==9)
            {
                const auto P=AtHub(B,R-.011,S*Z);
                Tube(Hardware,P,P+Out*(S*.004),.008);
                Mount.Box(P+Out*(S*.004),{.005,.001,.005});
            }
            for(double Q:{A,B})
            {
                const double Start=K==0 || K==11 ? .019 : Z;
                const double End=K==0 || K==11 ? Z : Pack.shoeDepth;
                if(Start==End)continue;
                Casting.Quad(AtHub(Q,Base,S*Start),AtHub(Q,Tip,S*Start),AtHub(Q,Tip,S*End),
                             AtHub(Q,Base,S*End),Ray(Q+(Q==A?-1.:1.)*UE_DOUBLE_PI*.5));
            }
        }
        if(K%4<2)Plate(Casting,Tip,Tip,-.019,.019,Normal);
    }
    // Stub axle and inboard intake. The mouth moves with the steering axis.
    Tube(Hardware,Out*(Pack.center+.024),Out*(Pack.outer-.014),.024);
    if(Detailed)WheelStudy::Cooling(Mount,Casting,Hardware,bFront,Side);
    else
    {
    const double Axle=.008-shsim::coachwork::TyreProfile::fitted(bFront).inner();
    const FRing Inlet{.144,Side*(Axle-.021),.023,.029,.074,.57,.017};
    Loft(Mount,{{-.007,Side*(Axle-.024),.014,.037,.082},Inlet},nullptr,0,true);
    Duct(Mount,Mount,Mount,Inlet,.048);
    for(int32 N=-2;N<=2;++N)
        Tube(Hardware,{.132,Side*(Axle-.039),.023+N*.018},
                      {.132,Side*(Axle-.003),.023+N*.018},.0015);
    }
    const FLinearColor Finish[]={{.125f,.139f,.172f},{.252f,.31f,.328f},{.306f,.122f,.092f}};
    Mount.Upload(Caliper,0,Paint,{.009f,.011f,.014f},2.f,.34f,.18f);
    Casting.Upload(Caliper,1,Paint,Finish[Variant],0.f,.27f,.69f);
    Hardware.Upload(Caliper,2,Paint,{.41f,.384f,.33f},0.f,.25f,.81f);
    Disc.Upload(Rotor,0,Paint,{.072f,.069f,.066f},.41f,.57f,.18f);
    Bell.Upload(Rotor,1,Paint,{.17f,.165f,.154f},0.f,.32f,.75f);
    Slots.Upload(Rotor,2,Paint,{.009f,.009f,.011f},0.f,.65f,.04f);
}

using FTail=BodyProfile::RearWing;
inline FVector RamRoot(const FTail& Tail)
{
    return FVector(-2.228,0.,Tail.height-Tail.bowl-.139);
}

inline FVector RamEye(const FTail& Tail,double Open)
{
    const auto Point=Tail.posed({FTail::pivotX-.026+.575*Tail.depth,
                                 Tail.height-Tail.bowl-.098},Open);
    return FVector(Point.x,0.,Point.z);
}
