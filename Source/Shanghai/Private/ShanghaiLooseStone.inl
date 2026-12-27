#include "UObject/StrongObjectPtr.h"

// Nine pooled three-metre cells. A stable seed per physical metre keeps the
// same aggregate when the camera reverses or goes into photo mode.
struct FShanghaiLooseStone
{
    struct FCell
    {
        UProceduralMeshComponent* Part=nullptr;
        int32 Station=INDEX_NONE;
        uint32 Revision=0,NextRevision=0;
        uint64 Session=0,Refresh=0;
    };
    static constexpr int32 CellCount=9;
    FCell Cells[CellCount]{};
    uint64 Frame=0;
    TStrongObjectPtr<UMaterialInterface> Scree;
    UMaterialInterface* Base=nullptr; // owned by AShanghaiCar
    void Init(AActor* Owner,UMaterialInterface* Material,TArray<TObjectPtr<UProceduralMeshComponent>>& Parts)
    {
        Base=Material;
        Scree.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finishes/M_TrapBed.M_TrapBed")));
        for(auto& C:Cells)
        {
            C.Part=ShanghaiStage::Part(Owner);
            Parts.Add(C.Part);
            C.Part->SetCastShadow(true);
            C.Part->SetVisibility(false);
        }
    }
    void Fill(FCell& Cell,const shsim::Drive& Drive,int32 S,int32 Side)
    {
        using namespace ShanghaiMesh;
        PavingDetail::FBatch Stones;
        FSurface Surface;
        const auto& Track=Drive.track;
        const auto& Bed=Drive.history.gravel;
        const auto A=Track.at(S),B=Track.at(S+3);
        const int32 Step=FMath::Abs(FMath::Sin(B.yaw-A.yaw))>.04?1:3;
        const FVector WallA=At(A,Side*19.,0.),WallB=At(B,Side*19.,0.);
        for(int32 J=0;J<3;J+=Step)
        {
            const PavingDetail::FPatch BasePatch{
                At(Track.at(S+J),Side*14.,0.),FMath::Lerp(WallA,WallB,double(J)/3.),
                FMath::Lerp(WallA,WallB,double(J+Step)/3.),At(Track.at(S+J+Step),Side*14.,0.)};
            Stones.Trap(Surface,BasePatch,S+J,Step,Side,true,&Bed);
        }
        if(Cell.Station!=S)
        {
            Stones.Ochre.Upload(Cell.Part,0,Base,{.138f,.095f,.064f},0.f,.91f);
            Stones.Flint.Upload(Cell.Part,1,Base,{.383f,.319f,.225f},0.f,.86f);
            UMaterialInterface* Grain=Scree.IsValid()?Scree.Get():Base;
            Surface.Upload(Cell.Part,2,Grain,{.241f,.189f,.138f},5.f,.91f);
            Stones.Dark.Upload(Cell.Part,3,Grain,{.161f,.125f,.089f},5.f,.84f);
        }
        else
        {
            auto Stream=[&](int32 Index,const FSurface& Skin)
            {
                Cell.Part->UpdateMeshSection(Index,Skin.Positions,Skin.Normals,
                    TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
            };
            Stream(0,Stones.Ochre);Stream(1,Stones.Flint);Stream(2,Surface);Stream(3,Stones.Dark);
        }
        Cell.Station=S;
        Cell.Session=Drive.history.session;
        Cell.Revision=Bed.revision(S,Side);
        Cell.NextRevision=Bed.revision(S+3,Side);
        Cell.Refresh=Frame+3;
    }
    void Update(const shsim::Drive& Drive,const FVector& Eye,bool Enabled)
    {
        const auto Position=Drive.track.project(Eye.X,Eye.Y);
        const int32 Side=Position.offset>0.?1:-1;
        const int32 Centre=FMath::FloorToInt(Position.s/3.);
        ++Frame;
        bool Filled=false;
        int32 UpdateSlot=INDEX_NONE,UpdateS=0;
        // At most one rebuild per frame, nearest first. A camera cut
        // prioritises the current patch before filling the surrounding ones.
        for(int32 K=0;K<CellCount;++K)
        {
            const int32 J=Centre+((K%2==0)?K/2:-(K+1)/2);
            FCell& Cell=Cells[(J+CellCount)%CellCount];
            const int32 S=J*3;
            const bool Near=Enabled && FMath::Abs(Position.offset)>2. && FMath::Abs(Position.offset)<30.
                && shsim::hasRunoff(S,Side);
            const bool Stale=Cell.Station!=S || Cell.Session!=Drive.history.session;
            if(Near && !Filled && Stale)
            {
                Fill(Cell,Drive,S,Side);
                Filled=true;
            }
            else if(Near && !Stale && UpdateSlot==INDEX_NONE && Frame>=Cell.Refresh)
            {
                const auto& Bed=Drive.history.gravel;
                if(Cell.Revision!=Bed.revision(S,Side) || Cell.NextRevision!=Bed.revision(S+3,Side))
                {
                    UpdateSlot=(J+CellCount)%CellCount;
                    UpdateS=S;
                }
            }
            const bool Show=Near && Cell.Station==S && Cell.Session==Drive.history.session;
            if(Cell.Part->IsVisible()!=Show)Cell.Part->SetVisibility(Show);
        }
        if(!Filled && UpdateSlot!=INDEX_NONE)Fill(Cells[UpdateSlot],Drive,UpdateS,Side);
    }

    template<class TBatch>
    static void RenderFragments(const shsim::GravelFlight& Fragments,const FVector& Eye,
                                int32 Quality,TBatch& Warm,TBatch& Light,TBatch& Dark)
    {
        int32 Index=0;
        for(const auto& Stone:Fragments.grains)
        {
            if(Stone.age>=Stone.life || (Quality==0 && ++Index%2))continue;
            const FVector At(Stone.x,Stone.y,Stone.z);
            if((Eye-At).SizeSquared()>2025.)continue;
            const double Size=Stone.radius*FMath::Clamp((Stone.life-Stone.age)*7.,0.,1.);
            const double A=Stone.angle;
            const double Twist=A*.61;
            const FVector X=FVector(FMath::Cos(A),FMath::Sin(A),0.)*(Size*1.16);
            const FVector Side=FVector::CrossProduct(FVector::UpVector,X);
            const FVector Y=(Side*FMath::Cos(Twist)+FVector::UpVector*(Size*FMath::Sin(Twist)))*.69;
            const FVector Z=FVector::CrossProduct(X,Y).GetSafeNormal(1.e-20)*Size;
            const FVector Top=At+Z*.87+X*.16,Bottom=At-Z*.63;
            auto& Rock=Stone.tone==0?Warm:Stone.tone==1?Light:Dark;
            Rock.Quad(Top,At+X,Bottom,At+Y,X+Y);
            Rock.Quad(Top,At-X*.81,Bottom,At+Y,-X+Y);
            Rock.Quad(Top,At-X*.81,Bottom,At-Y*.94,-X-Y);
            Rock.Quad(Top,At+X,Bottom,At-Y*.94,X-Y);
        }
    }
};
