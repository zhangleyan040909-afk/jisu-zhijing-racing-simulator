// Shared by panel clipping, louvre anchors, and independent mesh tests.
// Full-density shells meet the sculpted intake at all 80 vertices.
// Exact midpoints preserve the same 40 chords in the rival mesh.
using FPod=shsim::coachwork::PodLoft;
FVector PodNode(const FPod& Pod,int32 I,int32 J,double Side,double Offset=0.)
{
    const auto P=Pod.vertex(I,J,Offset);
    return {P.x,Side*P.y,P.z};
}

FVector PodAt(const FPod& Pod,double Station,double Arc,double Side,double Offset)
{
    const double Scaled=Station*FPod::divisions;
    const int32 I=std::clamp(static_cast<int32>(Scaled),0,static_cast<int32>(Pod.rings.size())-2);
    const double U=std::clamp(Scaled-I,0.,1.);
    const int32 J=static_cast<int32>(std::floor(Arc*2.));
    const double V=Arc*2.-J;
    const auto A=PodNode(Pod,I,J,Side,Offset), B=PodNode(Pod,I,J+1,Side,Offset);
    const auto C=PodNode(Pod,I+1,J+1,Side,Offset),D=PodNode(Pod,I+1,J,Side,Offset);
    if(Side>0.)return U<V ? A*(1.-V)+B*(V-U)+C*U : A*(1.-U)+D*(U-V)+C*V;
    return U+V<1. ? A*(1.-U-V)+B*V+D*U : C*(U+V-1.)+D*(1.-V)+B*(1.-U);
}

void SculptPod(FSurface& Skin,const FPod& Pod,double Side,bool Simple,FSurface* Return=nullptr)
{
    const int32 Last=static_cast<int32>(Pod.rings.size())-1;
    const int32 Step=Simple?2:1,Count=FPod::around;
    using FLoop=std::array<FVector,FPod::around>;
    std::vector<FLoop> Nodes(Pod.rings.size()),Normals(Pod.rings.size());
    for(int32 K=0;K<=Last;K+=Step)for(int32 I=0;I<Count;I+=Step)
        Nodes[K][I]=PodNode(Pod,K,I,Side);
    for(int32 K=0;K<=Last;K+=Step)for(int32 I=0;I<Count;I+=Step)
    {
        const auto U=Nodes[K==Last?K:K+Step][I]-Nodes[K?K-Step:K][I];
        const auto V=Nodes[K][(I+Step)%Count]-Nodes[K][(I+Count-Step)%Count];
        Normals[K][I]=FVector::CrossProduct(U,V).GetSafeNormal(1.e-18)*Side;
    }
    const ShanghaiPanel::FChart Chart(!Simple && Skin.Layout.Enabled,Last+1,Count,Nodes);
    for(int32 K=0;K<Last;K+=Step)for(int32 I=0;I<Count;I+=Step)
    {
        const int32 J=(I+Step)%Count;
        const int32 A=Side>0.?I:J,B=Side>0.?J:I;
        const auto P=Nodes[K][A],Q=Nodes[K][B],R=Nodes[K+Step][B],T=Nodes[K+Step][A];
        // Make the silver crown and the exposed lower carbon part of the
        // actual panel. Near-horizontal paint projected from the side used
        // to break into strips as the surface turned away from the camera.
        const bool Top=I<12 || I>=Count-16;
        const bool Keel=I>=(Pod.number==1?28:34) && I<Count-26;
        FSurface& Face=Return && (Pod.number==44?Top:Keel)?*Return:Skin;
        Face.Quad(P,Q,R,T,FVector::CrossProduct(T-P,Q-P));
        Chart.Record(Face,K,A,B);
        const int32 N=Face.Normals.Num()-4;
        Face.Normals[N]=Normals[K][A]; Face.Normals[N+1]=Normals[K][B];
        Face.Normals[N+2]=Normals[K+Step][B]; Face.Normals[N+3]=Normals[K+Step][A];
    }
    const auto& Root=Pod.rings.front();
    for(int32 J=0;J<Count;J+=Step*2)
        Skin.Quad({Root.x,Side*Root.y,Root.z},Nodes[0][J],Nodes[0][J+Step],Nodes[0][(J+2*Step)%Count],{-1,0,0});
}
