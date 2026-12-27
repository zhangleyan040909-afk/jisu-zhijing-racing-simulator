// Included inside ShanghaiCoachwork. Keep moulded rubber, rotating metal
// and stationary ducts in the existing material/transform groups.
namespace WheelStudy {
namespace Study=shsim::coachwork::wheelstudy;

void Bead(FSurface& Rubber,const FVector& A,const FVector& B,FVector Axis,double Width,int32 Slice,bool bFlex=false)
{
    auto Point=[&](FVector Ray,Study::Band Band) {
        return Ray*Band.radius+Axis*(Width-Band.recess);
    };
    const auto& Bands=Study::sidewall;
    for(int32 I=bFlex?Study::flexibleBands+1:1;I<static_cast<int32>(UE_ARRAY_COUNT(Bands));++I)
    {
        const auto L=Bands[I-1],R=Bands[I];
        Rubber.Quad(Point(A,L),Point(B,L),Point(B,R),Point(A,R),Axis);
    }
    // Narrow mould ribs near the bead. Bound their tips by the nominal
    // casing width, well away from the stripes and the compound lettering.
    if(Slice%2==0)
    {
        const FVector N=(A*.69+B*.31).GetSafeNormal();
        const FVector M=(A*.42+B*.58).GetSafeNormal();
        const FVector TipA=Point(N,{.2528,.00006}),TipB=Point(M,{.2458,.00076});
        Rubber.Quad(Point(A,{.2528,.00024}),TipA,TipB,Point(A,{.2458,.00175}),Axis);
        Rubber.Quad(TipA,Point(B,{.2528,.00024}),Point(B,{.2458,.00175}),TipB,Axis);
    }
}

void VentWall(FSurface& Disc,FSurface& Slots,bool Front,double Side)
{
    // Each sector shares its rim vertices around an octagonal mouth.
    // The dark inset tapers inward. The rotor carries both parts as it rolls.
    const auto Rotor=Study::rotor(Front);
    auto Point=[&](Study::Point P){return FVector(P.x,Side*P.y,P.z);};
    auto Vertex=[](FSurface& Mesh,FVector P,FVector N) {
        Mesh.Positions.Add(P*100.);
        Mesh.Normals.Add(N.GetSafeNormal(1.e-18));
    };
    auto Triangle=[&](FSurface& Mesh,int32 A,int32 B,int32 C) {
        // In (angle, axle) coordinates a positive winding faces +R on
        // the right. Reverse all indices on the mirrored left assembly.
        if(Side<0.)Mesh.Indices.Append({A,C,B});
        else Mesh.Indices.Append({A,B,C});
    };
    for(int32 I=0;I<Rotor.columns;++I)for(int32 Row=0;Row<Rotor.rows;++Row)
    {
        const auto Cell=Rotor.cell(I,Row);
        const int32 Border=Disc.Positions.Num(),Lip=Border+4;
        const int32 Hole=Slots.Positions.Num();
        const FVector Bottom=Point(Cell.recess);
        const FVector Radial=FVector(Bottom.X,0.,Bottom.Z).GetSafeNormal();
        for(const auto& P:Cell.rim)Vertex(Disc,Point(P),{P.x,0.,P.z});
        for(const auto& P:Cell.lip)
        {
            const FVector V=Point(P);
            Vertex(Disc,V,{P.x,0.,P.z});
            Vertex(Slots,V,Bottom-V+Radial*(Study::Rotor::depth+.00074));
        }
        Vertex(Slots,Bottom,Radial);
        for(int32 J=0;J<4;++J)
        {
            const int32 K=J*2;
            Triangle(Disc,Border+J,Lip+K+1,Lip+K);
            Triangle(Disc,Border+J,Lip+(K+2)%8,Lip+K+1);
            Triangle(Disc,Border+J,Border+(J+1)%4,Lip+(K+2)%8);
        }
        for(int32 J=0;J<8;++J)
            Triangle(Slots,Hole+8,Hole+J,Hole+(J+1)%8);
    }
}

// Axle spindle stays with the rotating bell when the wheel comes off.
// The bore is lined and closed behind the locating shoulder. No end-on
// view can see through the shaft to the suspension pickup.
void Spindle(FSurface& Metal,FSurface& Shadow,bool Front,double Side)
{
    const auto Kit=Study::rotor(Front).pack;
    const double Start=Kit.center+.027;
    const double End=Kit.outer-.018;
    const FVector Axis(0.,Side,0.);
    constexpr int32 Sectors=36;
    auto Ray=[](int32 J) {
        const double T=J*(2.*UE_DOUBLE_PI/Sectors);
        return FVector(FMath::Cos(T),0.,FMath::Sin(T));
    };
    for(int32 I=0;I<Sectors;++I)
    {
        const FVector A=Ray(I),B=Ray(I+1);
        auto Ring=[&](FSurface& Layer,double R0,double Y0,double R1,double Y1) {
            const FVector N=(A+B)*(.5*(Y1-Y0))+Axis*(R0-R1);
            Layer.Quad(A*R0+Axis*Y0,B*R0+Axis*Y0,B*R1+Axis*Y1,A*R1+Axis*Y1,N);
        };
        Ring(Metal,.035,Start-.001,.035,Start+.003);
        Ring(Metal,.035,Start+.003,.032,Start+.006);
        Ring(Shadow,.032,Start+.006,.029,Start+.006);
        Ring(Metal,.029,Start+.006,.026,Start+.009);
        Ring(Metal,.026,Start+.009,.026,Start+.023);
        Ring(Metal,.026,Start+.023,.0236,Start+.027);
        Ring(Metal,.0236,Start+.027,.0236,End-.037);
        Ring(Metal,.0236,End-.037,.0245,End-.035);
        Ring(Metal,.0245,End-.035,.0245,End-.032);
        Ring(Metal,.0245,End-.032,.0224,End-.031);
        Ring(Shadow,.0224,End-.031,.0224,End-.004);
        Ring(Metal,.0224,End-.004,.0204,End);
        Ring(Metal,.0204,End,.0142,End);
        Ring(Metal,.0142,End,.0128,End-.0021);
        Ring(Shadow,.0128,End-.0021,.0128,End-.024);
        Ring(Metal,.0128,End-.024,.0109,End-.0248);
        Ring(Shadow,.0109,End-.0248,.0109,End-.033);
        if(I%2==0)
        {
            const FVector C=Axis*(End-.033);
            Shadow.Quad(C,C+A*.0109,C+B*.0109,C+Ray(I+2)*.0109,Axis);
        }
    }
    // Nine turns cut on a continuous helix, with short lead-in and
    // run-out. The root goes slightly under the cylinder to avoid gaps.
    constexpr int32 Steps=9*Sectors;
    auto Thread=[&](int32 I,int32 Edge) {
        const double Along=End-.0294+.00265*I/Sectors;
        const double Gain=(I<6?I:(I>Steps-6?Steps-I:6))/6.;
        const double Radius=Edge==0 ? .02235+.00125*Gain : .02215;
        return Ray(I%Sectors)*Radius+Axis*(Along+.00115*Edge);
    };
    for(int32 I=0;I<Steps;++I)
        for(int32 Flank:{-1,1})
            Metal.Quad(Thread(I,Flank),Thread(I+1,Flank),Thread(I+1,0),Thread(I,0),
                       Ray(I%Sectors)+Axis*(Flank*.82));
}

void Cooling(FSurface& Mount,FSurface& Casting,FSurface& Hardware,bool Front,double Side)
{
    const auto Set=Study::inlet(Front);
    const FRing Mouth{Set.x,Side*Set.lateral,Set.height,Set.halfWidth,
                      Set.halfHeight,Set.round,Set.taper};
    const double Y=Set.lateral*Side;
    Loft(Mount,{{-.058,Y+Side*.043,-.021,.046,.046,.72,-.1},
                {-.031,Y+Side*.017,-.009,.041,.072,.66,-.06},
                {.026,Y,.005,.036,.084,.62,.01},
                {.077,Y-Side*.005,.013,.033,.081,.56,.08},
                Mouth},nullptr,0,true);
    Duct(Mount,Mount,Mount,Mouth,.055);
    // Ten shaped surfaces in the intake guide the eye into a recessed
    // mouth. The depth varies across each vane. A stainless divider casts
    // a fine shadow onto the two passages.
    for(int32 K=-2;K<=2;++K)
    {
        const double T=K*.292;
        const double Z=Set.height+Set.halfHeight*T;
        const double W=Set.halfWidth*.96*(1.+T*Set.taper);
        const FVector H(0.,W,0.);
        const FVector A(Set.x-.006,Y,Z),B(Set.x-.037,Y,Z-.0057);
        const FVector Lip(.0008,0.,.0014);
        Casting.Quad(A-H,A+H,B+H*.86,B-H*.86,{0.,0.,1.});
        Mount.Quad(A-H-Lip,A+H-Lip,A+H,A-H,{1.,0.,0.});
    }
    Tube(Hardware,{Set.x-.003,Y,Set.height-Set.halfHeight*.86},
                  {Set.x-.003,Y,Set.height+Set.halfHeight*.86},.0014);
    const auto Kit=Study::rotor(Front).pack;
    const double Mid=Front ? UE_DOUBLE_PI+.16 : -.26;
    // Three stepped piston bosses per cheek. In contrast to the disc,
    // the fins, connecting galleries and housing never roll with the tyre.
    for(double Face:{-1.,1.})
    {
        const FVector Axis(0.,Side*Face,0.);
        FVector Previous=FVector::ZeroVector;
        for(int32 Piston=-1;Piston<=1;++Piston)
        {
            const double T=Mid+Piston*.355;
            const FVector Radial(FMath::Cos(T),0.,FMath::Sin(T));
            const FVector Base=Radial*(Kit.discRadius-.0335)+FVector(0.,Kit.center*Side,0.)+Axis*Kit.shoeDepth;
            const double R=.0128+.0012*Piston;
            auto Ring=[&](int32 J,double Radius,double H) {
                const double Angle=J*UE_DOUBLE_PI/8.;
                return Base+FVector(FMath::Cos(Angle),0.,FMath::Sin(Angle))*Radius+Axis*H;
            };
            for(int32 J=0;J<16;++J)
            {
                const FVector A=Ring(J,R*1.15,-.001),B=Ring(J+1,R*1.15,-.001);
                const FVector C=Ring(J+1,R,.0042),D=Ring(J,R,.0042);
                Casting.Quad(A,B,C,D,(A+B)*.5-Base+Axis*.002);
                Casting.Quad(D,C,Ring(J+1,R*.72,.0042),Ring(J,R*.72,.0042),Axis);
                Mount.Quad(Ring(J,R*.72,.0042),Ring(J+1,R*.72,.0042),
                           Ring(J+1,R*.52,.0027),Ring(J,R*.52,.0027),Axis);
                if(J%2==0)Hardware.Quad(Base+Axis*.0027,Ring(J,R*.52,.0027),
                                        Ring(J+1,R*.52,.0027),Ring(J+2,R*.52,.0027),Axis);
            }
            const FVector Link=Base+Axis*.002;
            if(Piston>-1)Tube(Casting,Previous,Link,.003);
            Previous=Link;
        }
    }
}
} // namespace WheelStudy
