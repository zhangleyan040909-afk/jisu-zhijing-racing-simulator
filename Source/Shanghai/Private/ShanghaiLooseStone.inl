// Nine pooled three-metre cells. A stable seed per physical metre keeps the
// same aggregate when the camera reverses or goes into photo mode.
struct FShanghaiLooseStone
{
    struct FCell
    {
        UProceduralMeshComponent* Part=nullptr;
        int32 Station=INDEX_NONE;
    };
    static constexpr int32 CellCount=9;
    FCell Cells[CellCount]{};
    UMaterialInterface* Base=nullptr; // owned by AShanghaiCar
    void Init(AActor* Owner,UMaterialInterface* Material,TArray<TObjectPtr<UProceduralMeshComponent>>& Parts)
    {
        Base=Material;
        for(auto& C:Cells)
        {
            C.Part=ShanghaiStage::Part(Owner);
            Parts.Add(C.Part);
            C.Part->SetCastShadow(false);
            C.Part->SetVisibility(false);
        }
    }
    void Fill(FCell& Cell,const shsim::Circuit& Track,int32 S,int32 Side)
    {
        using namespace ShanghaiMesh;
        PavingDetail::FBatch Stones;
        FSurface Unused;
        const auto A=Track.at(S),B=Track.at(S+3);
        const int32 Step=FMath::Abs(FMath::Sin(B.yaw-A.yaw))>.04?1:3;
        const FVector WallA=At(A,Side*19.,0.),WallB=At(B,Side*19.,0.);
        for(int32 J=0;J<3;J+=Step)
        {
            const PavingDetail::FPatch BasePatch{
                At(Track.at(S+J),Side*14.,0.),FMath::Lerp(WallA,WallB,double(J)/3.),
                FMath::Lerp(WallA,WallB,double(J+Step)/3.),At(Track.at(S+J+Step),Side*14.,0.)};
            Stones.Trap(Unused,BasePatch,S+J,Step,Side,true);
        }
        Stones.Ochre.Upload(Cell.Part,0,Base,{.138f,.095f,.064f},0.f,.91f);
        Stones.Flint.Upload(Cell.Part,1,Base,{.383f,.319f,.225f},0.f,.86f);
        Cell.Station=S;
    }
    void Update(const shsim::Drive& Drive,const FVector& Eye,bool Enabled)
    {
        const auto Position=Drive.track.project(Eye.X,Eye.Y);
        const int32 Side=Position.offset>0.?1:-1;
        const int32 Centre=FMath::FloorToInt(Position.s/3.);
        bool Filled=false;
        // At most one rebuild per frame, nearest first. A camera cut
        // prioritises the current patch before filling the surrounding ones.
        for(int32 K=0;K<CellCount;++K)
        {
            const int32 J=Centre+((K%2==0)?K/2:-(K+1)/2);
            FCell& Cell=Cells[(J+CellCount)%CellCount];
            const int32 S=J*3;
            const bool Near=Enabled && FMath::Abs(Position.offset)>2. && FMath::Abs(Position.offset)<30.
                && shsim::hasRunoff(S,Side);
            if(Near && !Filled && Cell.Station!=S)
            {
                Fill(Cell,Drive.track,S,Side);
                Filled=true;
            }
            const bool Show=Near && Cell.Station==S;
            if(Cell.Part->IsVisible()!=Show)Cell.Part->SetVisibility(Show);
        }
    }
};
