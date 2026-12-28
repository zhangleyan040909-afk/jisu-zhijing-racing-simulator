// Split only large static site layers. UE culls procedural mesh components
// (including shadow passes) by their combined bounds. A single fence or
// tree layer can otherwise keep kilometres of invisible geometry in view.
// Preserve the original MIDs, vertex data, winding and triangle order within
// each cell. The source component remains the owner of each weather channel.
namespace ShanghaiVisibility
{
    static void Partition(AShanghaiCircuit* Owner,UProceduralMeshComponent* Source,
                          TArray<TObjectPtr<UProceduralMeshComponent>>& Parts)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("ShanghaiSingleBatch")))return;
        const double Begin=FPlatformTime::Seconds();
        constexpr double Span=21500.; // centimetres
        TMap<FIntPoint,UProceduralMeshComponent*> Grid;
        int32 Moved=0,Draws=0,InCount=0,OutCount=0,Verts=0,Submitted=0;
        const auto Address=[](const FVector& A,const FVector& B,const FVector& C)
        {
            // A triangle belongs to exactly one cell. Its true bounds include
            // the full overhang across the boundary, even for large slabs.
            return FIntPoint(FMath::FloorToInt((A.X+B.X+C.X)/(3.*Span)),
                             FMath::FloorToInt((A.Y+B.Y+C.Y)/(3.*Span)));
        };
        for(int32 Slot=0;Slot<Source->GetNumSections();++Slot)
        {
            FProcMeshSection* Piece=Source->GetProcMeshSection(Slot);
            if(!Piece || Piece->bEnableCollision || !Piece->bSectionVisible ||
               Piece->ProcIndexBuffer.Num()<36000 || !Source->GetMaterial(Slot))continue;
            const FVector Size=Piece->SectionLocalBox.GetSize();
            if(FMath::Max(Size.X,Size.Y)<Span)continue;
            const auto& Points=Piece->ProcVertexBuffer;
            const auto& Tri=Piece->ProcIndexBuffer;
            TMap<FIntPoint,TArray<uint32>> Bins;
            for(int32 K=0;K+2<Tri.Num();K+=3)
            {
                const auto Cell=Address(Points[Tri[K]].Position,Points[Tri[K+1]].Position,Points[Tri[K+2]].Position);
                Bins.FindOrAdd(Cell).Append(Tri.GetData()+K,3);
            }
            if(Bins.Num()<=1)continue;
            TArray<int32> Local;
            Local.Init(INDEX_NONE,Points.Num());
            InCount+=Tri.Num()/3;
            Verts+=Points.Num();
            for(auto& Pair:Bins)
            {
                auto*& Chunk=Grid.FindOrAdd(Pair.Key);
                if(!Chunk)
                {
                    Chunk=NewObject<UProceduralMeshComponent>(Owner);
                    Chunk->SetupAttachment(Owner->GetRootComponent());
                    Chunk->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Chunk->SetGenerateOverlapEvents(false);
                    Chunk->SetCanEverAffectNavigation(false);
                    // Include wind-displaced tips in the culling volume.
                    Chunk->SetBoundsScale(1.025f);
                    Parts.Add(Chunk);
                }
                FProcMeshSection Slice;
                auto& IDs=Pair.Value;
                Slice.ProcVertexBuffer.Reserve(IDs.Num()*2/3);
                Slice.ProcIndexBuffer.Reserve(IDs.Num());
                for(uint32 Key:IDs)
                {
                    int32& Index=Local[Key];
                    if(Index==INDEX_NONE)
                    {
                        Slice.SectionLocalBox+=Points[Key].Position;
                        Index=Slice.ProcVertexBuffer.Add(Points[Key]);
                    }
                    Slice.ProcIndexBuffer.Add(uint32(Index));
                }
                for(uint32 Key:IDs)Local[Key]=INDEX_NONE;
                // Leaf tips and animated spectators can move past a flat
                // cell boundary. Pad their actual displacement in cm.
                if(Slot==32 || Slot==34)
                    Slice.SectionLocalBox=Slice.SectionLocalBox.ExpandBy(Slot==32?80.:30.);
                const int32 Next=Chunk->GetNumSections();
                Chunk->SetProcMeshSection(Next,Slice);
                Chunk->SetMaterial(Next,Source->GetMaterial(Slot));
                OutCount+=Slice.ProcIndexBuffer.Num()/3;
                Submitted+=Slice.ProcVertexBuffer.Num();
                ++Draws;
            }
            Source->ClearMeshSection(Slot);
            ++Moved;
        }
        for(auto& Pair:Grid)Pair.Value->RegisterComponent();
        check(InCount==OutCount);
        if(FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCapture")))
        {
            const FString Line=FString::Printf(TEXT("layers=%d cells=%d sections=%d triangles_in=%d triangles_out=%d vertices_in=%d vertices_out=%d startup_ms=%.2f"),
                Moved,Grid.Num(),Draws,InCount,OutCount,Verts,Submitted,(FPlatformTime::Seconds()-Begin)*1000.);
            FFileHelper::SaveStringToFile(Line,*(FPaths::ProjectSavedDir()/TEXT("Visibility.txt")));
        }
    }
}
