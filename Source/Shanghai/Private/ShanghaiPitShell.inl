// Metres in the common 13 m workshop frame. The three player bays are
// completely open. Doors 29, 30 and 31 are full-depth workrooms. Other service
// modules have one or two shutters down with the same framing.
namespace ShanghaiPitShell
{
    constexpr int32 StudioBay=14;
    constexpr bool FullDepth(int32 Bay,double Side)
    {
        return Bay==StudioBay || (Bay==StudioBay+1 && Side<0.);
    }
    bool Raised(int32 Bay,double Side)
    {
        return FullDepth(Bay,Side) || (Bay%2==0 && (Bay%4==0 ? Side<0. : Side>0.));
    }

    // Upper service floor and roof use the common workshop frame,
    // including the three player bays. Place folds relative to the roof
    // datum, not the sloping ground under each point of the overhang.
    void Deck(const shsim::TrackPoint& P,int32 Bay,FSurface& Navy,FSurface& Pearl,
              FSurface& Aluminium,FSurface& Crystal)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        const FVector Origin=At(P,24.4,0.);
        auto Pt=[&](double A,double D,double H){return Origin+X*A+Y*(D-24.4)+Z*H;};
        auto Strip=[&](FSurface& Mat,double D0,double H0,double D1,double H1,FVector N){
            Mat.Quad(Pt(-6.493,D0,H0),Pt(6.493,D0,H0),Pt(6.493,D1,H1),Pt(-6.493,D1,H1),N);
        };
        // Deploy the shaped canopy, canted window band and balcony frames
        // over all 31 bays, including the active garage's upper terrace.
        FSurface* Terrace[]={&Aluminium,&Navy,&Pearl,&Crystal,&Navy,&Pearl};
        StraightBake::Instance(StraightBake::PitTerraceNodes,StraightBake::PitTerraceFaces,Terrace,Pt);
        Strip(Navy,29.96,15.196,30.238,15.196,Z);
        Strip(Aluminium,30.249,15.163,30.249,15.517,Y);
        Strip(Pearl,30.249,15.517,29.92,15.517,Z);
        Strip(Navy,29.92,15.517,29.92,15.16,-Y);
        Strip(Navy,21.93,15.182,23.61,15.182,Z);
        for(double A:{-5.2,-2.6,0.,2.6,5.2}) {
            const FVector L=Pt(A,19.612,15.199),R=Pt(A,29.88,15.199);
            const FVector Up=X*.038+Z*.062;
            Aluminium.Quad(L,R,R+Up,L+Up,-X);
            Aluminium.Quad(L+Up,R+Up,R+X*.076,L+X*.076,X);
            const FVector Path=Pt(A,21.99,15.211),W=X*1.262,D=Y*1.565;
            Aluminium.Quad(Path-W,Path+W,Path+W+D,Path-W+D,Z);
        }
        // Overhead service baffles above the commentary gallery.
        for(double H:{13.541,13.86,14.179}) {
            Strip(Aluminium,21.284,H,20.731,H-.124,-Z);
            Strip(Pearl,20.731,H-.124,20.731,H-.041,-Y);
            Strip(Aluminium,20.731,H-.041,21.284,H+.081,Z);
        }
        // Angled clerestory above the pit timing room breaks the single
        // flat reflection across the facade, with a deep dark head seal.
        Strip(Crystal,17.991,7.302,17.748,7.979,-Y-Z*.31);
        Strip(Navy,17.748,7.979,17.736,8.166,-Y);
        Strip(Aluminium,17.736,8.166,18.314,8.268,Z);
        for(int32 K=-4;K<=4;++K) {
            const FVector L=Pt(K*1.44,17.962,7.279),R=Pt(K*1.44,17.701,8.004);
            const FVector W=X*.029;
            Pearl.Quad(L-W,L+W,R+W,R-W,-Y);
            Aluminium.Quad(L+W,R+W,R+W+Y*.316,L+W+Y*.061,X);
            Aluminium.Quad(L-W,R-W,R-W+Y*.316,L-W+Y*.061,-X);
        }
        if(Bay%4!=1)return;
        // Intake grille, inspection covers and three axial fan cowls per
        // mechanical plant. Each louvre is folded to catch the sky.
        for(int32 I=0;I<6;++I) {
            const FVector L=Pt(-3.21,25.339,15.367+I*.216), R=L+X*6.42;
            const FVector Fold=Y*.149+Z*.093;
            Aluminium.Quad(L,R,R-Fold,L-Fold,Z-Y);
            Pearl.Quad(L-Fold,R-Fold,R-Fold-Z*.042,L-Fold-Z*.042,-Y);
        }
        for(double U:{-2.,0.,2.}) {
            const FVector C=Pt(U,27.,16.843);
            auto Circle=[&](int32 I) {
                const double T=.392699081698724*I;
                return X*FMath::Cos(T)+Y*FMath::Sin(T);
            };
            for(int32 I=0;I<16;++I) {
                const FVector A=Circle(I),B=Circle(I+1);
                Aluminium.Quad(C+A*.891-Z*.198,C+B*.891-Z*.198,C+B*.837,C+A*.837,A+B);
                Navy.Quad(C+A*.837,C+B*.837,C+B*.066,C+A*.066,Z);
                if(I%2==0) {
                    const FVector H=Circle(I+2)*.182+Z*.048;
                    Pearl.Quad(C+A*.094+Z*.034,C+A*.778+Z*.034,
                        C+B*.636+Z*.075,C+H,Z);
                }
            }
        }
    }

    void Build(const shsim::TrackPoint& P,int32 Bay,FSurface& Navy,FSurface& Pearl,
        FSurface& Cherry,FSurface& Aluminium,FSurface& Crystal,FSurface& Amber)
    {
        if(Bay>=8 && Bay<=10)return;
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        const auto Pt=[&](double U,double D,double H){return At(P,D,H)+X*U;};
        const auto Front=[&](FSurface& Mat,double U,double D,double H,double W,double V){
            const FVector A=Pt(U-W,D,H-V),B=A+X*(2.*W);
            Mat.Quad(A,B,B+Z*(2.*V),A+Z*(2.*V),-Y);
        };
        const auto Shelf=[&](FSurface& Mat,double U,double D,double H,double W,double Span,FVector N){
            const FVector A=Pt(U-W,D,H), B=A+X*(2.*W);
            Mat.Quad(A,B,Pt(U+W,D+Span,H),Pt(U-W,D+Span,H),N);
        };
        // Sun screens sit behind the existing 1.44 m pressure caps. Pairs of
        // panes share a roller with staggered drops across the occupied rooms.
        // A folded return projects a shadow over the upper viewing terrace.
        Front(Navy,0.,20.028,11.846,6.39,.217);
        Shelf(Aluminium,0.,19.577,11.644,6.39,.512,-Z);
        Front(Pearl,0.,19.566,11.681,6.39,.044);
        for(int32 I=-4;I<4;++I){
            const double U=(I+.5)*1.44;
            const int32 Blind=(Bay*5+(I+4)/2*7)%11;
            const double Drop=.23+(Blind<4?.27*Blind:0.);
            Front(Aluminium,U,20.054,11.625-Drop*.5,.692,Drop*.5);
            Front(Navy,U,20.029,11.626-Drop,.692,.038);
            // Thin folded louvers, distinct from the vertical glazing fins.
            if(Blind<4)for(int32 J=0;J<=Blind;++J){
                const double Top=11.523-.249*J;
                const FVector A=Pt(U-.687,20.016,Top);
                const FVector B=A+X*1.374;
                const FVector Fold=-Y*.067-Z*.153;
                Pearl.Quad(A,B,B+Fold,A+Fold,-Y+Z*.44);
            }
            Front(Navy,U,20.021,8.692,.699,.243);
            Front(Aluminium,U,20.012,8.958,.698,.022);
        }
        // Silver cable trunking, seam covers and a protected amber call box
        // at each jamb. Nothing crosses a door opening at pedestrian height.
        for(double Side:{-1.,1.}){
            const double U=Side*5.781;
            Front(Navy,U,19.385,2.368,.109,2.059);
            Front(Aluminium,U,19.366,2.373,.047,2.071);
            for(int32 J=0;J<5;++J)Front(Pearl,U,19.345,.572+J*.85,.094,.043);
            Front(Navy,U,19.339,1.368,.109,.161);
            Front(Amber,U,19.317,1.365,.086,.117);
            Front(Cherry,U,19.293,1.371,.045,.055);
        }
        // Continuous shutter boxes, two horizontal vents and a soffit
        // instead of exposed sky between the door heads and the balcony.
        Front(Navy,0.,19.865,5.085,6.47,1.16);
        Shelf(Navy,0.,19.84,3.92,6.47,4.04,-Z);
        for(double U:{-6.23,0.,6.23}) Front(Pearl,U,19.641,2.96,U==0.?.35:.26,2.89);
        for(double Sign:{-1.,1.}) {
            const double U=3.*Sign;
            const bool Open=Raised(Bay,Sign);
            FSurface* Trim[]={&Aluminium,&Navy,&Pearl,&Crystal,&Cherry,&Amber};
            const auto Place=[&](double Offset,double D,double H){return Pt(U+Offset,D,H);};
            StraightBake::Instance(StraightBake::GarageNodes,StraightBake::GarageFaces,Trim,Place);
            if(!Open)
                StraightBake::Instance(StraightBake::ShutterNodes,StraightBake::ShutterFaces,Trim,Place);
            const double Depth=FullDepth(Bay,Sign) ? 31.64 : Open ? 23.84 : 20.49;
            for(double Side:{-1.,1.}) {
                const double Edge=U+2.49*Side;
                Navy.Quad(Pt(Edge,19.638,.14),Pt(Edge,Depth,.14),
                          Pt(Edge,Depth,3.93),Pt(Edge,19.638,3.93),-X*Side);
                Front(Aluminium,Edge,19.598,2.03,.063,1.83);
                // Chamfered metal jamb returns cast shadows at grazing angles.
                const double Return=Edge-.092*Side;
                Aluminium.Quad(Pt(Edge,19.597,.19),Pt(Return,19.82,.19),
                    Pt(Return,19.82,3.88),Pt(Edge,19.597,3.88),-X*Side-Y);
            }
            Shelf(Aluminium,U,19.29,.134,2.51,Depth-19.29,Z);
            // Recessed cowl with a projecting folded nose over the number.
            Shelf(Pearl,U,19.21,4.655,2.67,.65,-Z);
            Front(Aluminium,U,19.205,4.707,2.67,.054);
            // Rubber compression seal and a pair of aluminium runners on
            // each closed door. Set the handles below the row of vision ports.
            if(!Open){
                Front(Navy,U,20.336,.266,2.346,.109);
                for(double Side:{-1.,1.}){
                    const double Runner=U+Side*2.165;
                    Front(Aluminium,Runner,20.359,2.023,.055,1.737);
                    for(int32 J=0;J<5;++J) {
                        const double H=.411+.62*J;
                        Front(Navy,Runner,20.333,H,.082,.083);
                        Front(Pearl,Runner,20.315,H,.061,.029);
                    }
                    Front(Navy,U+Side*1.59,20.327,1.15,.184,.087);
                    Front(Pearl,U+Side*1.59,20.315,1.173,.142,.022);
                }
                continue;
            }
            // The three studios continue through the former back wall.
            if(FullDepth(Bay,Sign)) {
                Shelf(Navy,U,23.88,3.92,2.49,7.76,-Z);
                Front(Navy,U,31.64,2.,2.49,1.93);
                continue;
            }
            // The rear workbench stands 3.6 m behind the door. The ceiling
            // lights, rolled shutter, tyre cabinets and consoles have depth.
            Front(Navy,U,23.71,2.,2.5,1.95);
            for(int32 J=0;J<3;++J)
                Front(Aluminium,U,19.872,3.41+.164*J,2.4,.073);
            Front(Amber,U,19.851,3.305,2.43,.034);
            for(double V:{-1.64,0.,1.64}){
                Front(Aluminium,U+V,23.58,1.98,.789,1.76);
                Front(Crystal,U+V,23.56,2.3,.72,.418);
                Front(Cherry,U+V,23.52,1.71,.778,.092);
                Front(Navy,U+V,22.89,.78,.809,.627);
                for(int32 I=0;I<4;++I)
                    Front(Aluminium,U+V,22.867,.315+.257*I,.674,.033);
                Front(Pearl,U+V,22.82,1.413,.811,.054);
                Shelf(Pearl,U+V,22.82,1.467,.811,.84,Z);
                Shelf(Pearl,U+V,20.42,3.851,.114,2.74,-Z);
            }
            #include "ShanghaiWorkshopFitout.inl"
            for(double Side:{-1.,1.}) {
                const double Edge=U+Side*2.446;
                Pearl.Quad(Pt(Edge,22.81,.17),Pt(Edge,23.62,.17),
                           Pt(Edge,23.62,1.458),Pt(Edge,22.81,1.458),X*Side);
                const double Guide=U+Side*1.947;
                Shelf(Amber,Guide,19.82,.156,.042,2.96,Z);
            }
        }
    }
}
