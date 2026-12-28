// The 13 m rhythm and roof level are the existing Shanghai datums.
// Interior dimensions and sky visibility are visual estimates. The two
// open storeys have real depth; the glazing at their back stays opaque.
namespace ShanghaiPitLight
{
    void Rooms(const shsim::TrackPoint& P,int32 Bay,FSurface& Pearl,FSurface& Metal,
               FSurface& Glass,FSurface& Dark,FSurface& Amber)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.),Z=FVector::UpVector;
        const FVector Floor=At(P,18.,0.);
        auto Pt=[&](double U,double D,double H){return Floor+X*U+Y*(D-18.)+Z*H;};
        auto Across=[&](FSurface& Part,double A,double B,double D,double H,double R,double T,FVector N){
            Part.Quad(Pt(A,D,H),Pt(B,D,H),Pt(B,R,T),Pt(A,R,T),N);
        };
        // The front edge of the timing suite is 0.45 m ahead of the
        // inclined glazing. Tie every cap to that glazing with a deep web.
        Across(Glass,-6.493,6.493,18.568,6.48,18.439,7.378,-Y);
        Across(Metal,-6.493,6.493,17.976,6.548,18.76,6.579,Z);
        Across(Dark,-6.493,6.493,17.982,7.298,18.719,7.342,-Z);
        Across(Metal,-6.493,6.493,17.741,7.973,18.77,8.074,Z);
        for(double Sign:{-1.,1.}){
            const double Edge=Sign*6.49;
            Dark.Quad(Pt(Edge,17.98,6.517),Pt(Edge,18.78,6.517),
                      Pt(Edge,18.78,8.117),Pt(Edge,17.73,8.023),X*Sign);
        }
        for(int32 I=-4;I<=4;++I){
            const double U=I*1.44;
            for(double Side:{-1.,1.}){
                const double K=U+.021*Side;
                Metal.Quad(Pt(K,18.07,6.553),Pt(K,18.572,6.572),
                           Pt(K,18.46,7.333),Pt(K,18.07,7.302),X*Side);
            }
        }
        // A recessed meeting room behind the shades. Vary partition
        // depth with an adjoining storage wall instead of painting a flat
        // sky band on the terrace. A return closes the gap on either side.
        const double Back=23.62+.21*(Bay%4);
        Across(Glass,-6.495,6.495,Back,8.4,Back,12.01,-Y);
        Across(Dark,-6.487,6.487,Back-.087,8.451,Back-.087,9.219,-Y);
        Across(Metal,-6.487,6.487,Back-.13,9.216,Back-.13,9.285,-Y);
        Across(Dark,-6.487,6.487,Back-.091,11.44,Back-.091,12.008,-Y);
        const auto CounterD=[&](double Sign){return 20.75+.16*((Bay+int32(Sign)+3)%4);};
        for(double Sign:{-1.,1.}){
            const auto A=Pt(Sign*6.461,20.084,8.407);
            const auto B=Pt(Sign*6.461,Back+.13,8.407);
            Pearl.Quad(A,B,B+Z*3.60,A+Z*3.60,-X*Sign);
            const double Centre=Sign*2.973;
            const double D=CounterD(Sign);
            // A recessed slot with a baffle and a slim reflector, plus
            // a work counter with an angled fascia seen from the track.
            Across(Dark,Centre-2.593,Centre+2.593,D,11.88,D+.51,11.88,-Z);
            Across(Pearl,Centre-2.415,Centre+2.415,D+.073,11.853,D+.27,11.853,-Z);
            Across(Metal,Centre-2.593,Centre+2.593,D,11.879,D,12.008,-Y);
            Across(Dark,Centre-2.205,Centre+2.205,D+.22,8.406,D+.162,9.429,-Y);
            Across(Metal,Centre-2.26,Centre+2.26,D+.084,9.459,D+.769,9.459,Z);
            Across(Bay%4==0?Amber:Pearl,Centre-2.26,Centre+2.26,D+.087,9.361,D+.087,9.456,-Y);
        }
        for(int32 I=-3;I<=3;++I){
            const double U=I*1.798;
            Across(Metal,U-.05,U+.05,Back-.047,9.227,Back-.047,11.501,-Y);
        }
        if(Bay<8 || Bay>24)return;
        // Partitions and angled monitor housings are visible between
        // the pressure caps on the near stretch only.
        for(double Sign:{-1.,1.}){
            const double U=Sign*2.971;
            const auto A=Pt(U,CounterD(Sign)+.38,9.458);
            const auto W=X*.472+Y*(Sign*.143);
            const auto Rise=Z*.502+Y*.074;
            Dark.Quad(A-W,A+W,A+W+Rise,A-W+Rise,-Y);
            const auto Border=Z*.031-Y*.023;
            Glass.Quad(A-W*.936+Border,A+W*.936+Border,
                       A+W*.936+Border+Rise*.854,A-W*.936+Border+Rise*.854,-Y);
            const auto Side=Pt(Sign*5.371,22.3,8.406);
            const auto Return=Y*(Back-22.31)-X*Sign*.43;
            Pearl.Quad(Side,Side+Return,Side+Return+Z*3.585,Side+Z*3.585,-X*Sign);
        }
    }

    void Rake(const shsim::TrackPoint& P,FSurface& Concrete,FSurface& Metal)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        const FVector Half=X*6.499;
        for(int32 I=0;I<7;++I){
            const auto Front=At(P,-15.28-1.45*I,2.+1.32*I);
            const auto A=Front-Half, B=Front+Half, Rise=Z*(I?1.32:2.);
            Concrete.Quad(A-Rise,B-Rise,B,A,Y);
            Concrete.Quad(A,B,B-Y*1.45,A-Y*1.45,Z);
            if(I==0){
                // Kicked hem below the first row, set clear of the railing.
                Metal.Quad(A+Y*.021,B+Y*.021,B+Y*.084-Z*.084,A+Y*.084-Z*.084,Y+Z);
                Metal.Quad(A+Y*.084-Z*.084,B+Y*.084-Z*.084,B-Z*.149,A-Z*.149,Y-Z);
            }
        }
    }

    // Store sky access, inverse diffuse bounce and rain exposure in RGB.
    // A white vertex is neutral on all existing sections and non-building
    // details. This is a local approximation, independent of light direction.
    FLinearColor Sample(double U,double D,double H,double Nz)
    {
        auto Ramp=[](double T){return std::clamp(T,0.,1.);};
        double Open=1.,Warm=0.,Cover=0.;
        if(D>17.4 && D<32. && H<15.18)
        {
            const bool Ground=H<6.43;
            const double Depth=Ground?D-19.18:H<8.38?D-17.96:H<12.06?D-19.42:D-20.59;
            const double Ceiling=Ground?3.92:H<8.38?7.345:H<12.06?12.01:14.97;
            const double Back=Ramp(Depth*(Ground?.27:.35));
            const double Head=Ramp(1.-std::abs(Ceiling-H)*1.89);
            const double Base=Ramp(1.-std::abs(H-(Ground?.14:8.4))*2.1);
            const double Side=Ramp((std::abs(U)-5.84)*1.58);
            const double Undercut=Ramp(-Nz);
            Cover=Ramp(.14+Depth*.58);
            Open=Ramp(.991-.335*Back-.134*Head-.13*Undercut-.127*Side-.21*Base);
            Warm=Ramp(.105*Cover+.38*Undercut+.084*Side+.12*Head);
        }
        else if(D< -14.96 && D> -48. && H<26.)
        {
            const double Deep=Ramp((-D-15.)/27.);
            const double Ground=Ramp(1.-H*.72);
            Open=.91-.26*Deep-.224*Ground-.079*Ramp(-Nz);
            Cover=Ramp(.59+Deep*.54);
            Warm=.17*Ramp(-Nz)+.117*Deep;
        }
        return FLinearColor{float(std::max(.35,Open)),float(1.-Warm),float(1.-Cover),1.f};
    }
    void WhiteTo(FSurface& Layer,int32 End)
    {
        while(Layer.Swatches.Num()<End)Layer.Swatches.Add(FLinearColor{1.f,1.f,1.f,1.f});
    }
    void Shade(FSurface& Layer,int32 First,const shsim::TrackPoint& P)
    {
        WhiteTo(Layer,First);
        const FVector Base=At(P,0.,0.);
        const double Cos=FMath::Cos(P.yaw),Sin=FMath::Sin(P.yaw);
        for(int32 I=First;I<Layer.Positions.Num();++I){
            const auto V=Layer.Positions[I]*.01-Base;
            Layer.Swatches.Add(Sample(Cos*V.X+Sin*V.Y,Cos*V.Y-Sin*V.X,V.Z,Layer.Normals[I].Z));
        }
    }
}
