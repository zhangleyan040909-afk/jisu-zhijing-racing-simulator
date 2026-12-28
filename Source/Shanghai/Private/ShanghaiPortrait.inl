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
        // A small head roll and pitch independent of the spectator's reach.
        const double Incline=.075*FMath::Sin(Style*1.91)-.066;
        const double Roll=.079*FMath::Cos(Style*1.378);
        Look=(Look+FVector::UpVector*Incline).GetSafeNormal();
        const FVector Z=(FVector::UpVector+Side*Roll-Look*(Look.Z)).GetSafeNormal();
        Side=(Side-Z*Roll).GetSafeNormal();
        // Choose features independently of the shirt, hat and skin
        // palette. A narrow chin does not imply a narrower hairline.
        const double WidthKey=FMath::Sin(Style*2.712);
        const double LengthKey=FMath::Cos(Style*.792);
        const double Expression=FMath::Cos(Style*1.736);
        const double W=.945+.047*WidthKey;
        const double H=1.012+.047*LengthKey;
        const double JawWidth=.071*FMath::Sin(Style*1.438);
        const double NoseDepth=.94+.128*FMath::Cos(Style*.953);
        const double Malar=.003+.00165*FMath::Sin(Style*.362);
        auto P=[&](double X,double Y,double Height){
            return Jaw+Side*(X*W)+Look*Y+Z*(Height*H);
        };
        struct FSlice {double Height,Width,Depth,Shift,Bridge;};
        constexpr FSlice Face[]={
            {-.007,.023,.026,.049,0.},{-.004,.032,.043,.043,0.},
            {.004,.044,.054,.037,0.},{.014,.054,.067,.026,0.},
            {.025,.063,.075,.019,0.},{.037,.068,.084,.014,0.},
            {.048,.071,.089,.009,0.},{.058,.073,.093,.004,.004},
            {.063,.074,.094,.003,.015},{.069,.076,.095,.002,.023},
            {.081,.080,.098,.000,.019},{.097,.082,.099,-.003,.013},
            {.111,.083,.099,-.006,.011},{.128,.084,.102,-.004,.006},
            {.148,.084,.101,-.005,.002},{.172,.082,.094,-.006,0.},
            {.201,.062,.064,-.008,0.}};
        // Sub-centimetre nose samples and wider spacing behind the ears.
        constexpr double Arc[]={0.,.068,.137,.217,.306,.411,.526,.674,.851,
            1.044,1.24,1.44,1.67,1.91,2.16,2.41,2.65,2.9,UE_DOUBLE_PI};
        constexpr double Ridge[]={1.,.85,.39,.08};
        auto At=[&](int32 I,int32 J){
            const int32 K=I<=18?I:36-I;
            const double A=I<=18?Arc[K]:-Arc[K];
            const auto& R=Face[J];
            constexpr double CheekHeight[]={0.,.24,.57,.85,1.,.44,0.};
            const double JawLine=1.+JawWidth*FMath::Max(0.,(8.-J)*.125);
            const double Nose=K<4?Ridge[K]*R.Bridge*NoseDepth:0.;
            const double Cheek=K>4 && K<10 && J>=6 && J<=12?
                Malar*CheekHeight[J-6]*FMath::Sin((K-4.)*.51):0.;
            const double Socket=K>2 && K<9 && (J==11 || J==12) ?
                (.0027+.0007*Expression)*FMath::Sin((K-2.)*.46):0.;
            const double Chin=J<5 && K<8?.0024*WidthKey*(1.-J*.2)*(1.-K*.125):0.;
            return P(FMath::Sin(A)*R.Width*JawLine,R.Shift+R.Depth*FMath::Cos(A)+Nose+Cheek-Socket+Chin,R.Height);
        };
        // Write positions once then reuse the ring neighbours for
        // smooth normals instead of resampling the face five times.
        const int32 Start=Skin.Positions.Num();
        for(int32 I=0;I<36;++I)for(int32 J=0;J<17;++J)
            Skin.Positions.Add(At(I,J)*100.);
        auto Position=[&](int32 I,int32 J){return Skin.Positions[Start+17*I+J];};
        for(int32 I=0;I<36;++I)for(int32 J=0;J<17;++J){
            const FVector Along=Position(I,J==16?16:J+1)-Position(I,J?J-1:0);
            const FVector Across=Position((I+1)%36,J)-Position((I+35)%36,J);
            Skin.Normals.Add(FVector::CrossProduct(Along,Across).GetSafeNormal());
            const int32 A=Start+I*17+J,B=Start+((I+1)%36)*17+J;
            if(J<16)Skin.Indices.Append({A,B,B+1,A,B+1,A+1});
        }
        // Shape the mouth corners, nostrils and eyelids in head coordinates.
        const bool Open=Style%4==3 || Style%13==3;
        for(double S:{-1.,1.}){
            auto Q=[&](double X,double Y,double Height){return P(S*X,Y,Height);};
            const FVector Out=Side*S;
            // Follow the cheek in short ribbons so the corners sit back
            // against the face in a side view.
            const double Smile=.0385+.0032*Expression+.00065*S*LengthKey;
            const double MouthSpan=.023+.0017*WidthKey+(Open?.0016:0.);
            auto Mouth=[&](int32 K,double Offset,double Depth){
                const double U=K*.2;
                return Q(MouthSpan*U,.0999-.0057*U*U+Depth,.037+U*U*(Smile-.037)+Offset);
            };
            for(int32 K=0;K<5;++K){
                auto Lower=[&](int32 I){return Mouth(I,-(Open?.008:.0046)*(1.04-.04*I*I),-.0007);};
                auto Upper=[&](int32 I){return Mouth(I,(.003+.0011*FMath::Sin(1.6*I))*(1.12-.04*I*I),0.);};
                Lip.Quad(Upper(K),Upper(K+1),Lower(K+1),Lower(K),Look);
                if(Open && K<4){
                    White.Quad(Mouth(K,.00045,.0007),Mouth(K+1,.00045,.0007),
                        Mouth(K+1,-.003+.00016*(K+1)*(K+1),.0007),Mouth(K,-.003+.00016*K*K,.0007),Look);
                }else if(!Open && K<4){
                    Hair.Quad(Mouth(K,.0001,.0005),Mouth(K+1,.0001,.0005),
                        Mouth(K+1,-.00072,.0005),Mouth(K,-.00072,.0005),Look);
                }
            }
            const double Nar=.014*(NoseDepth-1.);
            Lip.Quad(Q(.003,.113+Nar,.065),Q(.011,.109+Nar,.066),
                     Q(.011,.107+Nar,.063),Q(.004,.111+Nar,.064),Look);
            const FVector Ear=Q(.081,-.004,.087);
            const FRing Helix[]={{Ear-Z*.028,.005,.009,-.8},{Ear-Z*.013,.012,.016,-.2},
                {Ear+Z*.015,.014,.02,.17},{Ear+Z*.032,.006,.013,.86}};
            Shell(Skin,Side,Look,Helix,4,true,12);
            // Inner helix and antihelix in profile instead of a flat ear patch.
            const FVector Concha=Ear+Out*.014;
            for(int32 I=0;I<7;++I){
                auto Fold=[&](int32 J,double R){
                    const double A=J*.65-.55;
                    return Concha+Look*(FMath::Cos(A)*R*.011)+Z*(.004+FMath::Sin(A)*R*.016)-Out*(R*.0016);
                };
                Lip.Quad(Fold(I,.4),Fold(I+1,.4),Fold(I+1,1.),Fold(I,1.),Out);
                Skin.Quad(Fold(I,.91)+Out*.001,Fold(I+1,.91)+Out*.001,Fold(I+1,1.28),Fold(I,1.28),Out);
            }
            auto Brow=[&](int32 K,double Height){
                const double U=K*.125,X=.012+.044*U;
                const double Arch=.0048+.0013*LengthKey;
                return Q(X,.102-X*X*8.5,.123+Arch*FMath::Sin(U*UE_DOUBLE_PI)
                    -.003*U+.0017*Expression*(1.-U)+Height*(1.-.72*U*U));
            };
            for(int32 K=0;K<8;++K)
                Hair.Quad(Brow(K,0.),Brow(K+1,0.),Brow(K+1,-.0065),Brow(K,-.0065),Look);
            if(Style%4!=0){
                // The lid and eyeball both follow the eye socket. Keep the
                // iris inside the lid and add a small specular catchlight.
                auto Eye=[&](double X,double Height,double Offset){
                    return Q(X,.0976-.0076*(X/.032)*(X/.032)+Offset,Height);
                };
                auto Lid=[&](int32 I,double Height,double Depth){
                    const double U=I*.125,A=.061+.939*FMath::Sin(U*UE_DOUBLE_PI);
                    const double Aperture=.929-.102*Expression;
                    return Eye(.019+U*.027,.106+(.0015+.0008*LengthKey)*U+Height*A*Aperture,Depth);
                };
                for(int32 I=0;I<8;++I){
                    White.Quad(Lid(I,.0054,0),Lid(I+1,.0054,0),Lid(I+1,-.004,0),Lid(I,-.004,0),Look);
                    Hair.Quad(Lid(I,.00525,.00025),Lid(I+1,.00525,.00025),
                        Lid(I+1,.0069,.00025),Lid(I,.0069,.00025),Look);
                    Skin.Quad(Lid(I,.0069,.00025),Lid(I+1,.0069,.00025),
                        Lid(I+1,.0097,-.0004),Lid(I,.0097,-.0004),Look);
                }
                const double Centre=.0325+S*.0014*FMath::Sin(Style*.937);
                auto Iris=[&](int32 I,double Sign){
                    const double A=-1.48+I*.37;
                    return Eye(Centre+.0057*FMath::Sin(A),.10744+Sign*.0041*FMath::Cos(A),.0006);
                };
                for(int32 I=0;I<8;++I)Hair.Quad(Iris(I,1),Iris(I+1,1),Iris(I+1,-1),Iris(I,-1),Look);
                const double Glint=Centre+S*.001;
                White.Quad(Eye(Glint,.109,.001),Eye(Glint+.0016,.109,.001),
                    Eye(Glint+.0016,.1076,.001),Eye(Glint,.1076,.001),Look);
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
        const double Lift=Bare?.012+.009*LengthKey:.011;
        // Volumetric nape with a continuous curved hairline behind the ears.
        const int32 Base=Hair.Positions.Num();
        for(int32 I=0;I<=13;++I){
            const double A=.97+I*(2.*UE_DOUBLE_PI-1.94)/13.;
            const double X=FMath::Sin(A),Y=FMath::Cos(A);
            const FVector N=(Side*X+Look*Y).GetSafeNormal();
            const double End=.112-(Long?.206:.068)*FMath::Sin(I*UE_DOUBLE_PI/13.)+.011*FMath::Cos(I*4.);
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
        Shell(Bare?Hair:Cap,Side,Look,Crown,6,true,24);
        if(Bare){
            // A scalloped temple follows the forehead down towards the ears.
            // Stagger the roots on the side part to soften the straight band.
            for(double Sign:{-1.,1.})for(int32 J=0;J<12;++J){
                auto Lock=[&](double U,double T){
                    const double A=.48+U*.125-.12*T+.08*FMath::Sin(2.*T+Sign);
                    const double Length=.046+.027*FMath::Sin(.54*U)+.009*FMath::Cos(double(J+Style));
                    const double Depth=1.-.027*T;
                    return P(Sign*.094*FMath::Sin(A)*Depth,.111*FMath::Cos(A)*Depth-.005,.169-T*Length);
                };
                Hair.Quad(Lock(J,0.),Lock(J+1.1,0.),Lock(J+.69,1.),Lock(J+.26,.87),Side*Sign);
            }
        }
        if(Bare){
            // Low ridges flow from the off-centre part to a broken hairline.
            // Each lock follows the crown instead of protruding straight out.
            const double Sweep=(Style%2?1.:-1.)*(1.+.19*LengthKey);
            for(int32 I=-8;I<8;++I){
                auto Fringe=[&](int32 K,double T){
                    const double L=I+.62*K;
                    const double Wave=FMath::Sin(I*8.51+.79*Style);
                    const double Wind=Sweep*(.47+.062*Wave)*FMath::Sin(T*1.94);
                    const double A=L*.131+Wind+.033*FMath::Sin(7.*T+I);
                    const double End=.144+.009*LengthKey+.016*FMath::Cos(A*2.13)
                        -.018*FMath::Sin(A*3.6+Sweep*1.1)+.007*Wave+.004*FMath::Abs(double(K));
                    const double H=.224+Lift+T*(End-.224-Lift);
                    const double U=(H-.15-Lift*.42)/(.077+Lift*.65);
                    const double R=FMath::Sqrt(FMath::Max(.07,1.-U*U))*(1.051+.012*Wave-(K==0?0.:.018));
                    return P(.096*R*FMath::Sin(A),.113*R*FMath::Cos(A)-.006,H);
                };
                for(int32 J=0;J<4;++J)for(int32 K=-1;K<1;++K)
                    Hair.Quad(Fringe(K,J*.25),Fringe(K+1,J*.25),Fringe(K+1,(J+1)*.25),Fringe(K,(J+1)*.25),Look+Side*(I*.09));
            }
        }else{
            auto Bill=[&](int32 I,double T,double Down){
                const double U=.2*I;
                return P((.081+.004*WidthKey)*U,.095-.054*U*U+T*(.081+.004*(Style%3)-.015*U*U),
                    .153-(.018+.011*LengthKey)*T-(.021+.006*WidthKey)*U*U-Down);
            };
            for(int32 I=-5;I<5;++I){
                for(double D:{0.,.005})Cap.Quad(Bill(I,0,D),Bill(I,1,D),Bill(I+1,1,D),Bill(I+1,0,D),D>0.?-Z:Z);
                Cap.Quad(Bill(I,1,0),Bill(I+1,1,0),Bill(I+1,1,.005),Bill(I,1,.005),Look);
            }
            // Crown piping converges at the fabric-covered top button.
            for(double S:{-1.,1.})for(int32 J=0;J<5;++J){
                auto Stitch=[&](int32 K,double D){
                    const FRing& R=Crown[K];
                    const double A=S*(.52+D);
                    return R.Centre+Side*(FMath::Sin(A)*(R.Width+.0015))
                        +Look*(FMath::Cos(A)*(R.Depth+.0015))+Z*.001;
                };
                Cap.Quad(Stitch(J,-.014),Stitch(J,.014),Stitch(J+1,.014),Stitch(J+1,-.014),Look+Z);
            }
            const FVector Button=Crown[5].Centre;
            const FRing Tuft[]={{Button,.013,.013,.1},{Button+Z*.006,.009,.009,1.1}};
            Shell(Cap,Side,Look,Tuft,2,true,9);
            for(int32 Stripe=-1;Stripe<=1;++Stripe){
                const double X=Stripe*.012,Top=.18-.004*Stripe;
                White.Quad(P(X-.007,.108,.16),P(X+.001,.108,.16),
                    P(X+.008,.104,Top),P(X,.104,Top),Look);
            }
        }
    }

    // Sweep a closed shoulder-to-knuckle surface. The elbow is a circular
    // fillet tangent to both limbs. Its inner bend stays wider than zero,
    // even on the clapping and raised-phone poses.
    static void Arm(FSurface& Shirt,FSurface& Trim,FSurface& Skin,FVector Joint,
                    FVector Elbow,FVector Wrist,FVector Palm,FVector Facing,int32 Style,double Length)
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
        const FVector HandAxis=(Palm-Wrist).GetSafeNormal();
        const FVector Knuckles=FVector::CrossProduct(HandAxis,Facing).GetSafeNormal();
        const FVector WristAxis=(HandAxis+Lower).GetSafeNormal();
        const FLoop Profile[]={
            {Joint-Upper*.073,Upper,.014,&Shirt},{Joint-Upper*.063,Upper,.046,&Shirt},
            {Joint-Upper*.042,Upper,.067,&Shirt},{Joint-Upper*.012,Upper,.077,&Shirt},
            {Joint+Upper*.023,Upper,.081,&Shirt},{Cuff-Upper*.032,Upper,.07,&Shirt},
            {Cuff-Upper*.017,Upper,.068,&Shirt},{Cuff-Upper*.009,Upper,.071,&Trim},
            {Cuff,Upper,.071,&Shirt},{Cuff+Upper*.002,Upper,.057,Cloth},
            {A,Upper,.047,Cloth},Bend(.25),Bend(.5),Bend(.75),{B,Lower,.047,Cloth},
            {B*.79+Wrist*.21,Lower,.05,Cloth},{B*.5+Wrist*.5,Lower,.044,Cloth},
            {B*.25+Wrist*.75,Lower,.035,Cloth},{Wrist-Lower*.021,Lower,.029,Cloth},
            {Wrist,WristAxis,.027,Cloth},{Wrist+HandAxis*.022,HandAxis,.031,&Skin},
            {Wrist*.46+Palm*.54,HandAxis,.036,&Skin},{Palm,HandAxis,.039,&Skin},
            {Palm+HandAxis*.013,HandAxis,.029,&Skin}};
        constexpr int32 Steps=15,Last=23;
        auto Project=[](FVector X,FVector Y){return X.X*Y.X+X.Y*Y.Y+X.Z*Y.Z;};
        for(int32 J=0;J<Last;++J){
            FSurface& Part=*Profile[J].Material;
            const bool Reuse=J>0 && Profile[J-1].Material==&Part;
            const int32 Base=Part.Positions.Num()-(Reuse?Steps:0);
            for(int32 K=J+(Reuse?1:0);K<=J+1;++K){
                const FLoop& Lo=Profile[K?K-1:0];
                const FLoop& Hi=Profile[K==Last?Last:K+1];
                const FLoop& Ring=Profile[K];
                const double Slope=K==0?-2.:K==Last?2.:(Lo.Width-Hi.Width)/(Hi.Centre-Lo.Centre).Size();
                // Transport the upper forearm basis through the wrist. The
                // final rings gradually flatten in the plane of the palm.
                const FVector U=K<19?Pin:Pin-(Lower+Ring.Axis)*
                    (Project(Pin,Ring.Axis)/(1.+Project(Lower,Ring.Axis)));
                const FVector V=FVector::CrossProduct(Ring.Axis,U);
                const FVector Across=K<19?U:(Knuckles-Ring.Axis*Project(Knuckles,Ring.Axis)).GetSafeNormal();
                const double Flatten=K<19?1.:K==19?.89:K==20?.72:K==21?.556:.42;
                for(int32 I=0;I<Steps;++I){
                    const double T=I*2.*UE_DOUBLE_PI/Steps;
                    const FVector N=U*FMath::Cos(T)+V*FMath::Sin(T);
                    const FVector Tangent=Across*Project(N,Across),Depth=N-Tangent;
                    const double Ridge=K>=2 && K<=8?.0034*FMath::Sin(4.*T+.34*K+Style):0.;
                    const double Ruffle=K>=5 && K<=9?.005*FMath::Cos(T*2.+Style):0.;
                    const FVector P=Ring.Centre+(Tangent+Depth*Flatten)*(Ring.Width+Ridge)+Ring.Axis*Ruffle;
                    Part.Positions.Add(P*100.);
                    Part.Normals.Add((Tangent*Flatten+Depth+Ring.Axis*Slope).GetSafeNormal());
                }
            }
            for(int32 I=0;I<Steps;++I){
                const int32 P=Base+I,Q=Base+(I+1)%Steps;
                Part.Indices.Append({P,P+Steps,Q+Steps,P,Q+Steps,Q});
            }
            for(int32 I=1;I<Steps-1;++I){
                if(J==0)Part.Indices.Append({Base,Base+I,Base+I+1});
                if(J==Last-1)Part.Indices.Append({Base+Steps,Base+Steps+I+1,Base+Steps+I});
            }
        }
    }

    // Three phalanges and a rounded fingertip follow the palm plane.
    // The thumb is opposable and its tendon emerges below the knuckles.
    static void Fingers(FSurface& Skin,FVector Wrist,FVector Palm,FVector Side,FVector Facing,
                        bool Cheer,bool Clap,bool Phone,int32 Style)
    {
        const FVector Axis=(Palm-Wrist).GetSafeNormal();
        const FVector Across=FVector::CrossProduct(Axis,Facing).GetSafeNormal();
        const FVector In=FVector::CrossProduct(Across,Axis);
        auto Digit=[&](FVector Origin,FVector Travel,FVector Bend,double Width,double Depth){
            constexpr int32 Steps=7;
            const int32 Start=Skin.Positions.Num();
            for(int32 K=0;K<6;++K){
                constexpr double Lengths[]={0.,.238,.461,.732,.934,1.};
                constexpr double Scale[]={.96,1.,.905,.817,.699,.262};
                const double T=Lengths[K];
                const FVector Centre=Origin+Travel*T+Bend*(T*T);
                const FVector Along=(Travel+Bend*(2.*T)).GetSafeNormal();
                const FVector V=FVector::CrossProduct(Along,Across).GetSafeNormal();
                const FVector U=FVector::CrossProduct(V,Along);
                for(int32 J=0;J<Steps;++J){
                    const double X=FMath::Cos(J*2.*UE_DOUBLE_PI/Steps),Y=FMath::Sin(J*2.*UE_DOUBLE_PI/Steps);
                    Skin.Positions.Add((Centre+(U*(X*Width)+V*(Y*Depth))*Scale[K])*100.);
                    Skin.Normals.Add((U*X+V*(Y*Width/Depth)+Along*(K==5?1.9:K==0?-.5:K==4?.52:0.)).GetSafeNormal());
                    const int32 A=Start+Steps*K+J,B=Start+Steps*K+(J+1)%Steps;
                    if(K<5)Skin.Indices.Append({A,A+Steps,B+Steps,A,B+Steps,B});
                }
            }
            const int32 End=Start+5*Steps;
            for(int32 J=1;J<Steps-1;++J){
                Skin.Indices.Append({Start,Start+J,Start+J+1});
                Skin.Indices.Append({End,End+1+J,End+J});
            }
        };
        const double Sign=Clap?1.:(Across.X*Side.X+Across.Y*Side.Y)<0.?1.:-1.;
        for(int32 K=0;K<4;++K){
            constexpr double Length[]={.066,.073,.067,.054};
            const double Offset=(1.5-K)*Sign;
            const double Spread=Cheer?.008+.002*(Style%4):Clap?.002:.004;
            const double Curl=Phone?.018:Cheer?.008+.002*(Style%5):Clap?.005:.013+.003*K;
            Digit(Palm-Axis*.006+Across*(Offset*.0175),Axis*Length[K]+Across*(Offset*Spread),
                In*Curl,.0094-.00034*K,.0097-.00028*K);
        }
        Digit(Wrist+Axis*.016+Across*(Sign*.017),Axis*.048+Across*(Sign*.032),In*(Phone?-.01:.019),.014,.013);
    }
};
