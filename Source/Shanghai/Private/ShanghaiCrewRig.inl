// Included by ShanghaiPitCrew.inl and the platform-neutral pose sweep.
namespace ShanghaiService
{
    using ShanghaiMesh::FSurface;
    enum EPart : int32 { Suit, Band, Carbon, Ivory, Shield, Metal, Rubber, Compound, Lacquer, NumParts };

    double Phase(double Time, double Start, double End)
    {
        const double T = FMath::Clamp((Time-Start)/(End-Start),0.,1.);
        return T*T*(3.-2.*T);
    }

    // A contiguous run of fabric uses shared rings. A change of panel material
    // repeats only its boundary. Directions derive from the segment axis so the
    // same index buffer works in every frame of the stop.
    struct FSection
    {
        double T, Width, Depth;
        EPart Material; // from this station to the following station
        // Bias tilts a crease across a limb. Ripple deforms its contour,
        // including the adjacent normal derivatives, in metres.
        double Bias=0.,Ripple=0.;
    };

    template<int Steps=10,int Count>
    void Profile(FSurface* Part,FVector A,FVector B,FVector Right,const FSection (&Cut)[Count])
    {
        const FVector Axis=(B-A).GetSafeNormal();
        const double Length=(B-A).Size();
        const FVector U=(Right-Axis*FVector::DotProduct(Axis,Right)).GetSafeNormal();
        const FVector V=FVector::CrossProduct(Axis,U);
        double C[Steps],S[Steps];
        for(int32 I=0; I<Steps; ++I){
            const double R=I*2.*UE_DOUBLE_PI/Steps;
            C[I]=FMath::Cos(R);
            S[I]=FMath::Sin(R);
        }
        for(int32 J=0;J<Count-1;++J)
        {
            FSurface& Mesh=Part[Cut[J].Material];
            const bool Reuse=J>0 && Cut[J-1].Material==Cut[J].Material;
            const int32 Base=Mesh.Positions.Num()-(Reuse?Steps:0);
            for(int32 K=J+(Reuse?1:0);K<=J+1;++K){
                const FSection& Ring=Cut[K];
                const auto& Lo=Cut[K==0?0:K-1];
                const auto& Hi=Cut[K==Count-1?Count-1:K+1];
                const double Dist=Length*(Hi.T-Lo.T);
                const FVector Centre=FMath::Lerp(A,B,Ring.T);
                for(int32 I=0;I<Steps;++I){
                    const double X=C[I]*Ring.Depth,Y=S[I]*Ring.Width;
                    if(Ring.Bias!=0. || Ring.Ripple!=0. || Lo.Ripple!=0. || Hi.Ripple!=0.){
                        // Three shallow longitudinal folds crossing a diagonal
                        // compression seam. Keep duplicated material edges welded.
                        const double C3=C[I]*(4.*C[I]*C[I]-3.),S3=S[I]*(3.-4.*S[I]*S[I]);
                        const double Ripple=Ring.Ripple*S3,Delta=3.*Ring.Ripple*C3;
                        const FVector P=Centre+U*(C[I]*(Ring.Width+Ripple))+V*(S[I]*(Ring.Depth+Ripple))
                            +Axis*(Ring.Bias*C[I]);
                        const FVector Circ=U*(-S[I]*(Ring.Width+Ripple)+C[I]*Delta)
                            +V*(C[I]*(Ring.Depth+Ripple)+S[I]*Delta)-Axis*(Ring.Bias*S[I]);
                        const double Change=(Hi.Ripple-Lo.Ripple)*S3;
                        const FVector Along=Axis*(Dist+(Hi.Bias-Lo.Bias)*C[I])
                            +U*(C[I]*(Hi.Width-Lo.Width+Change))+V*(S[I]*(Hi.Depth-Lo.Depth+Change));
                        Mesh.Positions.Add(P*100.);
                        Mesh.Normals.Add(FVector::CrossProduct(Circ,Along).GetSafeNormal(1.e-24));
                    }else{
                        const double D=(X*C[I]*(Lo.Width-Hi.Width)+Y*S[I]*(Lo.Depth-Hi.Depth))/Dist;
                        Mesh.Positions.Add((Centre+U*(C[I]*Ring.Width)+V*(S[I]*Ring.Depth))*100.);
                        Mesh.Normals.Add((U*X+V*Y+Axis*D).GetSafeNormal(1.e-24));
                    }
                }
            }
            for(int32 I=0;I<Steps;++I){
                const int32 P=Base+I,Q=Base+(I+1)%Steps;
                Mesh.Indices.Append({P,P+Steps,Q+Steps,P,Q+Steps,Q});
            }
        }
    }

    void Sleeve(FSurface& Mesh,FVector A,FVector B,double Bottom,double Top)
    {
        const FVector Axis=(B-A).GetSafeNormal();
        const FVector U=FVector::CrossProduct(Axis,FMath::Abs(Axis.Z)>.95?
            FVector(1,0,0):FVector::UpVector).GetSafeNormal();
        const FSection Tool[]={{0.,Bottom,Bottom,Suit},{1.,Top,Top,Suit}};
        Profile(&Mesh,A,B,U,Tool); // Suit is slot zero in the local one-part view.
    }

    FVector Joint(FVector A, FVector B, FVector Bend, double Segment)
    {
        const FVector Axis = (B-A).GetSafeNormal();
        const FVector Pole = (Bend-Axis*FVector::DotProduct(Axis,Bend)).GetSafeNormal();
        const double Height = FMath::Sqrt(FMath::Max(.001,Segment*Segment-(B-A).SizeSquared()*.25));
        return (A+B)*.5+Pole*Height;
    }

    void Helmet(FSurface* Part,FVector Head,FVector Eye,FVector Across,FVector Crown,bool bJack)
    {
        // Round the skull separately from the protruding chin guard. Smooth
        // the paint, retaining a crisp visor gasket and a narrow crown stripe.
        constexpr double H[]={-.144,-.121,-.072,-.046,-.037,.032,.044,.057,.088,.117,.139,.147};
        constexpr double R[]={.064,.103,.128,.137,.14,.141,.139,.136,.124,.098,.054,.001};
        constexpr double Offset[]={.026,.022,.018,.013,.007,.004,0.,-.003,-.007,-.008,-.011,-.011};
        constexpr int32 Steps=20;
        const auto Paint=bJack?Ivory:Lacquer;
        FVector Radius[Steps],RadialN[Steps];
        for(int32 I=0;I<Steps;++I){
            const double A=I*2.*UE_DOUBLE_PI/Steps;
            Radius[I]=Eye*(1.135*FMath::Cos(A))+Across*FMath::Sin(A);
            RadialN[I]=Eye*(FMath::Cos(A)/1.135)+Across*FMath::Sin(A);
        }
        for(int32 J=0;J<11;++J){
            for(int32 I=0;I<Steps;++I){
                const bool Front=I<5||I>=15;
                const bool Stripe=(I==0||I==19||I==9||I==10);
                const EPart Tone=J==0?Carbon:J==2?Band:J==4&&Front?Shield:
                    ((J==3||J==5)&&Front)?Carbon:J==6?Band:J>6&&Stripe?(bJack?Lacquer:Ivory):Paint;
                FSurface& Mesh=Part[Tone];
                const int32 Base=Mesh.Positions.Num();
                for(int32 K:{J,J+1}){
                    const int32 Lo=(K==0?0:K-1),Hi=(K==11?11:K+1);
                    for(int32 P:{I,(I+1)%Steps}){
                        const FVector X=Head+Crown*H[K]+Eye*Offset[K]+Radius[P]*R[K];
                        const double Tilt=(R[Lo]-R[Hi]+(Offset[Lo]-Offset[Hi])*FVector::DotProduct(Eye,RadialN[P]))/(H[Hi]-H[Lo]);
                        Mesh.Positions.Add(X*100.);
                        Mesh.Normals.Add((RadialN[P]+Crown*Tilt).GetSafeNormal());
                    }
                }
                Mesh.Indices.Append({Base,Base+2,Base+3,Base,Base+3,Base+1});
            }
        }
        for(double Sign:{-1.,1.}){
            const FVector Ear=Head+Across*(.133*Sign)-Eye*.031;
            const FSection Headset[]={{0.,.043,.047,Carbon},{.48,.046,.049,Carbon},
                {.68,.038,.041,Band},{.79,.032,.035,Carbon},{.89,.029,.03,Metal},{1.,.003,.003,Metal}};
            Profile(Part,Ear-Across*(.012*Sign),Ear+Across*(.028*Sign),Crown,Headset);
            const FVector Pivot=Head+Across*(.136*Sign)+Eye*.053;
            Sleeve(Part[Metal],Pivot-Across*(.009*Sign),Pivot+Across*(.005*Sign),.013,.004);
            // Recessed paired intakes above the visor, a wraparound lower
            // grille and an air deflector that stands proud of the shell.
            const FVector Out=Across*Sign;
            // Slotted visor retainer and the layered tab of a tear-off film.
            const FVector Slot=Pivot+Out*.0053;
            Part[Carbon].Quad(Slot-Eye*.003-Crown*.001,Slot+Eye*.003-Crown*.001,
                Slot+Eye*.003+Crown*.001,Slot-Eye*.003+Crown*.001,Out);
            const FVector Strip=Pivot-Eye*.002-Crown*.024;
            Part[Metal].Quad(Strip,Strip+Eye*.035-Out*.018,
                Strip+Eye*.035-Out*.018+Crown*.009,Strip+Crown*.011,Out);
            Part[Ivory].Quad(Strip,Strip-Eye*.027+Out*.007,
                Strip-Eye*.024+Out*.007+Crown*.013,Strip+Crown*.011,Out);
            const FVector Vent=Head+Eye*.143+Crown*.061+Out*.027;
            Part[Carbon].Quad(Vent,Vent+Out*.031-Eye*.013,Vent+Out*.029+Crown*.013-Eye*.017,
                Vent+Crown*.014-Eye*.006,Eye+Crown);
            Part[Metal].Quad(Vent,Vent+Out*.031-Eye*.013,Vent+Out*.033-Eye*.009-Crown*.003,
                Vent+Eye*.003-Crown*.003,Eye);
            for(int32 I=0;I<3;++I){
                const FVector P=Head+Eye*(.164-.005*I)+Out*.009-Crown*(.078+.01*I);
                Part[Carbon].Quad(P,P+Out*.054-Eye*.015,P+Out*.051-Eye*.017-Crown*.006,
                    P-Eye*.003-Crown*.006,Eye);
            }
            const FVector Spoiler=Head-Eye*.121+Crown*.096;
            Part[Carbon].Quad(Spoiler,Spoiler+Out*.077+Eye*.031,Spoiler+Out*.073+Eye*.015-Crown*.011,
                Spoiler-Eye*.021-Crown*.011,Crown);
            Part[Band].Quad(Spoiler-Eye*.021-Crown*.011,Spoiler+Out*.073+Eye*.015-Crown*.011,
                Spoiler+Out*.073+Eye*.021-Crown*.022,Spoiler-Eye*.015-Crown*.022,-Eye);
        }
        // Rear exhaust fin and a reflective rectangle facing the jack camera.
        const FVector Back=Head-Eye*.158;
        for(double Sign:{-1.,1.}){
            const FVector Side=Across*Sign;
            Part[Carbon].Quad(Back+Crown*.02,Back+Crown*.045+Eye*.006,
                Back+Side*.085+Crown*.045+Eye*.035,Back+Side*.086+Crown*.016+Eye*.033,-Eye);
            Part[Ivory].Quad(Back-Crown*.006,Back-Crown*.023+Eye*.004,
                Back+Side*.05-Crown*.023+Eye*.016,Back+Side*.05-Crown*.006+Eye*.012,-Eye);
        }
    }

    // The worker faces the tool. Knees follow planted feet and elbows follow
    // the gripped part, independently of the wheel transfer or jack height.
    void Mechanic(FSurface* Part, FVector Feet, FVector Grip, double Crouch,
                  double Reach, double HandGap, bool bJack, double Load, double Step)
    {
        const FVector Up=FVector::UpVector;
        const FVector Forward=FVector(Grip.X-Feet.X,Grip.Y-Feet.Y,0).GetSafeNormal();
        const FVector Across(-Forward.Y,Forward.X,0);
        const double Lead=(bJack?Feet.X:Feet.Y)<0.?-1.:1.;
        const double Compression=.62+.38*Crouch;
        const FVector Hip=Feet+Up*(.873-.298*Crouch-.021*FMath::Abs(Load))
            -Forward*.074+Across*(Lead*.027*Crouch+.043*Load-.018*Step);
        const FVector Chest=Hip+Up*(.457-.088*Crouch)+Forward*(.108+.21*Reach)+Across*(.039*Load);
        const FVector Spine=(Chest-Hip).GetSafeNormal();
        const FVector Shoulders=Across-Forward*(.22*Load);
        const FVector Front=FVector::CrossProduct(Shoulders,Spine).GetSafeNormal();
        const FVector Width=FVector::CrossProduct(Spine,Front);
        const FSection Jacket[]={
            {-.21,.062,.066,Carbon},{-.16,.158,.132,Carbon},{-.05,.181,.137,Suit},
            {.06,.172,.132,Carbon},{.15,.165,.116,Band},{.167,.169,.12,Suit},
            {.207,.174,.132,Suit,.007,.003},{.239,.179,.138,Suit,.013,.006},
            {.264,.16,.117,Suit,.013,.003},{.302,.167,.126,Suit,.008,.005},
            {.326,.164,.121,Suit,.006,.004},{.356,.169,.129,Suit,.001,.007},
            {.398,.154,.117,Suit,-.008,.005},{.46,.161,.122,Suit,-.013,.004},
            {.526,.169,.133,Suit,-.017,.006},{.568,.167,.129,Suit,-.014,.004},
            {.69,.186,.144,Suit,-.008,.003},{.79,.197,.152,Band},
            {.852,.207,.152,Suit},{.946,.216,.144,Suit},{1.,.207,.128,Carbon},
            {1.094,.112,.098,Band},{1.118,.099,.094,Carbon},{1.24,.081,.079,Carbon}};
        Profile<20>(Part,Hip,Chest,Width,Jacket);
        // Contrasting shoulder yoke, piping and segmented reflective tab.
        for(double Side:{-1.,1.}){
            const FVector Out=Width*Side;
            const FVector A=Hip+Spine*.132-Front*.078+Out*.134;
            const FVector B=Chest-Spine*.13-Front*.094+Out*.148;
            const FVector C=Chest-Spine*.074-Front*.102+Out*.155;
            Part[Band].Quad(A,A-Out*.02-Front*.017,B-Out*.021-Front*.019,B,Out-Front);
            Part[Ivory].Quad(B,B-Out*.021-Front*.019,C-Out*.021-Front*.02,C,Out-Front);
            const FVector D=Chest-Spine*.031-Front*.157;
            Part[Ivory].Quad(D,D+Spine*.027,D+Out*.112+Spine*.023+Front*.022,D+Out*.112+Front*.021,-Front);
            const FVector E=Chest-Spine*.157-Front*.149;
            Part[Carbon].Quad(E,E-Spine*.078+Front*.016,E+Out*.086-Spine*.078+Front*.028,
                E+Out*.092+Front*.013,-Front);
            Part[Ivory].Quad(E-Front*.003-Spine*.016,E+Out*.064-Spine*.016,
                E+Out*.055-Spine*.038+Front*.001,E-Front*.003-Spine*.038,-Front);

            // Swing only one boot clear of the concrete during a transfer.
            const double Swing=FMath::Max(0.,Step*Side);
            const FVector Foot=Feet+Across*(Side*.216)+Forward*(Side*.106+.047*Swing)+Up*(.078+.074*Swing);
            const FVector Leg=Hip+Across*(Side*.097);
            const double Drape=Side*Compression;
            const FVector Knee=Joint(Leg,Foot,Forward+Across*(Side*.53),.42);
            const FSection Sole[]={{0.,.055,.022,Carbon},{.092,.068,.046,Carbon},
                {.311,.073,.068,Carbon},{.67,.069,.045,Lacquer},{.84,.069,.044,Carbon},
                {.955,.053,.034,Carbon},{1.,.015,.025,Carbon}};
            Profile(Part,Foot-Forward*.082+Up*.009,Foot+Forward*.192-Up*.028,Across,Sole);
            // Outsole follows a flat floor, unlike the radiused toe box above.
            const FVector Heel=Foot+Forward*.049-Up*.076;
            const FSection Tread[]={{0.,.069,.14,Carbon},{.54,.074,.148,Band},
                {.78,.073,.147,Carbon},{1.,.063,.142,Carbon}};
            Profile<12>(Part,Heel,Heel+Up*.028,Across,Tread);
            const FSection Shin[]={{-.042,.06,.057,Carbon},{.14,.071,.066,Band},
                {.177,.074,.068,Suit},{.218,.081,.077,Suit,.006*Drape,.004},
                {.247,.078,.074,Suit,.008*Drape,.005},{.28,.083,.081,Suit,.006*Drape,.004},
                {.325,.076,.076,Suit,-.003*Drape,.002},{.54,.102,.091,Suit,-.012*Drape,.003},
                {.684,.098,.093,Suit,-.008*Drape,.005},{.76,.093,.092,Carbon},{.96,.098,.093,Carbon},{1.13,.058,.057,Carbon}};
            Profile(Part,Foot,Knee,Across,Shin);
            const FSection Thigh[]={{-.171,.036,.033,Carbon},{-.116,.09,.081,Carbon},
                {.056,.103,.093,Carbon},{.144,.104,.105,Suit},{.205,.101,.102,Suit},
                {.273,.112,.113,Suit,-.013*Drape,.004},{.305,.108,.109,Suit,-.014*Drape,.003},
                {.367,.115,.117,Suit,-.009*Drape,.004},{.71,.119,.127,Suit,.011*Drape,.003},
                {.76,.122,.13,Suit,.014*Drape,.005},{.796,.112,.122,Suit,.011*Drape,.005},
                {.85,.119,.129,Suit,.005*Drape,.003},{.93,.115,.127,Suit},{1.106,.063,.064,Suit}};
            Profile(Part,Knee,Leg,Across,Thigh);
            const FSection Pad[]={{0.,.056,.046,Carbon},{.34,.081,.066,Carbon},
                {.64,.081,.066,Lacquer},{.69,.079,.061,Carbon},{1.,.048,.038,Carbon}};
            Profile<8>(Part,Knee+Forward*.044-Up*.071,Knee+Forward*.048+Up*.065,Across,Pad);

            const FVector Arm=Chest+Out*.19-Spine*.064;
            const FVector Hand=Grip+Across*(Side*HandGap);
            const FVector Elbow=Joint(Arm,Hand,Across*(Side*.81)-Up*.56,.341);
            const FSection Bicep[]={{-.21,.032,.038,Suit},{-.122,.079,.075,Suit},{.018,.096,.087,Suit},
                {.16,.089,.086,Band},{.238,.086,.083,Ivory},{.266,.084,.082,Suit},
                {.472,.08,.08,Suit,.006*Drape,.003},{.604,.076,.071,Suit,.012*Drape,.004},
                {.641,.08,.075,Suit,.011*Drape,.005},{.677,.071,.066,Suit,.009*Drape,.003},
                {.75,.078,.073,Suit,.004*Drape,.005},
                {.823,.069,.061,Carbon},{1.,.063,.067,Carbon},{1.146,.035,.034,Carbon}};
            Profile(Part,Arm,Elbow,Front,Bicep);
            const FSection Forearm[]={{-.19,.019,.021,Carbon},{-.113,.059,.055,Carbon},
                {.105,.069,.062,Suit},{.169,.075,.068,Suit,-.008*Drape,.004},
                {.198,.071,.064,Suit,-.009*Drape,.002},{.228,.074,.069,Suit,-.01*Drape,.004},
                {.285,.067,.065,Suit,-.014*Drape,.003},
                {.445,.066,.063,Suit},{.612,.053,.053,Band},{.678,.054,.052,Suit},
                {.74,.051,.05,Carbon},{.862,.051,.046,Ivory},{.89,.047,.042,Carbon},{1.055,.045,.038,Carbon}};
            Profile(Part,Elbow,Hand,Across,Forearm);
            const FSection Glove[]={{0.,.041,.036,Carbon},{.45,.053,.044,Lacquer},
                {.67,.052,.044,Carbon},{.86,.048,.037,Carbon},{1.,.016,.013,Carbon}};
            Profile<8>(Part,Hand-Forward*.02+Up*.014,Hand+Forward*.073-Up*.045,Across,Glove);
            // Four short embossed knuckle guards follow the glove's oval crown.
            const FVector PadTop=(Up*.093+Forward*.059).GetSafeNormal();
            for(int32 J=0;J<4;++J){
                const double Shift=.020*(J-1.5);
                const FVector PadStart=Hand+Forward*.021-Up*.012+Across*Shift+
                    PadTop*(.046-8.*Shift*Shift);
                const FVector PadEnd=PadStart+Forward*.015-Up*.0095;
                const FVector Rib=Across*.008-PadTop*(.128*Shift);
                Part[Band].Quad(PadStart-Rib,PadEnd-Rib,PadEnd+Rib,PadStart+Rib,PadTop);
            }
            const FSection Fingers[]={{0.,.012,.014,Carbon},{.48,.013,.015,Carbon},
                {.83,.012,.012,Carbon},{1.,.006,.007,Carbon}};
            for(int32 I=0;I<4;++I){
                const FVector Knuckle=Hand+Across*((I-1.5)*.022)+Forward*.059-Up*.016;
                Profile<6>(Part,Knuckle,Knuckle+Forward*.009-Up*(.061-.004*I),Across,Fingers);
            }
            const FVector Thumb=Hand-Across*(.042*Side);
            Sleeve(Part[Carbon],Thumb+Up*.018,Thumb+Forward*.058-Up*.004,.022,.011);
        }
        const FVector Head=Chest+Up*.177+Forward*(.077+.035*Crouch)+Across*(.012*Lead);
        const double Angle=.19+.34*Reach+.084*FMath::Abs(Load);
        const double Turn=-.31*Load+.061*Lead*(1.-Crouch);
        const FVector Gaze=Forward*FMath::Cos(Turn)+Across*FMath::Sin(Turn);
        const FVector Ears=Across*FMath::Cos(Turn)-Forward*FMath::Sin(Turn);
        Helmet(Part,Head,Gaze*FMath::Cos(Angle)-Up*FMath::Sin(Angle),Ears,
               Gaze*FMath::Sin(Angle)+Up*FMath::Cos(Angle),bJack);
    }

    void FreshWheel(FSurface* Part, FVector Hub, double Width)
    {
        for (int32 K=0; K<24; ++K)
        {
            const double A = K*UE_DOUBLE_PI/12., B = (K+1)*UE_DOUBLE_PI/12.;
            const FVector L(FMath::Cos(A),0,FMath::Sin(A)), R(FMath::Cos(B),0,FMath::Sin(B));
            const FVector Edge(0,Width-.023,0);
            Part[Rubber].Quad(Hub+L*.36-Edge,Hub+R*.36-Edge,Hub+R*.36+Edge,Hub+L*.36+Edge,L+R);
            for (double S : {-1.,1.})
            {
                const FVector Out(0,S,0), Center = Hub+Out*Width;
                auto Ring = [&](int32 Material, double Outer, double Inner, double Recess)
                {
                    const FVector End = Center-Out*Recess;
                    Part[Material].Quad(Center+L*Outer,Center+R*Outer,End+R*Inner,End+L*Inner,Out);
                };
                Part[Rubber].Quad(Hub+L*.36+Edge*S,Hub+R*.36+Edge*S,
                                  Center+R*.337,Center+L*.337,Out);
                Ring(Rubber,.337,.306,0.);
                Ring(Compound,.306,.289,0.);
                Ring(Rubber,.289,.239,0.);
                Ring(Metal,.239,.226,0.);
                Ring(Carbon,.226,.043,.014);
                Ring(Metal,.043,.004,.018);
            }
        }
    }

    struct FStop
    {
        double T, Lift, Approach, Release;

        explicit FStop(int32 Frame)
        {
            T = Frame/75.;
            Lift = .079*(Phase(T,.107,.224)-Phase(T,.764,.87));
            Approach = Phase(T,0.,.146);
            Release = Phase(T,.837,1.);
        }

        FVector OldWheel(double X, double Y) const
        {
            const double Pull = Phase(T,.277,.433);
            const double Carry = Phase(T,.36,.534);
            return {X+(X>0. ? 1. : -1.)*(Carry*.86+Release*.35),
                    Y+(Y>0. ? 1. : -1.)*(Pull*.676+Release*.24),
                    .36+Lift+Pull*(.15-Lift)};
        }

        void Corner(FSurface* Part, double X, double Y) const
        {
            const double End = X>0. ? 1. : -1.;
            const double Side = Y>0. ? 1. : -1.;
            const FVector Out(0,Side,0), Up = FVector::UpVector;
            const double Align = Phase(T,.424,.58), Fit = Phase(T,.56,.694);
            const double Retreat = 1.-Approach+Release;
            const FVector Old = OldWheel(X,Y);
            const FVector Fresh(X-End*(1.-Align)*.89,Y+Side*((1.-Fit)*.65+(1.-Approach)*.22),
                                .36+Lift+(1.-Fit)*(.17-Lift));
            const auto Casing=shsim::coachwork::TyreProfile::fitted(X>0.);
            FreshWheel(Part,Fresh-Out*Casing.dish,Casing.halfWidth);
            const double Work = Approach-Release;
            const FVector Take(Old.X+End*.32,Side*(1.83+.22*Retreat+.23*Phase(T,.29,.45)),0);
            const FVector FitFeet(Fresh.X-End*(.33+.42*Release),Side*(2.02+.24*Retreat-.18*Fit),0);
            const FVector TakeGrip = Old+Out*(.24+.24*(1.-Approach))+Up*(.17+.24*(1.-Approach));
            const FVector FitGrip = Fresh+Out*(.24+.55*Release)+Up*(.17+.25*Release);
            // The outgoing carrier loads the outside leg before the fitter
            // moves in. Grip targets remain locked to the actual hub path.
            const double Extract=Phase(T,.245,.368)-Phase(T,.39,.568);
            const double Insert=Phase(T,.401,.547)-Phase(T,.572,.729);
            const double CarryStep=FMath::Sin(2.*UE_DOUBLE_PI*Phase(T,.33,.552));
            const double FitStep=FMath::Sin(2.*UE_DOUBLE_PI*Phase(T,.401,.621));
            Mechanic(Part,Take,TakeGrip,Work-.105*Extract,Work,.207,false,
                Side*End*Extract,End*Side*CarryStep);
            Mechanic(Part,FitFeet,FitGrip,Work-.079*Insert,Work,.207,false,
                -Side*End*Insert,-End*Side*FitStep);
            // Gun retracts with the outgoing tyre. Second gun seats the new nut.
            const FVector Tool = Old+Out*(.17+.41*(1.-Approach)+.13*Phase(T,.28,.36));
            Sleeve(Part[Metal],Tool,Tool+Out*.17,.044,.05);
            Part[Band].Box(Tool+Out*.222,{.066,.10,.062});
            Part[Carbon].Box(Tool+Out*.24-Up*.068,{.037,.039,.079});
            const FVector Nut = Fresh+Out*(.19+.53*Release);
            Sleeve(Part[Metal],Nut,Nut+Out*.14,.04,.046);
            Part[Band].Box(Nut+Out*.185,{.067,.074,.057});
        }

        void Jack(FSurface* Part, double End) const
        {
            const double Retreat = 1.-Approach+Release;
            const double Work = Approach-Release;
            const FVector Foot(End*((End>0. ? 2.61 : 2.26)+Retreat*.8),End*.63*Retreat,.048);
            const FVector Ahead(End,0,0);
            const FVector Pivot = Foot+Ahead*.38;
            const FVector Grip = Pivot+Ahead*(.21+Lift*3.9)+FVector(0,0,.84-Lift*3.55);
            Part[Carbon].Box(Foot+Ahead*.18,{.291,.162,.044});
            Part[Metal].Box(Foot+FVector(0,0,.044+Lift),{.12,.149,.033});
            Sleeve(Part[Metal],Foot+FVector(0,0,Lift),Pivot,.038,.043);
            Sleeve(Part[Band],Pivot,Grip,.037,.026);
            Part[Carbon].Box(Grip,{.029,.218,.029});
            for (double Side : {-1.,1.})
                Part[Carbon].Box(Pivot+FVector(0,Side*.18,.027),{.077,.044,.071});
            const FVector Feet(Grip.X+End*.48,Grip.Y-End*.44,0.);
            Mechanic(Part,Feet,Grip,.48+.36*Work,.8,.165,true,
                End*(.66*Lift/.079-.22*Work),End*FMath::Sin(2.*UE_DOUBLE_PI*Retreat));
        }
    };
}
