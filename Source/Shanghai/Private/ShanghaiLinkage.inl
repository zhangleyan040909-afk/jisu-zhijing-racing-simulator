// All 26 moving links share one draw section. Reuse the topology, carbon
// coordinates and profile samples. Only hub movement changes the endpoint.
// The simplified opponent meshes continue to use static links.
struct FShanghaiLinkage
{
    struct FLink { FVector Root, Joint, LastEnd; int32 Index; };
    TArray<FLink> Links;
    TArray<shsim::coachwork::linkage::Section> Sections;
    TArray<FVector> Positions,Normals;
    TArray<FProcMeshTangent> Tangents;

    static FVector Cm(shsim::coachwork::linkage::Point P)
    {
        return FVector(P.x,P.y,P.z)*100.;
    }

    void Build(UProceduralMeshComponent* Mesh,const shsim::coachwork::BodyProfile& Style,
               double Front,double Rear,double Track)
    {
        using namespace shsim::coachwork::linkage;
        constexpr int32 Stride=sides+1;
        constexpr int32 Count=26*Stride*stations;
        TArray<int32> Faces;
        TArray<FVector2D> UV;
        Links.Reserve(26);
        Sections.Reserve(Count);
        UV.Reserve(Count);
        Faces.Reserve(26*(stations-1)*sides*6);
        Positions.SetNumUninitialized(Count);
        Normals.SetNumUninitialized(Count);
        Tangents.SetNum(Count);
        for(int32 I=0;I<4;++I)
        {
            const double Side=I%2?1.:-1.;
            const double Axle=I<2?Front:Rear;
            const auto Set=corners(Style,I<2,Axle,Side);
            const FVector Hub(Axle*100.,Side*Track*50.,36.);
            for(int32 K=0;K<Set.count;++K)
            {
                const auto& Rod=Set.arms[K];
                const FVector End=Hub+Cm(Rod.joint);
                const double Length=(End-Cm(Rod.root)).Size();
                Links.Add(FLink{Cm(Rod.root),Cm(Rod.joint),End,I});
                for(int32 R=0;R<stations;++R)
                {
                    double Arc=0.;
                    for(int32 J=0;J<Stride;++J)
                    {
                        const int32 V=Sections.Num();
                        const auto P=sample(Rod,R,J,K==6);
                        if(J)
                        {
                            const auto& Prev=Sections.Last();
                            Arc+=100.*std::hypot(P.x-Prev.x,P.z-Prev.z);
                        }
                        Sections.Add(P);
                        UV.Emplace(Length*P.span,Arc);
                        if(J<sides && R<stations-1)
                            Faces.Append({V,V+Stride,V+Stride+1,V,V+Stride+1,V+1});
                    }
                }
                Pose(Links.Num()-1,End);
            }
        }
        Mesh->CreateMeshSection(0,Positions,Faces,Normals,UV,TArray<FColor>(),Tangents,false);
    }

    void Pose(int32 I,const FVector& End)
    {
        using namespace shsim::coachwork::linkage;
        constexpr int32 Size=(sides+1)*stations;
        auto& Rod=Links[I];
        Rod.LastEnd=End;
        const FVector Span=End-Rod.Root;
        const FVector Axis=Span.GetSafeNormal();
        const FVector Z=FVector::CrossProduct(Axis,FVector::ForwardVector).GetSafeNormal();
        const FVector X=FVector::CrossProduct(Z,Axis);
        const FVector Width=X*100., Height=Z*100.;
        const FProcMeshTangent Fibre(Axis,true);
        for(int32 J=I*Size;J<(I+1)*Size;++J)
        {
            const auto& P=Sections[J];
            Positions[J]=Rod.Root+Span*P.span+Width*P.x+Height*P.z;
            Normals[J]=X*P.nx+Z*P.nz;
            Tangents[J]=Fibre;
        }
    }
};

void AShanghaiCar::UpdateLinkage()
{
    if(!Linkage)return;
    auto& State=*Linkage;
    bool bChanged=false;
    for(int32 I=0;I<State.Links.Num();++I)
    {
        const auto& Rod=State.Links[I];
        const auto Hub=Calipers[Rod.Index]->GetRelativeTransform();
        const auto End=Hub.TransformPosition(Rod.Joint);
        // Compare against the last uploaded pose, never against the last tick.
        if(FVector::DistSquared(End,Rod.LastEnd)<.025*.025)continue;
        State.Pose(I,End);
        bChanged=true;
    }
    if(bChanged)
        Wishbones->UpdateMeshSection(0,State.Positions,State.Normals,
            TArray<FVector2D>(),TArray<FColor>(),State.Tangents);
}

// Verify the actual procedural vertices after steering, kerb or puncture.
// Opposed tips of a chord give the centre, independently of the skin taper.
bool AShanghaiCar::CheckLinkage() const
{
    using namespace shsim::coachwork::linkage;
    constexpr int32 Ring=sides+1;
    const auto* Piece=Wishbones->GetProcMeshSection(0);
    if(!Linkage || !Piece || Linkage->Links.Num()!=26 ||
        Piece->ProcVertexBuffer.Num()!=26*stations*Ring)return false;
    auto Centre=[&](int32 First){
        const auto& Stream=Piece->ProcVertexBuffer;
        return .5*(Stream[First].Position+Stream[First+sides/2].Position);
    };
    for(int32 I=0;I<Linkage->Links.Num();++I)
    {
        const auto& Rod=Linkage->Links[I];
        const FVector Joint=Calipers[Rod.Index]->GetRelativeTransform().TransformPosition(Rod.Joint);
        if(!Centre(I*stations*Ring).Equals(Rod.Root,.001) ||
           !Centre((I*stations+stations-1)*Ring).Equals(Joint,.026))return false;
    }
    return true;
}
