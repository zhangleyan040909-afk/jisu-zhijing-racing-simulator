#include "ShanghaiRace.h"
#include "Sim/CasingShape.h"
#include "Sim/TyreProfile.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace ShanghaiBelt {
    constexpr int32 Steps=144,Shoulder=7,Half=2;
    constexpr int32 Span=Half+Shoulder+shsim::coachwork::wheelstudy::flexibleBands;
    constexpr int32 Stride=2*Span+1;
    constexpr double RowPitch=2.*UE_DOUBLE_PI*shsim::treadview::CasingShape::radius/Steps;
    static_assert((Steps+1)*Stride<=3625,"Live crown stream budget");
}

// Shared circumferential vertices (except at the UV seam) keep streaming
// bounded to the shoulder and contact surface. All distances below are cm.
void FShanghaiCasing::Build(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,int32 Id)
{
    using namespace ShanghaiBelt;
    const auto Profile=shsim::coachwork::TyreProfile::fitted(Id<2);
    const double Side=(Id%2)?1.:-1.;
    const double Centre=-100.*Side*Profile.dish;
    LastAngle=-100.; LastDamage=LastCrush=LastWear=-1.;
    Film=LastGrain=LastCure=LastDebris=-1;
    LastPattern=-1.f;
    FRandomStream Random(75801+Id*181);
    for(int32 Kind=0;Kind<3;++Kind)
    {
        auto& Layer=Layers[Kind];
        Layer.Rest.Reset();
        Layer.Position.Reset();
        Layer.Normal.Reset();
        TArray<int32> Indices;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        auto Emit=[&](double A,double R,double Y,double Out,double Seed) {
            const FVector Axis(FMath::Cos(A),0.,FMath::Sin(A));
            const FVector P=Axis*R+FVector(0.,Y+Centre,0.);
            const FVector N=Axis*FMath::Sqrt(FMath::Max(0.,1.-Out*Out))+FVector(0.,Out,0.);
            const double Band=FMath::Clamp(Side*Y/(100.*Profile.halfTread),-1.,1.);
            const double Flex=FMath::SmoothStep(32.1,35.7,R);
            // At forward roll phi, the low point is (sin phi,0,-cos phi).
            // Cache sector coordinates here, including the 63 -> 0 seam.
            const auto Bin=shsim::treadview::sector(A,shsim::TreadHistory::sectors);
            const auto Radial=shsim::treadview::CasingShape::profile(R);
            Layer.Rest.Add(FPoint{P,N,Band,Flex,Seed,Bin.blend,Radial.sleeve,Radial.flank,1./R,Bin.cell});
            Layer.Position.Add(P);
            Layer.Normal.Add(N);
            UV.Emplace(Y,A/(2.*UE_DOUBLE_PI));
            const FVector T=FVector::CrossProduct(FVector(-Axis.Z,0.,Axis.X),N);
            Tangents.Emplace(T,false);
        };
        if(Kind==0)
        {
            for(int32 I=0;I<=Steps;++I)
            for(int32 J=-Span;J<=Span;++J)
            {
                const double A=I*(2.*UE_DOUBLE_PI/Steps);
                const double S=J<0?-1.:1.;
                const int32 K=FMath::Abs(J)-Half;
                if(K<=0) Emit(A,36.,J*(100.*Profile.halfTread/Half),0.,0.);
                else if(K>Shoulder)
                {
                    // Continue through the upper moulded sidewall. Both edges
                    // are stitched to the stationary-bead profile at zero flex.
                    const auto Ring=shsim::coachwork::wheelstudy::sidewall[K-Shoulder];
                    Emit(A,100.*Ring.radius,100.*S*(Profile.halfWidth-Ring.recess),S,0.);
                }
                else
                {
                    const auto Corner=Profile.corner(double(K)/Shoulder);
                    const double Slope=(Corner.y-Profile.halfTread)/FMath::Square(Profile.halfWidth-Profile.halfTread);
                    const double Rise=(Corner.r-Profile.shoulder)/FMath::Square(Profile.radius-Profile.shoulder);
                    Emit(A,100.*Corner.r,100.*S*Corner.y,S*Slope/FMath::Sqrt(Slope*Slope+Rise*Rise),0.);
                }
                if(I>0 && J>-Span)
                {
                    const int32 D=Layer.Rest.Num()-1,C=D-1,B=D-(2*Span+1),A0=B-1;
                    Indices.Append({A0,C,D,A0,D,B});
                }
            }
        }
        else
        {
            // Irregular raised chips. A fixed threshold per chip guarantees
            // the same piece reappears at the same wheel angle after a pause.
            for(int32 I=0;I<(Kind==1?168:88);++I)
            {
                const double A=Random.FRand()*2.*UE_DOUBLE_PI;
                const double Y=(Random.FRand()*2.-1.)*96.*Profile.halfTread;
                const double L=(Kind==1?.031:.012)*(.4+Random.FRand());
                const double W=.14+.36*Random.FRand(), Seed=Random.FRand();
                const int32 J=Layer.Rest.Num();
                Emit(A-L,36.025,Y-W*.35,0.,Seed);
                Emit(A,36.025,Y-W,-.25,Seed);
                Emit(A+L,36.025,Y+.21*W,0.,Seed);
                Emit(A,36.025,Y+W,.25,Seed);
                Emit(A+.23*L,Kind==1?36.14:36.33,Y,0.,Seed);
                Indices.Append({J,J+4,J+3,J+3,J+4,J+2,J+2,J+4,J+1,J+1,J+4,J});
            }
        }
        const int32 Slot=4+Kind;
        Layer.Scars.Reset();
        if(Kind==0)
        {
            Layer.Scars.Init(FColor(0,0,0,255),Layer.Rest.Num());
            Layer.Baseline=Layer.Position;
            Layer.Deflected.Init(0,Steps+1);
        }
        Mesh->CreateMeshSection(Slot,Layer.Position,Indices,Layer.Normal,UV,Layer.Scars,Tangents,false);
        Layer.bShown=Kind==0;
        Mesh->SetMeshSectionVisible(Slot,Layer.bShown);
        if(Kind==0)
        {
            // AlwaysCook /Game/Finishes. A source checkout without the
            // authored shader can still run with the base sidewall paint.
            auto* RubberMaterial=LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/Finishes/M_RaceTyre.M_RaceTyre"));
            if(RubberMaterial)
            {
                auto* Tread=UMaterialInstanceDynamic::Create(RubberMaterial,Mesh);
                Tread->SetScalarParameterValue(TEXT("WidthCM"),float(100.*Profile.halfTread));
                Tread->SetScalarParameterValue(TEXT("TreadSeed"),float(Id+1)*.261f);
                Mesh->SetMaterial(Slot,Tread);
            }
            else Mesh->SetMaterial(Slot,Mesh->GetMaterial(0));
        }
        else
        {
            auto* Surface=UMaterialInstanceDynamic::Create(Paint,Mesh);
            Surface->SetVectorParameterValue(TEXT("Color"),Kind==1?
                FLinearColor(.031f,.029f,.026f):FLinearColor(.22f,.165f,.107f));
            Surface->SetScalarParameterValue(TEXT("Roughness"),.91f);
            Mesh->SetMaterial(Slot,Surface);
        }
    }
}

double FShanghaiCasing::Update(UProceduralMeshComponent* Mesh,int32 Id,const shsim::WheelState& Tyre,bool bOnJack)
{
    using namespace shsim::treadview;
    using namespace ShanghaiBelt;
    if(Layers[0].Rest.IsEmpty())return 0.;
    const auto Shape=CasingShape::fromWheel(Tyre,Id<2,bOnJack);
    const double Travel=CasingShape::radius-Shape.support;
    const double Rotation=Tyre.rollingAngle;
    const double Damage=Tyre.flatSpot+Tyre.wear+Tyre.graining+Tyre.pickup+Tyre.gravelCover+Tyre.grassCover
                       +Tyre.blisterBand[0]+Tyre.blisterBand[1]+Tyre.blisterBand[2];
    auto* Sidewall=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
    auto* Crown=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(4));
    const int32 FilmStep=FMath::RoundToInt(Tyre.waterFilm*50.);
    if(FilmStep!=Film)
    {
        Film=FilmStep;
        if(Sidewall)Sidewall->SetScalarParameterValue(TEXT("RainAmount"),.02f*Film);
        if(Crown && Crown!=Sidewall)Crown->SetScalarParameterValue(TEXT("RainAmount"),.02f*Film);
    }
    if(Crown && Crown!=Sidewall)
    {
        // The compound selector still owns the shared sidewall layer.
        // Forward wet tread grooves independently of wheel rotation.
        const float Pattern=Sidewall?Sidewall->K2_GetScalarParameterValue(TEXT("Layer")):3.f;
        if(Pattern!=LastPattern)
        {
            LastPattern=Pattern;
            Crown->SetScalarParameterValue(TEXT("Layer"),Pattern);
        }
        auto Parameter=[Crown](const TCHAR* Key,double Value,int32& Cache)
        {
            const int32 Code=FMath::RoundToInt(Value*255.);
            if(Code==Cache)return;
            Cache=Code;
            Crown->SetScalarParameterValue(FName(Key),float(Code)/255.f);
        };
        Parameter(TEXT("Grain"),Tyre.graining,LastGrain);
        Parameter(TEXT("Cured"),Tyre.heatAge,LastCure);
        Parameter(TEXT("Debris"),Tyre.pickup,LastDebris);
    }
    // Shear can reverse on a locked wheel without a change of load or angle.
    if(FMath::Abs(LastAngle-Rotation)<.0001 && FMath::Abs(Travel-LastCrush)<.0001 &&
       FMath::Abs(Shape.shearY-LastShearY)<.001 && FMath::Abs(Shape.shearX-LastShearX)<.001 &&
       FMath::Abs(Shape.half-LastPatch)<.001 && FMath::Abs(Shape.recovery-LastRecovery)<.001 &&
       FMath::Abs(Damage-LastDamage)<.00001)
        return LastCrush;
    LastShearX=Shape.shearX; LastShearY=Shape.shearY; LastPatch=Shape.half; LastRecovery=Shape.recovery;
    LastAngle=Rotation; LastDamage=Damage; LastCrush=Travel;
    // Counter-rotate the contact normal into tyre space. Yaw and banking
    // already follow the car's local road support plane.
    const FVector Down(FMath::Sin(Rotation),0.,-FMath::Cos(Rotation));
    const double Side=(Id%2)?1.:-1.;
    const FVector Along(-Down.Z,0.,Down.X);
    const double Wear=Tyre.wear+Tyre.flatSpot+Tyre.blisterBand[0]+Tyre.blisterBand[1]+Tyre.blisterBand[2];
    const bool bRecoat=FMath::Abs(Wear-LastWear)>.00003;
    if(bRecoat) LastWear=Wear;
    const double Rubber=FMath::Min(1.,Tyre.pickup+.8*Tyre.graining+.44*Tyre.wear+Tyre.flatSpot
                                       +Tyre.blisterBand[0]+Tyre.blisterBand[1]+Tyre.blisterBand[2]);
    const double Gravel=FMath::Min(1.,Tyre.gravelCover+.6*Tyre.grassCover+.76*Tyre.pickup);
    for(int32 Kind=0;Kind<3;++Kind)
    {
        auto& Layer=Layers[Kind];
        const int32 Slot=4+Kind;
        bool bShow=Kind==0;
        if(Kind==0)
        {
            // Locked and rolling wheels retain the same UV scars. Cache the
            // unloaded belt instead of looking up 3 x 64 samples per vertex
            // every frame. Only disturbed rows need a position write.
            if(bRecoat)
            {
                for(int32 I=0;I<Layer.Rest.Num();++I)
                {
                    auto& V=Layer.Rest[I];
                    if(V.Flex<=0.)continue;
                    const auto ScarData=scars(Tyre,V.Cell,V.CellAlpha,V.Band);
                    V.Loss=V.Flex*ScarData.lossCM();
                    Layer.Scars[I]=FColor(Scar::channel(ScarData.wear*V.Flex),
                        Scar::channel(ScarData.flat*V.Flex),
                        Scar::channel(FMath::Sqrt(ScarData.blister)*V.Flex),255);
                    Layer.Baseline[I]=V.Point-FVector(V.Point.X,0.,V.Point.Z)*(V.Loss/36.);
                }
            }
            for(int32 Row=0;Row<=Steps;++Row)
            {
                const int32 Start=Row*Stride;
                const auto& Axis=Layer.Rest[Start+Span].Normal;
                const auto Slice=Shape.section(FVector::DotProduct(Axis,Down),FVector::DotProduct(Axis,Along),RowPitch);
                if(!bRecoat && !Slice.active && Layer.Deflected[Row]<=0.f)continue;
                // Fade differential normals at the edge of the active rows.
                Layer.Deflected[Row]=Slice.active?float(FMath::Clamp(Slice.influence*6.,1.e-8,1.)):0.f;
                for(int32 I=Start;I<Start+Stride;++I)
                {
                    const auto& V=Layer.Rest[I];
                    FVector P=Layer.Baseline[I];
                    if(Slice.active)
                    {
                        const auto D=Shape.displacement(Slice,{V.Sleeve,V.Flank},Side*V.Band,V.Loss,
                                                        FVector::DotProduct(P,Down));
                        P+=Along*D.forward-Down*D.up;
                        P.Y+=D.right;
                    }
                    Layer.Position[I]=P;
                    Layer.Normal[I]=V.Normal;
                }
            }
            // Differentiated normals honour load and shear across both
            // shoulders. Use the identical neighbours on both UV seam copies.
            for(int32 Row=0;Row<=Steps;++Row)
            {
                if(Layer.Deflected[Row]<=0.f)continue;
                const int32 Prev=(Row==0?Steps-1:Row-1)*Stride;
                const int32 Next=(Row>=Steps-1?Row-(Steps-1):Row+1)*Stride;
                const auto& P=Layer.Position;
                for(int32 J=1;J<Stride-1;++J)
                {
                    const int32 I=Row*Stride+J;
                    const FVector N=FVector::CrossProduct(P[I+1]-P[I-1],P[Next+J]-P[Prev+J]);
                    const auto& RestN=Layer.Rest[I].Normal;
                    const FVector Bent=N.GetSafeNormal(1.e-16,RestN);
                    Layer.Normal[I]=Layer.Deflected[Row]>=1.f?Bent:
                        FMath::Lerp(RestN,Bent,double(Layer.Deflected[Row])).GetSafeNormal(1.e-16,RestN);
                }
            }
        }
        else if((Kind==1?Rubber:Gravel)>.003)
        {
            for(int32 Start=0;Start<Layer.Rest.Num();Start+=5)
            {
                const auto& Root=Layer.Rest[Start];
                const auto Mark=scars(Tyre,Root.Cell,Root.CellAlpha,Root.Band);
                const double Visibility=Kind==1?FMath::Min(1.,.34*Mark.wear+.64*Tyre.pickup+
                    Tyre.graining*(.5+.5*FMath::Abs(Root.Band))+.78*Mark.flat+.56*Mark.blister):Gravel;
                if(Visibility<Root.Seed)
                {
                    // Retire all four faces together. No hidden grit below
                    // the casing can poke through the belt during a skid.
                    for(int32 I=Start;I<Start+5;++I)Layer.Position[I]=FVector::ZeroVector;
                    continue;
                }
                bShow=true;
                for(int32 I=Start;I<Start+5;++I)
                {
                    const auto& V=Layer.Rest[I];
                    const auto ScarData=scars(Tyre,V.Cell,V.CellAlpha,V.Band);
                    const double Loss=V.Flex*ScarData.lossCM();
                    FVector P=V.Point-FVector(V.Point.X,0.,V.Point.Z)*(Loss*V.InvRadius);
                    const auto Slice=Shape.section(FVector::DotProduct(V.Point,Down)*V.InvRadius,
                                                   FVector::DotProduct(V.Point,Along)*V.InvRadius,RowPitch);
                    const auto D=Shape.displacement(Slice,{V.Sleeve,V.Flank},Side*V.Band,Loss,
                                                    FVector::DotProduct(P,Down));
                    P+=Along*D.forward-Down*D.up;
                    P.Y+=D.right;
                    Layer.Position[I]=P;
                }
            }
        }
        if(Layer.bShown!=bShow)
        {
            Mesh->SetMeshSectionVisible(Slot,bShow);
            Layer.bShown=bShow;
        }
        if(!bShow)continue;
        Mesh->UpdateMeshSection(Slot,Layer.Position,Layer.Normal,
            TArray<FVector2D>(),Layer.Scars,TArray<FProcMeshTangent>());
    }
    return Travel;
}
