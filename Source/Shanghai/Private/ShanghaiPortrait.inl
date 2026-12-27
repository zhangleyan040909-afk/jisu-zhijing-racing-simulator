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
            const double Smile=.039+.001*(Style%4);
            Lip.Quad(Q(0,.100,.041),Q(.013,.099,.043),Q(.025,.093,Smile),Q(0,.100,.036),Look);
            Lip.Quad(Q(0,.100,.037),Q(.025,.093,Smile),Q(.016,.096,.033),Q(0,.099,Open?.024:.031),Look);
            if(Open)White.Quad(Q(0,.101,.037),Q(.018,.097,.038),Q(.014,.098,.034),Q(0,.101,.032),Look);
            Lip.Quad(Q(.003,.113,.065),Q(.011,.109,.066),Q(.011,.107,.063),Q(.004,.111,.064),Look);
            const FVector Ear=Q(.081,-.004,.087);
            const FRing Helix[]={{Ear-Z*.028,.005,.009,-.8},{Ear-Z*.013,.012,.016,-.2},
                {Ear+Z*.015,.014,.02,.17},{Ear+Z*.032,.006,.013,.86}};
            Shell(Skin,Side,Look,Helix,4,true);
            Lip.Quad(Ear+Out*.014-Z*.007,Ear+Out*.015+Look*.008+Z*.005,
                     Ear+Out*.014+Z*.014,Ear+Out*.013-Look*.006,Out);
            Hair.Quad(Q(.013,.100,.124),Q(.038,.091,.129),Q(.056,.075,.122),Q(.027,.096,.120),Look);
            if(Style%3==1){
                White.Quad(Q(.018,.093,.108),Q(.032,.088,.113),Q(.046,.081,.108),Q(.032,.089,.103),Look);
                Hair.Quad(Q(.027,.092,.113),Q(.036,.089,.113),Q(.036,.089,.104),Q(.027,.092,.104),Look);
                Hair.Quad(Q(.017,.094,.108),Q(.032,.090,.116),Q(.048,.081,.111),Q(.032,.090,.112),Look);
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
                const double Height=K==0?End:K==1?.129:.172;
                Hair.Positions.Add(P(X*(K==0 && !Long?.082:.09),Y*.112-.007,Height)*100.);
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
                    const double A=K*.264-.18*T;
                    return P(.096*FMath::Sin(A),.114*FMath::Cos(A)-.005,
                        .173-T*(.029+.009*FMath::Sin(.83*K)+.004*FMath::Cos(K*4.)));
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
                    Skin.Normals.Add((U*X+V*(Y*Width/Depth)+Along*(K==3?1.9:0.)).GetSafeNormal());
                    const int32 A=Start+5*K+J,B=Start+5*K+(J+1)%5;
                    if(K<3)Skin.Indices.Append({A,A+5,B+5,A,B+5,B});
                }
            }
            for(int32 J=1;J<4;++J)Skin.Indices.Append({Start+15,Start+16+J,Start+15+J});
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
