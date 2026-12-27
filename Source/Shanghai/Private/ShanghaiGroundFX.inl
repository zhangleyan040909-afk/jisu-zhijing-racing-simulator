#include "ShanghaiLooseStone.inl"
#include "ShanghaiSprays.inl"
// Included by ShanghaiStage.inl. World-space, SI units until mesh upload.
// All transient effects consume the same fixed-step samples, independently
// of render frequency. No actors or collision bodies per stone or spark.
struct FShanghaiGroundFX
{
    FShanghaiLooseStone Aggregate;
    FShanghaiSprays Sprays;
    using FEvent=shsim::RoadEvent;
    static constexpr int32 CloudCount=ShanghaiStage::ParticleCount;
    static constexpr int32 ChipCount=176;
    static constexpr double H=shsim::Vehicle::dt;
    enum ELayer { Rubber, Rut, Damp, Stone, StoneLight, StoneDark, Hot, Ember, LayerCount };
    struct FBatch
    {
        UProceduralMeshComponent* Mesh=nullptr; // owned by the circuit, retained by GroundParts
        TArray<FVector> V,N;
        TArray<FVector2D> UV;
        TArray<FLinearColor> Colour;
        TArray<FProcMeshTangent> Tangents;
        int32 Head=0;
        bool Dirty=false;
        void Init(UProceduralMeshComponent* In,UMaterialInterface* Base,FLinearColor Tint,int32 Capacity,float Rough)
        {
            Mesh=In;
            Mesh->SetCastShadow(false);
            Mesh->SetVisibility(false);
            V.Init(FVector::ZeroVector,Capacity*4);
            N.Init(FVector::UpVector,Capacity*4);
            TArray<int32> Indices;
            for(int32 J=0;J<Capacity;++J)
            {
                const int32 K=J*4;
                Indices.Append({K,K+1,K+2,K,K+2,K+3});
                UV.Append({FVector2D(0.,0.),FVector2D(0.,1.),FVector2D(1.,1.),FVector2D(1.,0.)});
            }
            Mesh->CreateMeshSection_LinearColor(0,V,Indices,N,UV,Colour,Tangents,false,false);
            if(Base)
            {
                auto* Mat=UMaterialInstanceDynamic::Create(Base,Mesh);
                Mat->SetVectorParameterValue(TEXT("Color"),Tint);
                Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);
                Mesh->SetMaterial(0,Mat);
            }
        }
        void Quad(FVector A,FVector B,FVector C,FVector D,const FVector& Face)
        {
            const int32 I=Head;
            Head=(Head+4)%V.Num();
            FVector Normal=FVector::CrossProduct(D-A,B-A).GetSafeNormal(1.e-20);
            if(FVector::DotProduct(Normal,Face)<0.){Swap(B,D);Normal=-Normal;}
            V[I]=A*100.;V[I+1]=B*100.;V[I+2]=C*100.;V[I+3]=D*100.;
            for(int32 K=0;K<4;++K)N[I+K]=Normal;
            Dirty=true;
        }
        void Clear()
        {
            if(Mesh->IsVisible() || Dirty)
            {
                for(FVector& P:V)P=FVector::ZeroVector;
                Mesh->SetVisibility(false);
            }
            Head=0;Dirty=false;
        }
        void Flush()
        {
            if(!Dirty)return;
            Mesh->UpdateMeshSection_LinearColor(0,V,N,UV,Colour,Tangents,false);
            if(!Mesh->IsVisible())Mesh->SetVisibility(true);
            Dirty=false;
        }
    } Batch[LayerCount];
    struct FCloud
    {
        FVector At,Velocity,Direction;
        double Age=0.,Life=0.,Amount=0.,Stretch=0.;
        int32 Kind=0;
    } Clouds[CloudCount]{};
    struct FChip
    {
        FVector At,Velocity;
        double Age=0.,Life=0.,Floor=0.,Slope=0.,Size=0.,Exposure=0.;
        bool Metal=false;
        int32 Bounces=0;
    } Chips[ChipCount]{};
    struct FContact
    {
        double Haze=0.;
        int32 Prev=INDEX_NONE;
        FVector Left=FVector::ZeroVector,Right=FVector::ZeroVector;
    } Path[4]{};
    FRandomStream Stream{18275};
    uint64 Seen=0,Generation=0,Session=0;
    int32 ChipIndex=0,CloudIndex=0;
    double SparkDebt=0.,SprayDebt[shsim::RaceControl::fieldSize-1]{};
    double Rand(){return Stream.FRand();}
    void Init(TArray<TObjectPtr<UProceduralMeshComponent>>& Parts,AActor* Owner,
              UMaterialInterface* Paint,UMaterialInterface* Light)
    {
        auto Add=[&](ELayer L,FLinearColor C,int32 Count,float R)
        {
            auto* Piece=ShanghaiStage::Part(Owner);
            Parts.Add(Piece);
            Batch[L].Init(Piece,L>=Hot?Light:Paint,C,Count,R);
        };
        Sprays.Init(Owner);
        Aggregate.Init(Owner,Paint,Parts);
        Add(Rubber,{.026f,.026f,.025f},1024,.76f);
        Add(Rut,{.175f,.124f,.081f},768,.91f);
        Add(Damp,{.068f,.070f,.071f},384,.48f);
        constexpr int32 GrainFaces=shsim::GravelFlight::capacity*4;
        Add(Stone,{.31f,.217f,.142f},GrainFaces,.89f);
        Add(StoneLight,{.45f,.402f,.326f},GrainFaces,.83f);
        Add(StoneDark,{.11f,.086f,.065f},GrainFaces,.94f);
        Add(Hot,{38.f,12.5f,1.82f},ChipCount,.4f);
        Add(Ember,{8.7f,1.21f,.058f},ChipCount,.4f);
    }
    void Reset(bool bRoad)
    {
        Sprays.Clear();
        for(auto& P:Path)P=FContact{};
        for(auto& C:Clouds)C.Life=0.;
        for(auto& S:Chips)S.Life=0.;
        SparkDebt=0.;
        for(auto& Debt:SprayDebt)Debt=0.;
        for(int32 L=bRoad?0:Stone;L<LayerCount;++L)Batch[L].Clear();
    }
    void Mark(const FEvent::Foot& P,int32 Wheel)
    {
        auto& F=Path[Wheel];
        const int32 L=P.rut>.16?Rut:P.mark>.075?Rubber:P.damp>.24?Damp:INDEX_NONE;
        if(L==INDEX_NONE){F.Prev=INDEX_NONE;return;}
        const double Strength=L==Rubber?P.mark:L==Rut?P.rut:P.damp;
        const double Half=shsim::coachwork::TyreProfile::fitted(Wheel<2).halfTread;
        const FVector At(P.x,P.y,P.z+(L==Rut?-.020:.006));
        const FVector Side=FVector(-FMath::Sin(P.heading),FMath::Cos(P.heading),P.slope)
            *(Half*(.52+.40*Strength)*(.94+.08*Rand()));
        const FVector A=At-Side,B=At+Side;
        if(F.Prev==L)
        {
            const double Length=(A-F.Left).Size();
            if(Length<(L==Damp?.93:.34))return;
            if(Length<2.1)
            {
                // Thin outer ribs leave broken streaks in the contact edges.
                auto Band=[&](double Start,double End)
                {
                    Batch[L].Quad(FMath::Lerp(F.Left,F.Right,Start),FMath::Lerp(F.Left,F.Right,End),
                            FMath::Lerp(A,B,End),FMath::Lerp(A,B,Start),FVector::UpVector);
                };
                Band(.105,.895);
                if(L!=Damp && Rand()<.33+.65*Strength){Band(.0,.075);Band(.92,1.);}
            }
        }
        F.Prev=L;F.Left=A;F.Right=B;
    }
    void EmitChip(FVector Point,FVector Velocity,FVector Side,double Grade,bool bHot)
    {
        auto& S=Chips[ChipIndex];
        ChipIndex=(ChipIndex+1)%ChipCount;
        S.At=Point;S.Floor=Point.Z;S.Slope=Grade;
        S.At.Z+=.015;S.Metal=bHot;S.Age=0.;S.Bounces=0;
        S.Life=bHot?.12+.28*Rand():.38+.55*Rand();
        S.Size=bHot?.0028+.0054*Rand():.006+.014*Rand();
        S.Exposure=.0014+.0051*Rand();
        S.Velocity=Velocity*(bHot?.40+.46*Rand():.04+.24*Rand())
            +Side*((Rand()-.5)*(bHot?5.8:6.4));
        S.Velocity.Z=.44+(bHot?4.8:4.9)*Rand();
    }
    void Emit(const FEvent& E)
    {
        const FVector Velocity(E.vx,E.vy,0.);
        const FVector Side=FVector(-E.vy,E.vx,0.).GetSafeNormal();
        Sprays.Player(E);
        static const bool bIsolate=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiContactReview")) &&
            FParse::Param(FCommandLine::Get(),TEXT("ShanghaiNiagaraOnly"));
        if(!bIsolate)SparkDebt+=E.spark*H*(Sprays.Ready(FShanghaiSprays::Metal)?176.:455.);
        while(SparkDebt>=1.)
        {
            --SparkDebt;
            EmitChip(FVector(E.x,E.y,E.z)+Side*((Rand()-.5)*.16),Velocity,Side,E.slope,true);
        }
        for(int32 I=0;I<4;++I)
        {
            const auto& P=E.tyre[I];auto& F=Path[I];
            Mark(P,I);
            const FVector At(P.x,P.y,P.z);
            const double Peak=FMath::Max3(P.dust,P.smoke,P.spray);
            const int32 K=Peak==P.smoke?0:Peak==P.dust?1:2;
            if(bIsolate && K==0)continue;
            F.Haze+=H*Peak*(K==0?84.:K==1?41.:62.);
            if(F.Haze>=1.)
            {
                --F.Haze;
                auto& C=Clouds[CloudIndex];
                CloudIndex=(CloudIndex+1)%CloudCount;
                C.At=At+Side*((Rand()-.5)*.19)+FVector(0.,0.,.018);
                C.Direction=Velocity.GetSafeNormal();
                C.Stretch=FMath::Min(.76,Velocity.Size()*(K==2?.015:.013));
                C.At-=C.Direction*(C.Stretch*.41);
                C.Velocity=Velocity*(.07+.13*Rand())+Side*((Rand()-.5)*2.7+(I%2?.45:-.45));
                C.Velocity.Z=1.15+Rand()*(K==2?2.78:1.36);
                C.Age=0.;C.Life=(K==0?1.21:K==1?1.47:.65)*(.81+.35*Rand());
                C.Kind=K;C.Amount=Peak;
            }
        }
    }
    void Advect()
    {
        for(auto& C:Clouds)if(C.Age<C.Life)
        {
            C.Age+=H;
            C.At+=C.Velocity*H;
            C.Velocity+=(FVector(.72,.31,C.Kind==2?-.81:.51)-C.Velocity)*(3.8*H);
        }
        for(auto& S:Chips)if(S.Age<S.Life)
        {
            S.Age+=H;
            S.Velocity.Z-=9.81*H;
            S.At+=S.Velocity*H;
            S.Floor+=S.Slope*S.Velocity.Size2D()*H;
            S.Velocity*=1.-H*(S.Metal?2.6:1.34);
            if(S.At.Z<S.Floor+S.Size)
            {
                S.At.Z=S.Floor+S.Size;
                S.Velocity*=.61;
                S.Velocity.Z=.48*FMath::Abs(S.Velocity.Z);
                if(++S.Bounces>2 || S.Velocity.Z<.16)S.Life=0.;
            }
        }
    }
    void RenderChips(const FVector& Eye,int32 Quality,const shsim::GravelFlight& Fragments)
    {
        for(int32 L=Stone;L<LayerCount;++L)Batch[L].Clear();
        const FVector Up=FVector::UpVector;
        for(int32 I=0;I<ChipCount;++I)
        {
            const auto& S=Chips[I];
            if(S.Age>=S.Life || (Quality==0 && I%2))continue;
            const FVector View=Eye-S.At;
            if(View.SizeSquared()>19600.)continue;
            const double Size=S.Size*(1.-.72*S.Age/S.Life);
            if(S.Metal)
            {
                const FVector Dir=S.Velocity.GetSafeNormal();
                const FVector W=FVector::CrossProduct(Dir,View).GetSafeNormal()*Size;
                const FVector Tail=S.At-S.Velocity*S.Exposure;
                auto& Glow=Batch[S.Age<S.Life*.36?Hot:Ember];
                Glow.Quad(Tail-W*.18,Tail+W*.18,S.At+W,S.At-W,View);
            }
            else
            {
                // Four faceted sides. Twist as each fragment tumbles.
                const double A=I*2.417+S.Age*18.;
                const FVector X=FVector(FMath::Cos(A),FMath::Sin(A),0.)*(1.23*Size);
                const FVector Y=FVector::CrossProduct(Up,X)*.68;
                const FVector T=S.At+Up*Size;
                const FVector B=S.At-Up*Size*.74;
                auto& Rock=Batch[Stone];
                Rock.Quad(T,S.At+X,B,S.At+Y,X+Y);
                Rock.Quad(T,S.At-X,B,S.At+Y,-X+Y);
                Rock.Quad(T,S.At-X,B,S.At-Y,-X-Y);
                Rock.Quad(T,S.At+X,B,S.At-Y,X-Y);
            }
        }
        Aggregate.RenderFragments(Fragments,Eye,Quality,Batch[Stone],Batch[StoneLight],Batch[StoneDark]);
        for(auto& B:Batch)B.Flush();
    }
    void RenderClouds(const FVector& Eye,const TArray<TObjectPtr<UProceduralMeshComponent>>& Parts,int32 Quality)
    {
        for(int32 K=0;K<CloudCount;++K)
        {
            auto* Puff=Parts[ShanghaiStage::FirstParticle+K].Get();
            const auto& C=Clouds[K];
            const bool Show=C.Age<C.Life && (Quality!=0 || K%2==0);
            if(Puff->IsVisible()!=Show)Puff->SetVisibility(Show);
            if(!Show)continue;
            const double T=C.Age/C.Life;
            const double R=.126+FMath::Sqrt(T)*(C.Kind==1?1.26:C.Kind==2?1.11:1.12);
            const FVector View=(Eye-C.At).GetSafeNormal();
            const double Across=FVector::CrossProduct(View,C.Direction).Size();
            const FVector U=Across>.01?C.Direction:FVector::RightVector;
            FRotator Facing=FRotationMatrix::MakeFromXY(View,U).Rotator();
            Facing.Roll+=FMath::Sin(K*35.1)*7.+C.Age*16.;
            const double Width=R+C.Stretch*Across*(1.-T);
            const FVector Centre=C.At+FVector(0.,0.,.17*R);
            Puff->SetWorldTransform(FTransform(Facing,Centre*100.,FVector(1.,Width,R*.75)));
            const float Fade=float((1.-T)*(1.-T)*(.35+.65*C.Amount));
            FLinearColor Tone=C.Kind==0?FLinearColor(.57f,.61f,.649f,(Sprays.Ready(FShanghaiSprays::Tyre)?.255f:.48f)*Fade):
                 C.Kind==1?FLinearColor(.52f,.389f,.263f,.54f*Fade):FLinearColor(.53f,.61f,.702f,.30f*Fade);
            if(auto* M=Cast<UMaterialInstanceDynamic>(Puff->GetMaterial(0)))
                M->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Tone);
        }
    }
    void RivalSpray(const shsim::Drive& Drive,const shsim::RaceControl& Race,double Elapsed)
    {
        if(!Race.showField() || Elapsed<=0.)return;
        for(const auto& Car:Race.bots)
        {
            const double Gap=FMath::Abs(std::remainder(Car.s-Drive.road.s,shsim::Circuit::Length));
            if(Gap>86.)continue;
            const auto& V=Car.car;
            const FVector Heading(FMath::Cos(V.yaw),FMath::Sin(V.yaw),0.);
            const FVector Side(-Heading.Y,Heading.X,0.);
            double Strength=0.;
            for(int32 I=0;I<4;++I)
            {
                FEvent::Foot Foot;
                FEvent::classify(Foot,V.wheels[I],V.speed);
                if(I>=2)Strength+=Foot.spray*.5;
                const double X=I<2?V.setup.frontArm:-V.setup.rearArm;
                const double Y=V.setup.contactTrack(I<2)*(I%2? .5:-.5);
                Sprays.Feed(1+Car.color,I,Foot.smoke,Elapsed,
                    FVector(V.x,V.y,Car.contact.wheelZ[I]+.033)+Heading*X+Side*Y,Heading);
            }
            double Spark=0.,Z=0.;
            for(int32 K=0;K<3;++K)
                if(Car.contact.solidSkid[K] && V.skidX==shsim::GroundForces::skidStations[K])
                {
                    Spark=FMath::Sqrt(FEvent::unit(V.skidWatts/28500.));
                    Z=Car.contact.skidZ[K];
                }
            Sprays.Feed(1+Car.color,4,Spark,Elapsed,FVector(V.x,V.y,Z+.012)+Heading*V.skidX,Heading);
            if(Strength<=0.)continue;
            auto& Debt=SprayDebt[Car.color];
            Debt+=Strength*Elapsed*22.;
            while(Debt>=1.)
            {
                --Debt;
                const auto Line=Drive.track.at(Car.s-1.56-Car.speed*(Debt/22.));
                const double Right=Car.offset+(Rand()<.5?-.82:.82);
                const FVector Forward(FMath::Cos(Line.yaw),FMath::Sin(Line.yaw),0.);
                const FVector Across(-Forward.Y,Forward.X,0.);
                auto& C=Clouds[CloudIndex];
                CloudIndex=(CloudIndex+1)%CloudCount;
                C.At=FVector(Line.x,Line.y,shsim::surfaceAt(Line.station,Right).z+.06)+Across*Right;
                C.Velocity=Forward*(Car.speed*.15)+Across*(Rand()*2.-1.)+FVector(0.,0.,1.6+Rand());
                C.Direction=Forward;C.Stretch=.42;
                C.Age=0.;C.Life=.56;C.Kind=2;C.Amount=Strength*.85;
            }
        }
    }
    void Tick(const shsim::Drive& Drive,const shsim::RaceControl& Race,const FVector& Eye,
              const TArray<TObjectPtr<UProceduralMeshComponent>>& Parts,bool Garage,int32 Quality)
    {
        Sprays.Poll(Quality);
        const auto& History=Drive.history;
        if(Garage || Generation!=History.generation || Seen>History.serial)
        {
            Reset(Garage || Session!=History.session);
            Generation=History.generation;Session=History.session;
            Seen=Garage?History.serial:0;
        }
        if(History.serial-Seen>History.Count)
        {
            Reset(false);
            Seen=History.serial-History.Count;
        }
        const double Elapsed=double(History.serial-Seen)*H;
        while(Seen<History.serial)
        {
            Advect();
            Emit(History.event(++Seen));
        }
        Aggregate.Update(Drive,Eye,!Garage && Quality>0);
        RivalSpray(Drive,Race,Elapsed);
        RenderChips(Eye,Quality,History.fragments);
        RenderClouds(Eye,Parts,Quality);
    }
};
