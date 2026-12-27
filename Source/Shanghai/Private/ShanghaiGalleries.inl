// Independent cladding and steelwork share the structural datums of the
// two galleries. Reuse the pit building draw calls, in the road frame.
namespace ShanghaiGalleries
{
    void Detail(const shsim::Circuit& Circuit,FSurface& Aluminium,FSurface& Navy,
                FSurface& Cherry,FSurface& Pearl,FSurface& Crystal,FSurface& Amber)
    {
        const FVector Z=FVector::UpVector;
        for(double Sign:{-1.,1.})
        {
            const auto P=Circuit.at(-26.+Sign*182.);
            const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Y(-X.Y,X.X,0.);
            const FVector Centre=At(P,0.,0.);
            const FVector Label=Centre+X*(3.6*Sign-18.634)+Z*29.37;
            // Continuous lettering, including the city's 'shang' mark, at the
            // same anchors as the old sign. Edge returns prevent exposed gaps.
            Cherry.Box(Label,{.079,13.98,1.98},P.yaw);
            Trackside::Lettering(Pearl,Label-X*.106+Y*.27,Y,-X,.489);
            for(double S:{-1.,1.})
            {
                Navy.Box(Label+Z*(1.974*S),{.112,14.,.049},P.yaw);
                Aluminium.Box(Label+Y*(13.981*S),{.099,.051,1.96},P.yaw);
            }
            auto Rib=[&](double T,double U,double H)
            {
                const double R=5.6+12.8*FMath::Sqrt(1.001-T*T);
                return Centre+X*(Sign*(3.6-6.4*T*T)+U*R)+Y*(69.*T)+Z*(H+2.6*T*T);
            };
            // Crown joints continue the spindle across the opaque roof.
            // Keep the two pitches distinct to follow the folded aluminium.
            for(int32 I=-27;I<=27;I+=3) {
                const double T=I/34.;
                const FVector Lift=Z*.037, Flange=Y*.092;
                for(double S:{-1.,1.}) {
                    const FVector A=Rib(T,.946*S,35.63)+Lift;
                    const FVector B=Rib(T,.73*S,36.27)+Lift;
                    const FVector C=Rib(T,0.,36.9)+Lift;
                    Navy.Quad(A,B,B+Flange,A+Flange,Z);
                    Navy.Quad(B,C,C+Flange,B+Flange,Z);
                }
            }
            // Flush sunshades cant out over the two bands of glazing. Retain
            // the spindle silhouette and a continuous rolled lower edge.
            for(int32 I=0;I<68;++I)
            {
                const double T0=(I-34)/34., T1=(I-33)/34.;
                // Flush, recessed maintenance run along the soffit. The
                // downturned edges follow the varying cross section between
                // the two banks of lights rather than cutting across them.
                const FVector L0=Rib(T0,0.,25.748),R0=Rib(T1,0.,25.748);
                const FVector Half=X*.617;
                Navy.Quad(L0-Half,R0-Half,R0+Half,L0+Half,-Z);
                for(double S:{-1.,1.})
                {
                    const FVector Out=X*S;
                    const FVector LeftHem=L0+Half*S,RightHem=R0+Half*S;
                    Aluminium.Quad(LeftHem,RightHem,RightHem+Z*.098,LeftHem+Z*.098,Out);
                    const FVector Step=Out*.158-Z*.037;
                    Pearl.Quad(LeftHem,RightHem,RightHem+Step,LeftHem+Step,-Z);
                    // Deep window heads over each two-metre unit. Adjacent
                    // offices share a few lowered roller shades by daylight.
                    const int32 Room=(I/4+int32(Sign+1.)*2+int32(S+1.))%7;
                    const double Drop=Room<3?.32+.263*Room:.182;
                    const FVector TL=Rib(T0,.982*S,34.09),TR=Rib(T1,.982*S,34.09);
                    const FVector Fold=Z*Drop+Out*.067*Drop;
                    (Room==1 ? Aluminium:Navy).Quad(TL,TR,TR-Fold,TL-Fold,Out);
                    const FVector Lip=Out*.268-Z*.084;
                    Aluminium.Quad(TL-Fold,TR-Fold,TR-Fold+Lip,TL-Fold+Lip,-Z);
                    Pearl.Quad(TL-Fold+Lip,TR-Fold+Lip,TR-Fold+Lip+Z*.097,TL-Fold+Lip+Z*.097,Out);
                    const FVector LowerA=Rib(T0,.955*S,29.682),LowerB=Rib(T1,.955*S,29.682);
                    Navy.Quad(LowerA,LowerB,LowerB+Z*.259,LowerA+Z*.259,Out);
                    if(I%2==0) {
                        const FVector A=Rib(T0,.976*S,31.633),B=TL+Out*.459;
                        Aluminium.Quad(A,B,B-Out*.463,A-Out*.139,-Y);
                        Pearl.Quad(A,B,B+Y*.093,A+Y*.093,Out);
                    }
                    // A continuous folded sill wraps the bridge nose. It is
                    // split under the city mark, keeping the red fascia clear.
                    if(S>0. || I<27 || I>=41) {
                        const FVector L=Rib(T0,.94*S,29.05),R=Rib(T1,.94*S,29.05);
                        const FVector Sill=Out*.73-Z*.071, Edge=Z*.248;
                        Navy.Quad(L,R,R+Sill,L+Sill,-Z);
                        Pearl.Quad(L+Sill,R+Sill,R+Sill+Edge,L+Sill+Edge,Out);
                        Aluminium.Quad(L+Sill+Edge,R+Sill+Edge,R+Edge,L+Edge,Z);
                    }
                    // Triangulated spandrels and sloping glass fins anchor the
                    // opening to the changing curvature at both ends.
                    if(I%2==0) {
                        const FVector A=Rib(T0,.974*S,31.65),B=Rib(T1,.98*S,34.12);
                        const FVector Offset=Out*.324;
                        Aluminium.Quad(A,B,B+Offset,A+Offset,Y);
                        Pearl.Quad(A+Offset,B+Offset,B+Offset+Y*.106,A+Offset+Y*.106,Out);
                    }
                    for(double H:{31.56,34.43})
                    {
                        const double D=H<32.?.975:.993;
                        const FVector A=Rib(T0,D*S,H),B=Rib(T1,D*S,H);
                        const FVector U=Out*.451-Z*.055;
                        Aluminium.Quad(A,B,B+U,A+U,-Z);
                        Pearl.Quad(A+U,B+U,B+U+Z*.129,A+U+Z*.129,Out);
                    }
                    const FVector A=Rib(T0,.73*S,26.961),B=Rib(T1,.73*S,26.961);
                    Navy.Quad(A,B,B+Out*.13,A+Out*.13,-Z);
                    if(I%3==1)
                    {
                        const FVector C=Rib(T0,.292*S,25.894);
                        Navy.Box(C,{.54,.46,.116},P.yaw);
                        const FVector Lens=C-Z*.144, U=X*.464, V=Y*.385;
                        Pearl.Quad(Lens-U-V,Lens+U-V,Lens+U+V,Lens-U+V,-Z);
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
                        // The upper drum has a parapet with a stepped lip.
                        Rim(Navy,15.67,39.45,15.67,39.84,U+V);
                        Rim(Aluminium,15.67,39.84,15.36,39.84,Z);
                        Rim(Aluminium,15.36,39.84,15.36,39.47,-U-V);
                        if(K%3==0)
                            VenueBrace(Navy,Core+U*10.55+Z*17.,Core+U*15.04+Z*22.09,.19);

                        // Floating eaves project beyond the splayed glass.
                        // Keep a clear quadrant where the bridge enters.
                        if(K<16 || K>=32) {
                            for(double H:{30.,34.,38.}) {
                                Rim(Navy,15.,H,15.87,H-.115,-Z);
                                Rim(Pearl,15.87,H-.115,15.87,H+.136,U+V);
                                Rim(Aluminium,15.87,H+.136,15.,H+.22,Z);
                            }
                            Rim(Navy,14.19,27.36,16.52,27.61,-Z);
                            Rim(Pearl,16.52,27.61,16.4,27.94,U+V);
                            Rim(Aluminium,16.4,27.94,15.,28.39,Z);
                            if(K%2==0)
                                VenueBrace(Pearl,Core+U*15.72+Z*27.85,Core+U*15.19+Z*30.,.085);
                        }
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
                        Rim(Amber,8.43,38.48,8.91,38.79,U+V);
                        Rim(Cherry,8.91,38.79,8.91,39.65,U+V);
                        Rim(Amber,8.91,39.65,8.33,40.08,U+V);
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
