// Thin details are projected on the triangles actually rendered, including
// the chord used by the runoff wall. U follows station, V points outwards.
namespace PavingDetail
{
    struct FPatch
    {
        FVector A,B,C,D;
        FVector Sample(double U,double V) const
        {
            return U<V ? A*(1.-V)+B*(V-U)+C*U : A*(1.-U)+C*V+D*(U-V);
        }
    };

    struct FBatch
    {
        FSurface Dark,Ochre,Flint;
        int32 Stones=0,Marbles=0,Spalls=0,Joints=0,Cells=0;

        // A small shared-vertex cap. The asymmetric crown and tilted shoulders
        // catch grazing light, with the open base buried in the supporting bed.
        static void Chip(FSurface& Mesh,const FPatch& Patch,double U,double V,double Angle,double Radius,
                         double Aspect,double Rise,double Skew)
        {
            const FVector Centre=Patch.Sample(U,V);
            FVector Z=FVector::CrossProduct(Patch.C-Patch.A,U<V?Patch.B-Patch.A:Patch.D-Patch.A);
            if(Z.Z<0.)Z=-Z;
            Z=Z.GetSafeNormal();
            const FVector Axis(FMath::Cos(Angle),FMath::Sin(Angle),0.);
            const FVector Y=FVector::CrossProduct(Z,Axis).GetSafeNormal();
            const FVector X=FVector::CrossProduct(Y,Z);
            const int32 Id=Mesh.Positions.Num();
            const FVector Base=Centre-Z*.0018;
            auto Point=[&](FVector P,FVector N){
                Mesh.Positions.Add(P*100.);
                Mesh.Normals.Add(N.GetSafeNormal());
            };
            Point(Base+X*Radius, Z*.58+X);
            Point(Base+Y*(Radius*Aspect)+X*(Radius*Skew),Z*.54+Y);
            Point(Base-X*(Radius*.81),Z*.63-X);
            Point(Base-Y*(Radius*Aspect*.87),Z*.42-Y);
            Point(Centre+Z*Rise+X*(Radius*Skew)-Y*(Radius*Aspect*.18),Z);
            for(int32 K=0;K<4;++K)
                Mesh.Indices.Append({Id+4,Id+(K+1)%4,Id+K});
        }

        // Raked gravel has alternating ridges with low-frequency lateral
        // drift. Both ends, the apron and the wall meet the original ribbon.
        void Trap(FSurface& Bed,const FPatch& Base,int32 S,int32 Step,int32 Side,bool bClose=false,
                  const shsim::GravelBed* History=nullptr)
        {
            FRandomStream Stream(6571+S*137+Side);
            if(bClose)
            {
                // The local surface shares the 25 x 10 cm physics lattice.
                // Only the 27 m pool is this dense; tracks live in history,
                // independent of the view and the cell allocation order.
                constexpr int32 Across=shsim::GravelBed::cols-1;
                const int32 Rows=Step*4;
                FVector Prev[Across+1],Next[Across+1];
                for(int32 I=0;I<=Rows;++I)
                {
                    const double Along=double(I)/Rows;
                    const double Station=S+.25*I;
                    for(int32 J=0;J<=Across;++J)
                    {
                        const double T=double(J)/Across;
                        const double Offset=Side*(14.+5.*T);
                        FVector P=Base.Sample(Along,T);
                        const double Height=History?History->height(Station,Offset):
                            shsim::GravelBed::rake(Station,Offset);
                        P.Z=shsim::surfaceAt(Station,Offset).z+Height;
                        Next[J]=P;
                    }
                    if(I>0)for(int32 J=0;J<Across;++J)
                    {
                        const FPatch Patch{Prev[J],Prev[J+1],Next[J+1],Next[J]};
                        if(History)
                        {
                            Bed.Quad(Patch.A,Patch.B,Patch.C,Patch.D,FVector::UpVector);
                            // Close the step between a live tile and the distant underlay.
                            const FVector Down=FVector::UpVector*.032;
                            if(I==1)Bed.Quad(Patch.A,Patch.B,Patch.B-Down,Patch.A-Down,Patch.A-Patch.D);
                            if(I==Rows)Bed.Quad(Patch.D,Patch.C,Patch.C-Down,Patch.D-Down,Patch.D-Patch.A);
                        }
                        const double Offset=Side*(14.05+.10*J);
                        const auto Profile=History?History->sample(Station-.125,Offset):shsim::GravelBed::Sample{};
                        const double Rise=1.+Profile.ridge*18.-Profile.packing*.67;
                        // Use the actual deformed surface for the darker, compacted lane.
                        // Uncompressed vertices tuck below the bed. Constant topology
                        // allows in-place streaming through repeated tyre passes.
                        if(History)
                        {
                            const double Tint=(std::min)(1.,Profile.packing*2.75);
                            const FVector Dip=FVector::UpVector*(.0038*Tint-.0028);
                            Dark.Quad(Patch.A+Dip,Patch.B+Dip,Patch.C+Dip,Patch.D+Dip,FVector::UpVector);
                        }
                        // 620 stones per metre. Stable triangles and colours
                        // permit streaming new positions into existing sections.
                        const int32 Count=3+int32((J+I*3)%10==0);
                        for(int32 K=0;K<Count;++K)
                        {
                            const double U=(K+.13+.74*Stream.FRand())/Count;
                            const double V=.10+.80*Stream.FRand();
                            const double Radius=.007+.016*Stream.FRand();
                            const double Angle=6.283*Stream.FRand();
                            const double Ratio=.53+.42*Stream.FRand();
                            const double Skew=(Stream.FRand()-.5)*.45;
                            Chip(Stream.FRand()<.49f?Ochre:Flint,Patch,U,V,
                                Angle,Radius,Ratio,.49*Radius*Rise,Skew);
                            ++Stones;
                        }
                    }
                    for(int32 J=0;J<=Across;++J)Prev[J]=Next[J];
                }
                return;
            }
            constexpr int32 Cuts=20;
            auto Profile=[&](int32 Station,double V,FVector P){
                if(V<=0. || V>=1. || !shsim::hasRunoff(Station-.5,Side) ||
                   !shsim::hasRunoff(Station+.5,Side))return P;
                const double Drift=FMath::Sin(.186*Station+V*2.4);
                // A shallow recessed base lets close-up grooves displace
                // the visible surface instead of clipping below a flat plane.
                P.Z+=-.014+.008*FMath::Sin(46.*V+Drift)+.005*FMath::Cos(.47*Station+V*17.);
                return P;
            };
            FVector A=Base.A,D=Base.D;
            for(int32 Cut=1;Cut<=Cuts;++Cut)
            {
                const double V=double(Cut)/Cuts;
                const FVector B=Profile(S,V,Base.Sample(0.,V));
                const FVector C=Profile(S+Step,V,Base.Sample(1.,V));
                const FPatch Patch{A,B,C,D};
                Bed.Quad(A,B,C,D,FVector::UpVector);
                for(int32 M=0;M<Step;++M)
                {
                    if(Stream.FRand()>(Cut<=4 ? .63f : .32f))continue;
                    const double Mid=(M+.21+.58*Stream.FRand())/Step;
                    const double Lateral=.24+.52*Stream.FRand();
                    const int32 Count=Stream.RandRange(1,3);
                    for(int32 K=0;K<Count;++K)
                    {
                        const double T=Mid+.085*(K-1)/Step;
                        const double W=Lateral+.4*(Stream.FRand()-.5);
                        const double Size=Stream.FRand();
                        const double R=.008+.023*Size*Size;
                        const double Angle=6.28*Stream.FRand();
                        const double Width=.56+.39*Stream.FRand();
                        const double Skew=.52*(Stream.FRand()-.5);
                        Chip(Stream.FRand()<.55f?Ochre:Flint,Patch,T,W,
                             Angle,R,Width,R*.52,Skew);
                        ++Stones;
                    }
                }
                A=B; D=C;
            }
        }

        void Kerb(FSurface& Concrete,const FPatch& Patch,int32 S,int32 Side,int32 Rib,int32 Step)
        {
            FRandomStream Stream(3091+S*157+Side*31+Rib);
            if(Stream.FRand()>(Rib==1 || Rib==2 ? .43f : .13f))return;
            const double U=.18+.64*Stream.FRand(), V=.25+.45*Stream.FRand();
            const double Span=(.037+.109*Stream.FRand())/Step;
            auto Edge=[&](double T,double W){return Patch.Sample(T,W)+FVector::UpVector*.002;};
            Concrete.Quad(Edge(U-Span,V),Edge(U-Span*.67,V+.14),
                          Edge(U+Span,V+.07),Edge(U+Span*.45,V-.051),FVector::UpVector);
            ++Spalls;
        }

        // Small tapered rolls of tread accumulate just outside the swept
        // path where braking is heaviest. They share the existing culled
        // aggregate batches. Use metre-stable candidates across mesh splits.
        void BrakeScatter(const FPatch& Patch,int32 S,int32 Step,int32 Side,
                          double A0,double A1,double B0,double B1)
        {
            if(FMath::Max(A1,B1)<2.15 || FMath::Min(A0,B0)>3.17)return;
            const FVector Tangent=Patch.D-Patch.A;
            const double Direction=FMath::Atan2(Tangent.Y,Tangent.X);
            for(int32 I=0;I<Step;++I){
                const double Station=S+I+.5;
                const double Load=ShanghaiRoadFinish::transfer(Station);
                if(Load<.12)continue;
                FRandomStream Rng(135137+(S+I)*397+Side*911);
                if(Rng.FRand()>.425*Load)continue;
                const double Height=Rng.FRand();
                const int32 Shards=1+int32(Height>.41)+int32(Height>.86);
                const double Drift=.223*FMath::Sin(.125*Station+Side*.61);
                const double Lateral=2.624+Drift+.24*(2.*Rng.FRand()-1.);
                for(int32 J=0;J<Shards;++J){
                    const double U=(I+.16+J*.239+.16*Rng.FRand())/Step;
                    const double D=Lateral+.054*(Rng.FRand()-.5);
                    const double Start=A0+(B0-A0)*U;
                    const double End=A1+(B1-A1)*U;
                    const double Radius=.012+.024*Rng.FRand();
                    const double Aspect=.22+.226*Rng.FRand();
                    const double Yaw=Direction+.94*(Rng.FRand()-.5);
                    if(D<Start+.049 || D>End-.049)continue;
                    Chip(Dark,Patch,U,(D-Start)/(End-Start),Yaw,Radius,
                         Aspect,Radius*.237,.16*Side);
                    ++Marbles;
                }
            }
        }

        // Populate only the outer course, away from the swept tyre envelope.
        // Polished transverse repairs follow the existing settlement table.
        void Course(const FPatch& Patch,int32 S,int32 Step,int32 Side,
                    double WidthA,double WidthB,double Gap,double EdgeOffset,
                    bool bBraking,bool bRunoff,bool bJoint)
        {
            FRandomStream Stream(2731+S*97+Side*73);
            if(bJoint)
            {
                const double Span=(.019+.021*Stream.FRand())/Step;
                auto Edge=[&](double T,double W){return Patch.Sample(T,W)+FVector::UpVector*.002;};
                Dark.Quad(Edge(.33,0.),Edge(.33,1.),Edge(.33+Span,1.),Edge(.33+Span*.76,0.),FVector::UpVector);
                ++Joints;
            }
            const double Width=FMath::Min(WidthA,WidthB);
            const double Available=FMath::Min(Width-FMath::Max(0.,2.1-Gap),1.86-EdgeOffset);
            if(Available<.16 || (!bRunoff && !bBraking && Stream.FRand()>.06f))return;
            Stream.Initialize(2731+S*97+Side*73+int32(EdgeOffset*100.));
            const int32 Count=Step*(bRunoff?3:2);
            for(int32 K=0;K<Count;++K)
            {
                if(Stream.FRand()>Available*.75)continue;
                const double U=(K+.24+.52*Stream.FRand())/Count;
                const double V=1.-(.061+(Available-.122)*Stream.FRand())/Width;
                const FVector Along=Patch.D-Patch.A;
                const double Yaw=FMath::Atan2(Along.Y,Along.X)+1.47*(Stream.FRand()-.5);
                const double R=.011+.026*Stream.FRand();
                const double Aspect=.26+.41*Stream.FRand();
                Chip(Dark,Patch,U,V,Yaw,R,Aspect,R*.24,.39*(Stream.FRand()-.5));
                ++Marbles;
            }
        }

        void Flush(UProceduralMeshComponent* Road,UMaterialInterface* Paint)
        {
            if(Dark.Positions.IsEmpty() && Ochre.Positions.IsEmpty() && Flint.Positions.IsEmpty())return;
            auto* Mesh=NewObject<UProceduralMeshComponent>(Road->GetOwner());
            Mesh->SetupAttachment(Road);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            Mesh->SetCullDistance(12700.f);
            int32 Index=0;
            if(!Dark.Positions.IsEmpty())Dark.Consume(Mesh,Index++,Paint,{.016f,.017f,.019f},1.f,.72f);
            if(!Ochre.Positions.IsEmpty())Ochre.Consume(Mesh,Index++,Paint,{.18f,.131f,.087f},5.f,.89f);
            if(!Flint.Positions.IsEmpty())Flint.Consume(Mesh,Index++,Paint,{.326f,.287f,.228f},5.f,.84f);
            Mesh->RegisterComponent();
            ++Cells;
        }
    };
}
