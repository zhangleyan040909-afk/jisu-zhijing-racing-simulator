// Shared metric construction in ShanghaiMesh. Follow the road at each end
// of a paint stroke, rather than projecting a flat billboard through the road.
namespace TrackDetail
{
    // Grid paint is a thin optical offset. Follow the same paved height as
    // the ribbon and the four tyre contacts, including the grid undulations.
    FVector OnGrid(const shsim::TrackPoint& P,double D,double Lift)
    {
        return At(P,D,Lift+shsim::paving::ripple(P.station,D));
    }

    void Stripe(const shsim::Circuit& Circuit,FSurface& Ink,double Start,double End,
                double L,double R,double Lift)
    {
        const auto A=Circuit.at(Start), B=Circuit.at(End);
        Ink.Quad(At(A,L,Lift),At(A,R,Lift),At(B,R,Lift),At(B,L,Lift),FVector::UpVector);
    }

    // Use the actual front axle for the alignment mark, leaving the nose
    // room to overhang. Width denotes the clear distance between white edges.
    void Grid(const shsim::Circuit& Circuit,FSurface& Pearl,FSurface& Amber,FSurface& Navy)
    {
        const shsim::VehicleSetup Car;
        constexpr double Half=1.35, Edge=Half+.10;
        for(int32 Place=1;Place<=20;++Place)
        {
            const double S=shsim::RaceControl::gridStation(Place)+Car.frontArm;
            const double D=shsim::RaceControl::gridLane(Place);
            auto Paint=[&](FSurface& Ink,double L,double R,double From,double To)
            {
                const auto A=Circuit.at(S+From), B=Circuit.at(S+To);
                constexpr double Lift=.00135;
                Ink.Quad(OnGrid(A,D+L,Lift),OnGrid(A,D+R,Lift),OnGrid(B,D+R,Lift),
                         OnGrid(B,D+L,Lift),FVector::UpVector);
            };
            Paint(Pearl,-Edge,Edge,1.18,1.30);
            for(double Side:{-1.,1.})
            {
                Paint(Pearl,Side*Half,Side*Edge,-1.04,1.18);
                Paint(Pearl,Side*1.13,Side*Half,-1.04,-.94);
                Paint(Amber,Side*.49,Side*1.28,.427,.515);
            }
            // Extended on the driver's right to see past the front wheel.
            Paint(Amber,Edge+.03,3.91,.427,.515);

            // Saw cuts delimiting the timing loop outside the white paint.
            for(double Side:{-1.,1.})
                Paint(Navy,1.57*Side,1.61*Side,-1.37,.32);
            Paint(Navy,-1.61,1.61,-1.41,-1.37);

            // Small stencil numbers to the left. Strokes have relief at
            // corners so neither the caps nor the uprights share any area.
            auto Digit=[&](int32 Value,double Centre)
            {
                constexpr int32 Segments[]={63,6,91,79,102,109,125,7,127,111};
                const int32 Mask=Segments[Value];
                for(int32 J=0;J<7;++J)
                {
                    if((Mask&(1<<J))==0)continue;
                    if(J%3==0)
                    {
                        const double T=J==0?.73:J==3?.07:.40;
                        Paint(Pearl,Centre-.119,Centre+.119,T-.033,T+.033);
                    }
                    else
                    {
                        const double Y=Centre+(J<=2?.143:-.143);
                        const double T=(J==1 || J==5)?.565:.235;
                        Paint(Pearl,Y-.032,Y+.032,T-.119,T+.119);
                    }
                }
            };
            if(Place>=10)Digit(Place/10,-2.32);
            Digit(Place%10,-1.87);
        }
    }

    // Two worn rear contact patches with less transfer towards the leading
    // ends. Preserve the clear gap between rubber, paint and the loop cuts.
    void Launch(const shsim::Circuit& Circuit,FSurface& Rubber,FSurface& Scuff)
    {
        const shsim::VehicleSetup Car;
        for(int32 Place=1;Place<=20;++Place) for(double Side:{-1.,1.})
        {
            const double S=shsim::RaceControl::gridStation(Place)-Car.rearArm;
            const double D=shsim::RaceControl::gridLane(Place)+Side*.5*Car.contactTrack(false);
            const double End=S+1.21+.11*((Place*7)%6);
            const double Drift=.062*FMath::Sin(Place*5.6);
            const auto Start=Circuit.at(S-.44), Mid=Circuit.at(S+.32), Tip=Circuit.at(End);
            for(double Edge:{-1.,1.})
            {
                const double L=D+Edge*.014,R=D+Edge*.178;
                Scuff.Quad(OnGrid(Start,L,.001),OnGrid(Start,R,.001),OnGrid(Mid,R,.001),OnGrid(Mid,L,.001),FVector::UpVector);
                Rubber.Quad(OnGrid(Mid,L,.001),OnGrid(Mid,R,.001),OnGrid(Tip,D+Drift+Edge*.091,.001),
                    OnGrid(Tip,D+Drift+Edge*.008,.001),FVector::UpVector);
            }
        }
    }

    // Independent cast rims and two rows of slots. Each grate replaces the
    // former strip rather than layering two gratings at the same location.
    void Drain(const shsim::Circuit& Circuit,FSurface& Frame,FSurface& Gap,double S,double D)
    {
        Stripe(Circuit,Frame,S,S+1.,D-.18,D+.18,.006);
        for(int32 K=0;K<9;++K)
        {
            const double L=S+.043+.106*K;
            for(double Side:{-1.,1.})
                Stripe(Circuit,Gap,L,L+.066,D+Side*.018,D+Side*.148,.011);
        }
        for(double X:{.021,.979})for(double Side:{-1.,1.})
            Stripe(Circuit,Gap,S+X-.011,S+X+.011,D+Side*.128,D+Side*.154,.011);
    }

    // Ordinary shoulder drains alternate sides. Skip both ends of a raised
    // kerb, the pit route and the pit limiter stripes. Use one iterator for
    // the separate steel surrounds and the slots in the scuff batch.
    template<typename Emit>
    void ForGrates(Emit Draw)
    {
        for(int32 Side:{-1,1})for(int32 Index=0;Index<146;++Index)
        {
            const double S=Index*37.+(Side<0?11.:28.);
            if(Side>0 && (shsim::pitPavement(S) || shsim::pitPavement(S+1.)))continue;
            if(shsim::kerbZone(S-2.,Side)>.0 || shsim::kerbZone(S+3.,Side)>.0)continue;
            const double D=Side*(shsim::surfaceAt(S,0.).halfWidth+.68);
            Draw(S,D);
        }
    }

    void Surrounds(const shsim::Circuit& Circuit,FSurface& Rail)
    {
        ForGrates([&](double S,double D)
        {
            for(double Side:{-1.,1.})
                Stripe(Circuit,Rail,S,S+1.,D+Side*.18,D+Side*.221,.006);
            for(double End:{S-.035,S+1.})
                Stripe(Circuit,Rail,End,End+.035,D-.221,D+.221,.006);
        });
    }

    // These advance markers are tied to Drive::drsZone in the regression
    // suite. A line at each board ties the sign to an exact track station.
    constexpr double WingStarts[2]={3710.,5280.};
    void WingBoards(const shsim::Circuit& Circuit,FSurface& White,FSurface& Graphite)
    {
        const FVector Up=FVector::UpVector;
        for(double S:WingStarts)
        {
            const auto P=Circuit.at(S);
            const double Boundary=S>5180.?13.:19.;
            const double Half=shsim::surfaceAt(S).halfWidth-.175;
            Stripe(Circuit,White,S-.073,S+.073,-Half,Half,.011);
            const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Y(-X.Y,X.X,0.);
            const FVector Centre=At(P,-Boundary-.51,5.63);
            Graphite.Box(Centre-Up*2.78,{.088,.09,2.89},P.yaw);
            Graphite.Box(Centre+Up*.63,{.095,1.59,.043},P.yaw);
            Graphite.Box(Centre-Up*.63,{.095,1.59,.043},P.yaw);
            White.Box(Centre-X*.147,{.046,1.53,.614},P.yaw);
            const FVector Face=Centre-X*.203;
            auto Stroke=[&](double A,double B,double C,double D)
            {
                const FVector L=Face+Y*A+Up*B,R=Face+Y*C+Up*D;
                const FVector W=FVector::CrossProduct(X,R-L).GetSafeNormal()*.071;
                Graphite.Quad(L-W,R-W,R+W,L+W,-X);
            };
            // Block lettering with separated joints. Read from a car heading +X.
            Stroke(-1.19,-.47,-1.19,.47);
            Stroke(-1.118,.399,-.713,.399);
            Stroke(-.653,.381,-.52,.225);
            Stroke(-.513,.172,-.513,-.172);
            Stroke(-.52,-.225,-.653,-.381);
            Stroke(-.713,-.399,-1.118,-.399);
            Stroke(-.32,-.47,-.32,.47);
            Stroke(-.248,.399,.325,.399);
            Stroke(.254,.327,.254,.031);
            Stroke(.325,-.043,-.248,-.043);
            Stroke(.054,-.17,.316,-.463);
            Stroke(.55,.399,1.225,.399);
            Stroke(.621,.327,.621,.073);
            Stroke(.55,0.,1.225,0.);
            Stroke(1.154,-.073,1.154,-.327);
            Stroke(1.225,-.399,.55,-.399);
        }
    }

    // The clamp is behind the impact face. Folded feet and a boxed diagonal
    // attach the angled cantilever to the post and the two live cable runs.
    void Bracket(FSurface& Rail,FSurface& Graphite,const FVector& Foot,const FVector& Tip,
                 const FVector& Lip,const FVector& Inward,const FVector& Along)
    {
        const FVector Z=FVector::UpVector;
        const FVector U=Along*.132, V=Inward*.115, W=Z*.058;
        const FVector Root=Foot+W;
        Rail.Quad(Root-U-V,Root+U-V,Root+U+V,Root-U+V,Z);
        Graphite.Quad(Root-U+V-W,Root+U+V-W,Root+U+V,Root-U+V,Inward);
        for(double Side:{-1.,1.})
        {
            const FVector Bolt=Root+U*(.71*Side)+Z*.007, H=Along*.019;
            Graphite.Quad(Bolt-H-V*.21,Bolt+H-V*.21,Bolt+H+V*.21,Bolt-H+V*.21,Z);
            const FVector C=Along*(Side*.05);
            Rail.Quad(Tip+C-Z*.291,Lip+C-Inward*.096,Lip+C-Inward*.174,
                      Tip+C-Z*.173,Along*Side);
        }
        Rail.Quad(Tip-Along*.05-Z*.291,Tip+Along*.05-Z*.291,
            Lip+Along*.05-Inward*.096,Lip-Along*.05-Inward*.096,Inward-Z*.43);
        for(double Height:{.512,1.83})
        {
            const FVector P=Foot+Z*Height+Inward*.078;
            Graphite.Quad(P-U-W,P+U-W,P+U+W,P-U+W,Inward);
            Rail.Quad(P-U*.27-W*.58+Inward*.008,P+U*.27-W*.58+Inward*.008,
                      P+U*.27+W*.58+Inward*.008,P-U*.27+W*.58+Inward*.008,Inward);
        }
    }

    // Surface marks at the two edges of the retaining wall. All vertices lie
    // behind its existing rub strip and never extend the car collision hull.
    void Divider(FSurface& Rail,FSurface& Graphite,const FVector& Centre,const FVector& Along,
                 const FVector& Across)
    {
        const FVector Z=FVector::UpVector;
        for(double Side:{-1.,1.})
        {
            const FVector N=Across*Side, A=Centre+N*.337;
            auto Panel=[&](double L,double R,double Base,double Top)
            {
                Rail.Quad(A+Along*L+Z*Base,A+Along*R+Z*Base,
                          A+Along*R+Z*Top,A+Along*L+Z*Top,N);
            };
            Panel(-4.96,4.96,.051,.106);
            for(double X:{-2.54,2.54})
            {
                Panel(X-.031,X+.031,.108,.63);
                for(double B:{-.172,.172})
                {
                    const FVector Pin=A+Along*(X+B)+Z*.463+N*.002;
                    const FVector U=Along*.036,V=Z*.036;
                    Graphite.Quad(Pin-U-V,Pin+U-V,Pin+U+V,Pin-U+V,N);
                }
            }
        }
    }

    void PitDrain(const shsim::Circuit& Circuit,FSurface& Rail,FSurface& Scuff,FSurface& Apron)
    {
        // A narrow drainage channel along the outside of the divider, plus
        // access covers every service bay. It never crosses the live lane.
        for(int32 Bay=0;Bay<26;++Bay)
        {
            const double S=-222.+13.*Bay;
            Drain(Circuit,Rail,Scuff,S,9.48);
            Stripe(Circuit,Scuff,S+1.,S+13.,9.425,9.535,.006);
            Stripe(Circuit,Rail,S+1.,S+13.,9.535,9.584,.006);
            Stripe(Circuit,Rail,S+1.,S+13.,9.376,9.425,.006);
            for(double X:{2.,8.5})
                Stripe(Circuit,Apron,S+X,S+X+.039,11.04,13.81,.006);
        }
    }
}
