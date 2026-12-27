// Inside ShanghaiSpectators. All portrait extras still feed the single
// vertex-coloured crowd mesh. Dimensions below are metres.
struct FPortrait
{
    FSurface& Hair;
    FSurface& Lip;
    FSurface& White;

    // A front-biased sampling of the cheek and brow keeps several stations
    // across the nose, while the nape needs only a handful of vertices.
    void Head(FSurface& Skin,FSurface& Cap,FSurface& Lens,FVector Jaw,
              FVector Side,FVector Look,int32 Style)
    {
        const FVector Z=FVector::UpVector;
        const double W=.96+.022*(Style%5);
        const double H=.95+.025*(Style%5);
        auto P=[&](double X,double Y,double Height){
            return Jaw+Side*(X*W)+Look*Y+Z*(Height*H);
        };
        struct FSlice {double Height,Width,Depth,Shift,Bridge;};
        constexpr FSlice Face[]={
            {-.007,.025,.032,.048,0.},{.003,.043,.056,.035,0.},
            {.024,.062,.075,.019,0.},{.037,.068,.084,.014,0.},
            {.048,.071,.089,.008,0.},{.061,.074,.093,.003,.006},
            {.069,.076,.095,.002,.024},{.081,.080,.098,.000,.019},
            {.097,.082,.099,-.003,.013},{.111,.083,.099,-.006,.011},
            {.128,.084,.102,-.004,.006},{.148,.084,.101,-.005,.002},
            {.172,.082,.094,-.006,0.},{.201,.062,.064,-.008,0.}};
        constexpr double Arc[]={0.,.105,.22,.39,.61,.89,1.22,1.57,1.93,2.26,2.58,2.87,UE_DOUBLE_PI};
        auto At=[&](int32 I,int32 J){
            const double A=I<=12?Arc[I]:-Arc[24-I];
            const auto& R=Face[J];
            const double Nose=(I==0?1.:(I==1||I==23)?.68:0.)*R.Bridge;
            return P(FMath::Sin(A)*R.Width,R.Shift+R.Depth*FMath::Cos(A)+Nose,R.Height);
        };
        const int32 Start=Skin.Positions.Num();
        for(int32 I=0;I<24;++I)for(int32 J=0;J<14;++J){
            const FVector Along=At(I,J==13?13:J+1)-At(I,J?J-1:0);
            const FVector Across=At((I+1)%24,J)-At((I+23)%24,J);
            Skin.Positions.Add(At(I,J)*100.);
            Skin.Normals.Add((FVector::CrossProduct(Along,Across)*10000.).GetSafeNormal());
            const int32 A=Start+I*14+J,B=Start+((I+1)%24)*14+J;
            if(J<13)Skin.Indices.Append({A,B,B+1,A,B+1,A+1});
        }
        // Shape the mouth corners, nostrils and eyelids in head coordinates.
        const bool Open=Style%4==3 || Style%13==3;
        for(double S:{-1.,1.}){
            auto Q=[&](double X,double Y,double Height){return P(S*X,Y,Height);};
            const FVector Out=Side*S;
            // Follow the cheek in short ribbons so the corners sit back
            // against the face in a side view.
            const double Smile=.037+.001*(Style%4);
            const FVector UpperLip[]={Q(0,.1,.041),Q(.008,.0998,.042),Q(.016,.097,.04),Q(.022,.094,Smile+.0008)};
            const FVector LowerLip[]={Q(0,.098,Open?.028:.033),Q(.008,.0978,Open?.029:.033),
                Q(.016,.096,Open?.032:.035),Q(.022,.094,Smile-.0008)};
            for(int32 K=0;K<3;++K)Lip.Quad(UpperLip[K],UpperLip[K+1],LowerLip[K+1],LowerLip[K],Look);
            if(Open){
                White.Quad(Q(0,.101,.038),Q(.009,.1,.038),Q(.009,.1,.034),Q(0,.101,.033),Look);
                White.Quad(Q(.009,.1,.038),Q(.016,.098,.038),Q(.016,.098,.036),Q(.009,.1,.034),Look);
            }
            Lip.Quad(Q(.003,.113,.065),Q(.011,.109,.066),Q(.011,.107,.063),Q(.004,.111,.064),Look);
            const FVector Ear=Q(.081,-.004,.087);
            const FRing Helix[]={{Ear-Z*.028,.005,.009,-.8},{Ear-Z*.013,.012,.016,-.2},
                {Ear+Z*.015,.014,.02,.17},{Ear+Z*.032,.006,.013,.86}};
            Shell(Skin,Side,Look,Helix,4,true);
            Lip.Quad(Ear+Out*.014-Z*.007,Ear+Out*.015+Look*.008+Z*.005,
                     Ear+Out*.014+Z*.014,Ear+Out*.013-Look*.006,Out);
            Hair.Quad(Q(.013,.1,.123),Q(.029,.094,.127),Q(.029,.094,.122),Q(.014,.1,.119),Look);
            Hair.Quad(Q(.029,.094,.127),Q(.047,.082,.126),Q(.047,.082,.122),Q(.029,.094,.122),Look);
            Hair.Quad(Q(.047,.082,.126),Q(.055,.073,.121),Q(.055,.073,.120),Q(.047,.082,.122),Look);
            if(Style%3==1){
                const FVector Lid[]={Q(.018,.094,.108),Q(.027,.091,.112),Q(.037,.087,.112),Q(.046,.079,.109)};
                const FVector Rim[]={Q(.018,.094,.106),Q(.027,.091,.103),Q(.037,.087,.103),Q(.046,.079,.107)};
                for(int32 K=0;K<3;++K){
                    (K==1?Hair:White).Quad(Lid[K],Lid[K+1],Rim[K+1],Rim[K],Look);
                    Hair.Quad(Lid[K],Lid[K+1],Lid[K+1]+Z*.002,Lid[K]+Z*.002,Look);
                }
            }else{
                // Wraparound lenses with radiused outside corners, bridge
                // and narrow temples running back to the ears.
                const FVector Upper[]={Q(.007,.116,.119),Q(.023,.114,.126),Q(.05,.104,.126),
                    Q(.069,.088,.123),Q(.077,.075,.119)};
                const FVector Lower[]={Q(.009,.117,.102),Q(.023,.114,.086),Q(.049,.104,.084),
                    Q(.068,.088,.091),Q(.077,.075,.108)};
                for(int32 K=0;K<4;++K){
                    Lens.Quad(Upper[K],Upper[K+1],Lower[K+1],Lower[K],Look+Out);
                    Hair.Quad(Upper[K],Upper[K+1],Upper[K+1]+Z*.004,Upper[K]+Z*.004,Look+Out);
                }
                Hair.Quad(Q(0,.119,.117),Q(.012,.116,.119),Q(.012,.116,.112),Q(0,.119,.11),Look);
                Hair.Quad(Upper[4],Lower[4],Q(.088,-.023,.113),Q(.088,-.023,.119),Out);
                White.Quad(Q(.080,.066,.116),Q(.082,.052,.116),Q(.082,.052,.113),Q(.080,.066,.113),Out);
            }
        }
        const bool Bare=Style%5<2;
        const bool Long=Style%5==1 && Style%2;
        const double Lift=Bare?.009*(Style%4):.011;
        // Volumetric nape with a continuous curved hairline behind the ears.
        const int32 Base=Hair.Positions.Num();
        for(int32 I=0;I<=13;++I){
            const double A=.97+I*(2.*UE_DOUBLE_PI-1.94)/13.;
            const double X=FMath::Sin(A),Y=FMath::Cos(A);
            const FVector N=(Side*X+Look*Y).GetSafeNormal();
            const double End=.112-(Long?.246:.068)*FMath::Sin(I*UE_DOUBLE_PI/13.)+.006*FMath::Cos(I*4.);
            for(int32 K=0;K<3;++K){
                const double Height=K==0?End:K==1?.129:.15;
                const double Width=K==0 && !Long?.079:K==2?.084:.089;
                const double Depth=K==2?.101:K==0 && !Long?.094:.109;
                Hair.Positions.Add(P(X*Width,Y*Depth-.006,Height)*100.);
                Hair.Normals.Add(N);
                const int32 A0=Base+I*3+K;
                if(I<13 && K<2)Hair.Indices.Append({A0,A0+3,A0+4,A0,A0+4,A0+1});
            }
        }
        // Lateral crown offset breaks the symmetry of the hair part.
        const FRing Crown[]={{P(0,-.005,.141),.094*W,.111,-.1},
            {P(0,-.005,.155),.096*W,.113,.04},{P(.002,-.007,.177+Lift),.09*W,.107,.4},
            {P(.005,-.01,.198+Lift),.076*W,.094,.78},{P(.006,-.011,.214+Lift),.052*W,.066,1.3},
            {P(.005,-.012,.222+Lift),.015,.024,2.8}};
        Shell(Bare?Hair:Cap,Side,Look,Crown,6,true,15);
        if(Bare){
            for(int32 I=-4;I<4;++I){
                auto Fringe=[&](int32 K,double T){
                    const double A=K*.232-.11*T;
                    return P((.092+.003*T)*FMath::Sin(A),(.108+.004*T)*FMath::Cos(A)-.005,
                        .164-T*(.022+.007*FMath::Sin(.83*K)+.003*FMath::Cos(K*4.)));
                };
                Hair.Quad(Fringe(I,0),Fringe(I+1,0),Fringe(I+1,1),Fringe(I,1),Look+Side*(I*.24));
            }
        }else{
            auto Bill=[&](int32 I,double T,double Down){
                const double U=.2*I;
                return P(.082*U,.095-.054*U*U+T*(.081+.004*(Style%3)-.015*U*U),
                    .153-.017*T-.021*U*U-Down);
            };
            for(int32 I=-5;I<5;++I){
                for(double D:{0.,.005})Cap.Quad(Bill(I,0,D),Bill(I,1,D),Bill(I+1,1,D),Bill(I+1,0,D),D>0.?-Z:Z);
                Cap.Quad(Bill(I,1,0),Bill(I+1,1,0),Bill(I+1,1,.005),Bill(I,1,.005),Look);
            }
            White.Quad(P(-.014,.107,.164),P(.011,.107,.164),P(.018,.102,.182),P(-.008,.102,.182),Look);
        }
    }

    // Sweep a closed shoulder-to-wrist surface. The elbow is a circular
    // fillet tangent to both limbs. Its inner bend stays wider than zero,
    // even on the clapping and raised-phone poses.
    static void Arm(FSurface& Shirt,FSurface& Trim,FSurface& Skin,FVector Joint,
                    FVector Elbow,FVector Wrist,int32 Style,double Length)
    {
        const FVector Upper=(Elbow-Joint).GetSafeNormal(),Lower=(Wrist-Elbow).GetSafeNormal();
        const FVector Cross=FVector::CrossProduct(Upper,Lower),Pin=Cross.GetSafeNormal();
        const double Dot=Upper.X*Lower.X+Upper.Y*Lower.Y+Upper.Z*Lower.Z;
        const double Radius=.06;
        const double Inset=Radius*Cross.Size()/(1.+Dot);
        const FVector A=Elbow-Upper*Inset,B=Elbow+Lower*Inset;
        const FVector Pivot=A-FVector::CrossProduct(Upper,Pin)*Radius;
        const FVector Cuff=Joint+(A-Joint)*(.50+Length*.34);
        struct FLoop {FVector Centre,Axis; double Width; FSurface* Material;};
        FSurface* Cloth=Style%3==0?&Shirt:&Skin;
        auto Bend=[&](double T){
            const FVector Axis=(Upper*(1.-T)+Lower*T).GetSafeNormal();
            return FLoop{Pivot+FVector::CrossProduct(Axis,Pin)*Radius,Axis,.046,Cloth};
        };
        const FLoop Profile[]={
            {Joint-Upper*.069,Upper,.019,&Shirt},{Joint-Upper*.053,Upper,.055,&Shirt},
            {Joint-Upper*.022,Upper,.076,&Shirt},{Joint+Upper*.018,Upper,.081,&Shirt},
            {Cuff-Upper*.017,Upper,.069,&Shirt},{Cuff-Upper*.009,Upper,.071,&Trim},
            {Cuff,Upper,.071,&Shirt},{Cuff+Upper*.002,Upper,.058,Cloth},
            {A,Upper,.047,Cloth},Bend(.25),Bend(.5),Bend(.75),{B,Lower,.047,Cloth},
            {B*.72+Wrist*.28,Lower,.05,Cloth},{B*.43+Wrist*.57,Lower,.043,Cloth},
            {Wrist-Lower*.024,Lower,.031,Cloth},{Wrist,Lower,.029,Cloth},
            {Wrist+Lower*.015,Lower,.018,Cloth}};
        constexpr int32 Steps=9;
        for(int32 J=0;J<17;++J){
            FSurface& Part=*Profile[J].Material;
            const bool Reuse=J>0 && Profile[J-1].Material==&Part;
            const int32 Base=Part.Positions.Num()-(Reuse?Steps:0);
            for(int32 K=J+(Reuse?1:0);K<=J+1;++K){
                const FLoop& Lo=Profile[K?K-1:0];
                const FLoop& Hi=Profile[K==17?17:K+1];
                const FLoop& Ring=Profile[K];
                const double Slope=K==0?-2.:K==17?2.:(Lo.Width-Hi.Width)/(Hi.Centre-Lo.Centre).Size();
                const FVector Radial=FVector::CrossProduct(Ring.Axis,Pin);
                for(int32 I=0;I<Steps;++I){
                    const double T=I*2.*UE_DOUBLE_PI/Steps;
                    const FVector N=Pin*FMath::Cos(T)+Radial*FMath::Sin(T);
                    Part.Positions.Add((Ring.Centre+N*Ring.Width)*100.);
                    Part.Normals.Add((N+Ring.Axis*Slope).GetSafeNormal());
                }
            }
            for(int32 I=0;I<Steps;++I){
                const int32 P=Base+I,Q=Base+(I+1)%Steps;
                Part.Indices.Append({P,P+Steps,Q+Steps,P,Q+Steps,Q});
            }
            for(int32 I=1;I<Steps-1;++I){
                if(J==0)Part.Indices.Append({Base,Base+I,Base+I+1});
                if(J==16)Part.Indices.Append({Base+Steps,Base+Steps+I+1,Base+Steps+I});
            }
        }
    }

    // Individual tapered fingertips. All four digits follow one palm plane,
    // with increasing flexion from index to little finger.
    static void Hand(FSurface& Skin,FVector Wrist,FVector Palm,FVector Side,FVector Front,
              bool Cheer,bool Clap,bool Phone)
    {
        const FVector Z=FVector::UpVector;
        const FVector Axis=(Palm-Wrist).GetSafeNormal();
        const FVector Facing=Clap?-Side:Cheer||Phone?Front:-Z;
        const FVector Across=FVector::CrossProduct(Axis,Facing).GetSafeNormal();
        const FVector In=FVector::CrossProduct(Across,Axis);
        auto Digit=[&](FVector Origin,FVector Travel,FVector Bend,double Width,double Depth){
            const int32 Start=Skin.Positions.Num();
            for(int32 K=0;K<4;++K){
                const double T=K==3?1.:.392*K;
                const double Scale=K==0?.91:K==1?1.:K==2?.84:.31;
                const FVector Centre=Origin+Travel*T+Bend*(T*T);
                const FVector Along=(Travel+Bend*(2.*T)).GetSafeNormal();
                const FVector V=(FVector::CrossProduct(Along,Across)*10000.).GetSafeNormal();
                const FVector U=FVector::CrossProduct(V,Along);
                for(int32 J=0;J<5;++J){
                    const double X=FMath::Cos(J*2.*UE_DOUBLE_PI/5.),Y=FMath::Sin(J*2.*UE_DOUBLE_PI/5.);
                    Skin.Positions.Add((Centre+(U*(X*Width)+V*(Y*Depth))*Scale)*100.);
                    Skin.Normals.Add((U*X+V*(Y*Width/Depth)+Along*(K==3?1.9:K==0?-.5:0.)).GetSafeNormal());
                    const int32 A=Start+5*K+J,B=Start+5*K+(J+1)%5;
                    if(K<3)Skin.Indices.Append({A,A+5,B+5,A,B+5,B});
                }
            }
            for(int32 J=1;J<4;++J){
                Skin.Indices.Append({Start,Start+J,Start+J+1});
                Skin.Indices.Append({Start+15,Start+16+J,Start+15+J});
            }
        };
        Digit(Wrist-Axis*.012,Palm-Wrist+Axis*.025,In*.003,.039,.022);
        for(int32 K=0;K<4;++K){
            constexpr double Length[]={.061,.066,.061,.05};
            const double Offset=K-1.5;
            Digit(Palm+Across*(Offset*.018),Axis*Length[K]+Across*(Offset*(Cheer?.017:.004)),
                In*(Phone?.028:Cheer?.007:.013+.002*K),.0095,.009);
        }
        const double Sign=(Across.X*Side.X+Across.Y*Side.Y)<0.?1.:-1.;
        Digit(Wrist+Axis*.018+Across*(Sign*.022),Axis*.048+Across*(Sign*.028),In*.021,.013,.012);
    }
};
