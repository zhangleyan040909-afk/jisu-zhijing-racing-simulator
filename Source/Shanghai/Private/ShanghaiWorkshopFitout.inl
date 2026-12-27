// Inside a raised, non-player pit module. Dashboard graphics here are
// static details on equipment, never a source of driving telemetry.
{
    // Cabinet geometry uses the door centre as its datum. Box ends facing
    // the rear wall and hidden bottom faces are omitted on fixed equipment.
    auto Unit=[&](FSurface& M,double L,double D,double Bottom,double W,double Span,double H){
        const double C=U+L;
        Front(M,C,D,Bottom+H*.5,W,H*.5);
        Shelf(M,C,D,Bottom+H,W,Span,Z);
        for(double S:{-1.,1.}){
            const FVector A=Pt(C+S*W,D,Bottom),B=A+Y*Span;
            M.Quad(A,B,B+Z*H,A+Z*H,X*S);
        }
    };
    auto SidePlate=[&](FSurface& M,double S,double Setback,double D,double H,double R,double HalfH){
        const FVector C=Pt(U+S*(2.49-Setback),D,H),W=Y*R,V=Z*HalfH;
        M.Quad(C-W-V,C+W-V,C+W+V,C-W+V,-X*S);
    };
    FSurface& Accent=Bay%3==0 ? Pearl : Cherry;
    for(double S:{-1.,1.}){
        // Side service wall. A satin panel floats in the dark recess with
        // a lower removable kick plate and narrow equipment wiring raceway.
        for(int32 I=0;I<3;++I) {
            const double D=20.469+I*.947;
            SidePlate(Aluminium,S,.024,D,1.997,.466,1.601);
            SidePlate(Navy,S,.039,D,1.156,.464,.591);
            SidePlate(Accent,S,.044,D,1.812,.466,.055);
            SidePlate(Pearl,S,.046,D,3.26,.466,.045);
            SidePlate(Aluminium,S,.059,D,1.341,.283,.081);
            for(int32 J=-2;J<=2;++J)
                SidePlate(Navy,S,.076,D+.108*J,1.341,.031,.047);
        }
        // Cable feed and two hanging pneumatic lines on the side stanchions.
        const double Mast=S*2.36;
        Unit(Navy,Mast,20.905,.148,.065,.166,3.599);
        Unit(Aluminium,Mast,20.886,.152,.031,.055,3.548);
        for(int32 J=0;J<2;++J){
            const double CX=U+S*(2.239-.061*J), Width=.063+.057*J;
            const double D=21.141+J*.286;
            const double H=1.317+J*.141;
            const FVector C=Pt(CX,D,H);
            FSurface& Hose=J==0 ? Navy:Amber;
            for(int32 I=0;I<10;++I){
                auto Bend=[&](int32 K){
                    const double T=K*.3141592653589793;
                    return Y*(Width*FMath::Cos(T))-Z*(Width*FMath::Sin(T));
                };
                const FVector A=Bend(I),B=Bend(I+1);
                Hose.Quad(C+A,C+B,C+B*.73,C+A*.73,-X*S);
            }
            for(double K:{-1.,1.})
                SidePlate(Hose,S,2.49-(CX-U)*S,D+K*Width*.865,(H+3.335)*.5,
                    Width*.135,(3.335-H)*.5);
            Unit(Navy,(CX-U),D-.173,3.29,.101,.346,.092);
        }
        // Two return edges and the shade across the top keep the monitor
        // legible from an oblique angle down the pit lane.
        const double V=S*1.64;
        Unit(Navy,V,23.435,1.902,.735,.156,.815);
        Front(Crystal,U+V,23.413,2.306,.68,.354);
        Front(Accent,U+V,23.39,2.592,.663,.035);
        for(int32 J=0;J<4;++J){
            const double H=2.458-J*.124;
            Front(Aluminium,U+V-.473,23.39,H,.126,.017);
            Front(Navy,U+V+.167,23.391,H,.44,.028);
            const double L=.085+.04*((Bay+J*7+(S>0.?3:0))%8);
            Front(J==1?Amber:Pearl,U+V-.271+L,23.37,H,L,.022);
        }
        // A recessed pull on each drawer, removable ID tags and catches.
        for(int32 I=0;I<4;++I) {
            const double H=.315+.257*I;
            Front(Pearl,U+V-.485,22.842,H+.074,.103,.03);
            Front(I%2?Accent:Amber,U+V+.643,22.842,H+.074,.035,.031);
        }
    }
    // Narrow tyre rack parked outside the swept path at the back of
    // the room. Two horizontal slicks carry raised tread shoulders, a
    // hollow centre and a thin compound stripe around the upper sidewall.
    const double Rack=Bay%4==0 ? 1.38 : -1.38;
    Unit(Navy,Rack,21.489,.205,.499,1.001,.082);
    for(double Side:{-1.,1.}){
        Unit(Aluminium,Rack+Side*.431,21.506,.151,.042,.925,.082);
        Unit(Pearl,Rack+Side*.443,22.392,.285,.034,.065,.942);
    }
    Unit(Pearl,Rack,22.392,1.22,.477,.065,.067);
    for(int32 Wheel=0;Wheel<2;++Wheel){
        const FVector C=Pt(U+Rack,21.988,.293+Wheel*.346);
        for(int32 I=0;I<16;++I){
            auto Radial=[&](int32 K){
                const double T=K*.392699081698724;
                return X*FMath::Cos(T)+Y*FMath::Sin(T);
            };
            const FVector A=Radial(I),B=Radial(I+1);
            auto Hoop=[&](FSurface& M,double R0,double H0,double R1,double H1,FVector N){
                M.Quad(C+A*R0+Z*H0,C+B*R0+Z*H0,C+B*R1+Z*H1,C+A*R1+Z*H1,N);
            };
            Hoop(Navy,.353,0.,.37,.045,A+B-Z);
            Hoop(Navy,.37,.045,.37,.292,A+B);
            Hoop(Navy,.37,.292,.346,.326,A+B+Z);
            Hoop(Bay%4?Amber:Cherry,.346,.326,.332,.337,A+B+Z);
            Hoop(Navy,.332,.337,.211,.342,Z);
            Hoop(Navy,.211,.342,.211,.017,-A-B);
        }
    }
    // Aluminium flight case on the bench, opposing latches and recessed
    // handle. Keep everything behind the worktop lip at 22.82 m.
    Unit(Navy,0.,22.972,1.474,.469,.432,.36);
    Unit(Aluminium,0.,22.953,1.811,.477,.473,.063);
    for(double Side:{-1.,1.}){
        Front(Aluminium,U+Side*.432,22.945,1.658,.031,.173);
        Front(Pearl,U+Side*.298,22.933,1.798,.039,.049);
    }
    Front(Aluminium,U,22.93,1.672,.152,.055);
    Front(Navy,U,22.915,1.66,.123,.035);
    for(int32 I=0;I<4;++I){
        const double C=-.527+.349*I;
        Front(Navy,U+C,23.497,2.302,.053,.226);
        Front(I==2?Amber:Pearl,U+C,23.478,2.479,.089,.051);
        Front(I==3?Cherry:Aluminium,U+C,23.464,2.206,.036,.085);
    }
    // Tie each service light into the underside of the shutter box.
    for(double L:{-1.64,0.,1.64}){
        Unit(Navy,L,20.396,3.856,.152,2.778,.066);
        Front(Pearl,U+L,20.383,3.868,.122,.022);
    }
}
