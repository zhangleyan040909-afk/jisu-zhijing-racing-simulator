// A standing-seam rain hood with wing returns and radio aerials. Replace
// the stacked planks, retaining the monitor rows and service wall footprint.
namespace ShanghaiPitWall
{
    void Hood(const shsim::TrackPoint& P,int32 Index,FSurface& Navy,FSurface& Pearl,
              FSurface& Stripe,FSurface& Glass)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        const FVector Origin=At(P,8.65,0.);
        auto Pt=[&](double U,double D,double H){return Origin+X*U+Y*D+Z*H;};
        for(double Side:{-1.,1.})
        {
            // Overlap the structural channel just inside the crown. Fold
            // the drip edge outside the visor, clear of the monitor faces.
            constexpr double D[]={0.,.39,.691,.783,.783,.412,0.};
            constexpr double H[]={3.073,3.038,2.926,2.834,2.634,2.686,2.669};
            for(int32 K=0;K<6;++K)
            {
                const FVector A=Pt(-5.12,Side*D[K],H[K]);
                const FVector B=Pt(-5.12,Side*D[K+1],H[K+1]);
                const FVector N=Y*(Side*(H[K]-H[K+1]))+Z*(D[K+1]-D[K]);
                (K==0 ? Navy : K<4 ? Stripe : Pearl).Quad(A,A+X*10.24,B+X*10.24,B,N);
            }
            const FVector L=Pt(-5.12,Side*.785,2.69);
            Pearl.Quad(L,L+X*10.24,L+X*10.24+Z*.043,L+Z*.043,Y*Side);
            for(double End:{-1.,1.})
            {
                auto Edge=[&](int32 K){return Pt(5.12*End,Side*D[K],H[K]);};
                Navy.Quad(Edge(0),Edge(1),Edge(5),Edge(6),X*End);
                const FVector Mid=(Edge(1)+Edge(5))*.5;
                Stripe.Quad(Edge(1),Edge(2),Edge(3),Mid,X*End);
                Stripe.Quad(Mid,Edge(3),Edge(4),Edge(5),X*End);
                // Slight recess at the eave, with a ventilated side cheek.
                const double U=End*4.7;
                const FVector A=Pt(U,Side*.1,1.27),B=Pt(U,Side*.316,1.39);
                const FVector C=Pt(U,Side*.585,2.67),E=Pt(U,Side*.1,2.689);
                Glass.Quad(A,B,C,E,X*End);
                VenueBrace(Pearl,B,C,.037);
                VenueBrace(Navy,Pt(End*4.61,0.,2.132),Pt(End*4.61,Side*.683,2.712),.059);
            }
            for(double U:{-3.17,0.,3.17})
                VenueBrace(Pearl,Pt(U,0.,3.074),Pt(U,Side*.753,2.912),.029);
        }
        for(double End:{-1.,1.})
        {
            const double U=End*(Index%2 ? 3.69 : 2.58);
            const double Height=End>0. ? 3.96+.18*(Index%3) : 3.56;
            Navy.Box(Pt(U,0.,3.101),{.199,.162,.081},P.yaw);
            VenueBrace(Pearl,Pt(U,0.,3.112),Pt(U,0.,Height),.027);
            Navy.Box(Pt(U,0.,Height),{.042,.042,.092},P.yaw);
        }
    }
}
