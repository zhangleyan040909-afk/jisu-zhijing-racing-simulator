#include "ShanghaiCrewRig.inl"

void AShanghaiCar::UpdatePitCrew()
{
    using namespace ShanghaiService;
    if (bGarage || !Drive.run.servicing())
    {
        if (LastCrewFrame!=INDEX_NONE)
        {
            PitCrew->SetVisibility(false);
            LastCrewFrame = INDEX_NONE;
        }
        return;
    }

    // ApplyPose restored contact pose and all four wheel transforms first.
    // Lift only the visual assembly. Simulation and pit timing remain authoritative.
    constexpr double Duration = shsim::Session::serviceTicks/shsim::Session::hz;
    const int32 Frame = FMath::Clamp(FMath::FloorToInt(75.*(1.-Drive.run.serviceLeft/Duration)),0,75);
    const FStop Stop(Frame);
    const FVector JackHeight(0,0,Stop.Lift*100.);
    AddActorWorldOffset(JackHeight);
    PitCrew->SetRelativeLocation(-JackHeight);
    const auto& Setup = Drive.car.setup;
    for (int32 K=0; K<4; ++K)
    {
        const double X = K<2 ? Setup.frontArm : -Setup.rearArm;
        const double Y = Setup.track*(K%2==0 ? -.5 : .5);
        Wheels[K]->SetRelativeLocation(Stop.OldWheel(X,Y)*100.-JackHeight);
    }
    if (Frame==LastCrewFrame) return;
    const bool bEntering = LastCrewFrame==INDEX_NONE;
    LastCrewFrame = Frame;
    ShanghaiMesh::FSurface Part[NumParts];
    for (double X : {Setup.frontArm,-Setup.rearArm})
        for (double Sign : {-1.,1.})
            Stop.Corner(Part,X,Setup.track*.5*Sign);
    Stop.Jack(Part,1.);
    Stop.Jack(Part,-1.);

    const FLinearColor Suits[] = {{.019f,.047f,.113f},{.055f,.077f,.093f},{.42f,.012f,.018f}};
    const FLinearColor Trims[] = {{.99f,.208f,.011f},{.012f,.70f,.56f},{1.f,.59f,.023f}};
    const FLinearColor Tyres[] = {{.87f,.018f,.014f},{.957f,.488f,.013f},{.88f,.90f,.93f},{.017f,.77f,.21f},{.026f,.27f,1.f}};
    const FLinearColor Palette[NumParts] = {
        Suits[Drive.paint],Trims[Drive.paint],{.012f,.018f,.029f},{.86f,.91f,.95f},
        {.017f,.078f,.119f},{.33f,.40f,.47f},{.011f,.012f,.014f},Tyres[Drive.run.selected],Suits[Drive.paint]
    };
    // Reuse section topology and material instances. No per-frame UObject
    // allocation. At most 75 mesh updates for an entire 2.5 second service.
    for (int32 I=0; I<NumParts; ++I)
    {
        if (!PitCrew->GetProcMeshSection(I))
        {
            constexpr float Roughness[]={.81f,.47f,.61f,.32f,.09f,.19f,.82f,.61f,.19f};
            static_assert(UE_ARRAY_COUNT(Roughness)==NumParts);
            Part[I].Upload(PitCrew,I,Paint,Palette[I],0.f,Roughness[I],I==Metal?.79f:I==Shield?.28f:.0f);
            continue;
        }
        PitCrew->UpdateMeshSection(I,Part[I].Positions,Part[I].Normals,
            TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
        if (bEntering)
            if (auto* Mat = Cast<UMaterialInstanceDynamic>(PitCrew->GetMaterial(I)))
                Mat->SetVectorParameterValue(TEXT("Color"),Palette[I]);
    }
    if (bEntering) PitCrew->SetVisibility(true);
}
