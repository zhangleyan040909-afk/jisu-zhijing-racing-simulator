// Near spectators must read in profile when the car passes the first rows.
// Three short indexed shells per seated person. No per-person UE components.
namespace ShanghaiSpectators
{
    struct FRing
    {
        FVector Centre;
        double Width;
        double Depth;
        double Slope;
    };

    void Shell(FSurface& Batch,const FVector& Right,const FVector& Look,
               const FRing* Rings,int32 Count,bool bTop)
    {
        constexpr int32 Steps=6;
        const int32 First=Batch.Positions.Num();
        for(int32 J=0;J<Steps;++J)
        {
            const double A=J*2.*UE_DOUBLE_PI/Steps;
            const double X=FMath::Sin(A), Y=FMath::Cos(A);
            for(int32 K=0;K<Count;++K)
            {
                const FRing& Ring=Rings[K];
                const FVector V=Ring.Centre+Right*(X*Ring.Width)+Look*(Y*Ring.Depth);
                const FVector N=Right*(X*Ring.Depth/Ring.Width)+Look*Y+FVector::UpVector*Ring.Slope;
                Batch.Positions.Add(V*100.);
                Batch.Normals.Add(N.GetSafeNormal());
            }
        }
        for(int32 J=0;J<Steps;++J)
        {
            for(int32 K=0;K<Count-1;++K)
            {
                const int32 A=First+J*Count+K, B=First+((J+1)%Steps)*Count+K;
                Batch.Indices.Append({A,B,B+1,A,B+1,A+1});
            }
        }
        if(bTop)
        {
            const int32 A=First+Count-1;
            for(int32 J=1;J<Steps-1;++J)
                Batch.Indices.Append({A,A+J*Count,A+(J+1)*Count});
        }
    }

    void Person(FSurface& Shirt,FSurface& Face,FSurface& Cap,
                FVector Waist,FVector Shoulder,FVector Neck,FVector Head,
                FVector Span,FVector Front,int32 Style)
    {
        const FVector Z=FVector::UpVector;
        const FVector Right=Span.GetSafeNormal();
        const double Width=Span.Size();
        const FRing Sweater[]={
            {Waist-Front*.085,Width*.84,.102,0.},
            {Shoulder-Front*.085,Width*1.12,.127,.14},
            {Neck-Front*.072,Width*.59,.102,.8}
        };
        Shell(Shirt,Right,Front,Sweater,3,false);

        // Keep the neck attached, turning the head to follow passing cars.
        const double Angle=(Style%13-6)*.135;
        const FVector Look=Front*FMath::Cos(Angle)+Right*FMath::Sin(Angle);
        const FVector Side=Right*FMath::Cos(Angle)-Front*FMath::Sin(Angle);
        const FVector Jaw=Neck-Front*.063+Look*.022;
        const FVector Brow=Jaw+(Head-Neck)*.81;
        const FRing Skull[]={{Jaw-Z*.01,.076,.078,-.17},{Brow,.101,.113,.08}};
        Shell(Face,Side,Look,Skull,2,false);
        const FRing Crown[]={{Brow,.105,.116,.08},{Brow+Z*.088,.072,.076,1.23}};
        Shell(Cap,Side,Look,Crown,2,true);
        if(Style%5!=0)
        {
            const FVector Brim=Brow+Look*.091+Z*.012;
            const FVector Tip=Brim+Look*.088-Z*.017;
            Cap.Quad(Brim-Side*.086,Brim+Side*.086,Tip+Side*.07,Tip-Side*.07,Z);
        }
    }
}
