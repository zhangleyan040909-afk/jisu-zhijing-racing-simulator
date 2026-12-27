// Sub-stands on the approach to the hairpin. Taiyo Kogyo reports 26
// overlapping membranes with a 2.5 m high/low cadence. Niponica gives
// the finer 31.6 x 27.6 m plan sizes and 1 m diameter steel post.
namespace ShanghaiLotus
{
    constexpr int32 Count=13;
    constexpr int32 Rings=6, Angles=72;
    constexpr double Major=15.8, Minor=13.8, Length=288.;
    constexpr double SeatPitch=Length/Count;
    constexpr double RoofPitch=(Length-2.*Minor)/(Count-1);
    constexpr double Levels=2.5;
    constexpr double Radii[]={.025,.275,.524,.748,.902,1.};
    constexpr double Gauge=.077;
    struct Cover
    {
        FVector Base,Along,Away;
        int32 Number;
        double Side;
        double Height() const {return 18.79+Levels*(Number%2);}
        // Keep the shaft on the aisle. Taper its offset to the centre
        // of a regular 288 m chain so only the HIGH and LOW lips overlap.
        FVector Leaf(double T,double R) const
        {
            const double AlongShift=(Number-(Count-1)*.5)*(RoofPitch-SeatPitch);
            const double Rib=1.-FMath::Cos(12.*T);
            const double Fold=R*R*Rib;
            const double X=R*(AlongShift+Minor*FMath::Cos(T));
            const double Y=R*Major*FMath::Sin(T);
            // Hoisted centre, shallow middle, scalloped eaves. Each gore
            // falls away between the radial stays, with deeper edge folds.
            const double H=Height()+.097*Y-5.43*R*(1.-R)-.427*Fold;
            return Base+Along*X+Away*Y+FVector::UpVector*H;
        }
        FVector Sample(int32 I,double R) const
        {
            return Leaf((I%Angles)*(2.*UE_DOUBLE_PI/Angles),R);
        }
        void Membrane(FSurface& Mat,bool Upper) const
        {
            const int32 Start=Mat.Positions.Num();
            const double Step=2.*UE_DOUBLE_PI/Angles;
            const double Facing=Upper ? Side : -Side;
            const FVector Fall=FVector::UpVector*(Upper ? 0. : Gauge);
            for(int32 J=0;J<Rings;++J)for(int32 K=0;K<Angles;++K)
            {
                const double R=Radii[J],T=Step*K;
                // Differentiate the tension surface on the actual curved
                // section. Share the angular seam and smooth the rib crown.
                const FVector A=(Leaf(T,R+.0001)-Leaf(T,R-.0001))*5000.;
                const FVector B=(Leaf(T+.0001,R)-Leaf(T-.0001,R))*5000.;
                const FVector N=FVector::CrossProduct(A,B).GetSafeNormal()*Facing;
                Mat.Positions.Add((Sample(K,R)-Fall)*100.);
                Mat.Normals.Add(N);
                if(J==0)continue;
                const int32 L=Start+(J-1)*Angles;
                const int32 P=L+K,Q=L+(K+1)%Angles;
                if(Facing>0.) Mat.Indices.Append({P,Q,Q+Angles,P,Q+Angles,P+Angles});
                else Mat.Indices.Append({P,Q+Angles,Q,P,P+Angles,Q+Angles});
            }
        }
        void Build(FSurface& Metal,FSurface& Pearl,FSurface& Navy,FSurface& Cherry) const
        {
            const FVector Z=FVector::UpVector;
            Membrane(Pearl,true);
            Membrane(Pearl,false);
            const FVector Peak=Base+Z*(Height()+2.75);
            const double ShoulderHeight=Height()-(Number%2 ? 3.34 : 5.31);
            const FVector Shoulder=Base+Z*ShoulderHeight;
            // Circular post, tapered drain collar and a capped tie-rod head.
            constexpr int32 Sides=16;
            auto Radial=[&](int32 K) {
                const double A=K*(2.*UE_DOUBLE_PI/Sides);
                return Along*FMath::Cos(A)+Away*FMath::Sin(A);
            };
            for(int32 K=0;K<Sides;++K)
            {
                const FVector U=Radial(K),V=Radial(K+1);
                auto Band=[&](FSurface& Mat,double R0,double H0,double R1,double H1,FVector N) {
                    Mat.Quad(Base+U*R0+Z*H0,Base+V*R0+Z*H0,
                             Base+V*R1+Z*H1,Base+U*R1+Z*H1,N);
                };
                const double H=Height();
                Band(Metal,.5,7.84,.5,H-.991,U+V);
                Band(Navy,.512,ShoulderHeight-.26,.512,ShoulderHeight+.17,U+V);
                Band(Metal,.5,H-.991,.744,H-.289,U+V-Z);
                Band(Pearl,.744,H-.289,.753,H-.038,U+V);
                Band(Metal,.753,H-.038,.178,H+.126,Z);
                Band(Metal,.178,H+.126,.145,H+2.771,U+V);
                Band(Cherry,.228,H+2.54,.228,H+2.873,U+V);
                Band(Pearl,.228,H+2.873,.008,H+2.933,Z);
            }
            for(int32 K=0;K<Angles;++K) {
                const FVector A=Sample(K,1.),B=Sample(K+1,1.);
                const FVector Out=(A+B)*.5-Base-Z*Height();
                const FVector Lip=Z*.187;
                Metal.Quad(A,B,B-Lip,A-Lip,Out);
                Navy.Quad(A-Lip,B-Lip,B-Lip*1.43,A-Lip*1.43,Out);
                if(K%6!=0)continue;
                // Tangential edge pin and forked compression strut. The
                // stay terminates on a high rib, never in a tension valley.
                const FVector Node=Sample(K,.748)-Z*.14,Tip=A-Z*.155;
                const FVector T=FVector::CrossProduct(Z,Out).GetSafeNormal()*.19;
                VenueBrace(Metal,A-Z*.034,Peak,.035);
                VenueBrace(Metal,Shoulder,Node,.102);
                VenueBrace(Navy,Node,Tip,.067);
                VenueBrace(Metal,Tip-T,Tip+T,.079);
                VenueBrace(Pearl,Base+Z*(Height()-(Number%2 ? 2.12 : 3.04)),Node*.66+Shoulder*.34,.058);
            }
        }
    };
    constexpr double Station(int32 Index,double Side)
    {
        return (Side>0. ? 4398. : 4444.)+(Index+.5)*SeatPitch;
    }

    struct Section
    {
        FVector Along,Away,Anchor;
        double Side,Tread,Half;
        Section(const shsim::TrackPoint& P,double Direction,bool bLotus)
        {
            const bool bInside=bLotus && Direction>0.;
            Along=FVector(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0);
            Away=FVector(-Along.Y*Direction,Along.X*Direction,0);
            Anchor=At(P,Direction*(bInside ? 20.97 : 29.),0.);
            Side=Direction;
            Tread=bInside ? 1.63 : 1.85;
            Half=bLotus ? SeatPitch*.5 : 11.97;
        }
        Cover Roof(int32 Number) const
        {
            return {Anchor+Away*(Tread*4.15),Along,Away,Number,Side};
        }
    };

    // Both approaches share the same return-stair detail. The Lotus aisle
    // leaves the shaft exposed between rows and pairs the two flights.
    void Flight(FSurface& Metal,FSurface& Pearl,FSurface& Amber,FVector Origin,
                FVector Along,FVector Away,double Tread,bool Split)
    {
        const FVector Z=FVector::UpVector;
        for(int32 I=0;I<7;++I) {
            const FVector A=Origin+Away*(Tread*I)+Z*(2.55+I*1.37);
            const FVector Rise=Z*(1.37/7.),Run=Away*(Tread/7.);
            for(int32 J=0;J<7;++J) {
                const FVector Toe=A-Away*(Tread*.5)+(Run+Rise)*J;
                const FVector Top=Toe+Rise;
                auto Step=[&](double X,double W) {
                    const FVector L=Top+Along*(X-W),R=Top+Along*(X+W);
                    (J==0 ? Amber : Metal).Quad(L-Rise,R-Rise,R,L,-Away);
                    Pearl.Quad(L,R,R+Run,L+Run,Z);
                };
                if(Split && (I==3 || I==4)) {
                    for(double Sign:{-1.,1.})Step(.966*Sign,.372);
                } else Step(0.,Split?.98:.55);
            }
        }
    }
}
