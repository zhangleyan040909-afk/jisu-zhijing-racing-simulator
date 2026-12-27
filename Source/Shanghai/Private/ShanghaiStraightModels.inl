// Shared by the grandstand, pit shell and terminal returns. Keep the
// winding authored in Blender and mirror only the second terminal.
#include "ShanghaiStraightBake.inl"

namespace StraightBake
{
    template<class Nodes,class Faces,class Transform>
    void Instance(const Nodes& Points,const Faces& Panels,FSurface* const* Batches,
                  Transform Map,double Winding=1.)
    {
        constexpr int32 Count=sizeof(Points)/sizeof(Points[0]);
        static_assert(Count<=2048,"bay scratch space exceeded");
        FVector World[Count];
        for(int32 I=0;I<Count;++I){
            const FNode& Q=Points[I];
            World[I]=Map(Q.X*.001,Q.Y*.001,Q.Z*.001);
        }
        for(const FFace& F:Panels){
            const FVector& A=World[F.A];
            const FVector& B=World[F.B];
            const FVector& C=World[F.C];
            const FVector& D=World[F.D];
            Batches[F.Finish]->Quad(A,B,C,D,FVector::CrossProduct(D-A,B-A)*Winding);
        }
    }
}
