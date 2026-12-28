// Main grandstand. Station, depth and height are in metres. Keep the
// load-bearing rows, the visible opening and seat occupancy on the same datum.
namespace ShanghaiTribune
{
    constexpr bool Entrance(int32 Bay) { return Bay>=2 && Bay<=28 && Bay%2==0; }
    constexpr bool Passage(int32 Bay,int32 Row) { return Entrance(Bay) && Row>=5 && Row<=6; }
    // The lower seven rows have individual seat pans. Above them the
    // bench and riser form a single terrace. Apply the pan height once.
    constexpr double Riser(int32 Row) {return Row<7 ? 2.+Row*1.32 : 11.56+(Row-7)*1.14;}
    constexpr double Pan(int32 Row) {return Row<7?.422:.48;}
    constexpr double SeatOffset(int32 Row) {return Row<7 ? -15.83-Row*1.45 : -25.95-(Row-7)*1.48;}
    constexpr double HalfDoor=1.82;
    constexpr double Floor=16.12;
    constexpr double Mouth=25.408+1.48*5.;
    // Access bridges meet the back wall between 13 m canopy columns.
    // Align each return with an open span, avoiding the canopy posts.
    constexpr double StairStation(int32 Block)
    {
        constexpr int32 Bay[]={3,5,6,8,9,11,13,14,16,17,19,21,22,24,25,27};
        return -221.+13.*Bay[Block];
    }

    void Portals(const shsim::Circuit& Circuit,FSurface& Navy,FSurface& Pearl,
                 FSurface& Cherry,FSurface& Metal,FSurface& Amber,FSurface& Crystal)
    {
        const FVector Z=FVector::UpVector;
        for(int32 Bay=2;Bay<=28;Bay+=2)
        {
            const auto P=Circuit.at(-221.+13.*Bay);
            const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Y(-X.Y,X.X,0.);
            auto Wall=[&](double U,double D,double H) {return At(P,-D,H)+X*U;};
            auto Face=[&](FSurface& Mat,double U,double D,double H,double W,double Height) {
                const FVector A=Wall(U,D,H),B=X*W,C=Z*Height;
                Mat.Quad(A-B-C,A+B-C,A+B+C,A-B+C,Y);
            };
            // A pair of exposed cheeks returns into the raked slab. The top of
            // the passage meets the underside of the next tier at 18.39 m.
            constexpr double Roof=Floor+2.265;
            constexpr double Back=Mouth+2.95;
            auto Slab=[&](FSurface& Mat,double H,FVector N) {
                Mat.Quad(Wall(-HalfDoor,Mouth,H),Wall(HalfDoor,Mouth,H),
                         Wall(HalfDoor,Back,H),Wall(-HalfDoor,Back,H),N);
            };
            Slab(Metal,Floor,Z);
            Face(Navy,0.,Back,Floor+1.133,HalfDoor,1.135);
            for(double Side:{-1.,1.}) {
                const double Edge=HalfDoor*Side;
                Face(Crystal,Side*.831,Back-.017,Floor+1.011,.783,.998);
                // Two different slopes follow the steps. Leave the centre
                // of the portal completely clear of people and barriers.
                for(int32 I=0;I<2;++I) {
                    const double D=Mouth+I*1.48,H=Floor+(1.+I)*1.14;
                    const FVector A=Wall(Edge,D,H),B=Wall(Edge,D+1.48,H);
                    Cherry.Quad(A-Z*((I+1)*1.14),B-Z*((I+1)*1.14),B+Z*.052,A+Z*.052,-X*Side);
                    const FVector Inner=X*(.176*Side);
                    Pearl.Quad(A+Z*.052,B+Z*.052,B+Z*.052-Inner,A+Z*.052-Inner,Z);
                    VenueBrace(Metal,A-Inner*.5,A-Inner*.5+Z*.871,.044);
                    VenueBrace(Pearl,A-Inner*.5+Z*.871,B-Inner*.5+Z*.871,.047);
                    VenueBrace(Metal,B-Inner*.5,B-Inner*.5+Z*.871,.044);
                    Face(Metal,Edge-.088*Side,D-.035,H-.54,.088,.58);
                }
                const FVector Foot=Wall(Edge-.085*Side,Mouth-.38,Floor);
                VenueBrace(Metal,Foot,Foot+Z*1.01,.048);
                VenueBrace(Pearl,Foot+Z*1.01,Wall(Edge-.085*Side,Mouth,Floor+2.011),.047);
                Face(Amber,Side*.85,Back-.06,Floor+1.83,.45,.045);
            }
            Face(Cherry,0.,Mouth-.07,Roof+.456,HalfDoor,.461);
            Face(Navy,0.,Mouth-.085,Roof+.967,HalfDoor,.054);
            // Give the section sign a real canopy with two recessed downlights.
            Metal.Quad(Wall(-HalfDoor,Mouth-.07,Roof),Wall(HalfDoor,Mouth-.07,Roof),
                       Wall(HalfDoor,Mouth+2.98,Roof+.011),Wall(-HalfDoor,Mouth+2.98,Roof+.011),-Z);
            for(double Side:{-1.,1.}) {
                const FVector C=Wall(.91*Side,Mouth+.45,Roof-.047),A=X*.324,B=Y*.14;
                Pearl.Quad(C-A-B,C+A-B,C+A+B,C-A+B,-Z);
                const FVector Toe=Wall(HalfDoor*Side,Mouth-.07,Roof);
                Metal.Quad(Toe,Toe+Z*.917,Toe+Z*.917-Y*3.041,Toe-Y*3.041,-X*Side);
            }
            const double Level=Roof+.917;
            Metal.Quad(Wall(-HalfDoor,Mouth-.07,Level),Wall(HalfDoor,Mouth-.07,Level),
                       Wall(HalfDoor,Mouth+2.96,Level),Wall(-HalfDoor,Mouth+2.96,Level),Z);
            // White seven-segment digits, viewed from the pit wall.
            constexpr int32 Digits[]={63,6,91,79,102,109,125,7,127,111};
            for(int32 I=0;I<2;++I) {
                const int32 Mask=Digits[(Bay/2)/(I?1:10)%10];
                for(int32 K=0;K<7;++K)if(Mask & (1<<K)) {
                    constexpr double U[]={0,-1,-1,0,1,1,0}, V[]={2,1,-1,-2,-1,1,0};
                    const bool Bar=K==0 || K==3 || K==6;
                    Face(Pearl,(I?-.241:.241)+U[K]*.143,Mouth-.113,
                         Roof+.452+V[K]*.144,Bar?.127:.036,Bar?.036:.121);
                }
            }
            for(double Side:{-1.,1.}) {
                Face(Amber,Side*1.22,Mouth-.114,Roof+.451,.436,.042);
                Face(Pearl,Side*1.22,Mouth-.114,Roof+.313,.436,.02);
            }
        }
    }

    // Exterior curtain wall. Reuse the actual stair centres and landing
    // heights. The service band above the fourth floor has no stair doors.
    constexpr double Entry=.086,Storey=(Floor-Entry)/3.,LandingX=-3.513;
    void Concourse(const shsim::Circuit& Circuit,FSurface& Navy,FSurface& Pearl,
                   FSurface& Metal,FSurface& Glass,FSurface& Cherry,FSurface& Jade)
    {
        const FVector Z=FVector::UpVector;
        for(int32 Bay=0;Bay<31;++Bay) {
            const double S=-221.+13.*Bay;
            bool bStair=false;
            for(int32 I=0;I<16;++I)if(StairStation(I)==S)bStair=true;
            const auto P=Circuit.at(S);
            const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Out(X.Y,-X.X,0.);
            const FVector Wall=At(P,-49.68,Entry);
            auto Sheet=[&](FSurface& Mat,FVector Centre,double W,double H) {
                const FVector U=X*W,V=Z*H;
                Mat.Quad(Centre-U-V,Centre+U-V,Centre+U+V,Centre-U+V,Out);
            };
            auto Sill=[&](FSurface& Mat,FVector C,double W,double D) {
                const FVector L=C-X*W,R=C+X*W;
                Mat.Quad(L,R,R+Out*D,L+Out*D,Z);
                Mat.Quad(L-Z*.108,R-Z*.108,R+Out*D-Z*.108,L+Out*D-Z*.108,-Z);
                Sheet(Metal,C+Out*D-Z*.054,W,.054);
            };
            // Deep mullions. The centre mullion is concealed by the primary
            // roof pier. Run the jambs continuously to the clerestory.
            for(double Sign:{-1.,1.})for(int32 I=0;I<=3;++I) {
                const FVector A=Wall+X*(Sign*(.732+I*1.854));
                const FVector B=A+Z*26.644;
                for(double Side:{-1.,1.}) {
                    const FVector U=X*(Side*.058);
                    Metal.Quad(A+U,B+U,B+U+Out*.18,A+U+Out*.18,X*Side);
                }
                Sheet(Pearl,A+Out*.18+Z*13.322,.058,13.322);
            }
            for(int32 Level=0;Level<5;++Level) {
                const FVector Base=Wall+Z*(Level*Storey);
                for(double Sign:{-1.,1.})for(int32 I=0;I<3;++I) {
                    const FVector C=Base+X*(Sign*(1.659+I*1.854));
                    Sheet(Glass,C+Out*.049+Z*3.517,.91,.655);
                    if(!bStair || Sign>0. || I!=1 || Level==4) {
                        Sheet(Glass,C+Out*.049+Z*1.736,.91,1.013);
                        Sheet(Metal,C+Out*.102+Z*.51,.924,.211);
                        continue;
                    }
                    // Twin glazed doors with toe guards, handles, a recessed
                    // lintel and a projecting eyebrow above the landing.
                    for(double Edge:{-1.,1.}) {
                        const FVector Leaf=C+X*(Edge*.403);
                        Sheet(Metal,C+X*(Edge*.826)+Out*.183+Z*1.195,.055,1.195);
                        Sheet(Glass,Leaf+Out*.103+Z*1.285,.382,1.039);
                        Sheet(Pearl,Leaf+Out*.127+Z*.121,.386,.117);
                        Sheet(Metal,C+X*(Edge*.093)+Out*.189+Z*1.103,.031,.304);
                        Sheet(Pearl,Leaf+Out*.149+Z*1.11,.32,.035);
                    }
                    Sheet(Metal,C+Out*.149+Z*1.186,.023,1.186);
                    Sheet(Pearl,C+Out*.165+Z*2.37,.889,.048);
                    Sheet(Jade,C+Out*.172+Z*2.576,.853,.155);
                    Sheet(Pearl,C+Out*.205+Z*2.574,.279,.041);
                    Sill(Pearl,C+Z*2.858,1.097,1.192);
                    Sill(Metal,C+Z*.003,.836,.348);
                }
                Sheet(Pearl,Base+Out*.116+Z*2.803,6.49,.05);
                Sheet(Metal,Base+Out*.078+Z*4.542,6.493,.337);
                Sheet(Level==3 ? Cherry : Navy,Base+Out*.142+Z*4.994,6.496,.115);
                Sill(Pearl,Base+Z*5.225,6.494,.421);
            }
            // Keep the tower junctions and every stair approach clear.
            // The service pockets alternate with the 16 escape stairs.
            if(!bStair && Bay>=3 && Bay<=27){
                for(double Sign:{-1.,1.}){
                    const FVector Door=Wall+X*(Sign*3.513);
                    // Projecting entry portal with two metal-capped sliding
                    // leaves. The outer pair of cheeks support the canopy.
                    Sheet(Navy,Door+Out*.207+Z*1.448,1.434,1.462);
                    for(double Side:{-1.,1.}){
                        const FVector C=Door+X*(Side*.646);
                        Sheet(Glass,C+Out*.236+Z*1.322,.608,1.275);
                        Sheet(Metal,C+Out*.253+Z*.173,.633,.131);
                        Sheet(Pearl,C+Out*.263+Z*1.029,.621,.056);
                        Sheet(Cherry,C+Out*.266+Z*1.151,.621,.033);
                        const FVector Handle=C-X*(Side*.478)+Out*.339;
                        VenueBrace(Pearl,Handle+Z*.778,Handle+Z*1.436,.027);
                        for(double Height:{.791,1.423})
                            VenueBrace(Navy,Handle+Z*Height,Handle+Z*Height-Out*.119,.022);
                        const FVector D=Door+X*(Side*1.398);
                        Metal.Box(D+Z*1.534+Out*.365,{.085,.231,1.541},P.yaw);
                        const FVector Seat=Door+X*(Side*2.224)+Out*3.174;
                        Metal.Box(Seat+Z*.081,{.198,.198,.21},P.yaw);
                        VenueBrace(Pearl,Seat+Z*.194,Seat+Z*3.73,.083);
                        VenueBrace(Navy,Seat+Z*2.37,Seat+Z*3.627-Out*1.262,.056);
                    }
                    // Glazed canopy in seven bays. Support the rear edge
                    // independently of the existing curtain wall pressure caps.
                    const FVector Deck=Door+Z*3.716;
                    Sill(Glass,Deck,2.741,3.648);
                    for(int32 I=-3;I<=3;++I){
                        const FVector C=Deck+X*(I*.906);
                        VenueBrace(Metal,C-Z*.148,C+Out*3.624-Z*.148,.058);
                        if(I%2==0)
                            Pearl.Box(C+Out*1.864-Z*.217,{.068,1.122,.034},P.yaw);
                    }
                    VenueBrace(Navy,Deck-X*2.712+Out*3.177-Z*.25,Deck+X*2.712+Out*3.177-Z*.25,.094);
                    Sheet(Cherry,Deck+Out*3.668-Z*.163,2.741,.159);
                    Sheet(Pearl,Deck+Out*3.676-Z*.031,2.749,.031);
                    // Gate number and direction bars, visible from the
                    // courtyard path. Numbered separately from stair exits.
                    const FVector Plaque=Door+Out*.343+Z*2.979;
                    Sheet(Cherry,Plaque,1.332,.318);
                    constexpr int32 Glyphs[]={63,6,91,79,102,109,125,7,127,111};
                    const int32 Gate=Bay*2+(Sign>0.?2:1);
                    for(int32 I=0;I<2;++I)for(int32 K=0;K<7;++K) {
                        constexpr double U[]={0,-1,-1,0,1,1,0},V[]={2,1,-1,-2,-1,1,0};
                        const bool Horizontal=K==0 || K==3 || K==6;
                        if(Glyphs[Gate/(I?1:10)%10] & (1<<K))
                            Sheet(Pearl,Plaque+Out*.016+X*((I?.159:-.159)+U[K]*.105)+Z*(V[K]*.11),
                                  Horizontal?.091:.021,Horizontal?.021:.088);
                    }
                    for(double Side:{-1.,1.})
                        Sheet(Pearl,Plaque+Out*.02+X*(Side*.857),.413,.057);
                    // Separate bollards with retroreflective collars on
                    // the forecourt side of the doors. No collision bodies.
                    for(double Side:{-1.,1.}){
                        const FVector Foot=Door+Out*4.333+X*(Side*1.416);
                        Metal.Box(Foot+Z*.472,{.113,.113,.638},P.yaw);
                        Cherry.Box(Foot+Z*.944,{.128,.128,.086},P.yaw);
                        Pearl.Box(Foot+Z*1.103,{.127,.127,.024},P.yaw);
                    }
                }
            }
            // Recessed mechanical floor above the public concourse.
            // Implicit room zones determine the amount of solar shading.
            for(double Sign:{-1.,1.}){
                const FVector C=Wall+X*(Sign*3.513);
                for(int32 I=1;I<=3;++I) {
                    if((Bay+I+(Sign>0.?2:0))%5>=2)continue;
                    const FVector L=C+Z*(I*Storey+4.261);
                    Sheet(Navy,L+Out*.211-Z*.483,2.711,.48);
                    for(int32 K=0;K<4;++K){
                        const FVector A=L+Out*.215-Z*(.225*K)-X*2.713;
                        const FVector B=A+X*5.426,F=Out*.167-Z*.185;
                        Metal.Quad(A,B,B+F,A+F,Out+Z*.90);
                        Pearl.Quad(A+F,B+F,B+F-Z*.038,A+F-Z*.038,Out);
                    }
                }
                const FVector Vent=C+Out*.215+Z*24.391;
                Sheet(Navy,Vent,2.69,.696);
                for(int32 J=-2;J<=2;++J){
                    const FVector A=Vent+Z*(.254*J+.082)-X*2.618;
                    const FVector B=A+X*5.236,F=Out*.159-Z*.15;
                    Metal.Quad(A,B,B+F,A+F,Out+Z);
                    Sheet(Pearl,(A+B)*.5+F,2.62,.031);
                }
            }
            // Shadow gap and coping connect the curtain wall to the rear
            // glazing. The feet of the clerestory fins land on this beam.
            Sill(Metal,Wall+Z*26.758,6.498,2.112);
            Sheet(Metal,Wall+Z*26.395+Out*2.112,6.497,.25);
        }
    }

    // Six return flights connect the four levels. The 16 switchbacks
    // stand outside the main columns, clear of the two bridge drums.
    void Stairs(const shsim::Circuit& Circuit,FSurface& Navy,FSurface& Pearl,
                FSurface& Metal,FSurface& Crystal)
    {
        const FVector Z=FVector::UpVector;
        for(int32 Block=0;Block<16;++Block) {
            const auto P=Circuit.at(StairStation(Block));
            const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            const FVector Y(-X.Y,X.X,0.);
            const FVector Base=At(P,-57.1,Entry);
            constexpr double Run=5.44,Rise=Storey*.5;
            for(double End:{-1.,1.})for(double Edge:{-1.,1.}) {
                const FVector Post=Base+X*(End*4.23)+Y*(Edge*1.647);
                Metal.Box(Post-Z*.359,{.312,.312,.608},P.yaw);
                VenueBrace(Navy,Post-Z*1.18,Post+Z*(6.*Rise+1.11),.126);
            }
            // A braced outer cage carries wind loads around the flights.
            // Keep clear of the access bridges on the opposite face.
            for(int32 I=0;I<3;++I){
                const FVector A=Base-Y*1.786+Z*(Storey*I);
                const FVector B=A+Z*Storey;
                for(double S:{-1.,1.}) {
                    const FVector Start=A+X*(4.23*S);
                    VenueBrace(Metal,Start,B-X*(4.23*S),.049);
                    const FVector Pad=Start+Z*.118-Y*.069,W=X*.173,H=Z*.188;
                    Metal.Quad(Pad-W-H,Pad+W-H,Pad+W+H,Pad-W+H,-Y);
                }
                VenueBrace(Pearl,B-X*4.23,B+X*4.23,.077);
                const FVector Plate=(A+B)*.5-Y*.074;
                auto SignPanel=[&](FSurface& Mat,double HalfW,double HalfH,double Offset){
                    const FVector C=Plate-Y*Offset,W=X*HalfW,H=Z*HalfH;
                    Mat.Quad(C-W-H,C+W-H,C+W+H,C-W+H,-Y);
                };
                SignPanel(Navy,.484,.244,.054);
                SignPanel(Crystal,.431,.201,.072);
                SignPanel(Pearl,.242,.045,.101);
            }
            for(int32 FloorIndex=0;FloorIndex<=6;++FloorIndex) {
                const double Sign=FloorIndex%2 ? -1. : 1.;
                const FVector Start=Base+Z*(FloorIndex*Rise)-X*(Sign*Run*.5);
                const FVector Landing=Base+Z*(FloorIndex*Rise)+X*(Sign*LandingX);
                Metal.Box(Landing-Z*.117,{.794,1.687,.116},P.yaw);
                const FVector Seat=Landing-X*(Sign*.717)-Z*.298;
                if(FloorIndex>0)VenueBrace(Navy,Seat-Y*1.771,Seat+Y*1.771,.103);
                // Every other landing returns to an access door. Support the
                // landing off the two outside posts, with an exposed parapet.
                if(FloorIndex%2==0) {
                    Metal.Box(Landing+Y*4.566-Z*.117,{.794,2.892,.116},P.yaw);
                    for(double Edge:{-1.,1.}) {
                        const FVector L=Landing+X*(Edge*.751);
                        VenueBrace(Navy,L+Y*1.63+Z,L+Y*7.34+Z,.059);
                        VenueBrace(Navy,L+Y*4.45,L+Y*4.45+Z,.059);
                        if(FloorIndex>0)VenueBrace(Metal,L+Y*1.632-Z*.279,L+Y*7.49-Z*.279,.074);
                    }
                }
                const FVector C=Landing-X*(.765*Sign);
                VenueBrace(Pearl,C-Y*1.664+Z,C+Y*1.664+Z,.068);
                if(FloorIndex==6)continue;
                const FVector Foot=Start-Y*(Sign*.84);
                const FVector Step=X*(Run*Sign/16.);
                const FVector Riser=Z*(Rise/16.);
                const FVector Width=Y*.786;
                for(int32 I=0;I<16;++I) {
                    const FVector A=Foot+(Step+Riser)*I, B=A+Riser;
                    Metal.Quad(A-Width,A+Width,B+Width,B-Width,-X*Sign);
                    Pearl.Quad(B-Width,B+Width,B+Step+Width,B+Step-Width,Z);
                }
                const FVector Head=Foot+Step*16.+Z*Rise;
                Navy.Quad(Foot-Width,Foot+Width,Head+Width,Head-Width,-Z);
                for(double Side:{-1.,1.}) {
                    const FVector A=Foot+Width*Side,B=Head+Width*Side;
                    Crystal.Quad(A,B,B+Z*.995,A+Z*.995,Y*Side);
                    VenueBrace(Metal,A,B,.089);
                    VenueBrace(Pearl,A+Z,B+Z,.056);
                }
            }
        }
    }
}
