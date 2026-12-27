// Support compounds behind the barrier. All dimensions are in metres.
// Locations are a visual study. No rescue or marshal event is simulated.
namespace ShanghaiOperations
{
    struct FSite { double S; int32 Side; bool bHoist; };
    constexpr FSite Sites[]={{435.,-1,false},{1592.,-1,true},{2718.,1,false},
        {3500.,1,true},{3930.,1,true},{4194.,1,false},{5024.,-1,false}};

    struct FCamera { double S; int32 Side; };
    constexpr FCamera Cameras[]={{581.,-1},{914.,1},{1157.,-1},{1374.,1},{1760.,-1},
        {1951.,-1},{2180.,1},{2465.,-1},{2883.,1},{3356.,-1},{3648.,1},{3883.,-1},
        {4108.,1},{4336.,-1},{4810.,-1},{5150.,-1}};
    struct FBatches
    {
        FSurface &Dark,&Paint,&Stripe,&Steel,&Glass,&Beacon;
        void Tyre(FVector Hub,FVector X,FVector Out)
        {
            const FVector Z=FVector::UpVector;
            // Stepped rubber shoulder, metal wheel, dust cap and wheel nuts.
            auto Rim=[&](double A){return X*FMath::Cos(A)+Z*FMath::Sin(A);};
            for(int32 K=0;K<16;++K){
                const FVector A=Rim(K*UE_DOUBLE_PI/8.),B=Rim((K+1)*UE_DOUBLE_PI/8.);
                auto Band=[&](FSurface& Part,double L,double R,double R0,double R1,FVector N){
                    Part.Quad(Hub+Out*L+A*R0,Hub+Out*L+B*R0,
                              Hub+Out*R+B*R1,Hub+Out*R+A*R1,N);
                };
                Band(Dark,-.14,.11,.39,.39,A+B);
                Band(Dark,-.14,-.14,.39,.002,-Out);
                Band(Dark,.11,.149,.39,.355,Out+A);
                Band(Dark,.149,.158,.355,.244,Out);
                Band(Steel,.158,.134,.244,.179,Out);
                Band(Dark,.134,.132,.179,.102,Out);
                Band(Steel,.132,.161,.102,.085,Out);
                Band(Steel,.161,.161,.085,.002,Out);
                if(!(K%2)) Steel.Box(Hub+Out*.153+A*.128,{.016,.016,.016});
            }
        }

        // Pole-mounted closed-circuit cameras with two inspection lights.
        // Non-emissive by day. Bracket, camera, platform and cable share the
        // same material batches as the service vehicles.
        void CameraPole(const shsim::Circuit& Circuit,double Station,int32 Side)
        {
            const auto P=Circuit.at(Station);
            const FVector X=FVector(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.)*Side;
            const FVector Y(-X.Y,X.X,0.),Z=FVector::UpVector;
            const FVector Foot=At(P,Side*21.64,0.);
            auto Part=[&](FSurface& Mat,double U,double V,double H,FVector Half){
                Mat.Box(Foot+X*U+Y*V+Z*H,Half,P.yaw);
            };
            Part(Steel,0,0,-6.46,{.56,.53,7.});
            Part(Dark,0,0,.56,{.31,.30,.052});
            Part(Steel,0,0,3.12,{.145,.145,2.55});
            Part(Steel,0,0,8.28,{.103,.103,2.65});
            Part(Dark,0,0,5.64,{.159,.154,.089});
            Part(Stripe,0,0,9.07,{.111,.111,.146});
            Part(Paint,.31,.05,1.37,{.21,.218,.45});
            Part(Dark,.304,-.163,1.37,{.18,.018,.407});
            Part(Steel,.305,-.183,1.37,{.155,.01,.365});
            for(double S:{-1.,1.}){
                Part(Steel,.24*S,0,.63,{.036,.05,.09});
                VenueBrace(Steel,Foot+Z*8.12,Foot+Z*8.79+X*S*.98,.036);
                Part(Dark,1.04*S,0,8.88,{.482,.19,.317});
                Part(Steel,1.04*S,-.195,8.89,{.43,.016,.278});
                for(int32 J=-1;J<2;++J)Part(Paint,1.04*S+J*.271,-.213,8.89,{.114,.009,.227});
                Part(Steel,1.04*S,-.14,9.21,{.498,.29,.028});
            }
            Part(Steel,0,.045,8.81,{1.44,.078,.077});
            Part(Steel,0,-.45,10.854,{.074,.52,.059});
            VenueBrace(Dark,Foot+Z*10.115,Foot+Z*10.814-Y*.687,.037);
            Part(Dark,0,-.805,10.68,{.127,.13,.148});
            Part(Paint,0,-.916,10.466,{.164,.332,.13});
            Part(Dark,0,-1.283,10.461,{.137,.05,.112});
            Part(Glass,0,-1.346,10.461,{.081,.023,.074});
            Part(Paint,0,-1.216,10.61,{.17,.237,.024});
        }

        void Compound(const shsim::Circuit& Circuit,const FSite& Site)
        {
            const auto Axis=Circuit.at(Site.S);
            const FVector X=FVector(FMath::Cos(Axis.yaw),FMath::Sin(Axis.yaw),0.)*Site.Side;
            const FVector Y(-X.Y,X.X,0.),Z=FVector::UpVector;
            const FVector Base=At(Axis,25.9*Site.Side,.53);
            auto AtSite=[&](double U,double V,double H){return Base+X*U+Y*V+Z*H;};
            auto Block=[&](FSurface& Mat,double U,double V,double H,double L,double D,double T){
                Mat.Box(AtSite(U,V,H),{L*.5,D*.5,T*.5},Axis.yaw);
            };
            // A concrete pad with retaining face, drainage strip and painted bays.
            Block(Dark,0,0,-7.06,22.,8.9,14.004);
            Block(Steel,0,0,-.06,22.04,8.98,.12);
            for(double S:{-1.,1.}){
                Block(Paint,0,S*4.18,.005,21.65,.105,.009);
                Block(Dark,0,S*3.97,.003,21.94,.16,.005);
                for(int32 K=0;K<72;++K)
                    Block(Steel,-10.65+.30*K,S*3.97,.009,.041,.15,.012);
            }
            for(double U:{-9.,-1.,2.3,8.7}) Block(Paint,U,0,.006,.095,7.81,.01);
            for(int32 K=0;K<12;++K){
                const double U=-10.45+1.9*K;
                Block(Dark,U,4.33,.49,.06,.07,1.);
                if(K<11)for(double H:{.44,.97})Block(Steel,U+.95,4.33,H,1.94,.059,.055);
            }
            // Low-roof response van. The cab has a raked windscreen,
            // tapered cheeks, inset sill, split doors and a two-tone belt.
            Block(Dark,-4.8,-.35,.49,6.18,1.73,.29);
            Block(Paint,-5.41,-.35,1.59,4.78,2.12,1.93);
            Block(Paint,-2.40,-.35,.96,1.25,2.03,.74);
            Block(Stripe,-5.42,-.35,1.208,4.815,2.153,.255);
            Block(Stripe,-2.40,-.35,1.208,1.28,2.06,.22);
            Block(Dark,-1.76,-.35,.718,.12,2.09,.253);
            Block(Dark,-1.738,-.35,1.021,.11,1.14,.354);
            for(double H:{.94,1.028,1.116})Block(Steel,-1.672,-.35,H,.031,1.08,.02);
            auto Cab=[&](double A,double H,double U){return AtSite(A,-.35+U,H);};
            Glass.Quad(Cab(-2.07,1.34,-.95),Cab(-2.07,1.34,.95),Cab(-3.,2.46,.924),Cab(-3.,2.46,-.924),X);
            Paint.Quad(Cab(-1.77,1.33,-1.02),Cab(-1.77,1.33,1.02),Cab(-2.07,1.36,.99),Cab(-2.07,1.36,-.99),Z);
            Block(Paint,-5.42,-.35,2.542,4.92,2.03,.144);
            Block(Dark,-3.71,-.35,2.644,.26,1.65,.075);
            Block(Glass,-3.71,-.35,2.744,.24,1.63,.127);
            for(double W:{-.91,-.69,-.47,-.25,-.03,.19})
                Block(Steel,-3.71,W,2.748,.254,.029,.129);
            for(double W:{-.86,-.12})
                VenueBrace(Dark,Cab(-2.11,1.421,W),Cab(-2.21,1.508,W+.61),.013);
            Block(Paint,-5.94,-.35,2.711,.97,.76,.224);
            Block(Dark,-7.81,-.35,1.61,.033,.022,1.74);
            for(double S:{-1.,1.}){
                const double Outer=-.35+S*1.069;
                for(double U:{-6.72,-2.91})Tyre(AtSite(U,-.35+S*1.012,.39),X,Y*S);
                Glass.Quad(Cab(-4.11,1.43,S*1.077),Cab(-2.18,1.43,S*1.032),
                    Cab(-3.02,2.42,S*.982),Cab(-4.11,2.42,S*1.077),Y*S);
                VenueBrace(Paint,Cab(-2.08,1.34,.998*S),Cab(-3.02,2.50,.979*S),.058);
                Block(Glass,-5.21,Outer,1.948,1.72,.024,.802);
                Block(Dark,-4.22,Outer,1.61,.026,.036,1.72);
                Block(Steel,-4.88,Outer, .633,2.86,.103,.066);
                for(double U:{-6.72,-2.91}){
                    for(int32 K=0;K<8;++K){
                        auto Arch=[&](double Angle){
                            return AtSite(U+.462*FMath::Cos(Angle),Outer+S*.01,.392+.462*FMath::Sin(Angle));
                        };
                        VenueBrace(Dark,Arch(K*UE_DOUBLE_PI/8.),Arch((K+1)*UE_DOUBLE_PI/8.),.041);
                    }
                }
                Block(Dark,-6.32,Outer,1.65,.022,.029,1.68);
                Block(Dark,-4.79,Outer+S*.038,1.432,.264,.039,.051);
                for(int32 J=0;J<3;++J){
                    const auto A=AtSite(-7.50+J*.226,Outer+S*.029,1.68);
                    const auto B=A+X*.25+Z*.52;
                    Stripe.Quad(A,A+X*.13,B+X*.13,B,Y*S);
                }
                Block(Stripe,-7.834,-.35+S*.927,1.449,.092,.16,.564);
                Block(Glass,-7.825,-.35+S*.472,1.993,.047,.779,.763);
                Block(Paint,-1.727,-.35+S*.786,1.053,.113,.354,.19);
                Block(Beacon,-1.709,-.35+S*.977,1.065,.077,.078,.16);
                Block(Dark,-2.75,Outer+S*.096,1.599,.09,.31,.074);
                Block(Dark,-2.75,Outer+S*.233,1.718,.135,.112,.27);
            }
            if(Site.bHoist){
                // Stationary recovery boom stowed inside the compound.
                Block(Dark,5.39,.55,.54,5.48,2.42,.44);
                Block(Beacon,5.39,.55,.93,5.87,2.71,.53);
                Block(Dark,5.66,.55,1.28,3.23,2.22,.29);
                Block(Beacon,6.11,.55,1.76,3.27,2.25,.79);
                Block(Glass,6.77,-.18,2.69,1.71,1.,1.17);
                Block(Beacon,6.78,-.18,3.31,1.85,1.11,.12);
                for(double SX:{-1.,1.}){
                    for(double SY:{-1.,1.})
                        Block(Beacon,6.77+SX*.825,-.18+SY*.476,2.703,.099,.094,1.17);
                    Block(Dark,6.77+SX*.854,-.18,2.43,.046,1.04,.055);
                    Block(Dark,6.77+SX*.171,-.18,2.71,.048,1.054,1.159);
                    Block(Dark,5.01,.55+SX*1.132,1.76,1.02,.035,.46);
                    for(int32 J=0;J<6;++J)
                        Block(Steel,4.6+.169*J,.55+SX*1.16,1.76,.039,.032,.435);
                    Block(Dark,5.38,.55+SX*1.355,.94,5.74,.032,.15);
                    for(int32 J=0;J<8;++J)
                        Block(Paint,2.81+.732*J,.55+SX*1.378,.94,.287,.015,.145);
                    for(double XPos:{2.444,8.337})
                        Block(Stripe,XPos,.55+SX*.985,.93,.086,.457,.194);
                }
                for(int32 I=0;I<3;++I)
                    Block(Steel,6.51,-.94,1.28+.349*I,1.15,.548,.061);
                for(double Edge:{6.01,7.02})
                    VenueBrace(Dark,AtSite(Edge,-1.196,1.18),AtSite(Edge,-.716,2.5),.046);
                Block(Dark,7.32,-.18,3.428,.24,.24,.13);
                Block(Stripe,7.32,-.18,3.568,.18,.18,.17);
                for(double S:{-1.,1.})for(double D:{-1.,1.}){
                    Block(Dark,5.44+S*2.44,.55+D*1.87,.74,.29,1.85,.27);
                    Block(Steel,5.44+S*2.44,.55+D*2.70,.54,.218,.218,1.03);
                    Block(Dark,5.44+S*2.44,.55+D*2.70,.069,.56,.56,.138);
                    Tyre(AtSite(5.44+S*1.75,.55+D*1.23,.39),X,Y*D);
                }
                const FVector Heel=AtSite(7.,1.04,2.15);
                const FVector Tip=AtSite(-.46,1.03,14.65);
                const FVector Arm=Tip-Heel;
                VenueBrace(Beacon,Heel,Heel+Arm*.49,.362);
                VenueBrace(Dark,Heel+Arm*.47,Heel+Arm*.78,.29);
                VenueBrace(Beacon,Heel+Arm*.76,Tip,.228);
                const FVector Pin=AtSite(4.77,1.04,2.02),Rod=Heel+Arm*.438-Pin;
                VenueBrace(Dark,Pin,Pin+Rod*.61,.164);
                VenueBrace(Steel,Pin+Rod*.60,Pin+Rod,.113);
                // Section locks, external hose and a two-part tackle.
                for(double Ratio:{.06,.45,.475,.73,.755,.944}){
                    const double R=Ratio<.5?.401:Ratio<.8?.328:.258;
                    VenueBrace(Dark,Heel+Arm*Ratio,Heel+Arm*(Ratio+.011),R);
                }
                for(double Offset:{-.395,.395}){
                    const auto Hose=Heel+Y*Offset;
                    VenueBrace(Dark,Hose,Hose+Arm*.481,.031);
                    VenueBrace(Steel,Hose+Arm*.481,Hose+Arm*.748-Y*(Offset*.21),.035);
                    VenueBrace(Dark,Hose+Arm*.748-Y*(Offset*.21),Tip+Y*(Offset*.60),.024);
                }
                Block(Dark,-.46,1.03,14.69,.78,.64,.64);
                for(double S:{-1.,1.})
                    VenueBrace(Dark,Tip+X*(.17*S),Tip+X*(.066*S)-Z*2.35,.018);
                Block(Beacon,-.46,1.03,12.28,.36,.27,.48);
                VenueBrace(Dark,Tip-Z*2.56,Tip-Z*2.98,.056);
                VenueBrace(Dark,Tip-Z*2.98,Tip-Z*2.87+X*.21,.051);
            } else {
                // Fabric shade over service cases. Two flysheet slopes and
                // valances give the awning a readable profile from both sides.
                for(double S:{-1.,1.}){
                    const auto P=AtSite(5.,2.3*S,2.55);
                    Paint.Quad(P-X*3.65,P+X*3.65,AtSite(8.65,0,3.71),AtSite(1.35,0,3.71),Z);
                    Block(Stripe,5.,2.3*S,2.412,7.32,.037,.32);
                    for(double End:{-1.,1.}) {
                        const auto Foot=AtSite(5.+3.51*End,2.19*S,0.);
                        VenueBrace(Steel,Foot,Foot+Z*2.55,.051);
                        VenueBrace(Steel,Foot+Z*2.55,AtSite(5.+3.51*End,0.,3.67),.051);
                        Block(Dark,5.+3.51*End,2.19*S,.17,.32,.32,.34);
                    }
                }
                for(int32 I=0;I<4;++I){
                    const double U=2.5+I*1.48;
                    Block(Dark,U,1.22,.553,1.31,.86,1.09);
                    Block(Steel,U,1.22,1.09,1.35,.89,.074);
                    for(double H:{.33,.62,.91}) Block(Steel,U,.778,H,1.08,.033,.043);
                }
            }
        }
    };
}
