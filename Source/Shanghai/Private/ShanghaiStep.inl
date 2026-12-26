// Ingress rig. Hand mesh sections supply the current team's fabrics.
// Parts are rigid in their own local frames, no per-frame mesh upload.
namespace ShanghaiStep
{
    using ShanghaiMesh::FSurface;
    using ShanghaiCoachwork::Loft;
    using ShanghaiCoachwork::Tube;
    using ShanghaiStage::Round;
    void Shoe(FSurface& Leather,FSurface& Sole,FSurface& Thread)
    {
        Loft(Leather,{{-.066,0,-.025,.025,.035},{-.050,0,-.011,.036,.056},
            {0,0,-.006,.046,.061},{.048,0,-.02,.045,.049},{.109,0,-.032,.049,.033},
            {.161,0,-.038,.052,.027},{.187,0,-.041,.047,.023},{.206,0,-.044,.024,.015}});
        Loft(Sole,{{-.071,0,-.048,.026,.019},{-.045,0,-.066,.039,.009},
            {.033,0,-.067,.042,.007},{.091,0,-.064,.043,.006},{.144,0,-.067,.053,.007},
            {.183,0,-.064,.050,.008},{.212,0,-.052,.020,.012}});
        for(double S:{-1.,1.})
        {
            Tube(Sole,{-.033,S*.036,-.04},{.032,S*.045,-.014},.005);
            Tube(Sole,{.032,S*.045,-.014},{.130,S*.049,-.038},.005);
            Tube(Thread,{.059,S*.044,-.022},{.145,S*.051,-.045},.0013);
            for(int32 J=0;J<5;++J)
            {
                const FVector A(.019+.017*J,S*.018,.042-.009*J);
                Tube(Thread,A,A+FVector(.015,-S*.036,-.008),.00175);
            }
        }
        Round(Sole,{-.008,0,.028},{.046,.048,.020},20);
        Round(Thread,{.008,0,.034},{.034,.049,.003},16);
    }
    void Trouser(FSurface& Cloth,FSurface& Stripe,FSurface& Welt,bool bThigh)
    {
        // Tapered ankle, raised knee reinforcement and folded compression
        // seams. Round each station separately to avoid a faceted kneecap.
        constexpr int32 Rings=29,Steps=28;
        auto Surface=[&](int32 I,int32 J){
            const double U=double(I)/Rings,A=J*2.*UE_DOUBLE_PI/Steps;
            const double Knee=bThigh?1.-U:U;
            const double Ripple=FMath::Exp(-FMath::Square((Knee-.81)/.14));
            const double Pleat=.0038*Ripple*FMath::Sin(52.*U+2.2*FMath::Cos(A*2.)+.3);
            const double Width=(bThigh?.072-.012*Knee:.041+.019*U+.011*FMath::Sin(U*UE_DOUBLE_PI))+Pleat;
            const double End=FMath::SmoothStep(.91,1.,Knee);
            const double R=Width*(1.-.28*End);
            return FVector(.42*U+.038*End*(bThigh?-1.:1.),R*.953*FMath::Sin(A),R*1.08*FMath::Cos(A));
        };
        for(int32 I=0;I<Rings;++I)for(int32 J=0;J<Steps;++J)
        {
            const int32 K=J%14;
            auto& Mat=K==5 ? Welt : (K>=6 && K<8 ? Stripe : Cloth);
            const FVector A=Surface(I,J), B=Surface(I,J+1);
            const FVector C=Surface(I+1,J+1), D=Surface(I+1,J);
            Mat.Quad(A,B,C,D,FVector(0.,A.Y+B.Y,A.Z+B.Z));
            const int32 Base=Mat.Normals.Num()-4;
            for(int32 V=0;V<4;++V)
            {
                const int32 Row=I+(V>=2?1:0),Col=J+(V==1||V==2?1:0);
                const FVector Along=Surface(FMath::Min(Rings,Row+1),Col)-Surface(FMath::Max(0,Row-1),Col);
                Mat.Normals[Base+V]=FVector::CrossProduct(Along,Surface(Row,Col+1)-Surface(Row,Col-1)).GetSafeNormal();
            }
        }
        if(!bThigh) Round(Cloth,{.414,0,0},{.062,.059,.062},22);
        else Round(Cloth,{.013,0,0},{.051,.067,.071},20);
    }
    using FParts=TArray<TObjectPtr<UProceduralMeshComponent>>;
    void Build(AShanghaiCar* Car,FParts& Parts)
    {
        for(int32 Part=0;Part<3;++Part)
        {
            FSurface Main,Edge,Stitch;
            if(Part==0) Shoe(Main,Edge,Stitch);
            else Trouser(Main,Edge,Stitch,Part==2);
            for(int32 Foot=0;Foot<2;++Foot)
            {
                auto* Mesh=ShanghaiStage::Part(Car);
                Mesh->SetVisibility(false);
                Main.Upload(Mesh,0,nullptr,FLinearColor::White);
                Edge.Upload(Mesh,1,nullptr,FLinearColor::White);
                Stitch.Upload(Mesh,2,nullptr,FLinearColor::White);
                Parts.Add(Mesh);
            }
        }
    }
    void Pose(FParts& Parts,const FParts& Materials,double Clock,bool Active)
    {
        auto Pos=[](shsim::ingress::Point P){return FVector(P.x,P.y,P.z);};
        for(int32 K=0;K<2;++K)
        {
            const bool Show=Active && Clock>27.69+.48*K && Clock<30.43;
            if(Parts[4+K]->IsVisible()!=Show) for(int32 I=4+K;I<10;I+=2)
            {
                Parts[I]->SetVisibility(Show);
                if(Show) for(int32 Layer=0;Layer<3;++Layer)
                    Parts[I]->SetMaterial(Layer,Materials[K]->GetMaterial(Layer));
            }
            if(!Show)continue;
            const auto Path=shsim::ingress::step(Clock,K);
            const FVector A=Pos(Path.ankle),B=Pos(Path.knee),C=Pos(Path.hip);
            Parts[4+K]->SetRelativeLocationAndRotation(A,FRotator(Path.pitch,0.,0.));
            Parts[6+K]->SetRelativeLocationAndRotation(A,(B-A).Rotation());
            Parts[8+K]->SetRelativeLocationAndRotation(C,(B-C).Rotation());
        }
    }
}
