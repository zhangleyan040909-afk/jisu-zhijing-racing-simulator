// Part of ShanghaiMesh. Static objects reuse the venue's material batches.
// Stations and setbacks describe a visual study, not a surveyed asset plan.
namespace Trackside
{
    // Single-sided raised lettering and a compact '上' mark. Draw each
    // stroke as a bevel-free strip rather than constructing separate actors.
    void Lettering(FSurface& Ink,FVector Origin,FVector Right,FVector Front,double Unit)
    {
        const FVector Up=FVector::UpVector*Unit;
        auto Draw=[&](double X,double Z,double U,double V,double Radius)
        {
            const FVector A=Origin+Right*(X*Unit)+Up*Z, B=Origin+Right*(U*Unit)+Up*V;
            const FVector W=FVector::CrossProduct(Front,B-A).GetSafeNormal()*(Radius*Unit);
            Ink.Quad(A-W,A+W,B+W,B-W,Front);
        };
        Draw(-24.,-3.,-17.,-3.,.51);
        Draw(-20.9,-3.,-20.9,3.5,.56);
        Draw(-20.9,.67,-17.9,.67,.5);
        // Continuous, slanted signwriter's strokes instead of pixel glyphs.
        auto Stroke=[&](double Letter,double A,double B,double C,double D)
        {
            const double X=Letter*5.21-14.74;
            Draw(X+A+.105*B,B,X+C+.105*D,D,.446);
        };
        Stroke(0,.11,-2.63,3.67,-2.63);
        Stroke(0,3.48,-2.75,3.48,-.31);
        Stroke(0,3.72,-.55,.09,.55);
        Stroke(0,.35,.31,.35,2.74);
        Stroke(0,.17,2.62,3.78,2.62);
        for(double H:{1.,5.})
        {
            Stroke(H,.18,-3.06,.18,3.06);
            Stroke(H,3.74,-3.06,3.74,3.06);
            Stroke(H,.18,.17,3.74,.17);
        }
        for(double A:{2.,6.})
        {
            Stroke(A,-.14,-3.,1.63,3.);
            Stroke(A,4.01,-3.,2.24,3.);
            Stroke(A,.63,-1.12,3.22,-1.12);
        }
        Stroke(3,.16,-3.06,.16,3.06);
        Stroke(3,.26,2.89,3.83,-2.89);
        Stroke(3,3.87,-3.06,3.87,3.06);
        Stroke(4,-.06,2.62,3.94,2.62);
        Stroke(4,.22,-2.83,.22,2.83);
        Stroke(4,-.06,-2.62,4.06,-2.62);
        Stroke(4,3.65,-2.8,3.65,.25);
        Stroke(4,1.9,.15,4.09,.15);
        Stroke(7,.35,2.62,3.6,2.62);
        Stroke(7,2.,2.66,2.,-2.66);
        Stroke(7,.35,-2.62,3.6,-2.62);
    }

    // Brake-zone event gantries. Feet clear the collision barriers by over
    // two metres. Both decks have braced open backs seen in the mirrors.
    void Truss(const shsim::Circuit& Circuit,double S,FSurface& Steel,FSurface& Skin,
               FSurface& Pearl,FSurface& Accent,FSurface& Lamp)
    {
        const auto Axis=Circuit.at(S);
        const FVector Center=At(Axis,0.,9.61);
        const FVector X(FMath::Cos(Axis.yaw),FMath::Sin(Axis.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        auto P=[&](double Along,double Across,double H)
        {
            return Center+X*Along+Y*Across+Z*H;
        };
        for(double Side:{-1.,1.})
        {
            const double D=Side*22.6;
            Steel.Box(P(0.,D,-7.08),{.91,.99,9.28},Axis.yaw);
            Skin.Box(P(0.,D,-4.47),{1.03,1.09,4.89},Axis.yaw);
            Accent.Box(P(0.,D,-2.02),{1.053,1.11,.105},Axis.yaw);
            for(int32 L=0;L<7;++L)
                Steel.Box(P(0.,D,-8.6+L*.891),{1.05,1.111,.034},Axis.yaw);
            VenueBrace(Steel,P(.68,D,-3.24),P(.68,Side*18.9,-1.47),.16);
            VenueBrace(Pearl,P(-.68,D,-3.24),P(-.68,Side*18.9,-1.47),.11);
            for(double H:{-1.57,1.57})
                Steel.Box(P(.89*Side,0.,H),{.127,23.72,.145},Axis.yaw);
            for(int32 J=0;J<8;++J)
            {
                const double D0=(7.3+J*1.845)*Side;
                const FVector Edge=P(-1.087,D0,0.);
                const FVector V=Y*(Side*.92), R=Y*(Side*.62);
                (J==1 || J==4 ? Pearl : Accent).Quad(Edge-Z*1.35,Edge+R-Z*1.35,
                    Edge+R+V+Z*1.35,Edge+V+Z*1.35,-X);
            }
        }
        Skin.Box(Center-X*.972,{.092,23.71,1.5},Axis.yaw);
        Accent.Box(Center-X*1.063-Z*1.47,{.031,23.69,.074},Axis.yaw);
        Lettering(Pearl,Center-X*1.114,Y,-X,.263);
        for(int32 K=0;K<26;++K)
        {
            const double D=-22.62+K*1.74;
            const double H=K%2 ? 1.48 : -1.48;
            VenueBrace(Steel,P(.86,D,H),P(.86,D+1.74,-H),.083);
            VenueBrace(Steel,P(.86,D,H),P(-.86,D,H),.067);
            if(K%4==1)
            {
                Steel.Box(P(.17,D,-1.58),{.49,.51,.15},Axis.yaw);
                Lamp.Box(P(.17,D,-1.764),{.43,.47,.048},Axis.yaw);
            }
        }
    }

    // Marshal shelters stand outside the fence. Their floor extends to a
    // service plinth, leaving a clear view past the wire and brake markers.
    void Post(const shsim::Circuit& Circuit,double S,int32 Side,FSurface& Steel,
              FSurface& Pearl,FSurface& Orange,FSurface& Glass,FSurface& Skin)
    {
        const auto Axis=Circuit.at(S);
        const FVector X(FMath::Cos(Axis.yaw),FMath::Sin(Axis.yaw),0.);
        const FVector Y(-X.Y*Side,X.X*Side,0.), Z=FVector::UpVector;
        const FVector Origin=At(Axis,Side*22.72,0.);
        auto Box=[&](FSurface& Layer,double T,double D,double H,double L,double W,double R)
        {
            Layer.Box(Origin+X*T+Y*D+Z*H,{L,W,R},Axis.yaw);
        };
        Box(Steel,0.,.2,-2.84,2.24,1.56,4.64);
        Box(Pearl,0.,.2,1.83,2.32,1.69,.092);
        Box(Orange,0.,.2,4.67,2.47,1.79,.106);
        Box(Pearl,0.,.2,4.49,2.43,1.73,.078);
        Box(Glass,0.,1.42,3.18,2.14,.12,1.32);
        for(double Sign:{-1.,1.})
        {
            Box(Steel,Sign*2.16,-1.28,3.19,.082,.084,1.31);
            Box(Pearl,Sign*2.16,.1,2.44,.093,1.43,.48);
            Box(Steel,0.,-1.28,2.61+Sign*.29,2.16,.048,.061);
        }
        for(int32 I=0;I<3;++I)
        {
            const double T=I*1.29-1.23;
            Box(Orange,T,-.34,2.74,.221,.148,.27);
            Box(Pearl,T,-.34,2.77,.229,.16,.042);
            Box(Orange,T,-.34,3.2,.237,.146,.202);
            Box(Skin,T,-.36,3.523,.107,.111,.122);
            Box(Pearl,T,-.39,3.66,.149,.168,.086);
            for(double SideArm:{-1.,1.})
            {
                Box(Steel,T+SideArm*.126,-.34,2.19,.101,.124,.29);
                const FVector Shoulder=Origin+X*(T+SideArm*.223)-Y*.34+Z*3.32;
                VenueBrace(Orange,Shoulder,Shoulder-Y*.43-Z*.31,.076);
            }
        }
        Box(Steel,1.55,.66,5.7,.042,.042,1.07);
        Box(Orange,1.55,.66,6.76,.084,.084,.135);
    }

    // Low buildings on the service roads. Recesses, louvres and parapets give
    // the skyline a mid-distance layer behind the lower shelterbelts.
    void Infield(const shsim::Circuit& Circuit,FSurface& Navy,FSurface& Pearl,
                 FSurface& Cherry,FSurface& Aluminium,FSurface& Crystal)
    {
        const FVector Z=FVector::UpVector;
        struct FBlock { double S,D; int32 Storeys; };
        constexpr FBlock Halls[]={
            {-10.,111.,4},{57.,115.,3},{-126.,112.,4},{225.,107.,2},
            {380.,-113.,3},{574.,-152.,4},{674.,-115.,4},{894.,-132.,3},
            {1100.,122.,5},{1455.,-128.,3},{1654.,-161.,4},{1900.,-146.,3},
            {2160.,-131.,4},{2550.,-127.,2},{3076.,123.,5},{3150.,154.,4},
            {3264.,-152.,5},{3340.,-136.,3},{3411.,-149.,4},{3520.,-112.,2},
            {3945.,-124.,3},{4100.,-130.,5},{4543.,-134.,3},{4746.,-145.,4}
        };
        for(const FBlock& Hall:Halls)
        {
            const auto P=Circuit.at(Hall.S);
            const FVector Base=At(P,Hall.D,0.);
            if(FMath::Abs(Circuit.project(Base.X,Base.Y).offset)<93.)continue;
            const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Front=FVector(-X.Y,X.X,0.)*(Hall.D>0.?-1.:1.);
            const double Height=Hall.Storeys*4.14;
            const double Width=15.4+Hall.Storeys;
            Aluminium.Box(Base+Z*(Height*.5-4.),{Width,9.1,Height*.5+4.},P.yaw);
            Navy.Box(Base+Z*Height,{Width+.69,9.76,.35},P.yaw);
            Pearl.Box(Base+Z*(Height+.41),{Width+.86,9.99,.12},P.yaw);
            Navy.Box(Base+Z*(Height+1.84)-X*4.,{5.22,3.32,1.43},P.yaw);
            for(double H:{1.11,1.63,2.15,2.67})
                Aluminium.Box(Base+Z*(Height+H)-X*4.,{5.37,3.42,.058},P.yaw);
            for(int32 Floor=0;Floor<Hall.Storeys;++Floor)
            {
                const FVector L=Base+Front*9.2-X*(Width-.78)+Z*(1.03+4.14*Floor);
                const FVector R=L+X*(Width*2.-1.56);
                Crystal.Quad(L,R,R+Z*2.83,L+Z*2.83,Front);
                // The hospitality terrace looks onto the return facade. Break
                // the long blank wall into bays with recessed blinds and fins.
                if(Hall.D>0. && Hall.S<230.)
                {
                    const FVector Back=L-Front*18.4;
                    for(int32 Span=0;Span<8;++Span)
                    {
                        const FVector A=Back+X*((Width-.78)*Span*.25);
                        const FVector B=A+X*((Width-.78)*.25-.31);
                        const double Rise=((Floor*7+Span*3)%8)*.18;
                        Crystal.Quad(A,B,B+Z*2.76,A+Z*2.76,-Front);
                        const FVector Edge=A-Front*.046+Z*2.76;
                        Pearl.Quad(Edge,Edge+B-A,Edge+B-A-Z*(.17+Rise),Edge-Z*(.17+Rise),-Front);
                        VenueBrace(Navy,A-X*.13-Front*.1-Z*.42,A-X*.13-Front*.1+Z*3.52,.074);
                    }
                    Pearl.Box(Back+X*(Width-.78)+Z*2.94-Front*.36,{Width+.08,.52,.112},P.yaw);
                }
                Pearl.Box((L+R)*.5+Z*2.84+Front*.29,{Width,.42,.107},P.yaw);
            }
            for(int32 K=0;K<=9;++K)
            {
                const FVector V=Base+Front*9.43+X*((K/4.5-1.)*(Width-.69));
                const double Size=K%3==0?.35:.081;
                (K%3==0 ? Pearl : Navy).Quad(V-X*Size,V+X*Size,V+X*Size+Z*Height,V-X*Size+Z*Height,Front);
            }
            for(double Sign:{-1.,1.})
            {
                const FVector Facade=Base+X*(Sign*(Width+.15));
                Crystal.Box(Facade+Z*(Height*.5),{.21,5.64,Height*.47},P.yaw);
                Cherry.Box(Facade+Z*(Height-.53),{.28,8.42,.29},P.yaw);
                for(double D:{-4.,-2.,0.,2.,4.})
                    Pearl.Box(Facade+Front*D+Z*(Height*.5),{.29,.108,Height*.49},P.yaw);
            }
        }
        // TV observation scaffolds positioned just outside the safety fence.
        for(double S:{411.,732.,1260.,1535.,1998.,2410.,2820.,3112.,3398.,4082.,4719.,5085.})
        {
            const double D=S==3112. || S==2410. || S==1260. ? 24.64 : -24.64;
            const auto P=Circuit.at(S);
            const FVector Root=At(P,D,0.);
            if(FMath::Abs(Circuit.project(Root.X,Root.Y).offset)<24.)continue;
            const FVector Along(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Out(-Along.Y,Along.X,0.);
            const FVector Deck=Root+Z*6.41;
            Navy.Box(Deck,{1.65,1.62,.14},P.yaw);
            for(double Side:{-1.,1.})
            {
                for(double End:{-1.,1.})
                    VenueBrace(Aluminium,Root+Along*End+Out*Side-Z*7.23,Deck+Along*End+Out*Side+Z*2.63,.074);
                VenueBrace(Aluminium,Root+Along+Out*Side,Deck-Along+Out*Side,.048);
                VenueBrace(Aluminium,Root-Along+Out*Side,Deck+Along+Out*Side,.048);
                Cherry.Box(Deck+Out*Side*1.19+Z*.59,{1.27,.042,.46},P.yaw);
                Aluminium.Box(Deck+Out*Side*1.19+Z*1.14,{1.27,.049,.043},P.yaw);
            }
            Pearl.Box(Deck+Z*2.65,{1.72,1.66,.104},P.yaw);
            Navy.Box(Deck+Z*1.51,{.62,.27,.26},P.yaw);
            Crystal.Box(Deck+Z*1.51-Along*.73,{.16,.219,.182},P.yaw);
            for(double Side:{-1.,1.})VenueBrace(Navy,Deck+Out*Side*.51,Deck+Z*1.34,.067);
        }
    }

    void Facilities(const shsim::Circuit& Circuit,FSurface& Navy,FSurface& Pearl,
                    FSurface& Cherry,FSurface& Jade,FSurface& Ochre,FSurface& Aluminium,
                    FSurface& Amber,FSurface& Crystal)
    {
        Truss(Circuit,322.,Navy,Cherry,Pearl,Aluminium,Amber);
        Truss(Circuit,4377.,Navy,Crystal,Pearl,Jade,Amber);
        Truss(Circuit,2930.,Navy,Crystal,Pearl,Cherry,Amber);
        for(double S:{396.,639.,987.,1538.,2082.,2631.,3442.,4040.,4577.,4764.})
            Post(Circuit,S,S==987. || S==2631. ? 1 : -1,Navy,Pearl,Amber,Crystal,Ochre);
        Post(Circuit,3062.,1,Navy,Pearl,Amber,Crystal,Ochre);
        Infield(Circuit,Navy,Pearl,Cherry,Aluminium,Crystal);
    }
}
