// World-space planting goes into a separate, reusable pool. The verge
// strips remain station based; this layer also follows a free photo camera.
struct FShanghaiMeadow
{
    shsim::meadow::Atlas Map;
    shsim::meadow::Pool Pool;
    shsim::Circuit Track;
    // One scratch pair per circuit. The procedural component takes a
    // copy, so subsequent pool jobs can reuse array capacity immediately.
    ShanghaiMesh::FCanopyMesh Stems,Clumps;
    static void Clear(ShanghaiMesh::FCanopyMesh& Geometry)
    {
        Geometry.Points.Reset();Geometry.Normals.Reset();Geometry.UV.Reset();
        Geometry.Wind.Reset();Geometry.Tint.Reset();Geometry.Triangles.Reset();
        Geometry.BentSprays=0;
    }
    int32 Quality=0;
    uint64 LastFrame=MAX_uint64;

    void Collect(const ShanghaiMesh::FSurface& Mesh,shsim::meadow::Kind Category,
                 int32 FirstBank=-1,int32 FirstSite=-1,double MinArea=.0001)
    {
        using namespace shsim::meadow;
        const auto& V=Mesh.Positions;
        const auto& Id=Mesh.Indices;
        auto Metres=[&](int32 I){const auto& P=V[I];return Point{P.X*.01,P.Y*.01,P.Z*.01};};
        for(int32 I=0;I+2<Id.Num();I+=3)
        {
            const int32 Start=Id[I];
            const auto A=Metres(Start),B=Metres(Id[I+1]),C=Metres(Id[I+2]);
            auto Surface=Category;
            if(FirstSite>=0 && Start>=FirstSite)
            {
                // Anting.sic reed margins meet the 1.224 m shore contour.
                const bool Reed=std::abs(A.z-1.224)<.002 || std::abs(B.z-1.224)<.002 || std::abs(C.z-1.224)<.002;
                Surface=Reed?shsim::meadow::Kind::Shore:shsim::meadow::Kind::Garden;
            }
            else if(FirstBank>=0 && Start>=FirstBank)Surface=shsim::meadow::Kind::Bank;
            else if(FirstBank>=0)
            {
                const auto Near=Track.project((A.x+B.x+C.x)/3.,(A.y+B.y+C.y)/3.);
                if(std::abs(Near.offset)<22.)Surface=shsim::meadow::Kind::Margin;
            }
            Map.add(A,B,C,Surface,MinArea);
        }
    }
    void MaskVenue(UProceduralMeshComponent* Mesh)
    {
        // These sections are emitted directly by AddVenue. Include the
        // separate lake and grandstand slabs without keeping their meshes.
        using namespace shsim::meadow;
        for(int32 Slot:{18,19,20,21,22,28,29,30,31})
        {
            const auto* Section=Mesh->GetProcMeshSection(Slot);
            if(!Section)continue;
            const auto& Id=Section->ProcIndexBuffer;
            const auto Position=[&](int32 K){
                const auto& P=Section->ProcVertexBuffer[Id[K]].Position;
                return Point{P.X*.01,P.Y*.01,P.Z*.01};
            };
            for(int32 K=0;K+2<Id.Num();K+=3)
                Map.add(Position(K),Position(K+1),Position(K+2),
                        Slot==31?Kind::Water:Kind::Cover,Slot==31?.001:.33);
        }
    }
    void Populate(shsim::meadow::Tile Tile,ShanghaiMesh::FCanopyMesh& Solid,ShanghaiMesh::FCanopyMesh& Sprays)const
    {
        auto Distance=[&](double X,double Y){
            const auto P=Track.project(X,Y);
            const int32 Side=P.offset<0.?-1:1;
            if(shsim::hasRunoff(P.s,Side) || (Side>0 && shsim::pitPavement(P.s)))return -1.;
            return std::abs(P.offset)-shsim::vergeEdge(P.s,Side);
        };
        shsim::meadow::understorey(Map,Tile,Quality,[&](const shsim::meadow::Clump& C){
            const auto& P=C.base;
            const auto& E=C.edge;
            const double Light=C.tone*shsim::exposure::lawn(P.x,P.y).gain();
            const FVector Span(E.x,E.y,E.z);
            // Align low stems with a passing mower between wind patches.
            // Nearby stems are correlated but don't share one silhouette.
            const double Lay=.29*FMath::Sin(.83*P.x+.22*P.y)+.11*C.hue;
            const FVector Tip=FVector(-1.27*E.y+Lay,1.27*E.x-.55*Lay,1.)*C.height;
            Sprays.Card(FVector(P.x,P.y,P.z),Span,Tip,FVector::UpVector,3,
                        E.x*C.height*.38,Light,C.phase,C.height*3.15,C.hue-.26);
        });
        shsim::meadow::grow(Map,Tile,Quality,Distance,[&](const shsim::meadow::Clump& C){
            const auto& P=C.base;
            const auto& E=C.edge;
            const FVector Base(P.x,P.y,P.z),Across(E.x,E.y,E.z);
            const FVector Up=FVector::UpVector;
            const double Height=C.height;
            const double Light=C.tone*shsim::exposure::lawn(P.x,P.y).gain();
            const FVector Out(-E.y,E.x,0.);
            const FVector Rise=Up*Height+Out*(Height*1.24);
            Sprays.Card(Base,Across,Rise,Up,3,.07*Height*FMath::Sin(C.phase),
                        Light,C.phase,.37,C.hue-.32);
            // A shorter fan crosses the dominant growth direction. Conform
            // both edges to the actual grade instead of rotating a flat card.
            if(Tile.tier>1 && Quality>0){
                const FVector Cross=Out*.81;
                shsim::meadow::Hit L,R;
                if(Map.sample(P.x-Cross.X,P.y-Cross.Y,L) && Map.sample(P.x+Cross.X,P.y+Cross.Y,R)
                   && FMath::Abs(.5*(L.z+R.z)-P.z-.014)<.012 && FMath::Abs(L.z-R.z)<.16){
                    const FVector Edge(Cross.X,Cross.Y,.5*(R.z-L.z));
                    Sprays.Card(Base-Up*.004,Edge,Height*(Up*.84-Across*.83),Up,3,
                        Height*.062,Light*.94,C.phase+1.7,.26,C.hue-.28);
                }
            }
            if(C.reed && Tile.tier>1)
            {
                // Short seed stems stand clear of the mown lawn round the basin.
                Solid.Blade(Base,Across*.022,Up*(1.23*Height)+Out*.14,Light*1.32,
                            C.phase,.85,.2,.5);
            }
            for(int32 I=0;I<C.blades;++I)
            {
                const double T=I*2.399963+C.phase;
                const double Cs=FMath::Cos(T),Sn=FMath::Sin(T);
                const double X=P.x+.028*Cs,Y=P.y+.028*Sn;
                shsim::meadow::Hit Foot;
                if(!Map.sample(X,Y,Foot) || FMath::Abs(Foot.z-P.z)>.073)continue;
                const double H=Height*(.84+.31*FMath::Sin(T*1.81));
                const FVector Span=FVector(-Sn,Cs,-Sn*Foot.dx+Cs*Foot.dy)*(.0036+.0018*C.hue);
                const FVector Tip=(Up+FVector(Cs,Sn,0.)*(.19+.096*I))*H;
                Solid.Blade(FVector(X,Y,Foot.z-.004),Span,Tip,Light*1.22,
                            C.phase,C.hue,.47*Sn,Quality==2?.44:0.);
            }
        });
    }
};

void AShanghaiCircuit::TrackMeadow(const FVector& ViewLocation,const FVector& ViewForward)
{
    if(!Meadow || (!TuftWeather && !BladeWeather))return;
    auto& Field=*Meadow;
    // Centre the active ring on the visible ground. High photo stops can
    // be dozens of metres above a plaza or a pond.
    if(Field.LastFrame==GFrameCounter)return;
    Field.LastFrame=GFrameCounter;
    double Height=ViewLocation.Z*.01;
    if(Height>3.1 && Height<18.){
        const auto Below=Field.Track.project(ViewLocation.X*.01,ViewLocation.Y*.01);
        if(FMath::Abs(Below.offset)<24.)Height-=shsim::surfaceAt(Below.s,Below.offset).z;
    }
    const double Reach=shsim::meadow::Pool::ahead(Height,-ViewForward.Z);
    const FVector Focus=ViewLocation*.01+ViewForward*Reach;
    Field.Pool.plan(Focus.X,Focus.Y,Field.Quality,ViewForward.X,ViewForward.Y);
    Field.Pool.advance([&](int32 Slot,shsim::meadow::Tile Tile){
        auto* Cell=MeadowCells[Slot].Get();
        auto& Solid=Field.Stems;
        auto& Sprays=Field.Clumps;
        FShanghaiMeadow::Clear(Solid);
        FShanghaiMeadow::Clear(Sprays);
        if(Tile.tier)Field.Populate(Tile,Solid,Sprays);
        if(!Solid.Points.Num() && !Sprays.Points.Num()){
            if(Cell && Cell->IsVisible())Cell->SetVisibility(false);
            return;
        }
        const bool Fresh=!Cell;
        if(Fresh){
            Cell=NewObject<UProceduralMeshComponent>(this);
            MeadowCells[Slot]=Cell;
            Cell->SetupAttachment(GetRootComponent());
            Cell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Cell->SetGenerateOverlapEvents(false);
            Cell->SetCanEverAffectNavigation(false);
            Cell->SetVisibleInRayTracing(false);
            Cell->bCastShadowAsTwoSided=true;
            Cell->SetCullDistance(28100.f);
        }
        // The streamed understorey combines opaque blades and broad
        // impostors. Masked cards cast solid bars at shadow-map scale.
        // Retain base occlusion in the vertex tint and shadows from the
        // separate station-based blade strips and overhanging branches.
        Cell->SetCastShadow(false);
        auto Fill=[&](const ShanghaiMesh::FCanopyMesh& Skin,int32 Id,UMaterialInterface* Material){
            if(Material && Skin.Points.Num()){
                Cell->CreateMeshSection_LinearColor(Id,Skin.Points,Skin.Triangles,Skin.Normals,
                    Skin.UV,Skin.Wind,TArray<FVector2D>(),TArray<FVector2D>(),Skin.Tint,TArray<FProcMeshTangent>(),false,false);
                Cell->SetMaterial(Id,Material);
            }else if(!Fresh){
                const auto* Previous=Cell->GetProcMeshSection(Id);
                if(Previous && !Previous->ProcIndexBuffer.IsEmpty())Cell->ClearMeshSection(Id);
            }
        };
        Fill(Solid,0,BladeWeather.Get());
        Fill(Sprays,1,TuftWeather.Get());
        Cell->SetVisibility(true);
        if(Fresh)Cell->RegisterComponent();
    });
}
