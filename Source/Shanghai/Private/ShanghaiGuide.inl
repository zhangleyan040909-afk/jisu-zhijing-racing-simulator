// Included at file scope by ShanghaiRace.cpp. Single world-space ribbon on
// the circuit actor, depth-tested like the asphalt. No HUD draw-through.
#include "Sim/Guide.h"

struct FShanghaiGuide
{
    using FCue=shsim::guide::Cue;
    using FWindow=shsim::guide::Window;
    static constexpr int32 Rows=6,Stride=Rows*2;
    static constexpr int32 Capacity=FWindow::count*Stride;
    shsim::guide::Plan Plan;
    FWindow Last{};
    int32 LastWeight=-1;
    TArray<FVector> Vertices,Normals;
    TArray<FVector2D> Zero;
    TArray<FLinearColor> Colours;
    TArray<FProcMeshTangent> Tangents;

    explicit FShanghaiGuide(const shsim::Circuit& Track):Plan(Track){}

    void Build(UProceduralMeshComponent* Mesh,UMaterialInterface* Palette)
    {
        // The existing opaque vertex-colour material reads UV3.y as fabric
        // flex. Keep UV3 zero so the reference cannot move with spectators.
        Vertices.Init(FVector::ZeroVector,Capacity);
        Normals.Init(FVector::UpVector,Capacity);
        Zero.Init(FVector2D(0.,0.),Capacity);
        Colours.Init(FLinearColor::White,Capacity);
        TArray<int32> Indices;
        Indices.Reserve(FWindow::count*(Rows-1)*6);
        for(int32 I=0;I<Capacity;I+=Stride)
            for(int32 J=I;J<I+Stride-2;J+=2)
                Indices.Append({J,J+1,J+3,J,J+3,J+2});
        Mesh->SetCastShadow(false);
        Mesh->SetHiddenInSceneCapture(true);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetMaterial(0,Palette);
        Mesh->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,Zero,Zero,Zero,Zero,Colours,Tangents,false,false);
    }

    static FLinearColor Tint(FCue Cue) {
        switch(Cue) {
        case FCue::Brake:return {1.f,.025f,.008f,.8f};
        case FCue::Lift:return {1.f,.48f,.012f,.8f};
        case FCue::Pit:return {.016f,.52f,1.f,.8f};
        case FCue::Apex:return {1.f,.93f,.43f,.8f};
        default:return {.026f,.95f,.26f,.8f};
        }
    }
    void Draw(UProceduralMeshComponent* Mesh,const shsim::Circuit& Track,const FWindow& Frame,int32 Weight)
    {
        const auto& Path=Frame.gates;
        bool bChanged=Last.visible!=Frame.visible || LastWeight!=Weight;
        LastWeight=Weight;
        for(int32 I=0;I<FWindow::count && !bChanged;++I) {
            const auto& A=Last.gates[I];
            const auto& B=Path[I];
            bChanged=A.cue!=B.cue || (B.cue!=FCue::None &&
                (A.s!=B.s || FMath::Abs(A.offset-B.offset)>.025));
        }
        if(!bChanged)return;
        Last=Frame;
        int32 Next=0;
        for(int32 I=0;I<FWindow::count;++I) {
            const auto& Gate=Path[I];
            if(Gate.cue==FCue::None)continue;
            const auto Colour=Tint(Gate.cue);
            // Track-anchored three-metre cadence; leave daylight between
            // tiles for road texture. The dark bands distinguish braking
            // and lift-off even with reduced red/green discrimination.
            const int32 Before=FMath::Max(0,I-1),After=FMath::Min(FWindow::count-1,I+1);
            const double Slope=(Path[After].offset-Path[Before].offset)/(3.*(After-Before));
            static constexpr double Longitudinal[]={-1.13,-.60,-.48,-.18,-.06,1.13};
            for(int32 J=0;J<Rows;++J) {
                const double Along=Longitudinal[J];
                const auto P=Track.at(Gate.s+Along);
                const double Right=Gate.offset+Slope*Along;
                const double Width=Gate.cue==FCue::Apex?.67-.48*FMath::Abs(Along):
                    Gate.cue==FCue::Pit?.48-.23*Along:.53;
                const bool bBand=Gate.cue==FCue::Brake && (J==2 || J==3);
                const bool bTip=Gate.cue==FCue::Lift && J==0;
                const auto Ink=bBand || bTip?FLinearColor(.03f,.023f,.017f,.93f):Colour;
                const double C=FMath::Cos(P.yaw),S=FMath::Sin(P.yaw);
                for(int32 Sign:{-1,1}) {
                    const double D=Right+Width*Sign*(.65+.35*Weight);
                    const auto Bed=shsim::surfaceAt(P.station,D);
                    const double Z=Bed.z+shsim::paving::ripple(P.station,D)+.023;
                    Vertices[Next]=FVector(P.x-S*D,P.y+C*D,Z)*100.;
                    Normals[Next]=FVector(-C*Bed.grade+S*Bed.bank,-S*Bed.grade-C*Bed.bank,1.).GetSafeNormal();
                    Colours[Next]=Ink;
                    ++Next;
                }
            }
        }
        // Compact the occupied part of the ring; collapse unused triangles
        // at the first tile to keep culling bounds local to this bend.
        while(Next<Capacity){Vertices[Next]=Vertices[0];++Next;}
        Mesh->UpdateMeshSection_LinearColor(0,Vertices,Normals,Zero,Zero,Zero,Zero,Colours,Tangents,false);
    }
};

void AShanghaiCar::UpdateGuide()
{
    SuggestedGear=0;
    static const int32 Override=[]{
        int32 Value=-1;
        FParse::Value(FCommandLine::Get(),TEXT("ShanghaiGuideCheck="),Value);
        return Value;
    }();
    // An explicit clean film export has no cockpit overlays. Regular driving,
    // qualification, races and performance runs retain the configured mode.
    static const bool bCleanFilm=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCapture")) &&
        FParse::Param(FCommandLine::Get(),TEXT("ShanghaiPass"));
    const int32 Mode=FMath::Clamp(Override>=0?Override:(bCleanFilm?0:GuideMode),0,4);
    auto Hide=[&](){ if(GuideMesh && GuideMesh->IsVisible())GuideMesh->SetVisibility(false); };
    if(!Mode || bPhoto || bGarage || Screen!=EDriveScreen::Racing || !Raceway ||
       Race.phase==shsim::RacePhase::Finished || Drive.run.servicing() ||
       !shsim::guide::Plan::aligned(Drive)) {
        Hide();
        return;
    }
    for(const auto& Wheel:Drive.car.wheels)if(Wheel.failed()){Hide();return;}
    if(!GuideState)GuideState=MakeShared<FShanghaiGuide>(Drive.track);
    const auto Limits=shsim::guide::Limits::read(Drive,Race.safetyLeft>0.);
    const auto Frame=GuideState->Plan.predict(Drive.road.s,static_cast<shsim::guide::Mode>(Mode),Limits);
    if(!Frame.visible){Hide();return;}
    if(!GuideMesh) {
        auto* Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finishes/M_Supporters.M_Supporters"));
        if(!Palette)return;
        GuideMesh=NewObject<UProceduralMeshComponent>(Raceway);
        GuideMesh->SetMobility(EComponentMobility::Movable);
        GuideMesh->SetupAttachment(Raceway->GetRootComponent());
        GuideState->Build(GuideMesh,Palette);
        GuideMesh->RegisterComponent();
    }
    if(ShowAdvice && !Limits.pit && !Limits.vsc){
        double Target=Limits.speed;
        for(const auto& G:Frame.gates)if(G.cue!=shsim::guide::Cue::None)Target=FMath::Min(Target,G.target);
        if(Target<Limits.speed-3.){
            constexpr double Shift[]={95,137,173,208,241,272,304};
            SuggestedGear=1;
            for(double Limit:Shift)if(Target*3.6>=Limit)++SuggestedGear;
        }
    }
    GuideState->Draw(GuideMesh,Drive.track,Frame,LineWeight);
    if(!GuideMesh->IsVisible())GuideMesh->SetVisibility(true);
}
