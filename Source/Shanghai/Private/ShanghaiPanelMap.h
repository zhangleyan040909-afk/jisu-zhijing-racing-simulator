#pragma once
// Procedural paint and carbon use local centimetres. Unroll the actual
// cross-section chords, with a single cut along the underside. This keeps
// a changing shoulder radius from stretching the transverse fibre pitch.
// Records are temporary and limited to opted-in coachwork sections.
namespace ShanghaiPanel
{
    struct FPatch
    {
        int32 First;
        FVector2D Corner[4];
    };
    struct FLayout
    {
        bool Enabled=false;
        std::vector<FPatch> Patches;
        template<class Stream,class Write>
        void Apply(const Stream& Points,const Stream& Normals,Write Set) const
        {
            for(const auto& Patch:Patches)for(int32 K=0;K<4;++K)
            {
                const int32 I=Patch.First+K;
                const int32 Start=K<2?0:3,End=K<2?1:2;
                const int32 Rear=K==0||K==3?0:1,Front=Rear==0?3:2;
                const auto* UV=Patch.Corner;
                const auto V=Points[Patch.First+End]-Points[Patch.First+Start];
                const auto U=Points[Patch.First+Front]-Points[Patch.First+Rear];
                const double Across=UV[End].Y-UV[Start].Y;
                const auto Axis=U-V*((UV[Front].Y-UV[Rear].Y)/Across);
                const auto N=Normals[I];
                const auto T=(Axis-N*FVector::DotProduct(N,Axis)).GetSafeNormal(1.e-20);
                const bool Flip=FVector::DotProduct(FVector::CrossProduct(N,T),V)*Across<0.;
                Set(I,UV[K],T,Flip);
            }
        }
    };
    struct FChart
    {
        const int32 Count;
        std::vector<FVector2D> Points;
        template<class Grid>
        FChart(bool Active,int32 Rows,int32 Columns,const Grid& Nodes):Count(Columns)
        {
            if(!Active)return;
            const int32 Half=Count/2;
            Points.reserve(Rows*(Count+1));
            double Distance=0.;
            for(int32 K=0;K<Rows;++K)
            {
                if(K>0)
                {
                    double Total=0.;
                    for(int32 J=0;J<Count;++J)Total+=(Nodes[K][J]-Nodes[K-1][J]).Size();
                    Distance+=100.*Total/Count;
                }
                const int32 Base=K*(Count+1);
                for(int32 J=0;J<=Count;++J)Points.emplace_back(Distance,0.);
                for(int32 S:{-1,1})for(int32 I=1;I<=Half;++I)
                {
                    const int32 Col=Base+Half+S*I;
                    const int32 J=(Count+S*I)%Count,Prev=(Count+J-S)%Count;
                    Points[Col].Y=Points[Col-S].Y+100.*S*(Nodes[K][J]-Nodes[K][Prev]).Size();
                }
            }
        }
        template<class Surface>
        void Record(Surface& Face,int32 K,int32 A,int32 B) const
        {
            if(Points.empty() || !Face.Layout.Enabled)return;
            const int32 Half=Count/2,Stride=Count+1;
            auto Index=[&](int32 J,int32 Other){
                return K*Stride+Half+J-((J>Half || (J==Half && Other>Half))?Count:0);
            };
            const int32 I=Index(A,B),J=Index(B,A);
            Face.Layout.Patches.push_back({Face.Positions.Num()-4,
                {Points[I],Points[J],Points[J+Stride],Points[I+Stride]}});
        }
    };
}
