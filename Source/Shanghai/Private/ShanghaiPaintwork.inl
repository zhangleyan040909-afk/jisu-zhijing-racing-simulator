// Included inside ShanghaiCoachwork. FSurface stores positions in centimetres.
// Keep a private list of the outward-facing triangles of one panel at a time.
// This prevents graphics from leaking through scoops or wrapping onto the floor.
using FPrintPoint=shsim::coachwork::transfer::XY;
using FPrintWeights=shsim::coachwork::transfer::Weight;
struct FCarPanel
{
    struct FFacet
    {
        shsim::coachwork::transfer::Triangle Screen;
        FVector P[3], N[3];
        double MinX,MaxX,MinZ,MaxZ;
    };
    const double Side;
    const FVector Offset;
    std::vector<FFacet> Faces;
    FCarPanel(const FSurface& Skin,int32 FirstIndex,double Sign,bool Top=false,int32 LastIndex=-1)
        :Side(Sign),Offset(Top?FVector(0.,0.,.1):FVector(0.,Sign*.1,0.))
    {
        const int32 End=LastIndex<0?Skin.Indices.Num():FMath::Min(LastIndex,Skin.Indices.Num());
        Faces.reserve((End-FirstIndex)/5);
        for(int32 I=FirstIndex;I<End;I+=3)
        {
            const int32 A=Skin.Indices[I],B=Skin.Indices[I+1],C=Skin.Indices[I+2];
            const FVector U=Skin.Positions[A],V=Skin.Positions[B],W=Skin.Positions[C];
            auto Project=[&](const FVector& T){return FPrintPoint{T.X*.01,(Top?-T.Y:T.Z)*.01};};
            const FPrintPoint P=Project(U),Q=Project(V),R=Project(W);
            const shsim::coachwork::transfer::Triangle Screen(P,Q,R);
            if(Screen.area*Side<1.e-10)continue;
            Faces.push_back({Screen,{U,V,W},{Skin.Normals[A],Skin.Normals[B],Skin.Normals[C]},
                std::min({P.x,Q.x,R.x}),std::max({P.x,Q.x,R.x}),
                std::min({P.y,Q.y,R.y}),std::max({P.y,Q.y,R.y})});
        }
    }
    void Triangle(FSurface& Paint,double Millimetres,FPrintPoint A,FPrintPoint B,FPrintPoint C) const
    {
        const double MinX=std::min({A.x,B.x,C.x}),MaxX=std::max({A.x,B.x,C.x});
        const double MinZ=std::min({A.y,B.y,C.y}),MaxZ=std::max({A.y,B.y,C.y});
        const double Orient=shsim::coachwork::transfer::cross(B-A,C-A)*Side;
        if(std::abs(Orient)<1.e-11)return;
        if(Orient<0.)Swap(B,C);
        for(const auto& Face:Faces)
        {
            if(MinX>=Face.MaxX || MaxX<=Face.MinX || MinZ>=Face.MaxZ || MaxZ<=Face.MinZ)continue;
            Face.Screen.clip(A,B,C,[&](FPrintWeights I,FPrintWeights J,FPrintWeights K){
                const int32 Base=Paint.Positions.Num();
                for(const FPrintWeights W:{I,J,K})
                {
                    auto Blend=[&](const FVector* V){return V[0]*W.a+V[1]*W.b+V[2]*W.c;};
                    Paint.Positions.Add(Blend(Face.P)+Offset*Millimetres);
                    Paint.Normals.Add(Blend(Face.N).GetSafeNormal(1.e-20));
                }
                Paint.Indices.Append({Base,Base+1,Base+2});
            });
        }
    }
};

struct FPanelInk
{
    const FCarPanel& Panel;
    FSurface& Paint;
    double Lift;
    void Quad(FPrintPoint A,FPrintPoint B,FPrintPoint C,FPrintPoint D,FVector = FVector::ZeroVector) const
    {
        Panel.Triangle(Paint,Lift,A,B,C);
        Panel.Triangle(Paint,Lift,A,C,D);
    }
    void Disk(FPrintPoint Centre,double Radius,int32 Steps) const
    {
        auto Rim=[&](int32 K){
            const double Angle=K*(2.*UE_DOUBLE_PI/Steps);
            return Centre+FPrintPoint{Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle)};
        };
        for(int32 K=0;K<Steps;++K)
            Panel.Triangle(Paint,Lift,Centre,Rim(K),Rim(K+1));
    }
    template<typename Profile>
    void Stripe(int32 Steps,Profile Sample)const
    {
        for(int32 K=0;K<Steps;++K)
        {
            const double L=double(K)/Steps,R=double(K+1)/Steps;
            Quad(Sample(L,0.),Sample(R,0.),Sample(R,1.),Sample(L,1.));
        }
    }
};

// Two-colour silkscreen tracing the project's own Content/Brand/Logo.png.
// Project each shape onto the source triangles. Display the mark in vehicle
// space, independent of the screen-space garage overlay.
template<class Frame>
void ShanghaiBadge(const FCarPanel& Panel,FSurface& Light,FSurface& Flash,Frame P)
{
    const FPanelInk Base{Panel,Light,.83},Tip{Panel,Flash,.85};
    Base.Quad(P(.345,.682),P(.488,.118),P(.617,.024),P(.455,.664));
    Base.Quad(P(.524,.32),P(.850,.32),P(.814,.448),P(.487,.448));
    Base.Quad(P(.006,.947),P(.088,.778),P(.853,.668),P(.823,.708));
    Tip.Quad(P(.025,.998),P(.849,.747),P(.865,.859),P(.214,.998));
    Tip.Quad(P(.849,.747),P(.886,.73),P(.936,.797),P(.865,.859));
    Tip.Quad(P(.886,.73),P(.918,.668),P(.998,.638),P(.936,.797));
    Tip.Quad(P(.918,.668),P(.914,.628),P(.974,.579),P(.998,.638));
    Tip.Quad(P(.914,.628),P(.670,.532),P(.763,.541),P(.974,.579));
}

// Pressure pickups and a detachable access lid. Keep all fasteners, seal
// and identification graphics in the existing car material sections.
void Scuttle(const FCarPanel& Bridge,FSurface& Carbon,FSurface& Flash,
             FSurface& Ink,FSurface& Alloy,FSurface& Dark,int32 Team)
{
    FPanelInk Seal{Bridge,Dark,.54},Screw{Bridge,Alloy,.82},Key{Bridge,Carbon,1.04};
    for(double S:{-1.,1.})
    {
        Seal.Quad({.414,.103*S},{.947,.085*S},{.947,.087*S},{.414,.105*S});
        Seal.Quad({.414,.103*S},{.367,.058*S},{.367,.061*S},{.414,.105*S});
        Seal.Quad({.947,.085*S},{.986,.049*S},{.986,.052*S},{.947,.087*S});
        for(const double X:{.431,.920})
        {
            const FPrintPoint Pin{X,S*(X>.7?.070:.088)};
            Seal.Disk(Pin,.009,12);
            Screw.Disk(Pin,.0064,12);
            Key.Quad(Pin+FPrintPoint{-.004,-.001},Pin+FPrintPoint{.004,-.001},
                     Pin+FPrintPoint{.004,.001},Pin+FPrintPoint{-.004,.001});
        }
    }
    Seal.Quad({.365,-.061},{.367,-.061},{.367,.061},{.365,.061});
    Seal.Quad({.986,-.052},{.988,-.052},{.988,.052},{.986,.052});
    FPanelInk Name{Bridge,Team==1?Carbon:Ink,.82};
    TeamWord(Name,Team,[&](double U,double V){
        return FPrintPoint{1.028+.00525*V,(U-.50)*.304};
    },{0,0,1});
    // Circled electrical isolator and contrasting arrow behind the pitot.
    const FPanelInk Alert{Bridge,Flash,1.18};
    const FPrintPoint C{.605,.056};
    Screw.Disk(C,.022,20);
    Key.Disk(C,.018,20);
    Alert.Quad(C+FPrintPoint{-.013,.003},C+FPrintPoint{-.012,.010},
               C+FPrintPoint{.003,-.001},C+FPrintPoint{-.002,-.008});
    Alert.Quad(C+FPrintPoint{.003,.008},C+FPrintPoint{.014,-.006},
               C+FPrintPoint{.013,-.009},C+FPrintPoint{-.003,.001});
}

// A hand-designed racing motif. The sun sits on the continuous cooling
// shoulder, with ruby and yellow tapered cuts sweeping into the aft duct.
void SplitCooler(FSurface& Paint,FSurface& Carbon,FSurface& Shade,FSurface& Red,
                 FSurface& Gold,FSurface& Metal,double Side,bool Simple)
{
    using FShoulder=shsim::coachwork::CoolingShoulder;
    const FShoulder Shape;
    const int32 Step=Simple?2:1;
    const int32 Start=Paint.Indices.Num();
    ClosedRings(FShoulder::rows/Step,FShoulder::around/Step,false,
        [&](int32 I,int32 J){return Shape.sample(I*Step,J*Step,Side);},
        [&](int32,int32)->FSurface&{return Paint;});
    const FCarPanel Panel(Paint,Start,Side);
    const FPanelInk Sun{Panel,Gold,.8},Slash{Panel,Red,1.54};
    Sun.Disk({-1.046,.776},.119,Simple?20:44);
    // Original angular silhouette, oriented in the direction of travel on
    // both sides. Each pair draws the far and near contour of a painted
    // stroke. Taper the legs and tail independently of the main body.
    struct CrossCut {FPrintPoint Upper,Lower;};
    auto Brush=[&](std::initializer_list<CrossCut> Cuts){
        auto Prev=Cuts.begin();
        for(auto It=Prev+1;It!=Cuts.end();++It,++Prev)
            Slash.Quad(Prev->Upper,It->Upper,It->Lower,Prev->Lower);
    };
    Brush({{{-1.265,.749},{-1.246,.713}},{{-1.220,.793},{-1.204,.704}},
           {{-1.173,.797},{-1.158,.731}},{{-1.116,.789},{-1.116,.739}},
           {{-1.059,.810},{-1.058,.727}},{{-1.000,.844},{-.997,.706}},
           {{-.965,.850},{-.970,.711}},{{-.907,.829},{-.924,.735}},
           {{-.854,.782},{-.900,.710}},{{-.805,.739},{-.863,.696}},
           {{-.808,.715},{-.828,.697}}});
    Brush({{{-1.215,.744},{-1.194,.703}},{{-1.301,.713},{-1.283,.693}},
           {{-1.338,.698},{-1.322,.682}},{{-1.427,.642},{-1.411,.636}}});
    Brush({{{-1.259,.743},{-1.240,.718}},{{-1.340,.702},{-1.342,.694}},
           {{-1.387,.707},{-1.383,.695}},{{-1.426,.688},{-1.419,.680}}});
    Brush({{{-.989,.753},{-1.033,.729}},{{-1.058,.690},{-1.094,.695}},
           {{-.972,.664},{-.986,.654}},{{-.938,.647},{-.952,.637}}});
    Brush({{{-.960,.754},{-1.003,.714}},{{-.955,.688},{-.974,.683}},
           {{-.861,.657},{-.871,.648}},{{-.829,.657},{-.843,.644}}});
    Brush({{{-.877,.776},{-.901,.755}},{{-.825,.801},{-.822,.782}},
           {{-.769,.854},{-.781,.829}}});
    Slash.Quad({-.893,.801},{-.857,.827},{-.844,.851},{-.883,.838});
    if(!Simple)
    {
        Brush({{{-1.229,.788},{-1.236,.773}},{{-1.288,.792},{-1.300,.785}},
               {{-1.321,.773},{-1.325,.762}},{{-1.362,.760},{-1.357,.751}}});
        const FPanelInk Light{Panel,Gold,1.84};
        Light.Quad({-.881,.759},{-.858,.751},{-.861,.745},{-.873,.746});
        Light.Quad({-.831,.724},{-.816,.729},{-.816,.723},{-.826,.719});
        Light.Quad({-.990,.828},{-.936,.816},{-.909,.787},{-.941,.804});
        Light.Quad({-1.243,.753},{-1.219,.778},{-1.167,.786},{-1.208,.775});
        const FPanelInk Trim{Panel,Carbon,.55};
        Trim.Quad({-.797,.852},{-.796,.851},{-.748,.688},{-.750,.688});
        const FPanelInk Stud{Panel,Metal,.98};
        Stud.Disk({-.793,.836},.004,10);
        Stud.Disk({-.765,.735},.004,10);
    }
    // The rolled rear relief rests on the terminal ring. Recess the grille
    // into the lip in the -X facing plane, independently of body shading.
    const auto& End=Shape.keys[0];
    const FVector Centre(End.x,Side*End.y,End.z);
    auto Vertex=[&](int32 J,double Scale,double Setback){
        const auto P=Shape.sample(0,J,Side);
        return Centre+(FVector(P.x,P.y,P.z)-Centre)*Scale-FVector(Setback,0.,0.);
    };
    for(int32 J=0;J<FShoulder::around;J+=Step)
    {
        const int32 K=J+Step;
        const FVector A=Vertex(J,1.,0.),B=Vertex(K,1.,0.);
        const FVector C=Vertex(K,.87,.008),D=Vertex(J,.87,.008);
        Carbon.Quad(A,B,C,D,{-1,0,0});
        Carbon.Quad(D,C,Vertex(K,.80,.0015),Vertex(J,.80,.0015),Centre-A);
        if((J/Step)%2==0)
            Shade.Quad(Centre-FVector(.0015,0.,0.),Vertex(J,.80,.0015),
                       Vertex(K,.80,.0015),Vertex(K+Step,.80,.0015),{-1,0,0});
    }
    if(!Simple)
        for(int32 K=-2;K<=2;++K)
        {
            const FVector A=Centre+FVector(-.003,.028*K,-.030);
            const FVector H(.0005,0.,.060),W(0.,.002,0.);
            Carbon.Quad(A,A+W,A+H+W,A+H,{-1,0,0});
        }
}

FPrintPoint TapePoint(const shsim::coachwork::studio::Stripe (&Tape)[37],double U,double V)
{
    const int32 I=std::clamp(static_cast<int32>(U*36.+.5),0,36);
    const auto& At=Tape[I];
    return {At.x,At.z+At.width*V};
}

// Draw a filled, sloping display face on the existing side-panel
// triangle carrier. The counters follow concentric elliptical arcs;
// joins between the horizontal and vertical stems share an edge.
void StudioFlankWord(const FPanelInk& Ink,double Side,int32 Team)
{
    constexpr double Stroke=1.46;
    constexpr const char* Words[]={"RED BULL","MERCEDES","FERRARI"};
    const int32 Count=Team==2?7:8;
    for(int32 Letter=0;Letter<Count;++Letter)
    {
        auto At=[&](double U,double V){
            const double T=(Letter+.5+(U-3.25)*.105)/Count;
            if(Team==1)
            {
                const double X=-.320+Side*((T-.5)*.890+.021*(1.-V*.1));
                return FPrintPoint{X,.459+X*.075-.0107*V};
            }
            if(Team==2)
            {
                const double X=-.265+Side*((T-.5)*.880+.016*(1.-V*.1));
                return FPrintPoint{X,.462+X*.071-.0118*V};
            }
            const double X=-.301+Side*((T-.5)*.97+.016-.00165*V);
            return FPrintPoint{X,.479+.107*X-.0112*V};
        };
        auto Block=[&](double L,double Top,double R,double Bottom){
            Ink.Quad(At(L,Top),At(R,Top),At(R,Bottom),At(L,Bottom));
        };
        auto Arc=[&](double X,double Y,double W,double H,double Start=-.5,double Sweep=1.){
            auto P=[&](int32 I,double Inset){
                const double A=UE_DOUBLE_PI*(Start+Sweep*I/16.);
                return At(X+(W-Inset)*std::cos(A),Y+(H-Inset)*std::sin(A));
            };
            for(int32 I=0;I<16;++I)
                Ink.Quad(P(I,0.),P(I+1,0.),P(I+1,Stroke),P(I,Stroke));
        };
        auto Bowl=[&](double Top,double Bottom,double X){
            Block(Stroke,Top,X,Top+Stroke);
            Block(Stroke,Bottom-Stroke,X,Bottom);
            Arc(X,(Top+Bottom)*.5,6.5-X,(Bottom-Top)*.5);
        };
        const char Glyph=Words[Team][Letter];
        if(Glyph=='R' || Glyph=='E' || Glyph=='F' || Glyph=='D' ||
           Glyph=='B' || Glyph=='L' || Glyph=='M')Block(0.,0.,Stroke,10.);
        switch(Glyph)
        {
        case 'R':
            Bowl(0.,5.82,3.88);
            Ink.Quad(At(2.42,5.82),At(4.22,5.82),At(6.74,10.),At(4.94,10.));
            break;
        case 'E':case 'F':
            Block(Stroke,0.,6.5,Stroke);Block(Stroke,4.27,5.9,5.73);
            if(Glyph=='E')Block(Stroke,10.-Stroke,6.5,10.);
            break;
        case 'D':Bowl(0.,10.,2.97);break;
        case 'B':Bowl(0.,5.,3.99);Bowl(5.,10.,3.84);break;
        case 'U':
            Block(0.,0.,Stroke,6.76);Block(6.5-Stroke,0.,6.5,6.76);
            Arc(3.25,6.76,3.25,3.24,0.);break;
        case 'C':Arc(3.35,5.,3.35,5.,.19,1.62);break;
        case 'M':
            Block(6.5-Stroke,0.,6.5,10.);
            Ink.Quad(At(Stroke,0.),At(3.25,3.94),At(3.25,6.96),At(Stroke,3.08));
            Ink.Quad(At(6.5-Stroke,0.),At(3.25,3.94),At(3.25,6.96),At(6.5-Stroke,3.08));
            break;
        case 'S':
            Arc(2.76,2.865,2.76,2.865,.5);
            Block(2.76,0.,6.32,Stroke);Block(2.76,4.27,3.74,5.73);
            Arc(3.74,7.135,2.76,2.865);
            Block(.18,10.-Stroke,3.74,10.);
            break;
        case 'A':
            Ink.Quad(At(2.45,0.),At(4.05,0.),At(4.54,2.),At(1.96,2.));
            Ink.Quad(At(1.96,2.),At(3.25,2.),At(1.55,10.),At(0.,10.));
            Ink.Quad(At(3.25,2.),At(4.54,2.),At(6.5,10.),At(4.95,10.));
            Ink.Quad(At(2.4,6.),At(4.1,6.),At(4.41025,7.46),At(2.08975,7.46));
            break;
        case 'I':
            Block(.6,0.,5.9,Stroke);Block(2.52,Stroke,3.98,10.-Stroke);Block(.6,10.-Stroke,5.9,10.);
            break;
        case 'L':Block(Stroke,10.-Stroke,6.5,10.);break;
        default:break;
        }
    }
}

void BlueFlank(const FCarPanel& Panel,FSurface& Gold,FSurface& Red,FSurface& Ink,bool Simple)
{
    const FPanelInk Edge{Panel,Gold,.8},Flash{Panel,Red,.8};
    // Preserve a clear field for the name. In projected metres the letters
    // keep the same stroke width across non-uniform station spacing.
    auto Latch=[](double U,double V){
        return TapePoint(shsim::coachwork::studio::RB20Tape,U,V);
    };
    Flash.Stripe(36,[&](double U,double V){return Latch(U,V*.72);});
    Edge.Stripe(36,[&](double U,double V){return Latch(U,.72+V*.28);});
    const double Side=Panel.Side;
    FPanelInk Name{Panel,Ink,1.22};
    if(!Simple)StudioFlankWord(Name,Side,0);
    else TeamWord(Name,0,[&](double U,double V){
        const double X=-.303+Side*((U-.5)*.970+.018*(1.-V*.1));
        return FPrintPoint{X,.479+X*.107-.0112*V};
    },{0,Side,0});
    auto Return=[](double U,double V){
        return FPrintPoint{-.983+1.144*U,.203+.100*U+.024*U*U+V*(.004+.023*std::sin(UE_DOUBLE_PI*U))};
    };
    Flash.Stripe(24,[&](double U,double V){return Return(U,V*.58);});
    Edge.Stripe(24,[&](double U,double V){return Return(U,.58+V*.42);});
    if(!Simple)
    {
        for(int32 K=0;K<4;++K)
        {
            const double X=.204+.027*K;
            const double Z=.468+.008*K;
            (K==3?Edge:Flash).Quad({X,Z},{X+.018,Z+.003},{X+.028,Z-.031},{X+.010,Z-.034});
        }
    }
}

// Long polished shoulder and dark side in projection. A tapered aqua sweep
// follows the increasing upward curvature towards the mouth, then peels
// away to reveal the uncovered front of the floor.
void W15Flank(const FCarPanel& Panel,FSurface& Silver,FSurface& Aqua,
              FSurface& Alloy,FSurface& Ink,bool Simple)
{
    const FPanelInk Belt{Panel,Aqua,1.0},Top{Panel,Silver,.65},Edge{Panel,Alloy,.82};
    auto Arch=[](double T,double V){
        return TapePoint(shsim::coachwork::studio::W15Tape,T,V);
    };
    Belt.Stripe(36,Arch);
    Top.Stripe(36,[&](double T,double V){
        const auto At=Arch(T,1.);
        return FPrintPoint{At.x,At.y+V*(.04+.02*std::sin(UE_DOUBLE_PI*T))};
    });
    Edge.Stripe(36,[&](double T,double V){
        const auto At=Arch(T,0.);
        return FPrintPoint{At.x,At.y-V*.003};
    });
    FPanelInk Name{Panel,Ink,1.24};
    if(!Simple)StudioFlankWord(Name,Panel.Side,1);
    else TeamWord(Name,1,[&](double U,double V){
        // Retain clear space ahead of the name at the lower intake flash.
        const double X=-.320+Panel.Side*((U-.5)*.890+.021*(1.-V*.1));
        return FPrintPoint{X,.459+X*.075-.0107*V};
    },{0.,Panel.Side,0.});
    auto Spear=[](double T,double V){
        const double Lift=T*T*(.025+.054*T);
        const double Width=.029*std::sin(UE_DOUBLE_PI*T)+.006;
        return FPrintPoint{-.964+1.067*T,.228+.031*T+Lift+V*Width};
    };
    Belt.Stripe(24,[&](double T,double V){return Spear(T,.68+.32*V);});
    if(!Simple)
    {
        for(int32 J=0;J<20;++J)
        {
            const double T=(J+.15)/20.;
            const double W=.006+.030*std::sin(UE_DOUBLE_PI*T);
            Edge.Quad(Spear(T,.61),Spear(T+W,.61),Spear(T+W-.015,0.),Spear(T-.015,0.));
        }
    }
    Belt.Quad({.174,.440},{.242,.488},{.209,.435},{.172,.405});
    Top.Quad({.204,.422},{.271,.482},{.246,.436},{.195,.392});
}

// The white and yellow lines remain a paired stroke. Their physical width
// changes with the direction of the sweep, independently of the station grid.
void SF24Flank(const FCarPanel& Panel,FSurface& Gold,FSurface& White,
               FSurface& Carbon,FSurface& Ink,bool Simple)
{
    const FPanelInk Line{Panel,White,.93},Key{Panel,Gold,.93},Base{Panel,Carbon,.76};
    auto Sweep=[](double U,double V){
        return TapePoint(shsim::coachwork::studio::SF24Tape,U,V);
    };
    Key.Stripe(36,[&](double U,double V){return Sweep(U,.61+.39*V);});
    Line.Stripe(36,[&](double U,double V){return Sweep(U,.61*V);});
    Base.Stripe(36,[&](double U,double V){return Sweep(U,-.12*V);});
    FPanelInk Name{Panel,Ink,1.26};
    if(!Simple)StudioFlankWord(Name,Panel.Side,2);
    else TeamWord(Name,2,[&](double U,double V){
        const double X=-.265+Panel.Side*((U-.5)*.880+.016*(1.-V*.1));
        return FPrintPoint{X,.462+X*.071-.0118*V};
    },{0.,Panel.Side,0.});
    auto Keel=[](double T,double V){
        const double Top=.251+.025*T+.040*T*T;
        return FPrintPoint{-.925+1.11*T,Top-V*(.009+.046*std::sin(T*UE_DOUBLE_PI))};
    };
    Base.Stripe(24,Keel);
    Key.Stripe(24,[&](double T,double V){return Keel(T,.02-.105*V);});
    // Offset two checkered rows into the curved area ahead of the name.
    for(int32 Row=0;Row<(Simple?1:2);++Row)
        for(int32 K=0;K<3;++K)
        {
            const double X=.228+.013*Row+.036*K;
            const double Z=.459-.022*Row+.009*K;
            (K==0?Key:Line).Quad({X,Z},{X+.017,Z+.004},{X+.013,Z-.017},{X-.005,Z-.021});
        }
}

// Custom three-bladed flecks on the silver car, gold and white twin hip
// lines with a tapered lacquer patch on the red car. These are small vector
// primitives over the engine deck, independent of the rear number panel.
void DeckMarkings(const FCarPanel& Deck,FSurface& BodyPaint,FSurface& Accent,
                  FSurface& Secondary,FSurface& Metal,bool Silver,bool Simple)
{
    if(Silver)
    {
        const FPanelInk Fleck{Deck,BodyPaint,1.0},Shadow{Deck,Metal,.93};
        for(int32 Row=0;Row<5;++Row)
        {
            for(int32 N=0;N<9;N+=Simple?2:1)
            {
                const double X=-1.311+.056*N+.028*(Row%2);
                const double Z=.599+.282*(X+1.311)+.050*Row;
                if((Row>=3 && N==0) || (Row>=4 && N<4) || (Row<=1 && N>6))continue;
                const FPrintPoint P{X,Z};
                const double D=.009+.009*N/8.+.003*Row/4.;
                for(int32 Ray=0;Ray<3;++Ray)
                {
                    const double Angle=UE_DOUBLE_PI*(.5+Ray*2./3.);
                    const FPrintPoint Tip{D*FMath::Cos(Angle),D*FMath::Sin(Angle)};
                    const FPrintPoint Wing{-Tip.y*.24,Tip.x*.24};
                    (N+Row<5?Shadow:Fleck).Quad(P-Tip*.12,P+Wing,P+Tip,P-Wing);
                }
            }
        }
    }
    else
    {
        const FPanelInk Gold{Deck,Accent,.93},White{Deck,Secondary,.93};
        auto Path=[](double U,double V){
            const double Lift=.224*U+.043*U*U-.012*std::sin(UE_DOUBLE_PI*U);
            return FPrintPoint{-1.683+.930*U,.509+Lift+(.026+.023*U)*V};
        };
        Gold.Stripe(28,[&](double T,double V){return Path(T,.61+.39*V);});
        White.Stripe(28,[&](double T,double V){return Path(T,.61*V);});
        Gold.Quad({-1.068,.780},{-.936,.834},{-.933,.820},{-1.044,.768});
        White.Quad({-1.010,.782},{-.944,.815},{-.938,.810},{-.997,.776});
    }
}
