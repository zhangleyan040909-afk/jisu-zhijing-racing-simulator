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
    FCarPanel(const FSurface& Skin,int32 FirstIndex,double Sign,bool Top=false)
        :Side(Sign),Offset(Top?FVector(0.,0.,.1):FVector(0.,Sign*.1,0.))
    {
        Faces.reserve((Skin.Indices.Num()-FirstIndex)/5);
        for(int32 I=FirstIndex;I<Skin.Indices.Num();I+=3)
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
    Slash.Quad({-1.440,.686},{-1.175,.809},{-.950,.826},{-1.193,.737});
    Slash.Quad({-1.295,.683},{-1.019,.813},{-.907,.845},{-.982,.776});
    Slash.Quad({-1.153,.714},{-.920,.836},{-.812,.764},{-.925,.739});
    Slash.Quad({-.944,.809},{-.896,.794},{-.848,.775},{-.781,.848});
    Slash.Quad({-.944,.788},{-.849,.784},{-.785,.720},{-.867,.711});
    Slash.Quad({-1.203,.694},{-1.011,.762},{-.931,.750},{-1.078,.703});
    Slash.Quad({-1.427,.647},{-1.239,.699},{-1.286,.673},{-1.418,.639});
    Sun.Quad({-1.393,.685},{-1.234,.757},{-1.168,.778},{-1.342,.697});
    if(!Simple)
    {
        Sun.Quad({-.872,.759},{-.857,.760},{-.849,.755},{-.865,.754});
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

void BlueFlank(const FCarPanel& Panel,FSurface& Gold,FSurface& Red,FSurface& Ink,bool Simple)
{
    const FPanelInk Edge{Panel,Gold,.8},Flash{Panel,Red,.8};
    // Preserve a clear field for the name. In projected metres the letters
    // keep the same stroke width across non-uniform station spacing.
    auto Latch=[](double U,double V){
        const double X=-.978+1.346*U;
        const double Arc=.378+.119*U+.051*FMath::Sin(UE_DOUBLE_PI*U);
        const double Width=.002+.029*FMath::Sin(UE_DOUBLE_PI*U);
        return FPrintPoint{X,Arc+V*Width};
    };
    Flash.Stripe(28,[&](double U,double V){return Latch(U,V*.72);});
    Edge.Stripe(28,[&](double U,double V){return Latch(U,.72+V*.28);});
    const double Side=Panel.Side;
    FPanelInk Name{Panel,Ink,1.22};
    TeamWord(Name,0,[&](double U,double V){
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
        const FPanelInk Pins{Panel,Ink,.88};
        Pins.Quad({-.850,.340},{-.840,.341},{-.840,.317},{-.850,.316});
        Pins.Quad({-.829,.342},{-.824,.343},{-.824,.318},{-.829,.318});
    }
}
