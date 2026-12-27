// One local frame for the display, the supporting structure and the working
// light banks. Metres relative to the start stripe. Dimensions are estimates.
namespace ShanghaiStartLine
{
    void Gantry(const shsim::TrackPoint& Line,FSurface& Navy,FSurface& Pearl,
                FSurface& Metal,FSurface& Glass,FSurface& Jade,FSurface& Amber)
    {
        const FVector X(FMath::Cos(Line.yaw),FMath::Sin(Line.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        const FVector Base=At(Line,0.,0.);
        auto Pt=[&](double U,double D,double H){return Base+X*U+Y*D+Z*H;};
        // The old left footing was two metres ahead of the collision wall.
        // Fit both service towers outside the barriers at -13 and +18.5 m.
        for(double Side:{-1.,1.})
        {
            const double D=Side<0. ? -13.88 : 19.09;
            const double Floor=At(Line,D,0.).Z-Base.Z;
            auto Leg=[&](double U,double H){return Pt(U,D,H);};
            Navy.Box(Leg(0.,Floor+.48),{.65,.446,.72},Line.yaw);
            Pearl.Box(Leg(0.,1.21+Floor),{.66,.461,.063},Line.yaw);
            for(double End:{-1.,1.})
            {
                const double A=End*.428;
                VenueBrace(Metal,Leg(A,1.+Floor),Leg(A,6.95),.121);
                for(double H:{1.49,4.07,6.57})
                    Navy.Box(Leg(A,H),{.157,.23,.097},Line.yaw);
                VenueBrace(Pearl,Leg(A,5.17),Leg(A,6.89)-Y*(Side*1.65),.098);
            }
            for(int32 K=0;K<6;++K)
            {
                const double U=K%2==0 ? -.428 : .428;
                VenueBrace(Navy,Leg(U,1.4+.88*K),Leg(-U,2.28+.88*K),.054);
            }
            // Inspection ladder on the return face, bolted to the column.
            for(double R:{-1.,1.})
            {
                const FVector L=Leg(.784,1.22+Floor)+Y*(R*.218);
                VenueBrace(Metal,L,Leg(.784,8.93)+Y*(R*.218),.032);
                for(double H:{1.49,4.07,6.57})
                    VenueBrace(Metal,Leg(.45,H)+Y*(R*.17),Leg(.784,H)+Y*(R*.218),.034);
            }
            for(int32 K=0;K<23;++K)
            {
                const FVector L=Leg(.784,1.45+.321*K);
                VenueBrace(K<3 ? Amber : Metal,L-Y*.22,L+Y*.22,.026);
            }
        }
        Navy.Box(Pt(0.,2.82,7.4),{.54,17.23,.62},Line.yaw);
        Jade.Box(Pt(0.,2.82,6.8),{.56,17.23,.065},Line.yaw);
        // Keep the timing face clear, with a deep reveal below the cladding.
        for(double S:{-1.,1.})
        {
            Metal.Box(Pt(.56*S,2.82,7.992),{.057,17.24,.067},Line.yaw);
            for(int32 K=-13;K<=19;++K)
            {
                const FVector Corner=Pt(.561*S,K,8.02);
                VenueBrace(Metal,Corner,Corner+Z*1.01,.03);
                if(K%3==0)
                    VenueBrace(Navy,Corner,Corner+Y+Z*.95,.035);
            }
            for(double H:{8.51,9.03})
                VenueBrace(Metal,Pt(.561*S,-13.,H),Pt(.561*S,19.,H),.034);
        }
        for(int32 K=0;K<5;++K)
        {
            // Only the housing is static. The paired lenses are still driven
            // individually by race control. No permanent red backing exposed.
            const FVector C=At(Line,(K-2)*.95,6.06);
            Navy.Box(C,{.32,.41,.73},Line.yaw);
            for(double Side:{-1.,1.})
            {
                const FVector V=C+Y*(Side*.38)+X*.17;
                VenueBrace(Metal,V-Z*.53,V+Z*.77,.052);
                Metal.Box(V+Z*.61,{.221,.074,.061},Line.yaw);
            }
        }
        // Enclosed photo-finish units straddle the beam. A recessed glass
        // port and an overhanging rain hood face back up the main straight.
        for(double D:{-8.5,7.6,14.1})
        {
            const FVector C=Pt(0.,D,6.34);
            VenueBrace(Metal,C,C+Z*.46,.056);
            Pearl.Box(C,{.325,.193,.153},Line.yaw);
            Navy.Box(C-X*.316,{.099,.169,.134},Line.yaw);
            Glass.Box(C-X*.417,{.012,.124,.096},Line.yaw);
            Metal.Box(C+Z*.159-X*.176,{.379,.231,.028},Line.yaw);
        }
    }

    // Ballasted outside-broadcast positions on the existing grandstand
    // masts. All fixtures above the safety net. No extra live render targets.
    void Platform(const shsim::TrackPoint& P,FSurface& Navy,FSurface& Pearl,
                  FSurface& Metal,FSurface& Glass,FSurface& Amber)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        const FVector Mount=At(P,-13.62,8.18);
        auto Pt=[&](double U,double D,double H){return Mount+X*U+Y*D+Z*H;};
        Metal.Box(Pt(0.,.09,0.),{1.52,1.04,.098},P.yaw);
        Navy.Box(Pt(0.,.09,-.113),{1.49,1.021,.054},P.yaw);
        for(double End:{-1.,1.})
        {
            VenueBrace(Pearl,Pt(0.,0.,-1.46),Pt(1.37*End,.9,-.14),.075);
            VenueBrace(Pearl,Pt(0.,0.,-1.46),Pt(1.37*End,-.74,-.14),.075);
            for(double D:{-.835,1.026})
            {
                VenueBrace(Navy,Pt(End*1.41,D,.085),Pt(End*1.41,D,1.18),.052);
                if(End>0.) for(double H:{.53,1.16})
                    VenueBrace(Metal,Pt(-1.41,D,H),Pt(1.41,D,H),.034);
            }
            for(double H:{.53,1.16})
                VenueBrace(Metal,Pt(End*1.41,-.835,H),Pt(End*1.41,1.026,H),.034);
        }
        Amber.Box(Pt(0.,1.14,.044),{1.49,.019,.042},P.yaw);
        const FVector Head=Pt(-.69,.49,1.55);
        for(double A:{0.,2.094395102,4.188790205})
            VenueBrace(Navy,Head-Z*.223,Head-Z*1.46+
                (X*FMath::Cos(A)+Y*FMath::Sin(A))*.524,.036);
        Navy.Box(Head-Z*.22,{.131,.14,.148},P.yaw);
        // Pan towards approaching cars. The lens hood flares out towards
        // the aperture, leaving the front element in shade.
        const double Yaw=P.yaw-.43;
        const FVector F(-FMath::Cos(Yaw),-FMath::Sin(Yaw),0.);
        const FVector B(-F.Y,F.X,0.);
        Pearl.Box(Head,{.316,.19,.171},Yaw);
        Navy.Box(Head+F*.48,{.21,.161,.142},Yaw);
        Glass.Box(Head+F*.697,{.018,.153,.133},Yaw);
        const FVector L=Head+F*.66,R=Head+F*.892;
        for(double Side:{-1.,1.})
        {
            const FVector A=L+B*(.16*Side),C=R+B*(.23*Side);
            Navy.Quad(A-Z*.144,C-Z*.19,C+Z*.19,A+Z*.144,B*Side);
            const FVector V=L+Z*(.144*Side),W=R+Z*(.19*Side);
            Navy.Quad(V-B*.16,W-B*.23,W+B*.23,V+B*.16,Z*Side);
        }
    }

    // Cantilevered podium one bay upstream of the timing stripe. The deck
    // returns to the existing balcony slab. Sweep the glass parapet, drip
    // edge and roof around the same shallow arc, rather than stacking boxes.
    void Rostrum(const shsim::TrackPoint& P,FSurface& Navy,FSurface& Pearl,
                 FSurface& Metal,FSurface& Glass,FSurface& Cherry)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        auto Pt=[&](double U,double D,double H){return At(P,D,H)+X*U;};
        auto Rim=[&](int32 K,double S,double H)
        {
            const double T=K/8.;
            return Pt(5.92*T,13.19+1.09*T*T+S,H);
        };
        for(int32 K=-8;K<8;++K)
        {
            auto Band=[&](FSurface& Skin,double D0,double H0,double D1,double H1,FVector N)
            {
                Skin.Quad(Rim(K,D0,H0),Rim(K+1,D0,H0),Rim(K+1,D1,H1),Rim(K,D1,H1),N);
            };
            for(double H:{7.86,8.42,11.68,12.08})
            {
                const bool Bottom=H==7.86 || H==11.68;
                const double Shift=H>10.?-.34:0.;
                Pearl.Quad(Rim(K,Shift,H),Rim(K+1,Shift,H),Pt(.74*(K+1),18.21,H),
                           Pt(.74*K,18.21,H),Bottom?-Z:Z);
            }
            Band(Metal,0.,7.86,-.117,7.97,-Y-Z);
            Band(Navy,-.117,7.97,-.117,8.34,-Y);
            Band(Cherry,-.117,8.34,0.,8.42,-Y+Z);
            Band(Glass,.22,8.42,.14,9.36,-Y);
            Band(Metal,.109,9.36,.109,9.432,-Y);
            Band(Metal,-.34,11.68,-.503,11.754,-Y-Z);
            Band(Cherry,-.503,11.754,-.503,12.,-Y);
            Band(Pearl,-.503,12.,-.34,12.08,-Y+Z);
            VenueBrace(Metal,Rim(K,.186,8.42),Rim(K,.106,9.436),.033);
            if(K%2==0)
            {
                VenueBrace(Navy,Rim(K,.39,7.91),Pt(.74*K,18.43,6.51),.107);
                VenueBrace(Pearl,Rim(K,.15,12.032),Pt(.74*K,18.77,14.86),.052);
                VenueBrace(Metal,Rim(K,.16,11.71),Pt(.74*K,18.09,11.69),.084);
            }
        }
        for(double End:{-1.,1.})
        {
            VenueBrace(Metal,Pt(End*5.92,14.42,9.39),Pt(End*5.92,18.84,9.39),.043);
            for(double D:{14.42,16.58,18.08})
                VenueBrace(Metal,Pt(End*5.92,D,8.42),Pt(End*5.92,D,11.72),.066);
            for(double H:{8.14,11.88})
                Navy.Box(Pt(End*5.89,16.08,H),{.034,2.045,H<10.?.254:.189},P.yaw);
        }
        // Stepped plinths and a recessed chequered backdrop.
        Navy.Box(Pt(0.,18.02,10.05),{4.91,.103,1.62},P.yaw);
        for(int32 I=-8;I<=8;++I)for(int32 J=0;J<5;++J)
        {
            const FVector C=Pt(I*.57,17.904,8.84+J*.58);
            const FVector A=X*.282,B=Z*.286;
            ((I+J)%2 ? Glass : Pearl).Quad(C-A-B,C+A-B,C+A+B,C-A+B,-Y);
        }
        for(int32 K=-1;K<=1;++K)
        {
            const double H=K==0?.79:K<0?.56:.37;
            Navy.Box(Pt(K*1.69,16.02,8.42+H*.5),{.839,.794,H*.5},P.yaw);
            Cherry.Box(Pt(K*1.69,16.02,8.42+H),{.842,.811,.037},P.yaw);
        }
    }
}
