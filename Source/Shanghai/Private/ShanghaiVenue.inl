// Included inside ShanghaiMesh. Extend the existing seating terraces and pits.
// All dimensions are authored in metres, in the local road frame.
#include "ShanghaiTrackside.inl"
void AddVenue(const shsim::Circuit& Circuit, UProceduralMeshComponent* Pavement,
              UMaterialInterface* Paint)
{
    FSurface Navy, Pearl, Cherry, Jade, Ochre, Signals[5];
    FSurface Aluminium, Amber, Crystal;
    Trackside::Facilities(Circuit,Navy,Pearl,Cherry,Jade,Ochre,Aluminium,Amber,Crystal);
    AddSkyGalleries(Circuit,Aluminium,Cherry,Navy,Crystal,Amber);
    AddGrandstandRoof(Circuit,Aluminium,Navy,Cherry,Amber,Crystal);
    const FVector Up = FVector::UpVector;
    // Batch the crowd into the facade draw calls. A staggered row has empty
    // seats, contrasting shirts, faces and team caps visible from the track.
    auto Crowd = [&](FVector Seat, FVector Along, FVector Forward, int32 Count, int32 Seed, bool bNear=false)
    {
        for (int32 K=0; K<Count; ++K)
        {
            const int32 Style = (Seed*197+K*97+K*K*41+K*Seed*3)%613;
            if (Style%7==0) continue;
            const FVector Root = Seat+Along*((K-(Count-1)*.5)*.601+.015*(Style%7-3));
            const double Rise=(Style%13==3 || Style%11==5) ? .327 : 0.;
            const FVector Neck = Root+Up*(.41+Rise+.016*(Style%9))+Along*(.019*(Style%5-2));
            const FVector Head = Neck+Up*(.162+.009*(Style%5))+Forward*(.024*(Style%4));
            FSurface& Shirt = Style%4==0 ? Navy : (Style%7==1 ? Jade :
                (Style%5==2 ? Crystal : (Style%9==2 ? Amber : (Style%3 ? Cherry : Pearl))));
            const FVector Half = Along*(.183+.009*(Style%6));
            const FVector Waist=Root+Up*Rise;
            if(Rise>0.) Navy.Quad(Root-Half*.69,Root+Half*.69,Waist+Half*.77,Waist-Half*.77,Forward);
            const FVector Shoulder=Neck-Up*.064;
            Shirt.Quad(Waist-Half*.77,Waist+Half*.77,Shoulder+Half,Shoulder-Half,Forward);
            Shirt.Quad(Shoulder-Half,Shoulder+Half,Neck+Half*.55,Neck-Half*.55,Forward);
            Ochre.Quad(Neck-Along*.099,Neck+Along*.099,Head+Along*.085,Head-Along*.085,Forward);
            (Style%2 ? Navy : Pearl).Quad(Head-Along*.115,Head+Along*.115,
                Head+Along*.079+Up*.065,Head-Along*.079+Up*.065,Forward);
            if (Style%6==2)
            {
                const FVector Hand=Head+Half*1.8+Up*.15;
                Shirt.Quad(Neck+Half-Up*.117,Neck+Half,Hand,Hand-Up*.109,Forward);
                Ochre.Quad(Hand-Up*.105,Hand,Hand+Along*.071+Up*.064,Hand+Along*.109-Up*.041,Forward);
            }
            if(bNear)
            {
                // Close rows are usually seen at grazing incidence down the straight.
                // Give shirts, heads and caps a side silhouette in both directions.
                const FVector Back=Forward*(.192+.008*(Style%7));
                for(double Sign:{-1.,1.})
                {
                    const FVector Arm=Half*Sign;
                    const FVector Brow=Head+Along*(.085*Sign);
                    const FVector Jaw=Neck+Along*(.099*Sign);
                    Shirt.Quad(Waist+Arm*.77,Shoulder+Arm,Shoulder+Arm*.78-Back,
                               Waist+Arm*.8-Back,Along*Sign);
                    if(Sign<0. || Style%6!=2) {
                        const FVector Elbow=Shoulder+Arm*1.13-Up*(.19+.012*(Style%5))+Forward*.046;
                        const FVector Wrist=Root+Up*(Rise+.121)+Arm*.59+Forward*.18;
                        Shirt.Quad(Shoulder+Arm*.73,Shoulder+Arm,Elbow+Arm*.18,Elbow-Arm*.39,Forward);
                        Ochre.Quad(Elbow-Arm*.39,Elbow+Arm*.16,Wrist,Wrist-Arm*.32+Up*.051,Forward);
                    }
                    if(Style%5==1)
                        Pearl.Quad(Shoulder+Arm*.13,Shoulder+Arm*.61,
                            Shoulder+Arm*.61-Up*.052+Forward*.013,Shoulder+Arm*.13-Up*.052+Forward*.013,Forward);
                    Ochre.Quad(Jaw,Brow,Brow-Back*.82,Jaw-Back*.64,Along*Sign);
                    (Style%2 ? Navy : Pearl).Quad(Brow+Forward*.054,Brow-Back*.85,
                        Brow-Back*.68+Up*.063,Brow+Up*.065,Along*Sign);
                }
                const FVector Lap=Root+Forward*(.128+.018*(Style%6));
                Navy.Quad(Root-Half*.86,Root+Half*.86,Lap+Half*.74-Up*.077,
                          Lap-Half*.74-Up*.077,Up);
            }
        }
    };

    auto Flag = [&](FVector Base, FVector Along, FVector Forward, int32 Seed)
    {
        Pearl.Box(Base+Up*1.77,{.033,.033,1.77});
        FSurface& Fabric=Seed%3==0 ? Cherry : (Seed%3==1 ? Jade : Navy);
        auto Vertex = [&](int32 K,double H)
        {
            const double T=K*.125;
            return Base+Along*(2.17*T)+Forward*(.28*T*FMath::Sin(T*10.+Seed))+
                   Up*(3.48-H-.29*T+.11*T*FMath::Cos(T*9.+Seed));
        };
        for (int32 K=0; K<8; ++K)
            for (double Side : {-1.,1.})
                for (int32 Row=0; Row<3; ++Row)
                {
                    constexpr double Stripes[]={0.,.68,.812,1.09};
                    const double A=Stripes[Row], B=Stripes[Row+1];
                    (Row==1 ? Pearl : Fabric).Quad(Vertex(K,A),Vertex(K+1,A),
                        Vertex(K+1,B),Vertex(K,B),Forward*Side);
                }
    };

    for (int32 Bay=0; Bay<31; ++Bay)
    {
        const auto P = Circuit.at(-221.+Bay*13.);
        const FVector Along(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0);
        const FVector Facing(-Along.Y,Along.X,0);
        auto Point = [&](double X,double Y,double H){ return At(P,Y,H)+Along*X; };
        // Repeating fascia, recessed lettering and a thin steel return. Keep
        // the original wall and its collision plane at exactly 13 metres.
        if(Bay%4<2)
        {
            const FVector Wall=Point(0.,-12.977,.583);
            const FVector H=Up*.455,L=Along*6.36;
            (Bay%4 ? Cherry : Navy).Quad(Wall-L-H,Wall+L-H,Wall+L+H,Wall-L+H,Facing);
            Trackside::Lettering(Pearl,Wall+Facing*.026,Along,Facing,.104);
            for(double Sign:{-1.,1.})
            {
                const FVector A=Wall+Facing*.019+Along*(4.53*Sign);
                for(int32 T=0;T<4;++T)
                {
                    const FVector B=A+Along*(T*.32);
                    const FVector R=Along*.16;
                    Pearl.Quad(B-H*.59,B+R-H*.59,B+R*3.+H*.59,B+R*2.+H*.59,Facing);
                }
            }
        }
        if(Bay%3)
        {
            Crowd(Point(0.,19.38,8.513),Along,-Facing,12,1382+Bay*13);
            if(Bay%3==1) Flag(Point(-4.71,19.41,8.58),Along,-Facing,146+Bay);
        }
        // Dark return behind the first rank of seats. Glass and balcony
        // rails are offset from the window plane to retain shadow depth.
        for(double D:{-5.65,-2.82,0.,2.82,5.65})
        {
            Aluminium.Box(Point(D,18.89,9.16),{.043,.081,.755},P.yaw);
            Pearl.Box(Point(D,18.26,12.08),{.53,.25,.046},P.yaw);
        }
        Crystal.Box(Point(0.,18.91,8.72),{6.39,.035,.33},P.yaw);
        Aluminium.Box(Point(0.,18.86,9.91),{6.47,.066,.041},P.yaw);
        for (int32 Row=0; Row<21; ++Row)
        {
            const double Y=Row<7 ? -15.83-Row*1.45 : -25.95-(Row-7)*1.48;
            const double H=Row<7 ? 2.+Row*1.32 : 12.12+(Row-7)*1.14;
            Crowd(Point(0,Y,H),Along,Facing,19,Bay*21+Row,Row<5);
        }
        // Shaded risers at the lower seven seating levels keep the crowd from
        // reading as isolated dots against alternating white concrete steps.
        for(int32 Row=0; Row<7; ++Row)
        {
            const double Depth=-16.-1.45*Row, Level=2.+1.32*Row;
            const FVector A=Point(-5.89,Depth-.05,Level+.042);
            const FVector B=A+Along*11.78;
            ((Bay/3+Row/2)%3 ? Navy : Crystal).Quad(A,B,B+Up*.34,A+Up*.34,Facing);
        }
        if (Bay%2==0) Flag(Point(-5.7,-23.26,8.63),Along,Facing,Bay);
        // Shallow door trim is only visible from the apron. Keep each strip
        // to one outward-facing panel, avoiding hidden box faces at distance.
        auto Mark=[&](FSurface& Mat,double X,double Y,double Z,double DX,double DZ)
        {
            const FVector A=Point(X-DX,Y,Z-DZ), B=A+Along*(2.*DX);
            Mat.Quad(A,B,B+Up*(2.*DZ),A+Up*(2.*DZ),-Facing);
        };
        for (double Side : {-1.,1.})
        {
            if (Bay>=8 && Bay<=10) continue; // Open workshop beneath the control deck.
            // Full-height bay mullions, sliding panel joints and overhead light strips.
            const double X=Side*3.;
            Navy.Box(Point(X,19.675,4.31),{1.01,.10,.275},P.yaw);
            for (int32 K=0; K<6; ++K)
                Mark(Navy,X,19.797,.39+K*.62,2.6,.014);
            for (double Edge : {-1.,1.})
            {
                Pearl.Box(Point(X+Edge*2.54,19.78,2.07),{.053,.07,1.88},P.yaw);
                Jade.Box(Point(X+Edge*2.36,19.76,2.07),{.039,.072,1.88},P.yaw);
            }
            Pearl.Box(Point(X,19.03,5.48),{1.49,.026,.042},P.yaw);
            // Two-digit garage number, read left-to-right from the pit apron.
            constexpr int32 Segments[]={63,6,91,79,102,109,125,7,127,111};
            const int32 Number=Bay*2+(Side>0. ? 2 : 1);
            for (int32 Digit=0; Digit<2; ++Digit)
            {
                const int32 Bits=Segments[Digit==0 ? Number/10 : Number%10];
                const double C=X+(Digit==0 ? .154 : -.154);
                for (int32 K=0; K<7; ++K)
                {
                    if (!(Bits & (1<<K))) continue;
                    const bool bFlat=K==0 || K==3 || K==6;
                    constexpr double DX[]={0,-1,-1,0,1,1,0};
                    constexpr double DZ[]={2,1,-1,-2,-1,1,0};
                    Mark(Pearl,C+DX[K]*.099,19.551,4.31+.096*DZ[K],bFlat ? .113 : .017,bFlat ? .017 : .088);
                }
            }
        }
        for (int32 K=-4; K<=4; ++K)
        {
            Pearl.Box(Point(K*1.44,18.041,7.3),{.024,.046,.71},P.yaw);
            Navy.Box(Point(K*1.44,19.97,10.29),{.023,.19,1.86},P.yaw);
        }
        Pearl.Box(Point(0.,18.018,7.14),{6.44,.047,.032},P.yaw);
        Navy.Box(Point(0.,17.854,12.22),{6.44,.17,.089},P.yaw);
        // Door framing and wire guard rail at the balcony edge.
        for (double X:{-4.5,-1.5,1.5,4.5})
            Aluminium.Box(Point(X,18.76,8.72),{.042,.042,.42},P.yaw);
        for(double Z:{8.68,9.08}) Aluminium.Box(Point(0.,18.74,Z),{6.48,.041,.032},P.yaw);
        // A contrasting band runs under the roof line.
        (Bay%3==1 ? Jade : Cherry).Box(Point(0.,17.813,12.41),{6.44,.173,.101},P.yaw);
    }

    // The opposite ribbon after T15 leaves little room for the pit-side
    // bank at T14. End it ahead of the bend and use a shallower cross-section.
    // Each longitudinal row has 13 independent masts within a 288 m run.
    auto Bank = [&](double S,double Side,int32 Seed,bool bLotus)
    {
        const auto P=Circuit.at(S);
        const FVector Along(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0);
        const FVector Away(-Along.Y*Side,Along.X*Side,0);
        const bool bInside=bLotus && Side>0.;
        const double Face=bInside ? 20.97 : 29.;
        const double Half=bLotus ? 144./13. : 11.97;
        const double Tread=bInside ? 1.63 : 1.85;
        const FVector Anchor=At(P,Side*Face,0.);
        const FVector Axis=Anchor+Away*(Tread*4.15);
        const double Depth=bInside ? 8.38 : 12.14;
        const FVector Rear=Anchor+Away*(7.5*Tread);
        for (int32 Row=0; Row<8; ++Row)
        {
            const double H = 2.55+Row*1.37;
            const FVector Step = Anchor+Away*(Row*Tread);
            // Single riser and tread instead of a separate hidden box per row.
            const FVector L=Step-Along*Half-Away*(Tread*.5)+Up*H;
            const FVector R=L+Along*(Half*2.);
            const FVector Drop=Up*(Row==0 ? H+7. : 1.37);
            Aluminium.Quad(L,R,R-Drop,L-Drop,-Away);
            Pearl.Quad(L,R,R+Away*Tread,L+Away*Tread,Up);
            for (double Sign : {-1.,1.})
            {
                const FVector Offset=Along*(Sign*Half*.5);
                (Row%4==0 ? Crystal : (Row/2%2 ? Navy : Cherry)).Box(
                    Step+Offset+Up*(H+.25),{Half*.45,.48,.257},P.yaw);
                const FVector End=Step+Along*(Sign*Half);
                Aluminium.Quad(End-Away*Tread*.5-Up*7.,End+Away*Tread*.5-Up*7.,
                    End+Away*Tread*.5+Up*H,End-Away*Tread*.5+Up*H,Along*Sign);
                Crowd(Step+Offset+Up*(H+.51),Along,-Away,16,Seed+Row*79+(Sign>0. ? 0 : 17),Row<2);
            }
        }
        Navy.Quad(Rear-Along*Half-Up*7.,Rear+Along*Half-Up*7.,Rear+Along*Half+Up*12.14,
                  Rear-Along*Half+Up*12.14,Away);
        Flag(Anchor-Along*(Half-.68)+Away*(Tread*3.)+Up*6.65,Along,-Away,Seed/24);
        for (double X:{-1.,1.})
        {
            const FVector Start=Anchor+Along*(X*.41)+Up*3.49;
            VenueBrace(Navy,Start,Start+Away*(7.23*Tread)+Up*9.8,.052);
            for(int32 J=0;J<=3;++J)
                Navy.Box(Start+Away*(2.33*Tread*J)+Up*(J*3.2-.46),{.042,.042,.49},P.yaw);
        }
        if(!bLotus)
        {
            // Rear screen on two masts, with a low fascia facing the track.
            const FVector Toe=Anchor-Away*Tread*.53;
            const FVector L=Toe-Along*Half, R=Toe+Along*Half;
            (Seed%5<2 ? Cherry : Crystal).Quad(L+Up*.85,R+Up*.85,R+Up*2.34,L+Up*2.34,-Away);
            for(double Sign:{-1.,1.})
            {
                const FVector Back=Rear+Along*(Half*Sign*.8);
                VenueBrace(Navy,Back+Up*12.,Back+Up*14.4,.105);
            }
            Crystal.Box(Rear+Up*13.42,{Half,.10,.67},P.yaw);
            Pearl.Box(Rear+Up*14.18,{Half,.13,.085},P.yaw);
            return;
        }

        // A continuous ribbon outside the barrier and a pair of sloping rails.
        const FVector FrontEdge=Anchor-Away*(Tread*.5+.027);
        const FVector U=FrontEdge-Along*Half, V=FrontEdge+Along*Half;
        (Seed%7<3 ? Cherry : Crystal).Quad(U+Up*.78,V+Up*.78,V+Up*2.31,U+Up*2.31,-Away);
        Trackside::Lettering(Pearl,FrontEdge+Up*1.53-Away*.05,-Along*Side,-Away,.172);
        // Resolve each public access stair at the end of the bank. Add ribs
        // on the visible ends so the grandstand has no flat end slab.
        if(Seed==700 || Seed==901 || Seed==784 || Seed==1033)
        {
            const double Sign=(Seed==700 || Seed==901) ? -1. : 1.;
            const FVector Edge=Anchor+Along*((Half+.031)*Sign);
            for(int32 T=0;T<8;++T)
            {
                const double H=2.55+T*1.37;
                const FVector Foot=Edge+Away*(T*Tread);
                Navy.Box(Foot+Up*(H*.5),{.047,Tread*.465,H*.49},P.yaw);
                Pearl.Box(Foot+Up*(H-.39),{.063,Tread*.47,.045},P.yaw);
                Cherry.Box(Foot+Up*(H-.156),{.054,Tread*.47,.115},P.yaw);
                if(T>2)
                    Crystal.Box(Foot+Up*2.32,{.074,Tread*.386,.912},P.yaw);
            }
        }
        for(double X:{-1.,1.})
        {
            const FVector Base=Anchor+Along*(Half*X*.929);
            VenueBrace(Aluminium,Base+Up*3.,Base+Away*(7.*Tread)+Up*12.7,.078);
        }

        // Scalloped membrane with nine tension valleys, a thickened lip,
        // radial stays and splayed struts. Rotate the lower ribs off the mast.
        const FVector Hub=Axis+Up*18.63;
        const FVector Peak=Axis+Up*21.76;
        VenueBrace(Aluminium,Axis+Up*5.,Peak,.27);
        Cherry.Box(Peak,{.245,.245,.18},P.yaw);
        auto Leaf = [&](int32 K,double Radius)
        {
            const double T=K*UE_DOUBLE_PI/27.;
            const double Valley = FMath::Cos(9.*T);
            const double Shape=Radius*(1.-.027*Valley);
            const double Z=1.32*Radius*FMath::Sin(T)-4.95*Radius+
                           Radius*Radius*(4.36-.64*Valley);
            return Hub+Along*(Half*.971*Shape*FMath::Cos(T))+
                Away*(Depth*Shape*FMath::Sin(T))+Up*Z;
        };
        for (int32 K=0; K<54; ++K)
        {
            for (int32 Rib=0; Rib<4; ++Rib)
            {
                constexpr double Radius[]={.024,.32,.6,.84,1.};
                const double A=Radius[Rib], B=Radius[Rib+1];
                const FVector V0=Leaf(K,A), V1=Leaf(K+1,A), V2=Leaf(K+1,B), V3=Leaf(K,B);
                Pearl.Quad(V0,V1,V2,V3,Up);
                const FVector Lip=Up*.109;
                Aluminium.Quad(V0-Lip,V1-Lip,V2-Lip,V3-Lip,-Up);
            }
            const FVector A=Leaf(K,1.), B=Leaf(K+1,1.);
            const FVector Out=(A+B)*.5-Hub;
            Pearl.Quad(A,B,B-Up*.30,A-Up*.30,Out);
            Navy.Quad(A-Up*.30,B-Up*.30,B-Up*.42,A-Up*.42,Out);
            if (K%6==0)
            {
                VenueBrace(Aluminium,A-Up*.07,Peak,.049);
                VenueBrace(Aluminium,Axis+Up*13.35,Leaf(K,.72)-Up*.14,.109);
                VenueBrace(Navy,Leaf(K,.72)-Up*.14,A-Up*.24,.071);
            }
        }
    };
    for (int32 I=0;I<13;++I)
    {
        const double Advance=(I+.5)*(288./13.);
        Bank(4444.+Advance,-1.,700+I*7,true);
        Bank(4398.+Advance, 1.,901+I*11,true);
    }
    for (double S : {477.,501.,525.,1404.,1428.,1452.,1476.,1500.,1524.,3021.,3045.,3069.})
        Bank(S,S>3000. ? 1. : -1.,static_cast<int32>(S),false);

    // Individual lens materials allow the race controller to sequence each pair.
    const auto Line=Circuit.at(0.);
    const FVector Front(-FMath::Cos(Line.yaw),-FMath::Sin(Line.yaw),0);
    const FVector Across(Front.Y,-Front.X,0);
    for (int32 K=0; K<5; ++K)
    {
        for (double H : {5.73,6.37})
        {
            const FVector Center=At(Line,(K-2)*.95,H)+Front*.401;
            Navy.Box(Center,{.011,.387,.305},Line.yaw);
            auto Arc=[&](int32 Index)
            {
                const double Angle=Index*UE_DOUBLE_PI/10.;
                return Center+Front*.021+(Across*FMath::Sin(Angle)+Up*FMath::Cos(Angle))*.243;
            };
            for (int32 J=0; J<20; J+=2)
                Signals[K].Quad(Center+Front*.055,Arc(J),Arc(J+1),Arc(J+2),Front);
            Navy.Box(Center+Up*.27+Front*.143,{.161,.31,.022},Line.yaw);
        }
        Signals[K].Upload(Pavement,23+K,Paint,{.042f,.003f,.003f});
    }
    Navy.Upload(Pavement,18,Paint,{.013f,.022f,.046f});
    Pearl.Upload(Pavement,19,Paint,{.808f,.824f,.842f});
    Cherry.Upload(Pavement,20,Paint,{.67f,.021f,.019f});
    Jade.Upload(Pavement,21,Paint,{.013f,.46f,.37f});
    Ochre.Upload(Pavement,22,Paint,{.45f,.252f,.147f});
    Aluminium.Upload(Pavement,28,Paint,{.508f,.558f,.617f},0.f,.38f,.31f);
    Amber.Upload(Pavement,29,Paint,{.977f,.292f,.031f},0.f,.43f,.18f);
    Crystal.Upload(Pavement,30,Paint,{.053f,.119f,.157f},0.f,.21f,.47f);
}
