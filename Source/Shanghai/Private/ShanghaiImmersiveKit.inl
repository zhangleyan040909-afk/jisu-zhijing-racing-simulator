// Shared geometry, lettering and event identity in the 1280 x 720 safe area.
auto Segment=[&](float X1,float Y1,float X2,float Y2,FLinearColor Col,float Thickness=1.f){
    DrawLine(OX+X1*K,OY+Y1*K,OX+X2*K,OY+Y2*K,Col,Thickness*K);
};
auto Label=[&](const FString& Str,float X,float Y,float Size,FLinearColor Ink,float Align=0.f){
    Text(Str,X,Y,Size,Ink,Align);
    Text(Str,X+.72f,Y,Size,Ink,Align);
};
auto Skew=[&](float X,float Y,float Width,float Height,FLinearColor Ink,float Slant=7.f){
    const FVector2D A(OX+(X+Slant)*K,OY+Y*K), B(A.X+Width*K,A.Y);
    const FVector2D D(OX+X*K,OY+(Y+Height)*K), C(D.X+Width*K,D.Y);
    FCanvasUVTri First;
    First.V0_Color=First.V1_Color=First.V2_Color=Ink;
    First.V0_Pos=A; First.V1_Pos=B; First.V2_Pos=C;
    FCanvasUVTri Second=First;
    Second.V1_Pos=C; Second.V2_Pos=D;
    Canvas->K2_DrawTriangle(nullptr,{First,Second});
};
auto Ring=[&](float X,float Y,float Radius,FLinearColor Tone,float Weight) {
    constexpr int32 Steps=32;
    for(int32 I=0;I<Steps;++I){
        const float A=2*UE_PI*I/Steps,B=2*UE_PI*(I+1)/Steps;
        Segment(X+Radius*FMath::Cos(A),Y+Radius*FMath::Sin(A),X+Radius*FMath::Cos(B),Y+Radius*FMath::Sin(B),Tone,Weight);
    }
};
// The single circuit has a fixed plan view. Share the same projection for
// the venue badge, mode selector, sector markers, driver and AI opponents.
struct FTrackPlan {
    TArray<FVector2D> Points;
    FVector2D Mid,Span;
    explicit FTrackPlan(const shsim::Circuit& Track){
        FBox2D Bounds(ForceInit);
        for(int32 I=0;I<=200;++I){
            const auto P=Track.at(shsim::Circuit::Length*I/200.);
            Bounds+=Points.Emplace_GetRef(-P.x,-P.y);
        }
        Mid=Bounds.GetCenter();
        Span=Bounds.GetSize();
    }
};
static const FTrackPlan Plan(Sim.track);
auto TrackOutline=[&](float X,float Y,float Width,float Height,FLinearColor Ink,float Thickness=1.25f){
    const FVector2D Center(X+.5f*Width,Y+.5f*Height);
    const double Scale=FMath::Min(Width/Plan.Span.X,Height/Plan.Span.Y);
    auto XY=[Center,Scale](FVector2D P){return Center+(P-Plan.Mid)*Scale;};
    for(int32 I=1;I<Plan.Points.Num();++I){
        const auto A=XY(Plan.Points[I-1]),B=XY(Plan.Points[I]);
        Segment(A.X,A.Y,B.X,B.Y,Ink,Thickness);
    }
    return XY;
};
auto Banner=[&](const TCHAR* Title){
    Box(-OX/K,-OY/K,W/K,80+OY/K,FLinearColor(.005f,.006f,.008f));
    Box(-OX/K,79,W/K,1,Fade(White,.12f));
    SymbolAt(46,22,63,1);
    Label(TEXT("急速之境"),120,23,26,White);
    Box(245,28,1,24,Muted);
    Label(Title,269,28,19,White);
    auto XY=TrackOutline(928,17,47,46,White,1.5f);
    const auto Start=XY(Plan.Points[0]);
    Box(Start.X-2,Start.Y-2,4,4,Red);
    Label(TEXT("上海国际赛车场"),994,19,17,White);
    Text(TEXT("5.451  KM    /    16  弯"),994,44,13,Soft);
    Box(1141,28,1,24,Muted);
    const TCHAR* Light[]={TEXT("日间"),TEXT("清晨"),TEXT("黄昏")};
    const int32 Time=Car->Practice==5?1:Car->SessionLight;
    const FLinearColor Sun=Time==0?White:Warm;
    Ring(1181,40,5,Sun,1.6f);
    for(int32 I=0;I<8;++I){
        const float DX=FMath::Cos(I*UE_PI*.25f),DY=FMath::Sin(I*UE_PI*.25f);
        Segment(1181+8*DX,40+8*DY,1181+11*DX,40+11*DY,Sun,1.6f);
    }
    Text(Light[Time],1203,29,17,White);
};
