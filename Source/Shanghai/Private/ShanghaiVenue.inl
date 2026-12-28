// Included inside ShanghaiMesh. Extend the existing seating terraces and pits.
// All dimensions are authored in metres, in the local road frame.
#include "ShanghaiTrackside.inl"
#include "ShanghaiSpectators.inl"
#include "ShanghaiPavilions.inl"
#include "ShanghaiGalleries.inl"
#include "ShanghaiStraight.inl"
#include "ShanghaiStartLine.inl"
#include "ShanghaiPitStudios.inl"
#include "ShanghaiStandSpan.inl"
#include "ShanghaiLotus.inl"
#include "ShanghaiOperations.inl"
#include "ShanghaiPitLight.inl"
void AddVenue(const shsim::Circuit& Circuit, UProceduralMeshComponent* Pavement,
              UMaterialInterface* Paint,const shsim::VenuePlan* Site=nullptr)
{
    FSurface Navy, Pearl, Cherry, Jade, Ochre, Signals[5];
    FSurface Aluminium, Amber, Crystal, Water;
    TrackDetail::Grid(Circuit,Pearl,Amber,Navy);
    ShanghaiPavilions::Garden(Water,Navy,Pearl,Cherry,Aluminium,Crystal,Amber);
    ShanghaiOperations::FBatches Ops{Navy,Pearl,Cherry,Aluminium,Crystal,Amber};
    for(const auto& Pole:ShanghaiOperations::Cameras) Ops.CameraPole(Circuit,Pole.S,Pole.Side);
    for(const auto& Station:ShanghaiOperations::Sites) Ops.Compound(Circuit,Station);
    Trackside::Facilities(Circuit,Navy,Pearl,Cherry,Jade,Ochre,Aluminium,Amber,Crystal,Site);
    AddSkyGalleries(Circuit,Aluminium,Cherry,Navy,Crystal,Amber);
    AddGrandstandRoof(Circuit,Aluminium,Navy,Cherry,Amber,Crystal);
    ShanghaiTribune::Portals(Circuit,Navy,Pearl,Cherry,Aluminium,Amber,Crystal);
    ShanghaiTribune::Stairs(Circuit,Navy,Pearl,Aluminium,Crystal);
    ShanghaiTribune::Concourse(Circuit,Navy,Pearl,Aluminium,Crystal,Cherry,Jade);
    ShanghaiGalleries::Detail(Circuit,Aluminium,Navy,Cherry,Pearl,Crystal,Amber);
    const FVector Up = FVector::UpVector;
    FSurface Supporters, Tee, Face, Cap, Jeans, Binding, Sunglasses;
    FSurface Locks, Lips, Ivory;
    ShanghaiSpectators::FPortrait Portrait{Locks,Lips,Ivory};
    // Distant rows share the facade batches. A staggered row has empty
    // seats, contrasting shirts, faces and team caps visible from the track.
    auto Crowd = [&](FVector Seat, FVector Along, FVector Forward, int32 Count, int32 Seed, bool bNear=false,int32 Tier=-1)
    {
        for (int32 K=0; K<Count; ++K)
        {
            const int32 Style = (Seed*197+K*97+K*K*41+K*Seed*3)%613;
            if (Style%7==0) continue;
            // Small runs of vacant seats on the upper rake break the
            // regular silhouette above the entrances and the rear aisles.
            if(Tier>8 && (Seed*31+K/3*17+Tier*7)%11<2)continue;
            // Root is the pelvis, not the concrete surface. The balcony
            // datum already includes 113 mm above its finished floor.
            const double SeatHeight=Count==12?.317:Tier>=0?ShanghaiTribune::Pan(Tier):0.;
            const FVector Root = Seat+Up*SeatHeight+Along*((K-(Count-1)*.5)*.601+.017*(Style%7-3));
            const bool Staff=Count==12 && (K==1 || K==9) && Style%7!=4 && Style%11!=6 && Style%11!=0;
            const double Rise=(Staff || Style%13==3 || Style%11==5) ? .327 : 0.;
            const FVector Neck = Root+Up*(.427+Rise+.017*(Style%9))+Along*(.029*(Style%5-2))
                +Forward*(.035*(Style%6));
            const FVector Head = Neck+Up*(.171+.009*(Style%5))+Forward*(.024*(Style%4))
                +Along*(.015*(Style%3-1));
            // Travelling supporters sit together. Neighbours share an
            // affinity, while coats, tees and hats vary independently.
            const int32 Group=(Seed/3+K/4+Seed/21*13)%9;
            FSurface& BlockColour=Group<3?Cherry:Group<6?Navy:Group<8?Pearl:Jade;
            FSurface& Shirt = Style%5<2 ? BlockColour : Style%13==2 ? Amber :
                Style%7==4 ? Jade : Style%4==0 ? Cherry : Style%3==1 ? Pearl : Navy;
            const FVector Half = Along*(.176+.010*(Style%6));
            const FVector Waist=Root+Up*Rise;
            if(Rise>0.) Navy.Quad(Root-Half*.69,Root+Half*.69,Waist+Half*.77,Waist-Half*.77,Forward);
            const FVector Shoulder=Neck-Up*.064;
            const bool Reverse=Along.X*Forward.Y-Along.Y*Forward.X<0.;
            const FVector ArmSpan=Reverse ? -Half : Half;
            FSurface& Hat=Style%5==0 ? Navy : (Style%3 ? (Style%2 ? Cherry : Pearl) : Amber);
            if(bNear)
            {
                // One vertex-coloured section for the front rows and pit balcony.
                if((Count==19 && (Seat.Z<2.7 || (Seat.Z<4.9 && Seat.X> -55. && Seat.X<14.))) || Count==12){
                    // Alternate portrait seats on the pit balconies, retaining
                    // the complete grid rail and a few front-row aisle seats.
                    const bool Close=(Count==19 && Seat.Z<2.7 && Seat.X>=-42. &&
                        (Seat.X<-10. || (Seat.X<13. && K==8))) || (Count==12 && K==5 && Seed%2);
                    const int32 First=Supporters.Positions.Num();
                    const ShanghaiSpectators::FGuest Guest(Neck,ArmSpan.GetSafeNormal(),Forward,
                                                            Style,Close,Rise>0.,Staff);
                    ShanghaiSpectators::Person(Tee,Face,Cap,Waist,Shoulder,Neck,Head,ArmSpan,Forward,Style,
                        true,Close?&Portrait:nullptr,&Sunglasses);
                    ShanghaiSpectators::Fan(Tee,Face,Jeans,Binding,Sunglasses,
                        Root,Waist,Shoulder,Neck,Head,ArmSpan,Forward,Style,Close,Staff);
                    Guest.Detail(Locks,Lips,Ivory,Sunglasses,Binding,Waist,Neck,Head,Forward,
                                 Style,Close,Count==12);
                    const FLinearColor Cloth[]={{.022f,.029f,.063f,.86f},{.017f,.226f,.193f,.81f},
                        {.21f,.241f,.30f,.76f},{.47f,.023f,.018f,.78f},{.066f,.132f,.216f,.82f},
                        {.64f,.228f,.025f,.8f},{.031f,.038f,.049f,.91f},{.62f,.586f,.54f,.79f}};
                    const FLinearColor Skin[]={{.46f,.231f,.136f,.62f},{.57f,.329f,.218f,.6f},
                        {.333f,.148f,.082f,.63f},{.192f,.086f,.051f,.59f},{.411f,.210f,.128f,.61f}};
                    const FLinearColor Hair[]={{.03f,.019f,.014f,.71f},{.018f,.014f,.013f,.72f},{.062f,.032f,.018f,.73f}};
                    Supporters.Dress(Tee,Waist,Style,Cloth[Staff?6:Style%8]);
                    Supporters.Dress(Face,Waist,Style,Skin[Style%5],Close?&Neck:nullptr);
                    Supporters.Dress(Cap,Waist,Style,Style%5<2?Hair[Style%3]:Cloth[(Style/3)%8]);
                    Supporters.Dress(Locks,Waist,Style,Hair[(Style/5+Style/7)%3]);
                    Supporters.Dress(Lips,Waist,Style,{.203f,.056f,.042f,.64f});
                    Supporters.Dress(Ivory,Waist,Style,{.448f,.442f,.409f,.56f});
                    Supporters.Dress(Jeans,Waist,Style,{.018f,.026f,.043f,.88f});
                    Supporters.Dress(Binding,Waist,Style,Cloth[Staff || Style%3==0?5:7]);
                    Supporters.Dress(Sunglasses,Waist,Style,{.012f,.021f,.026f,.185f});
                    Guest.Rig(Supporters,First,Forward,ArmSpan.GetSafeNormal());
                    continue;
                }
                ShanghaiSpectators::Person(Shirt,Ochre,Hat,Waist,Shoulder,Neck,Head,ArmSpan,Forward,Style);
            }
            else
            {
                // Far rows retain a six-vertex silhouette, including a shared shoulder seam.
                const int32 Start=Shirt.Positions.Num();
                for(FVector V:{Waist-ArmSpan*.77,Waist+ArmSpan*.77,
                               Shoulder-ArmSpan,Shoulder+ArmSpan,Neck-ArmSpan*.55,Neck+ArmSpan*.55})
                {
                    Shirt.Positions.Add(V*100.);
                    Shirt.Normals.Add(Forward);
                }
                for(int32 Row=0;Row<2;++Row)
                {
                    const int32 A=Start+Row*2;
                    Shirt.Indices.Append({A,A+1,A+3,A,A+3,A+2});
                }
                Ochre.Quad(Neck-Along*.08,Neck+Along*.08,Head+Along*.093,Head-Along*.093,Forward);
                Hat.Quad(Head-Along*.115,Head+Along*.115,
                    Head+Along*.079+Up*.065,Head-Along*.079+Up*.065,Forward);
            }
            if (Style%6==2)
            {
                const FVector Hand=Head+Half*(1.25+.12*(Style%5))+Up*(.12+.026*(Style%7));
                Shirt.Quad(Neck+Half-Up*.117,Neck+Half,Hand,Hand-Up*.109,Forward);
                Ochre.Quad(Hand-Up*.105,Hand,Hand+Along*.071+Up*.064,Hand+Along*.109-Up*.041,Forward);
                if(Style%11==3)
                {
                    const FVector Tip=Hand+Up*.39+Half*.15;
                    const FVector Edge=Tip+Half*2.14+Forward*.11-Up*.064;
                    Pearl.Quad(Hand,Hand+Half*.093,Tip+Half*.093,Tip,Forward);
                    (K%2?Cherry:Jade).Quad(Tip,Edge,Edge-Up*.258,Tip-Up*.235,Forward);
                }
            }
            if(Tier>=2 && Tier<=7)
            {
                // Split the foreground trouser silhouette at the knee.
                // Seat height is measured from the concrete, so feet end
                // at the tread even when a fan stands up to cheer.
                for(double Sign:{-1.,1.}){
                    const FVector Hip=Waist+Half*(Sign*.421);
                    const FVector Foot=Root+Forward*(Rise>0.?.181:.368)
                        +Half*(Sign*(.445+.037*(Style%4)))-Up*(SeatHeight-.026);
                    Navy.Quad(Hip-Half*.417,Hip+Half*.417,Foot+Half*.263,Foot-Half*.263,Forward);
                }
            }
            if(bNear)
            {
                for(double Sign:{-1.,1.})
                {
                    const FVector Arm=Half*Sign;
                    if(Sign<0. || Style%6!=2) {
                        const FVector Elbow=Shoulder+Arm*1.13-Up*(.19+.012*(Style%5))+Forward*.046;
                        const FVector Wrist=Root+Up*(Rise+.121)+Arm*.59+Forward*.18;
                        Shirt.Quad(Shoulder+Arm*.73,Shoulder+Arm,Elbow+Arm*.18,Elbow-Arm*.39,Forward);
                        Ochre.Quad(Elbow-Arm*.39,Elbow+Arm*.16,Wrist,Wrist-Arm*.32+Up*.051,Forward);
                    }
                    if(Style%5==1)
                        Pearl.Quad(Shoulder+Arm*.13,Shoulder+Arm*.61,
                            Shoulder+Arm*.61-Up*.052+Forward*.013,Shoulder+Arm*.13-Up*.052+Forward*.013,Forward);
                }
                const FVector Lap=Root+Forward*(.128+.018*(Style%6));
                Navy.Quad(Root-Half*.86,Root+Half*.86,Lap+Half*.74-Up*.077,
                          Lap-Half*.74-Up*.077,Up);
            }
        }
    };

    auto Flag = [&](FVector Base, FVector Along, FVector Forward, int32 Seed)
    {
        Pearl.Box(Base+Up*1.77,{.033,.033,1.77});
        FSurface& Fabric=Seed%3==0 ? Cherry : (Seed%3==1 ? Jade : Navy);
        auto Vertex = [&](int32 K,double H)
        {
            const double T=K*.125;
            return Base+Along*(2.17*T)+Forward*(.28*T*FMath::Sin(T*10.+Seed))+
                   Up*(3.48-H-.29*T+.11*T*FMath::Cos(T*9.+Seed));
        };
        for (int32 K=0; K<8; ++K)
            for (double Side : {-1.,1.})
                for (int32 Row=0; Row<3; ++Row)
                {
                    constexpr double Stripes[]={0.,.68,.812,1.09};
                    const double A=Stripes[Row], B=Stripes[Row+1];
                    (Row==1 ? Pearl : Fabric).Quad(Vertex(K,A),Vertex(K+1,A),
                        Vertex(K+1,B),Vertex(K,B),Forward*Side);
                }
    };

    for (int32 Bay=0; Bay<31; ++Bay)
    {
        const auto P = Circuit.at(-221.+Bay*13.);
        const FVector Along(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0);
        const FVector Facing(-Along.Y,Along.X,0);
        auto Point = [&](double X,double Y,double H){ return At(P,Y,H)+Along*X; };
        const int32 Plinth=Pearl.Positions.Num(), Frame=Aluminium.Positions.Num(), Pane=Crystal.Positions.Num();
        ShanghaiPitLight::Rooms(P,Bay,Pearl,Aluminium,Crystal,Navy,Amber);
        ShanghaiPitLight::Rake(P,Pearl,Aluminium);
        if(Bay==16) ShanghaiStartLine::Rostrum(P,Navy,Pearl,Aluminium,Crystal,Cherry);
        if(Bay%4==2) ShanghaiStartLine::Platform(P,Navy,Pearl,Aluminium,Crystal,Amber);
        if(Bay>=ShanghaiStandSpan::First && Bay<=ShanghaiStandSpan::Last)
            ShanghaiStandSpan::Build(Circuit,Bay,Navy,Pearl,Aluminium,Crystal,Cherry,Amber);
        else ShanghaiStandSpan::Outer(Circuit,Bay,Navy,Pearl,Aluminium,Crystal,Cherry);
        if(Bay==ShanghaiPitShell::StudioBay)
            ShanghaiPitStudios::Pair(P,Navy,Pearl,Aluminium,Crystal,Cherry,Jade,Amber,Pavement);
        if(ShanghaiPitShell::FullDepth(Bay,-1.))
            ShanghaiPitStudios::Team(P,Bay,Navy,Pearl,Aluminium,Crystal,Cherry,Jade,Amber,Ochre,Pavement);
        ShanghaiPitShell::Deck(P,Bay,Navy,Pearl,Aluminium,Crystal);
        ShanghaiPitShell::Build(P,Bay,Navy,Pearl,Cherry,Aluminium,Crystal,Amber);
        ShanghaiStraight::Facades(P,Bay,Navy,Pearl,Cherry,Aluminium,Crystal,Amber);
        // Repeating fascia, recessed lettering and a thin steel return. Keep
        // the original wall and its collision plane at exactly 13 metres.
        if(Bay%4<2)
        {
            const FVector Wall=Point(0.,-12.977,.583);
            const FVector H=Up*.455,L=Along*6.36;
            (Bay%4 ? Cherry : Navy).Quad(Wall-L-H,Wall+L-H,Wall+L+H,Wall-L+H,Facing);
            Trackside::Lettering(Pearl,Wall+Facing*.026,Along,Facing,.104);
            for(double Sign:{-1.,1.})
            {
                const FVector A=Wall+Facing*.019+Along*(4.53*Sign);
                for(int32 T=0;T<4;++T)
                {
                    const FVector B=A+Along*(T*.32);
                    const FVector R=Along*.16;
                    Pearl.Quad(B-H*.59,B+R-H*.59,B+R*3.+H*.59,B+R*2.+H*.59,Facing);
                }
            }
        }
        if(Bay%3)
        {
            Crowd(Point(0.,19.38,8.513),Along,-Facing,12,1382+Bay*13,true);
            if(Bay%3==1) Flag(Point(-4.71,19.41,8.58),Along,-Facing,146+Bay);
        }
        // Dark return behind the first rank of seats. Glass and balcony
        // rails are offset from the window plane to retain shadow depth.
        for(double D:{-5.65,-2.82,0.,2.82,5.65})
        {
            Aluminium.Box(Point(D,18.89,9.16),{.043,.081,.755},P.yaw);
            Pearl.Quad(Point(D-.53,18.01,11.986),Point(D+.53,18.01,11.986),
                       Point(D+.53,18.51,11.986),Point(D-.53,18.51,11.986),-Up);
        }
        Crystal.Box(Point(0.,18.91,8.72),{6.39,.035,.33},P.yaw);
        Aluminium.Box(Point(0.,18.86,9.91),{6.47,.066,.041},P.yaw);
        for (int32 Row=0; Row<21; ++Row)
        {
            const double Y=ShanghaiTribune::SeatOffset(Row);
            const double H=ShanghaiTribune::Riser(Row);
            if(ShanghaiTribune::Entrance(Bay) && Row>=11 && Row<=13) {
                for(double Side:{-1.,1.})
                    Crowd(Point(Side*3.91,Y,H),Along,Facing,6,Bay*21+Row+(Side>0.?17:0),false,Row);
            }
            else Crowd(Point(0,Y,H),Along,Facing,19,Bay*21+Row,Row<5,Row);
        }
        // Shaded risers at the lower seven seating levels keep the crowd from
        // reading as isolated dots against alternating white concrete steps.
        for(int32 Row=0; Row<7; ++Row)
        {
            const double Depth=-16.-1.45*Row, Level=2.+1.32*Row;
            const FVector A=Point(-5.89,Depth-.05,Level+.042);
            const FVector B=A+Along*11.78;
            FSurface& Lining=(Bay/2+Row/2)%3 ? Cherry : Amber;
            Lining.Quad(A,B,B+Up*.34,A+Up*.34,Facing);
            if(Row<6) {
                // Tucked into the next riser, behind the line of seat backs.
                const FVector L=Point(-5.737,Depth-.668,Level+.516),R=L+Along*11.474;
                Navy.Quad(L,R,R+Up*.729,L+Up*.729,Facing);
                const FVector Edge=Up*.664+Facing*.138;
                Lining.Quad(L+Edge-Up*.474,R+Edge-Up*.474,R+Edge,L+Edge,Facing);
                Pearl.Quad(L+Edge,R+Edge,R+Up*.686,L+Up*.686,Up);
            }
        }
        // Red, ochre and ivory inserts break the continuous concrete risers
        // into banks of individual seat backs with staggered aisle steps.
        for(int32 Row=0;Row<7;++Row)
        {
            FSurface& Seat=((Bay+Row/2)%5==0)?Pearl:((Bay/2+Row/2)%3?Cherry:Amber);
            const double H=2.+Row*1.32;
            const double D=-16.-Row*1.45;
            for(int32 K=-9;K<=9;++K)
            {
                const FVector Foot=Point(K*.601,D-.33,H+.013);
                const FVector Top=Foot+Up*.855-Facing*.132;
                const FVector Rear=Foot+Up*(ShanghaiTribune::Pan(Row)-.013);
                const FVector Edge=Rear+Facing*.526;
                Seat.Quad(Rear-Along*.251,Rear+Along*.251,Edge+Along*.247,Edge-Along*.247,Up);
                Seat.Quad(Foot-Along*.264,Foot+Along*.264,Top+Along*.242,Top-Along*.242,Facing);
            }
            if(Row==6)continue;
            // Each 1.32 m terrace rises in seven shorter steps. Start
            // at the front edge so the next terrace cannot bury the run.
            constexpr double Rise=1.32/7., Run=1.45/7.;
            for(int32 Step=0;Step<7;++Step)
            {
                const FVector L=Point(5.78,D+.725-Step*Run,H+(Step+1)*Rise);
                const FVector B=L+Along*.69;
                (Step==0?Amber:Aluminium).Quad(L-Up*Rise,B-Up*Rise,B,L,Facing);
                Pearl.Quad(L,B,B-Facing*Run,L-Facing*Run,Up);
            }
        }
        if (Bay%2==0) Flag(Point(-5.7,-23.26,8.63),Along,Facing,Bay);
        // Shallow door trim is only visible from the apron. Keep each strip
        // to one outward-facing panel, avoiding hidden box faces at distance.
        auto Mark=[&](FSurface& Mat,double X,double Y,double Z,double DX,double DZ)
        {
            const FVector A=Point(X-DX,Y,Z-DZ), B=A+Along*(2.*DX);
            Mat.Quad(A,B,B+Up*(2.*DZ),A+Up*(2.*DZ),-Facing);
        };
        for (double Side : {-1.,1.})
        {
            if (Bay>=8 && Bay<=10) continue; // Open workshop beneath the control deck.
            // Full-height bay mullions, sliding panel joints and overhead light strips.
            const double X=Side*3.;
            Navy.Box(Point(X,19.675,4.31),{1.01,.10,.275},P.yaw);
            if(!ShanghaiPitShell::Raised(Bay,Side)) for (int32 K=0; K<6; ++K)
                Mark(Navy,X,20.397,.39+K*.62,2.6,.014);
            for (double Edge : {-1.,1.})
            {
                ShanghaiStraight::Cap(Pearl,Point(X+Edge*2.54,19.71,2.07),Along*.053,Up*1.88,Facing*.14);
                ShanghaiStraight::Cap(Jade,Point(X+Edge*2.36,19.688,2.07),Along*.039,Up*1.88,Facing*.17);
            }
            Pearl.Box(Point(X,19.03,5.48),{1.49,.026,.042},P.yaw);
            // Two-digit garage number, read left-to-right from the pit apron.
            constexpr int32 Segments[]={63,6,91,79,102,109,125,7,127,111};
            const int32 Number=Bay*2+(Side>0. ? 2 : 1);
            for (int32 Digit=0; Digit<2; ++Digit)
            {
                const int32 Bits=Segments[Digit==0 ? Number/10 : Number%10];
                const double C=X+(Digit==0 ? .154 : -.154);
                for (int32 K=0; K<7; ++K)
                {
                    if (!(Bits & (1<<K))) continue;
                    const bool bFlat=K==0 || K==3 || K==6;
                    constexpr double DX[]={0,-1,-1,0,1,1,0};
                    constexpr double DZ[]={2,1,-1,-2,-1,1,0};
                    Mark(Pearl,C+DX[K]*.099,19.551,4.31+.096*DZ[K],bFlat ? .113 : .017,bFlat ? .017 : .088);
                }
            }
        }
        for (int32 K=-4; K<=4; ++K)
        {
            // Three visible faces of the pressure cap. The glass occupies
            // the back and the slab hides both ends of each mullion.
            ShanghaiStraight::Cap(Pearl,Point(K*1.44,17.995,7.3),Along*.024,Up*.71,Facing*.09);
            ShanghaiStraight::Cap(Navy,Point(K*1.44,19.78,10.29),Along*.023,Up*1.86,Facing*.38);
        }
        Pearl.Box(Point(0.,18.018,7.14),{6.44,.047,.032},P.yaw);
        Navy.Box(Point(0.,17.854,12.22),{6.44,.17,.089},P.yaw);
        // Door framing and wire guard rail at the balcony edge.
        for (double X:{-4.5,-1.5,1.5,4.5})
            Aluminium.Box(Point(X,18.76,8.72),{.042,.042,.42},P.yaw);
        for(double Z:{8.68,9.08}) Aluminium.Box(Point(0.,18.74,Z),{6.48,.041,.032},P.yaw);
        // A contrasting band runs under the roof line.
        (Bay%3==1 ? Jade : Cherry).Box(Point(0.,17.813,12.41),{6.44,.173,.101},P.yaw);
        // Shade the pit apron under a perforated cantilever. The soffit and
        // horizontal glazing stay above the open workshop and walking route.
        Aluminium.Box(Point(0.,18.75,6.44),{6.49,.84,.085},P.yaw);
        Navy.Box(Point(0.,17.88,6.44),{6.49,.078,.117},P.yaw);
        for(int32 J=-4;J<=4;++J)
        {
            const double X=J*1.398;
            ShanghaiStraight::Cap(Pearl,Point(X,18.79,6.283),Along*.093,Facing*.68,Up*.076);
            if(J%2==0)
                VenueBrace(Navy,Point(X,19.79,5.34),Point(X,18.06,6.32),.061);
        }
        for(double Sign:{-1.,1.})
        {
            const double X=Sign*5.81;
            VenueBrace(Pearl,Point(X,20.13,11.87),Point(X,18.27,10.17),.069);
            VenueBrace(Aluminium,Point(X,18.27,10.17),Point(X,18.27,12.11),.058);
            if(Bay<8 || Bay>10)
            {
                for(int32 K=0;K<5;++K)
                    Mark(Aluminium,Sign*3.02,19.632,4.91+K*.125,2.61,.026);
                Mark(Navy,Sign*5.32,19.556,1.54,.113,.32);
                Mark(Amber,Sign*5.32,19.538,1.72,.092,.054);
                Mark(Jade,Sign*5.32,19.538,1.37,.092,.054);
            }
        }
        if(Bay%2==0)
        {
            const FVector Pole=Point(-3.83,22.38,15.13);
            VenueBrace(Aluminium,Pole,Pole+Up*3.96,.041);
            Flag(Pole,Along,-Facing,Bay*7+3);
        }
        if(Bay==0 || Bay==30)
        {
            const double End=Bay==0 ? -1. : 1.;
            auto EndPanel=[&](FSurface& Skin,double Y,double Z,double W,double H,double Shift)
            {
                const FVector C=Point(End*(6.72+Shift),Y,Z);
                const FVector U=Facing*W, V=Up*H;
                Skin.Quad(C-U-V,C+U-V,C+U+V,C-U+V,Along*End);
            };
            EndPanel(Navy,25.82,3.1,6.15,3.18,.01);
            EndPanel(Crystal,25.82,6.95,6.15,.71,.01);
            EndPanel(Crystal,25.82,10.09,5.72,1.83,.01);
            for(int32 J=0;J<9;++J)
            {
                const double Y=20.15+J*1.423;
                EndPanel(Aluminium,Y,6.41,.096,5.76,.11);
                EndPanel(Pearl,Y,13.86,.041,1.07,.11);
            }
            for(double H:{1.01,3.66,5.92,7.85,9.74,11.74,13.42,14.92})
                EndPanel(Aluminium,25.82,H,6.12,.071,.13);
            EndPanel(Cherry,25.82,4.86,6.13,.876,.19);
            Trackside::Lettering(Pearl,Point(End*6.99,25.82,4.86),Facing*(-End),Along*End,.184);
            for(int32 K=0;K<10;++K)
            {
                const double Y=-16.9-K*3.;
                const double H=K<3?1.9+K*2.65:11.36+(K-3)*2.29;
                EndPanel(Navy,Y,H*.5,1.41,H*.48,.09);
                for(double Level=1.6;Level<H-1.;Level+=3.52)
                {
                    EndPanel(Crystal,Y,Level,1.25,1.13,.14);
                    EndPanel(Aluminium,Y,Level-.96,1.29,.04,.21);
                    EndPanel(Aluminium,Y,Level,.05,1.12,.22);
                }
            }
        }
        ShanghaiPitLight::Shade(Pearl,Plinth,P);
        ShanghaiPitLight::Shade(Aluminium,Frame,P);
        ShanghaiPitLight::Shade(Crystal,Pane,P);
    }

    // The three open team bays form a deeper room than the adjacent shallow
    // garages. Wrap the service yard behind the workshop, not across its
    // entrance. The live room reaches D=37.31 and X=-22.65..16.65 relative to
    // the box, so the permanent walls stay clear even during the walk-in shot.
    {
        const auto BoxAxis=Circuit.at(shsim::Session::boxS);
        const FVector LongAxis(FMath::Cos(BoxAxis.yaw),FMath::Sin(BoxAxis.yaw),0.);
        const FVector BackAxis(-LongAxis.Y,LongAxis.X,0.);
        const FVector Base=At(BoxAxis,24.,0.)-LongAxis*3.;
        auto ReturnPanel=[&](FSurface& Mat,double X,double D,double H,double Width,double Depth,double Height)
        {
            Mat.Box(Base+LongAxis*X+BackAxis*(D-24.)+Up*H,{Width,Depth,Height},BoxAxis.yaw);
        };
        ReturnPanel(Navy,0.,38.31,3.15,21.83,.21,3.48);
        ReturnPanel(Navy,0.,35.26,6.39,21.84,3.26,.134);
        for(double Sign:{-1.,1.})
        {
            ReturnPanel(Navy,Sign*20.84,28.94,3.11,.87,9.42,3.39);
            ReturnPanel(Aluminium,Sign*20.84,19.49,3.06,.88,.084,3.12);
            ReturnPanel(Cherry,Sign*20.84,19.39,4.76,.89,.034,.11);
        }
        for(int32 J=-3;J<=3;++J)
        {
            const double X=J*5.69;
            ReturnPanel(Crystal,X,38.,3.04,2.68,.046,1.36);
            ReturnPanel(Pearl,X,37.93,4.46,2.69,.057,.062);
            ReturnPanel(Aluminium,X,37.93,1.67,2.69,.057,.052);
            ReturnPanel(Cherry,X,37.93,.42,2.8,.06,.083);
            for(double Sign:{-1.,1.})
                ReturnPanel(Navy,X+Sign*.91,37.879,3.05,.051,.05,1.31);
        }
    }

    // The opposite ribbon after T15 leaves little room for the pit-side
    // bank at T14. End it ahead of the bend and use a shallower cross-section.
    // Each longitudinal row has 13 independent masts within a 288 m run.
    auto Bank = [&](double S,double Side,int32 Seed,int32 Number)
    {
        const auto P=Circuit.at(S);
        const bool bLotus=Number>=0;
        const ShanghaiLotus::Section Layout(P,Side,bLotus);
        const FVector Along=Layout.Along,Away=Layout.Away,Anchor=Layout.Anchor;
        const double Half=Layout.Half,Tread=Layout.Tread;
        const FVector Rear=Anchor+Away*(7.5*Tread);
        const FVector Fascia=Anchor-Away*(bLotus?Tread*.5+.027:Tread*.53);
        ShanghaiStandSpan::Bank(Fascia,Along,Away,Half,Seed,Navy,Pearl,Aluminium,Amber);
        if(bLotus) {
            ShanghaiLotus::Terrace(Layout,Number,Seed,Aluminium,Pearl,Navy,Amber,Cherry,Crystal,Crowd);
            Flag(Anchor-Along*(Half-.68)+Away*(Tread*3.28)+Up*6.6,Along,-Away,Seed/24);
            const FVector FrontEdge=Anchor-Away*(Tread*.5+.027);
            const FVector U=FrontEdge-Along*Half, V=FrontEdge+Along*Half;
            (Seed%7<3 ? Cherry : Crystal).Quad(U+Up*.78,V+Up*.78,V+Up*2.31,U+Up*2.31,-Away);
            Trackside::Lettering(Pearl,FrontEdge+Up*1.53-Away*.05,-Along*Side,-Away,.172);
            Layout.Roof(Number).Build(Aluminium,Pearl,Navy,Cherry);
            return;
        }
        for (int32 Row=0; Row<8; ++Row)
        {
            const double H = 2.55+Row*1.37;
            const FVector Step = Anchor+Away*(Row*Tread);
            // Single riser and tread instead of a separate hidden box per row.
            const FVector L=Step-Along*Half-Away*(Tread*.5)+Up*H;
            const FVector R=L+Along*(Half*2.);
            const FVector Drop=Up*(Row==0 ? H+7. : 1.37);
            Aluminium.Quad(L,R,R-Drop,L-Drop,-Away);
            Pearl.Quad(L,R,R+Away*Tread,L+Away*Tread,Up);
            for (double Sign : {-1.,1.})
            {
                constexpr double Gap=.78;
                const double SeatHalf=(Half-Gap-.51)*.5;
                const FVector Offset=Along*(Sign*(Gap+SeatHalf));
                (Row%4==0 ? Pearl : (Row/2%2 ? Amber : Cherry)).Box(
                    Step+Offset+Up*(H+.25),{SeatHalf,.48,.257},P.yaw);
                const FVector End=Step+Along*(Sign*Half);
                Aluminium.Quad(End-Away*Tread*.5-Up*7.,End+Away*Tread*.5-Up*7.,
                    End+Away*Tread*.5+Up*H,End-Away*Tread*.5+Up*H,Along*Sign);
                Crowd(Step+Offset+Up*(H+.51),Along,-Away,16,
                      Seed+Row*79+(Sign>0. ? 0 : 17),Row<2);
            }
        }
        Navy.Quad(Rear-Along*Half-Up*7.,Rear+Along*Half-Up*7.,Rear+Along*Half+Up*12.14,
                  Rear-Along*Half+Up*12.14,Away);
        Flag(Anchor-Along*(Half-.68)+Away*(Tread*3.)+Up*6.65,Along,-Away,Seed/24);
        ShanghaiLotus::Flight(Aluminium,Pearl,Amber,Anchor,Along,Away,Tread,false);
        for(double Sign:{-1.,1.})
        {
            auto Handrail=[&](int32 K){
                constexpr double W=.55;
                return Anchor+Along*(Sign*W)+Away*((K-.5)*Tread)+Up*(3.57+K*1.37);
            };
            for(int32 K=0;K<8;++K)
            {
                const FVector A=Handrail(K);
                VenueBrace(Navy,A-Up*1.05,A,.04);
                if(K<7)VenueBrace(Navy,A,Handrail(K+1),.044);
            }
        }
        // Approaching T1, T6 and T11: raked end stringers, upper fences,
        // internal aisles and modular windbreaks in the braking zones.
        for(double Sign:{-1.,1.})
        {
            const FVector U=Anchor+Along*((Half+.052)*Sign);
            const FVector A=U+Up*2.49, B=A+Away*(Tread*7.)+Up*(1.37*7.);
            VenueBrace(Navy,A,B,.127);
            VenueBrace(Cherry,A+Up*1.12,B+Up*1.12,.073);
            for(int32 K=0;K<8;++K)
            {
                const FVector M=U+Away*(K*Tread);
                const double H=2.55+K*1.37;
                VenueBrace(Aluminium,M-Up*6.,M+Up*(H+1.12),.078);
                if(K>=4)
                {
                    const FVector N=M+Along*(Sign*.102);
                    Crystal.Quad(N-Away*.77+Up*.27,N+Away*.77+Up*.27,
                                 N+Away*.77+Up*2.17,N-Away*.77+Up*2.17,Along*Sign);
                }
                // Section-end sun baffles above the glazed concourse.
                if(K>=4 && (Seed==477 || Seed==525 || Seed==1404 ||
                            Seed==1524 || Seed==3021 || Seed==3069))
                {
                    const FVector N=M+Along*(Sign*.126);
                    for(int32 Slat=0;Slat<4;++Slat)
                    {
                        const FVector D=N+Up*(2.52+.53*Slat);
                        const FVector Blade=Up*.19+Along*(Sign*.117);
                        Pearl.Quad(D-Away*.8,D+Away*.8,D+Away*.8+Blade,
                                   D-Away*.8+Blade,Along*Sign-Up*.62);
                    }
                }
            }
        }
        // Rear screen on two masts, with a low fascia facing the track.
        const FVector Toe=Anchor-Away*Tread*.53;
        const FVector L=Toe-Along*Half, R=Toe+Along*Half;
        (Seed%5<2 ? Cherry : Crystal).Quad(L+Up*.85,R+Up*.85,R+Up*2.34,L+Up*2.34,-Away);
        for(double Sign:{-1.,1.})
        {
            const FVector Back=Rear+Along*(Half*Sign*.8);
            VenueBrace(Navy,Back+Up*12.,Back+Up*14.4,.105);
        }
        Crystal.Box(Rear+Up*13.42,{Half,.10,.67},P.yaw);
        Trackside::Lettering(Pearl,Rear+Up*13.42-Away*.14,-Along*Side,-Away,.148);
        for(int32 K=-4;K<=4;++K)
        {
            const FVector Hook=Rear+Along*(K*Half*.245);
            VenueBrace(Navy,Hook+Up*12.13,Hook+Up*14.16,.06);
        }
        Pearl.Box(Rear+Up*14.18,{Half,.13,.085},P.yaw);
    };
    for (int32 I=0;I<ShanghaiLotus::Count;++I)
    {
        Bank(ShanghaiLotus::Station(I,-1.),-1.,700+I*7,I);
        Bank(ShanghaiLotus::Station(I, 1.), 1.,901+I*11,I);
    }
    for (double S : {477.,501.,525.,1404.,1428.,1452.,1476.,1500.,1524.,3021.,3045.,3069.})
        Bank(S,S>3000. ? 1. : -1.,static_cast<int32>(S),-1);

    // Individual lens materials allow the race controller to sequence each pair.
    const auto Line=Circuit.at(0.);
    const FVector Front(-FMath::Cos(Line.yaw),-FMath::Sin(Line.yaw),0);
    const FVector Across(Front.Y,-Front.X,0);
    ShanghaiStartLine::Gantry(Line,Navy,Pearl,Aluminium,Crystal,Jade,Amber);
    // Timing arch. The central recess contains the original five light pairs.
    const FVector Arch=At(Line,0.,7.4)+Front*.641;
    for(double Sign:{-1.,1.})
    {
        const FVector Board=Arch+Across*(Sign*6.71);
        Crystal.Box(Board,{.094,3.78,.591},Line.yaw);
        Trackside::Lettering(Pearl,Board+Front*.11,Across,Front,.132);
        for(int32 I=0;I<4;++I)
            for(int32 J=0;J<4;++J)
            {
                const FVector C=Arch+Across*(Sign*(1.96+I*.259))+Up*((J-1.5)*.26)+Front*.14;
                (I%2==J%2?Navy:Pearl).Quad(C-Across*.13-Up*.13,C+Across*.13-Up*.13,
                    C+Across*.13+Up*.13,C-Across*.13+Up*.13,Front);
            }
    }
    for (int32 K=0; K<5; ++K)
    {
        for (double H : {5.73,6.37})
        {
            const FVector Center=At(Line,(K-2)*.95,H)+Front*.401;
            Navy.Box(Center,{.011,.387,.305},Line.yaw);
            auto Arc=[&](int32 Index)
            {
                const double Angle=Index*UE_DOUBLE_PI/10.;
                return Center+Front*.021+(Across*FMath::Sin(Angle)+Up*FMath::Cos(Angle))*.243;
            };
            for (int32 J=0; J<20; J+=2)
                Signals[K].Quad(Center+Front*.055,Arc(J),Arc(J+1),Arc(J+2),Front);
            Navy.Box(Center+Up*.27+Front*.143,{.161,.31,.022},Line.yaw);
        }
        Signals[K].Upload(Pavement,23+K,Paint,{.042f,.003f,.003f});
    }
    for(auto* Layer:{&Pearl,&Aluminium,&Crystal})ShanghaiPitLight::WhiteTo(*Layer,Layer->Positions.Num());
    Supporters.Upload(Pavement,34,Paint,{.12f,.074f,.066f});
    Navy.Upload(Pavement,18,Paint,{.013f,.022f,.046f});
    Pearl.Upload(Pavement,19,Paint,{.808f,.824f,.842f},.1f,.71f);
    Cherry.Upload(Pavement,20,Paint,{.67f,.021f,.019f});
    Jade.Upload(Pavement,21,Paint,{.013f,.46f,.37f});
    Ochre.Upload(Pavement,22,Paint,{.45f,.252f,.147f});
    Aluminium.Upload(Pavement,28,Paint,{.508f,.558f,.617f},.2f,.35f,.62f);
    Amber.Upload(Pavement,29,Paint,{.977f,.292f,.031f},0.f,.43f,.18f);
    Water.Upload(Pavement,31,Paint,{.032f,.103f,.121f},6.f,.128f,.24f);
    Crystal.Upload(Pavement,30,Paint,{.041f,.077f,.095f},.3f,.18f,.026f);
}
