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
        constexpr int32 Letters[][7]={
            {15,16,16,14,1,1,30},{17,17,17,31,17,17,17},
            {14,17,17,31,17,17,17},{17,25,25,21,19,19,17},
            {15,16,16,23,17,17,14},{17,17,17,31,17,17,17},
            {14,17,17,31,17,17,17},{31,4,4,4,4,4,31}
        };
        for(int32 J=0;J<8;++J)
            for(int32 Row=0;Row<7;++Row)
                for(int32 Col=0;Col<5;++Col)
                {
                    const int32 Mask=Letters[J][Row];
                    if(!(Mask&(16>>Col))) continue;
                    const int32 Begin=Col;
                    while(Col<4 && (Mask&(8>>Col))) ++Col;
                    const double X=J*5.14-14.9;
                    const double Z=(3.-Row)*.89;
                    Draw(X+Begin*.846,Z,X+(Col+1)*.846,Z,.45);
                }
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
    }
}
