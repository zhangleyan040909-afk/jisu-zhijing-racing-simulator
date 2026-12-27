// Bridge adjacent triangular roof trusses in the home straight viewing
// zone. Fit the top chord to the raked leading edge, clear of all skylight
// bores. Adjacent modules use the same station at their shared support.
namespace ShanghaiStandSpan
{
    constexpr int32 First=10, Last=24; // -97.5 to +97.5 metres

    void Build(const shsim::Circuit& Circuit,int32 Bay,FSurface& Navy,FSurface& Pearl,
               FSurface& Metal,FSurface& Glass,FSurface& Red,FSurface& Amber)
    {
        const double S=-221.+13.*Bay;
        const auto P=Circuit.at(S);
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.),Z=FVector::UpVector;
        auto Pt=[&](double U,double D,double H){return At(P,D,H)+X*U;};
        auto Joint=[&](int32 I,bool Upper){
            const double U=-6.5+I*1.625;
            const auto Q=Circuit.at(S+U);
            return At(Q,Upper?-13.99:-14.441,Upper?26.074:24.405);
        };
        const FVector L=Joint(0,false),R=Joint(8,false);
        VenueBrace(Pearl,Joint(0,true),Joint(8,true),.122);
        VenueBrace(Metal,L,R,.104);
        VenueBrace(Navy,L-Z*.213,R-Z*.213,.061);
        // Warren web with a sloping lower brace back to the existing
        // frame. Pier shoes alternate on the field side of the beam.
        for(int32 I=0;I<8;++I)
        {
            const bool Top=(I%2==0);
            VenueBrace(Pearl,Joint(I,Top),Joint(I+1,!Top),.073);
            if(!Top)
            {
                const FVector Node=Joint(I,false);
                Navy.Box(Node,{.225,.138,.164},P.yaw);
                const FVector Tab=Node+Y*.144;
                const FVector H=X*.173,V=Z*.114;
                Metal.Quad(Tab-H-V,Tab+H-V,Tab+H+V,Tab-H+V,Y);
                VenueBrace(Metal,Node-Z*.231,Node+Z*.096,.048);
            }
        }
        auto Hanger=[&](int I) {
            const FVector Lo=Joint(I,false),Hi=Joint(I,true);
            VenueBrace(Metal,Lo,Hi,.097);
            VenueBrace(Pearl,Lo,Hi-Y*2.944+Z*.674,.092);
            Navy.Box(Lo,{.314,.17,.154},P.yaw);
        };
        Hanger(0);
        if(Bay==Last)Hanger(8);

        // Connect the light rails to the lower chord in alternate spans.
        // The broad folded shades aim down, leaving the daylight openings
        // clear. A shaded glass insert sits behind each perimeter trim.
        if(Bay%3==1)
        {
            for(double Sign:{-1.,1.})
            {
                const FVector C=Pt(Sign*2.46,-14.546,23.76);
                VenueBrace(Metal,C+Z*.651,C,.073);
                Navy.Box(C,{1.291,.329,.304},P.yaw);
                const FVector W=X*1.241,V=Y*.126+Z*.249;
                const FVector Rim=C+Y*.468-Z*.083;
                Metal.Quad(Rim-W-V,Rim+W-V,Rim+W+V,Rim-W+V,Y-Z*.5);
                for(int32 K=-2;K<=2;++K)
                {
                    const FVector Face=Rim+X*(K*.481)+Y*.024;
                    const FVector H=X*.212,A=V*.841;
                    Glass.Quad(Face-H-A,Face+H-A,Face+H+A,Face-H+A,Y-Z*.5);
                }
                const FVector Lip=Rim+V;
                Pearl.Quad(Lip-W,Lip+W,Lip+W+Y*.243,Lip-W+Y*.243,-Z);
            }
        }

        // Split the blank concrete edge of the lower terrace into individual
        // inset service doors, drainage slots and aluminium backing panels.
        // Keep the narrow apron between the wall and seating unobstructed.
        auto Front=[&](FSurface& Skin,double U,double D,double H,double W,double V){
            const FVector C=Pt(U,D,H),A=X*W,B=Z*V;
            Skin.Quad(C-A-B,C+A-B,C+A+B,C-A+B,Y);
        };
        for(int32 I=0;I<4;++I)
        {
            const double U=-4.272+I*2.848;
            const bool Door=(I==(Bay*7)%4);
            Front(Navy,U,-15.254,1.433,1.409,.474);
            if(Door)
            {
                for(int32 K=0;K<5;++K)
                {
                    const FVector A=Pt(U-1.22,-15.21,1.096+.154*K),B=A+X*2.44;
                    const FVector Blade=Y*.116-Z*.093;
                    Metal.Quad(A,B,B+Blade,A+Blade,Y+Z);
                }
                Front(Amber,U+.996,-15.084,1.761,.133,.052);
            }
            else
            {
                Front((Bay+I)%5 ? Metal : Glass,U,-15.232,1.431,1.36,.428);
                Front(Navy,U-1.066,-15.214,1.44,.064,.117);
                Front(Pearl,U-1.06,-15.198,1.451,.029,.082);
            }
        }
        // The glass guard is supported by an actual slotted sill. A blade
        // at each section break gives a readable marker from the track.
        Metal.Box(Pt(0.,-15.147,1.956),{5.78,.114,.048},P.yaw);
        const double Edge=-5.99;
        const FVector Post=Pt(Edge,-15.055,1.953);
        VenueBrace(Metal,Post-Z*.928,Post+Z*.635,.067);
        (Bay%3==0 ? Red : Navy).Box(Post+Y*.162,{.257,.163,.471},P.yaw);
        for(int32 K=0;K<1+Bay%3;++K)
            Front(Pearl,Edge,-14.722,1.692+K*.224,.17,.047);
        if(Bay%3==2)
        {
            // Intermittent folded pennants on the facing of the rail.
            // Three creases turn the colour bands toward different normals.
            const double U=Bay%2?-2.7:2.7;
            const double Drop=.796+.077*(Bay%4);
            auto Cloth=[&](int32 K,double T){
                const double a=K/6.;
                return Pt(U-1.827+3.654*a,-14.984+.204*T+.126*T*FMath::Sin(a*15.31+Bay),
                          2.586-T*(Drop+.119*FMath::Sin(a*2.77)));
            };
            for(int32 K=0;K<6;++K)
            {
                constexpr double Stripes[]={0.,.66,.821,1.};
                for(int32 J=0;J<3;++J)
                {
                    const double A=Stripes[J],B=Stripes[J+1];
                    FSurface& Skin=J==1?Pearl:(Bay%2 ? Red : Navy);
                    Skin.Quad(Cloth(K,A),Cloth(K+1,A),Cloth(K+1,B),Cloth(K,B),Y);
                }
            }
        }
    }
}
