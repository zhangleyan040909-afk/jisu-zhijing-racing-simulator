// Inside ShanghaiMesh. Open-ended steel sections terminate inside the adjoining
// members. This keeps the lattice in the existing static material batches.
void VenueBrace(FSurface& Skin, FVector Root, FVector End, double Radius)
{
    const FVector Tangent = (End-Root).GetSafeNormal();
    const FVector Ref = FMath::Abs(Tangent.Z)>.96 ? FVector(1,0,0) : FVector::UpVector;
    const FVector U = FVector::CrossProduct(Tangent,Ref).GetSafeNormal()*Radius;
    const FVector V = FVector::CrossProduct(Tangent,U);
    for (double Sign : {-1.,1.})
    {
        Skin.Quad(Root+U*Sign-V,Root+U*Sign+V,End+U*Sign+V,End+U*Sign-V,U*Sign);
        Skin.Quad(Root+V*Sign-U,Root+V*Sign+U,End+V*Sign+U,End+V*Sign-U,V*Sign);
    }
}

// The press centre and restaurant each span 138 m. The lower keel is
// deep over the racing line, tapering laterally into the two lift cores.
void AddSkyGalleries(const shsim::Circuit& Circuit, FSurface& Skin, FSurface& Red,
                     FSurface& Steel, FSurface& Glass, FSurface& Gold)
{
    const FVector Up = FVector::UpVector;
    for (double Sign : {-1.,1.})
    {
        const auto Point = Circuit.at(-26.+Sign*182.);
        const FVector Along(FMath::Cos(Point.yaw),FMath::Sin(Point.yaw),0);
        const FVector Across(-Along.Y,Along.X,0.);
        const FVector Origin = At(Point,0.,0.);
        auto Gallery = [&](double T,double Chord,double H)
        {
            const double Width = 5.6+12.8*FMath::Sqrt(1.001-T*T);
            const double Sweep = Sign*(3.6-6.4*T*T);
            return Origin+Along*(Sweep+Chord*Width)+Across*(69.*T)+Up*(H+2.6*T*T);
        };
        constexpr int32 Slabs = 68;
        constexpr double RibChord[]={0.,.21,.43,.59,.73,.847,.92};
        constexpr double Keel[]={25.8,25.88,26.15,26.51,27.04,27.71,28.56};
        for (int32 Segment=0; Segment<Slabs; ++Segment)
        {
            const double L = -1.+2.*Segment/Slabs, R = -1.+2.*(Segment+1)/Slabs;
            auto Strip = [&](FSurface& Layer, double X0, double H0, double X1, double H1, FVector Normal)
            {
                Layer.Quad(Gallery(L,X0,H0),Gallery(R,X0,H0),
                    Gallery(R,X1,H1),Gallery(L,X1,H1),Normal);
            };
            for (double Side : {-1.,1.})
            {
                const FVector Out = Along*Side;
                auto Panel = [&](FSurface& Mat, double X0,double H0,double X1,double H1)
                {
                    Strip(Mat,X0*Side,H0,X1*Side,H1,Out+Up*((X0-X1)*9.));
                };
                // Rounded aluminium soffit, double window band, projecting lip.
                // Cambered wing section. Preserve the three original
                // transverse rib landings while rounding the shoulder.
                for(int32 K=0;K<6;++K)
                    Strip(Skin,Side*RibChord[K],Keel[K],Side*RibChord[K+1],Keel[K+1],-Up);
                Panel(Steel,.92,28.56,.94,28.91);
                Panel(Skin,.94,28.91,.95,29.65);
                Panel(Glass,.95,29.65,.968,31.38);
                Panel(Steel,.968,31.38,.969,31.64);
                Panel(Glass,.969,31.64,.98,34.1);
                Panel(Skin,.98,34.1,1.,34.85);
                Panel(Steel,1.,34.85,1.,35.14);
                Panel(Skin,1.,35.14,.946,35.63);
                Strip(Skin,.946*Side,35.63,.73*Side,36.27,Up);
                Strip(Skin,.73*Side,36.27,0.,36.9,Up);
                VenueBrace(Steel,Gallery(L,.952*Side,29.64),Gallery(L,.981*Side,34.16),.061);
                if (Segment%3==0)
                {
                    VenueBrace(Skin,Gallery(L,.97*Side,31.58),Gallery(L,.989*Side,34.2),.103);
                    for(int32 K=0;K<6;++K) {
                        const FVector A=Gallery(L,RibChord[K]*Side,Keel[K]-.041);
                        const FVector B=Gallery(L,RibChord[K+1]*Side,Keel[K+1]-.041);
                        Steel.Quad(A,B,B+Across*.068,A+Across*.068,-Up);
                    }
                }
                // End caps face along the span, out past the support towers.
                if (Segment==0 || Segment==Slabs-1)
                {
                    const double T = Segment==0 ? -1. : 1.;
                    // Match both sides of every shoulder exactly, including
                    // the tapered belly. Alternate glass and opaque parapets.
                    auto End=[&](FSurface& Mat,double D0,double H0,double D1,double H1){
                        Mat.Quad(Gallery(T,0.,H0),Gallery(T,Side*D0,H0),
                                 Gallery(T,Side*D1,H1),Gallery(T,0.,H1),Across*T);
                    };
                    // A horizontal fan going from the actual keel to the
                    // 28.56 m springline avoids a diagonal hole in the end.
                    for(int32 K=0;K<6;++K) {
                        const double A=Side*RibChord[K],B=Side*RibChord[K+1];
                        Skin.Quad(Gallery(T,A,Keel[K]),Gallery(T,B,Keel[K+1]),
                                  Gallery(T,B*(.94/.92),28.91),Gallery(T,A*(.94/.92),28.91),Across*T);
                    }
                    End(Skin,.94,28.91,.95,29.65);
                    End(Glass,.95,29.65,.968,31.38);
                    End(Steel,.968,31.38,.969,31.64);
                    End(Glass,.969,31.64,.98,34.1);
                    End(Skin,.98,34.1,1.,34.85);
                    End(Steel,1.,34.85,1.,35.14);
                    End(Skin,1.,35.14,.946,35.63);
                    Skin.Quad(Gallery(T,0.,35.63),Gallery(T,Side*.946,35.63),
                              Gallery(T,Side*.73,36.27),Gallery(T,0.,36.9),Across*T);
                    for(int32 K=0;K<3;++K) {
                        if(K==0 && Side<0.)continue;
                        const FVector Foot=Gallery(T,Side*K*.32,29.55)+Across*(.052*T);
                        VenueBrace(Steel,Foot,Foot+Up*4.72,.074);
                    }
                }
            }
        }

        // Red and gold cylindrical lift shaft on the spectator side. The pit
        // side has a wider, glazed control drum, setbacks and an antenna crown.
        for (double Side : {-1.,1.})
        {
            const bool bControl = Side>0.;
            const FVector Core = Origin+Across*(Side*54.)-Along*Sign*.38;
            const double R = bControl ? 10.6 : 8.4;
            auto Radial = [&](int32 K)
            {
                const double A=K*UE_DOUBLE_PI/24.;
                return Across*FMath::Cos(A)+Along*FMath::Sin(A);
            };
            for (int32 I=0; I<48; ++I)
            {
                const FVector A=Radial(I), B=Radial(I+1);
                auto Course = [&](FSurface& Surface,double R0,double Z0,double R1,double Z1)
                {
                    Surface.Quad(Core+A*R0+Up*Z0,Core+B*R0+Up*Z0,Core+B*R1+Up*Z1,
                        Core+A*R1+Up*Z1,A+B+Up*((R0-R1)*2.));
                };
                Course(bControl ? Glass : Red,R,-7.,R,29.8);
                if (bControl)
                {
                    Course(Skin,R,20.2,R+2.8,22.4);
                    Course(Glass,R+2.8,22.4,R+3.6,27.4);
                    Course(Skin,R+3.6,27.4,R+4.4,28.2);
                    Course(Glass,R+4.4,28.2,R+4.4,39.);
                    Course(Skin,R+4.4,39.,R+5.1,39.48);
                    Course(Skin,R+5.1,39.48,.015,39.78);
                    for (double H : {4.,8.,12.,16.,20.,30.,34.,38.})
                    {
                        const double Radius=H>22. ? R+4.46 : R+.06;
                        Course(Skin,Radius,H,Radius,H+.19);
                    }
                    VenueBrace(Steel,Core+A*(R+.07),Core+A*(R+.07)+Up*20.2,.093);
                    VenueBrace(Steel,Core+A*(R+4.44)+Up*28.22,Core+A*(R+4.44)+Up*39.,.091);
                }
                else
                {
                    Course(Red,R,29.8,R,40.02);
                    for (double H : {5.,11.,17.,23.,39.6})
                        Course(Gold,R+.08,H,R+.08,H+.34);
                    Course(Skin,R,40.02,.015,40.42);
                }
            }
            if (bControl)
                for (double X : {-3.,0.,3.})
                {
                    const double H=X==0. ? 5.2 : 3.;
                    const FVector Post=Core+Along*X+Up*39.68;
                    VenueBrace(Steel,Post,Post+Up*H,.102);
                    Red.Box(Post+Up*H,{.17,.17,.22});
                }
        }

        // Solid backing for the continuous letterforms in Galleries::Detail.
        // Omit the old pixel text hidden behind the raised enamel face.
        const FVector Band=Origin+Along*(3.6*Sign-17.9)+Up*29.37;
        Red.Box(Band,{.63,13.83,1.94},Point.yaw);
    }
}

// Main stand. Adjacent stations sample the same roof edges including the slight
// bend ahead of the timing line. Lantern apertures are true bores through the
// soffit, so there is a moving sun patch on the seating below each opening.
void AddGrandstandRoof(const shsim::Circuit& Circuit, FSurface& Skin, FSurface& Steel,
                       FSurface& Red, FSurface& Gold, FSurface& Glass)
{
    const FVector Up=FVector::UpVector;
    for (int32 Bay=2; Bay<=28; ++Bay)
    {
        const double S=-221.+Bay*13.;
        const auto Axis=Circuit.at(S);
        const FVector Forward(FMath::Cos(Axis.yaw),FMath::Sin(Axis.yaw),0.);
        const FVector Out(-Forward.Y,Forward.X,0.);
        auto Roof = [&](double X,double Depth,double V)
        {
            const double Slope=Depth/40.6;
            const double Top=27.4+Slope*13.02;
            const double Thickness=1.07+Slope*1.95;
            return At(Circuit.at(S+X),-13.4-Depth,Top-Thickness*(1.-V));
        };
        // The rear V-strut must split wide enough to miss each coloured well.
        auto HasWell=[&](int32 Band) {
            // Leave the end bay solid where the east gallery crosses.
            if(Band==1 && (Bay==25 || Bay==28))return Bay==25;
            return Band!=2 && ((Bay*7+Band*3)%9<3);
        };
        for(int32 Band=0;Band<3;++Band)
        {
            const double Start=13.*Band, Stop=Band==2 ? 40.6 : Start+13.;
            const bool bLantern=HasWell(Band);
            if(!bLantern)
            {
                for(double V : {0.,1.})
                    Skin.Quad(Roof(-6.5,Start,V),Roof(6.5,Start,V),
                              Roof(6.5,Stop,V),Roof(-6.5,Stop,V),V==0. ? -Up : Up);
                continue;
            }
            const double Radius=3.45+((Bay+Band)%3)*.89;
            const double Centre=Start+6.5;
            auto Circle=[&](int32 K,double R,double V)
            {
                const double T=K*UE_DOUBLE_PI/16.;
                const double U=FMath::Cos(T), W=FMath::Sin(T);
                const double D=R>0. ? R : 6.5/(FMath::Abs(U)>FMath::Abs(W)?FMath::Abs(U):FMath::Abs(W));
                return Roof(D*U,Centre+D*W,V);
            };
            for(int32 K=0;K<32;++K)
            {
                for(double V:{0.,1.})
                    Skin.Quad(Circle(K,0.,V),Circle(K+1,0.,V),
                              Circle(K+1,Radius,V),Circle(K,Radius,V),V==0. ? -Up : Up);
                const FVector Inside=Roof(0.,Centre,0.)-Circle(K,Radius,0.);
                (Bay%2 ? Red : Gold).Quad(Circle(K,Radius,1.),Circle(K+1,Radius,1.),
                    Circle(K+1,Radius,-.36),Circle(K,Radius,-.36),Inside);
                // Rolled curb above the sheet, a splayed lower bell and a
                // hemmed lip. Radial ribs only touch the outer casing.
                FSurface& Enamel=Bay%2 ? Red : Gold;
                auto Ring=[&](FSurface& Mat,double R0,double H0,double R1,double H1,FVector Face) {
                    Mat.Quad(Circle(K,Radius+R0,H0),Circle(K+1,Radius+R0,H0),
                             Circle(K+1,Radius+R1,H1),Circle(K,Radius+R1,H1),Face);
                };
                Ring(Skin,0.,1.,.124,1.12,Inside);
                Ring(Enamel,.124,1.12,.335,1.12,Up);
                Ring(Steel,.335,1.12,.392,.984,-Inside);
                Ring(Enamel,0.,-.36,.124,-.641,Inside);
                // Three raised beading courses turn the inner casing out
                // towards daylight without spanning the lantern bore.
                for(double V:{-.213,.286,.785}) {
                    Ring(Skin,0.,V,-.053,V+.035,Inside-Up);
                    Ring(Enamel,-.053,V+.035,0.,V+.077,Inside+Up);
                }
                Ring(Skin,.124,-.641,.208,-.685,-Up);
                Ring(Enamel,.208,-.685,.454,-.685,-Up);
                Ring(Steel,.454,-.685,.454,-.593,-Inside);
                Ring(Enamel,.454,-.593,.333,.022,-Inside);
                if(K%2==0) {
                    const FVector A=Circle(K,Radius+.461,-.606);
                    const FVector B=Circle(K,Radius+.348,-.005);
                    const FVector Fold=FVector::CrossProduct(Inside,Up).GetSafeNormal()*.068;
                    Steel.Quad(A,B,B+Fold,A+Fold,-Inside);
                }
            }
        }
        auto BandFace=[&](FSurface& Mat,double H0,double H1)
        {
            Mat.Quad(Roof(-6.5,0.,H0),Roof(6.5,0.,H0),Roof(6.5,0.,H1),Roof(-6.5,0.,H1),Out);
        };
        // Aligned joints and folded returns give the 40.6 m roof an
        // exposed edge in the aerial view, including the two open ends.
        for (int32 I=0;I<4;++I) {
            const double A=I*10.15,B=A+10.15;
            const FVector Lift=Up*.032;
            const FVector Root=Roof(-6.5,A,1.)+Lift, Tip=Roof(-6.5,B,1.)+Lift;
            Steel.Quad(Root,Tip,Tip+Forward*.081,Root+Forward*.081,Up);
            if(Bay==2 || Bay==28) {
                const double Sign=Bay==2?-1.:1.;
                const double X=Sign*6.5;
                Skin.Quad(Roof(X,A,0.),Roof(X,B,0.),Roof(X,B,1.),Roof(X,A,1.),Forward*Sign);
            }
        }
        Skin.Quad(Roof(-6.5,40.6,0.),Roof(6.5,40.6,0.),Roof(6.5,40.6,1.),Roof(-6.5,40.6,1.),-Out);
        for(int32 I=0;I<3;++I) {
            const double X=-6.5+I*13./3.;
            const FVector A=Roof(X,0.,.24)+Out*.023, B=Roof(X,0.,1.)+Out*.023;
            Steel.Quad(A,B,B+Forward*.064,A+Forward*.064,Out);
        }
        BandFace(Skin,.24,1.);
        BandFace(Steel,.11,.24);
        BandFace(Red,0.,.11);
        // The dark setback, rolled aluminium nose and louver bank follow
        // the rake without crossing the aperture in the first roof panel.
        for(int32 I=0;I<3;++I) {
            const double V=.345+.203*I;
            const FVector A=Roof(-6.5,0.,V)+Out*.031,B=Roof(6.5,0.,V)+Out*.031;
            const FVector Fold=Out*.326-Up*.093;
            Skin.Quad(A,B,B+Fold,A+Fold,-Up);
            Steel.Quad(A+Fold,B+Fold,B+Fold+Up*.066,A+Fold+Up*.066,Out);
        }
        for(double V:{-.12,1.}) {
            const FVector A=Roof(-6.5,0.,V)+Out*.079,B=Roof(6.5,0.,V)+Out*.079;
            const FVector Hem=Out*.281+Up*.082;
            Skin.Quad(A,B,B+Hem,A+Hem,-Up);
            Skin.Quad(A+Hem,B+Hem,B+Hem+Up*.09,A+Hem+Up*.09,Out);
            Steel.Quad(A+Hem+Up*.09,B+Hem+Up*.09,B+Up*.169,A+Up*.169,Up);
        }
        // Exposed underside with a lit service edge backed by a dark reveal.
        for(int32 I=0;I<7;++I) {
            const double U=-5.46+1.82*I;
            const FVector Anchor=Roof(U,.48,-.012),X=Forward*.843;
            const FVector Outboard=Anchor+Out*.556-Up*.231;
            Steel.Quad(Anchor-X,Anchor+X,Outboard+X,Outboard-X,-Up);
            const FVector Joint=Anchor+Out*.104-Up*.059,Light=Joint+Out*.298-Up*.124;
            Skin.Quad(Joint-X*.86,Joint+X*.86,Light+X*.86,Light-X*.86,-Up);
        }
        const FVector Rear=Roof(0.,38.,0.);
        const FVector Base=At(Axis,-51.4,-5.);
        VenueBrace(Skin,Base,Rear+Up*.6,.74);
        if(HasWell(1)) {
            for(double Side:{-1.,1.}) {
                const FVector Knuckle=Roof(Side*5.946,26.,0.)-Up*2.07;
                VenueBrace(Skin,Rear-Up*6.2,Knuckle,.248);
                VenueBrace(Skin,Knuckle,Roof(Side*5.946,18.,0.),.231);
            }
        } else VenueBrace(Skin,Rear-Up*6.2,Roof(0.,18.,0.),.31);
        VenueBrace(Steel,Roof(-6.5,.1,-.08),Roof(-6.5,40.6,-.04),.182);
        VenueBrace(Steel,Roof(-6.5,40.56,0.),Roof(6.5,40.56,0.),.24);
        // Fork each rear pier into the lower truss chords at both
        // boundaries. Stiffened knuckles transfer load into the back wall.
        const FVector Knee=Rear-Up*6.29;
        Steel.Box(Knee,{.886,.887,.243},Axis.yaw);
        Skin.Box(Knee+Up*.331,{.826,.823,.107},Axis.yaw);
        for(double Side:{-1.,1.}) {
            const FVector Tip=Roof(6.5*Side,37.71,0.)-Up*2.094;
            VenueBrace(Skin,Knee,Tip,.197);
            VenueBrace(Steel,Tip,Tip+Up*2.14,.156);
            VenueBrace(Skin,Tip,Roof(6.5*Side,33.12,0.)-Up*.127,.154);
        }
        // Back wall below the roof forms a band of clerestory glazing.
        Glass.Quad(Roof(-6.5,38.2,0.)-Up*10.9,Roof(6.5,38.2,0.)-Up*10.9,
            Roof(6.5,38.2,0.),Roof(-6.5,38.2,0.),Out);
        // Back faces are culled. Add the outward glass leaf and a drip
        // flashing at the head so that the rear has a real facade too.
        const FVector Left=Roof(-6.5,38.2,0.)-Out*.059;
        const FVector Right=Roof(6.5,38.2,0.)-Out*.059;
        Glass.Quad(Left,Right,Right-Up*10.91,Left-Up*10.91,-Out);
        for(double Drop:{.46,2.94,5.88,8.82,10.78}) {
            const FVector L=Left-Up*Drop,R=Right-Up*Drop;
            const FVector Lip=Out*.516+Up*.113;
            Skin.Quad(L,R,R-Lip,L-Lip,Up);
            Steel.Quad(L-Lip,R-Lip,R-Lip-Up*.118,L-Lip-Up*.118,-Out);
            Skin.Quad(L-Lip-Up*.118,R-Lip-Up*.118,R,L,-Up);
        }
        for(int32 I=0;I<6;++I) {
            const FVector Top=Roof(-6.5+I*(13./6.),38.2,0.);
            VenueBrace(Skin,Top,Top-Up*10.88,.092);
        }
        for(double Drop:{2.94,5.88,8.82}) {
            const FVector A=Roof(-6.5,38.2,0.)-Up*Drop;
            const FVector B=Roof(6.5,38.2,0.)-Up*Drop;
            VenueBrace(Steel,A,B,.106);
        }
        for (double D : {13.,26.,38.})
        {
            const FVector A=Roof(-6.5,D,0.), B=Roof(6.5,D,0.);
            VenueBrace(Steel,A,B,.109);
        }
        if (Bay%2)
        {
            const FVector Hook=Roof(-6.5,1.,0.);
            VenueBrace(Steel,Hook,Hook-Up*1.4,.105);
            Steel.Box(Hook-Up*1.46,{.61,.24,.28},Axis.yaw);
            Skin.Box(Hook-Up*1.53+Out*.236,{.54,.044,.158},Axis.yaw);
        }
    }
}
