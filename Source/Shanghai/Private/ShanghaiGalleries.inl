// Independent cladding and steelwork share the structural datums of the
// two galleries. Reuse the pit building draw calls, in the road frame.
namespace ShanghaiGalleries
{
    void Detail(const shsim::Circuit& Circuit,FSurface& Aluminium,FSurface& Navy,
                FSurface& Cherry,FSurface& Pearl,FSurface& Crystal,FSurface& /*Amber*/)
    {
        const FVector Z=FVector::UpVector;
        for(double Sign:{-1.,1.})
        {
            const auto P=Circuit.at(-26.+Sign*182.);
            const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Y(-X.Y,X.X,0.);
            const FVector Centre=At(P,0.,0.);
            const GalleryBake::FSpan Span{Centre,X,Y,Sign};
            // Inset enamel cassette over the centre of the glazed band.
            // The returns stop inside the facade even at the outer corners.
            const FVector Label=Centre+X*(3.6*Sign-18.034)+Z*32.628;
            const FVector Edge=Y*12.716, HalfHeight=Z*1.672;
            Cherry.Quad(Label-Edge-HalfHeight,Label+Edge-HalfHeight,
                        Label+Edge+HalfHeight,Label-Edge+HalfHeight,-X);
            Trackside::Lettering(Pearl,Label-X*.069+Y*.036,Y,-X,.447);
            for(double S:{-1.,1.})
            {
                const FVector Corner=Label+Edge*S;
                const FVector Back=Corner+X*1.979+Edge*(.056*S);
                Navy.Quad(Corner-HalfHeight,Back-HalfHeight,Back+HalfHeight,Corner+HalfHeight,Y*S);
                const FVector Root=Label+HalfHeight*S;
                const FVector Return=Root+X*1.979;
                Navy.Quad(Root-Edge,Root+Edge,Return+Edge*1.056,Return-Edge*1.056,Z*S);
                Pearl.Quad(Root-Edge,Root+Edge,Root+Edge+Z*(.064*S),Root-Edge+Z*(.064*S),-X);
            }

            for(int32 I=2;I<GalleryBake::Bays-2;++I)
            {
                // Every trim runs along the baked rings. This keeps the
                // glazing reveal attached as both width and height diminish.
                for(double S:{-1.,1.})
                {
                    const FVector Out=X*S;
                    auto A=[&](int32 K){return Span.Point(I,K,S);};
                    auto B=[&](int32 K){return Span.Point(I+1,K,S);};
                    const FVector Tangent=(B(15)-A(15)).GetSafeNormal();
                    const FVector N=FVector::CrossProduct(Tangent,Z)*S;
                    for(int32 K:{11,15}){
                        const FVector Bottom=A(K)+Out*.054,Top=A(K+1)+Out*.054;
                        const FVector Return=N*(K==11?.201:.288);
                        const FVector Width=Tangent*(I%3==0?.118:.067);
                        Aluminium.Quad(Bottom,Top,Top+Return,Bottom+Return,Tangent);
                        Pearl.Quad(Bottom+Return-Width,Top+Return-Width,
                                   Top+Return+Width,Bottom+Return+Width,N);
                        // Intermediate black silicone joint splits the large
                        // units into human-scale panes on the main elevation.
                        const FVector L=(Bottom+B(K))*.5, H=(Top+B(K+1))*.5;
                        const FVector D=Tangent*.032;
                        Navy.Quad(L-D,H-D,H+D,L+D,N);
                    }
                    const int32 Room=(I/3+int32(Sign+1.)+int32(S+1.)*2)%8;
                    const FVector Left=A(16)+Out*.049,Right=B(16)+Out*.049;
                    const double Drop=Room<3?.31+.11*Room:.092;
                    const FVector L=Left+(A(15)-A(16))*Drop,R=Right+(B(15)-B(16))*Drop;
                    Navy.Quad(Left,Right,R,L,N);
                    Aluminium.Quad(L,R,R+Out*.177,L+Out*.177,-Z);
                    // The central seam, inspection lights and restrained
                    // radial joints read across the soffit from a moving car.
                    const FVector Keel=A(0)-Z*.035,Next=B(0)-Z*.035;
                    const FVector Gap=Out*.52;
                    Navy.Quad(Keel,Next,Next+Gap,Keel+Gap,-Z);
                    Aluminium.Quad(Keel+Gap,Next+Gap,Next+Gap+Z*.09,Keel+Gap+Z*.09,Out);
                    if(I%3==1){
                        for(int32 K=0;K<7;++K){
                            const FVector Start=A(K)-Z*.046,End=A(K+1)-Z*.046;
                            const FVector D=(B(K)-A(K)).GetSafeNormal()*.062;
                            Navy.Quad(Start,End,End+D,Start+D,-Z);
                        }
                        const FVector C=A(2)-Z*.09;
                        const FVector U=X*.523,V=Y*.407;
                        Navy.Quad(C-U-V,C+U-V,C+U+V,C-U+V,-Z);
                        const FVector Puck=C-Z*.04,H=U*.84,W=V*.681;
                        Pearl.Quad(Puck-H-W,Puck+H-W,Puck+H+W,Puck-H+W,-Z);
                        for(int32 K=20;K<25;++K){
                            const FVector Start=A(K)+Z*.043,End=A(K+1)+Z*.043;
                            const FVector D=(B(K)-A(K)).GetSafeNormal()*.058;
                            Navy.Quad(Start,End,End+D,Start+D,Z);
                        }
                    }
                }
            }

            for(double S:{-1.,1.})
            {
                const FVector Core=Centre+Y*(54.*S)-X*Sign*.38;
                if(S>0.) for(double End:{-1.,1.}){
                    // A cantilevered vestibule lands on the existing plinth
                    // between the paired entrance steps. Keep the underside
                    // open and frame the cylindrical curtain wall directly.
                    const FVector Axis=X*End;
                    auto DoorPt=[&](double A,double D,double H){return Core+Y*A+Axis*D+Z*H;};
                    auto DoorPane=[&](FSurface& Mat,double A,double D,double H,double W,double V){
                        const FVector C=DoorPt(A,D,H),Span=Y*W,Height=Z*V;
                        Mat.Quad(C-Span-Height,C+Span-Height,C+Span+Height,C-Span+Height,Axis);
                    };
                    Navy.Box(DoorPt(0.,11.268,3.766),{1.686,3.876,.117},P.yaw);
                    Aluminium.Box(DoorPt(0.,11.367,3.892),{1.619,3.913,.046},P.yaw);
                    DoorPane(Cherry,0.,12.999,3.724,3.826,.133);
                    DoorPane(Navy,0.,11.041,1.987,3.026,1.625);
                    for(int32 J=-2;J<=2;++J){
                        const double U=J*1.171;
                        DoorPane(Crystal,U,11.084,1.926,.536,1.441);
                        DoorPane(Pearl,U,11.119,1.492,.532,.036);
                        DoorPane(Aluminium,U,11.105,.632,.536,.136);
                        DoorPane(Pearl,U,11.125,3.175,.536,.036);
                    }
                    for(double V:{-1.,1.}){
                        const FVector Foot=DoorPt(V*3.437,10.671,.377);
                        VenueBrace(Aluminium,Foot,Foot+Z*3.282,.105);
                        VenueBrace(Pearl,Foot+Z*2.035,Foot+Z*3.292+Axis*1.951,.067);
                        const FVector A=DoorPt(3.008*V,9.922,.48),B=A+Axis*1.134;
                        Navy.Quad(A,B,B+Z*3.173,A+Z*3.173,Y*V);
                        for(int32 J=0;J<=2;++J){
                            const FVector Top=DoorPt((.586+1.17*J)*V,11.145,3.606);
                            VenueBrace(Aluminium,Top,Top-Z*3.148,.045);
                        }
                    }
                }
                auto Radial=[&](int32 K)
                {
                    const double A=K*UE_DOUBLE_PI/24.;
                    return Y*FMath::Cos(A)+X*FMath::Sin(A);
                };
                for(int32 K=0;K<48;++K)
                {
                    const FVector U=Radial(K), V=Radial(K+1);
                    auto Rim=[&](FSurface& Batch,double A,double H,double B,double Level,FVector N)
                    {
                        Batch.Quad(Core+U*A+Z*H,Core+V*A+Z*H,
                                   Core+V*B+Z*Level,Core+U*B+Z*Level,N);
                    };
                    if(S>0.)
                    {
                        // Window blinds grouped into rooms at each floor,
                        // with the upper mullion passing in front of the seam.
                        for(int32 Level=1;Level<=4;++Level){
                            const double H=4.*Level+3.368;
                            const double Drop=((K/4+Level*5)%9)*.144+.077;
                            Rim(Navy,10.631,H-Drop,10.631,H,U+V);
                            Rim(Aluminium,10.759,H-Drop-.074,10.759,H-Drop,U+V);
                        }
                        // Splayed control room glass, continuous sill, projecting
                        // observation deck with an open handrail on its nosing.
                        VenueBrace(Pearl,Core+U*13.48+Z*22.39,Core+U*14.32+Z*27.46,.075);
                        Rim(Aluminium,13.42,22.39,15.24,22.43,Z);
                        Rim(Navy,15.24,22.43,15.24,22.08,U+V);
                        Rim(Aluminium,15.24,22.08,13.09,22.,-Z);
                        VenueBrace(Navy,Core+U*15.14+Z*22.41,Core+U*15.14+Z*23.5,.043);
                        Rim(Aluminium,15.14,23.45,15.14,23.54,U+V);
                        Rim(Crystal,15.12,22.56,15.12,23.12,U+V);
                        // The upper control rooms now flare outwards. Attach
                        // each mullion and blind to the corresponding glass
                        // course of the same lathed model as the shell.
                        if(K<16 || K>=32) {
                            for(int32 J:{5,9,13}) {
                                const auto& Base=GalleryBake::Tower[J];
                                const auto& Top=GalleryBake::Tower[J+1];
                                const FVector A=Core+U*(Base.Radius+.104)+Z*Base.Z;
                                const FVector B=Core+U*(Top.Radius+.104)+Z*Top.Z;
                                const FVector W=(V-U)*.048;
                                (K%3 ? Aluminium:Pearl).Quad(A-W,B-W,B+W,A+W,U);
                                Aluminium.Quad(A,B,B-U*.13,A-U*.13,W);
                                const double F=((K/3+J)%5)*.062+.043;
                                Rim(Navy,Top.Radius+.037,Top.Z,Top.Radius+.037+
                                    F*(Base.Radius-Top.Radius),Top.Z+F*(Base.Z-Top.Z),U+V);
                            }
                            Rim(Navy,14.19,27.36,16.52,27.61,-Z);
                            Rim(Pearl,16.52,27.61,16.4,27.94,U+V);
                            Rim(Aluminium,16.4,27.94,15.,28.39,Z);
                            if(K%2==0)
                                VenueBrace(Pearl,Core+U*15.72+Z*27.85,Core+U*15.19+Z*30.,.085);
                        }
                        if(K%3==0)
                            VenueBrace(Navy,Core+U*10.55+Z*17.,Core+U*15.04+Z*22.09,.19);
                        // A stepped rooftop plant penthouse screens the base
                        // of the broadcast aerials, with a bevelled cap.
                        Rim(Navy,7.41,39.58,7.41,40.49,U+V);
                        for(double H:{39.87,40.15}) Rim(Aluminium,7.49,H,7.49,H+.065,U+V);
                        Rim(Pearl,7.41,40.49,6.83,40.71,U+V+Z);
                        Rim(Aluminium,6.83,40.71,.07,40.71,Z);
                        if(K%4==0)
                            VenueBrace(Aluminium,Core+U*7.52+Z*39.56,Core+U*7.52+Z*40.52,.091);
                        // Horizontal spandrels retain the circular plan at
                        // each floor, with an angled metallic drip edge.
                        for(double H:{4.,8.,12.,16.}) {
                            Rim(Navy,10.74,H-.48,10.74,H-.06,U+V);
                            Rim(Aluminium,10.76,H-.076,10.96,H+.012,-Z);
                            Rim(Pearl,10.96,H+.012,10.96,H+.142,U+V);
                        }
                    }
                    else
                    {
                        // Flutes and a brass-edged head on the red lift shaft.
                        if(K%2==1) VenueBrace(Cherry,Core+U*8.46+Z*.45,Core+U*8.46+Z*25.72,.109);
                        // Recessed vertical glazing between the red flutes
                        // faces the forecourt, away from the stand roof.
                        if(K>=16 && K<32) {
                            for(double H:{5.,11.,17.,23.}) {
                                Rim(Navy,8.42,H-4.49,8.42,H-.07,U+V);
                                if(K%4!=0)Rim(Crystal,8.45,H-4.32,8.45,H-.23,U+V);
                                Rim(Aluminium,8.4,H-.42,8.96,H-.268,-Z);
                                Rim(Cherry,8.96,H-.268,8.48,H,U+V+Z);
                            }
                        }
                    }
                }
            }
        }
        // A swept aluminium visor projects beyond the louvres. Its two
        // ends recede beside the bridge shoulders. Sample both sides of each
        // joint on the same track station to follow the main stand's grade.
        constexpr int32 Panels=54;
        auto Nose=[&](int32 I,double Run,double Level){
            const double T=2.*I/Panels-1.;
            const auto Point=Circuit.at(-201.5+6.5*I);
            const double Overhang=.94+1.58*(1.-T*T);
            return At(Point,-13.4+Run*Overhang,27.47+Level-Run*.246*Overhang);
        };
        for(int32 I=0;I<Panels;++I){
            const FVector A=Nose(I,0.,0.),B=Nose(I+1,0.,0.);
            const FVector Y=FVector::CrossProduct(Z,B-A).GetSafeNormal();
            auto Fold=[&](FSurface& Mat,double T,double H,double U,double V,FVector N){
                Mat.Quad(Nose(I,T,H),Nose(I+1,T,H),Nose(I+1,U,V),Nose(I,U,V),N);
            };
            Fold(Aluminium,0.,.055,.713,.126,Z);
            Fold(Aluminium,.713,.126,.942,.091,Z);
            Fold(Pearl,.942,.091,1.,.035,Z+Y);
            Fold(Aluminium,1.,.035,1.019,-.058,Y);
            Fold(Aluminium,1.019,-.058,1.,-.126,Y-Z);
            Fold(Navy,1.,-.126,.96,-.145,-Z);
            Fold(Cherry,.96,-.145,.906,-.173,-Z);
            Fold(Aluminium,.906,-.173,0.,-.216,-Z);
            const FVector Root=Nose(I,.035,-.242),Tip=Nose(I,.905,-.196);
            const FVector Gap=(B-A).GetSafeNormal()*.047;
            Navy.Quad(Root,Tip,Tip+Gap,Root+Gap,-Z);
            if(I%2==0){
                const FVector Foot=Nose(I,.015,-1.231);
                VenueBrace(Aluminium,Foot,Tip,.069);
            }
        }
        // Vierendeel-like roof trusses at the bay boundaries, keeping clear
        // of the lanterns and the glazed rear clerestory.
        for(int32 Bay=2;Bay<=29;++Bay)
        {
            const auto P=Circuit.at(-227.5+Bay*13.);
            const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Y(-X.Y,X.X,0.);
            auto Soffit=[&](double D){return At(P,-13.4-D,26.33+11.07*D/40.6);};
            auto Beam=[&](int32 K,double Down)
            {
                const double D=.27+K*3.12;
                return Soffit(D)-Z*(.11+Down*(.21+.047*D));
            };
            // A triangular space frame is readable from either end of the
            // straight. The truss splits at its heel, beneath the two
            // balustrades, staying inside the spare edges of a 13 m bay.
            auto Chord=[&](int32 I,double Side) {
                return Beam(I,1.)+X*(Side*(.156+.031*I));
            };
            for(double S:{-1.,1.}) {
                VenueBrace(Pearl,Chord(0,S),Chord(12,S),.103);
                for(int32 I=0;I<12;I+=2) {
                    const FVector A=Chord(I+1,S);
                    VenueBrace(Aluminium,Beam(I,0.),A,.069);
                    VenueBrace(Aluminium,A,Beam(I+2,0.),.069);
                }
            }
            for(int32 I=1;I<=12;I+=2) {
                VenueBrace(Navy,Chord(I,-1.),Chord(I,1.),.064);
                VenueBrace(Aluminium,Chord(I,-1.),Chord(I-1,1.),.059);
            }
            VenueBrace(Navy,Chord(12,-1.),Chord(12,1.),.094);
            if(Bay%3==2)
            {
                const FVector Mast=Beam(0,1.)-Z*.31;
                VenueBrace(Navy,Mast+Z*.31,Mast-Z*1.38,.09);
                for(int32 K=0;K<4;++K)
                {
                    const FVector Box=Mast-Z*(.405*K)-Y*(.041*K*K);
                    Navy.Box(Box,{.49,.29,.177},P.yaw);
                    Crystal.Box(Box+Y*.291,{.428,.023,.129},P.yaw);
                }
            }
        }
    }
}
