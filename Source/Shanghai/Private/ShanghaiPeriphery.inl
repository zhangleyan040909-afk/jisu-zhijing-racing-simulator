// Included inside ShanghaiMesh. The low-rise approaches are a design study,
// not surveyed building footprints. Use the same metres and local axes as
// the track, with the paired shelterbelts centred on (0,303).
namespace ShanghaiPeriphery {
    struct FPlot {
        double X,Y,HalfX,HalfY;
        int Id;
        bool Hall;
    };
    inline double Radius(double X,double Y) {
        X/=810.; Y=(Y-303.)/828.;
        return std::sqrt(X*X+Y*Y);
    }
    inline std::vector<FPlot> Plan(const shsim::Circuit& Circuit){
        std::vector<FPlot> Lots;
        Lots.reserve(215);
        auto Reserve=[&](const FPlot& P){
            const double R=Radius(P.X,P.Y);
            const double Corner=std::sqrt(P.HalfX*P.HalfX+P.HalfY*P.HalfY);
            // Two undulating ellipses reach [.939,1.229] before their
            // leaf masks. Leave another 20 m for the cutout silhouettes.
            if(R-Corner/810.<.53 || (R-Corner/810.<1.255 && R+Corner/810.>.91))return;
            // The service buildings and camera platforms use the inner
            // 185 m. Check against every other bend via nearest projection.
            if(std::abs(Circuit.project(P.X,P.Y).offset)<195.+Corner)return;
            for(const FPlot& Other:Lots)
                if(std::abs(P.X-Other.X)<P.HalfX+Other.HalfX+6. &&
                   std::abs(P.Y-Other.Y)<P.HalfY+Other.HalfY+6.)return;
            Lots.push_back(P);
        };
        // Retain the existing districts and lot sizes. Shift parcels that
        // straddled the tree line outwards and stagger groups of towers.
        for(int I=0;I<89;++I){
            double X=I<33?890.+(I*79)%421:-1160.+(I-33)*54.;
            double Y=I<33?-820.+I*49.:-720.-(I*103)%389;
            if(I>=59 && I<75){X=-932.-(I*53)%270;Y=-474.+(I-59)*87.;}
            if(I>=75){X=-278.+(I-75)*76.;Y=1180.+(I*103)%260;}
            const double R=Radius(X,Y);
            const double Depth=std::max(R,1.305+.188*(.5+.5*std::sin(I*1.89)));
            const double W=I%4?9.+(I*7)%11:24.,D=I%4?8.+(I*11)%10:18.;
            Reserve({X*Depth/R,303.+(Y-303.)*Depth/R,W+3.,D+3.,I,false});
        }
        // Separate campus blocks from the tree line, with occasional
        // forecourts visible on the circuit side of the belt. Two or
        // three halls at a time share an axis and a service alley.
        for(int K=0;K<85 && Lots.size()<215;++K){
            const double A=K*2.399963+.5;
            const double Depth=K%4==0?.78:K%4==1?1.64:1.348+.018*std::cos(3.7*K);
            const double X=810.*std::cos(A)*Depth,Y=303.+828.*std::sin(A)*Depth;
            const bool EastWest=std::abs(std::sin(A))>.64;
            const double SX=EastWest?0.:std::cos(A)>0.?1.:-1.;
            const double SY=EastWest?(std::sin(A)>0.?1.:-1.):0.;
            for(int J=0;J<2+K%2 && Lots.size()<215;++J){
                const int Id=3*K+J;
                const double Along=14.*std::sin(Id*4.53);
                const double W=32.+(Id*19)%24,D=12.+(Id*13)%9;
                Reserve({X+SX*J*53.+SY*Along,Y+SY*J*53.+SX*Along,
                    (EastWest?W:D)+3.,(EastWest?D:W)+3.,Id,true});
            }
        }
        return Lots;
    }

    inline void BuildHall(const FPlot& P,FSurface& White,FSurface& Graphite,FSurface& Glass){
        const bool EW=P.HalfX>P.HalfY;
        const double W=(EW?P.HalfX:P.HalfY)-3.,D=(EW?P.HalfY:P.HalfX)-3.;
        const FVector U=EW?FVector(1.,0.,0.):FVector(0.,1.,0.);
        const FVector V=EW?FVector(0.,P.Y<303.?1.:-1.,0.):FVector(P.X<0.?1.:-1.,0.,0.);
        const FVector Z=FVector::UpVector,Base(P.X,P.Y,0.);
        auto AtLocal=[&](double X,double Y,double H){return Base+U*X+V*Y+Z*H;};
        auto Box=[&](FSurface& M,double X,double Y,double H,double L,double B,double T){
            M.Box(AtLocal(X,Y,H),EW?FVector(L,B,T):FVector(B,L,T));
        };
        const int I=P.Id;
        const double H=11.+(I*17)%13;
        FSurface& Wall=I%5<2?White:Graphite;
        FSurface& Trim=I%5<2?Graphite:White;
        // The dock plinth bridges the background plane and the doors.
        Box(Graphite,0.,0.,-4.12,W+2.75,D+2.86,4.05);
        Box(Wall,0.,0.,(H-.38)*.5,W,D,(H+.38)*.5);
        if(I%3){
            // Joined sawtooth roofs with glazed risers and solid gable infill.
            const int Bays=3+I%4;
            const double Pitch=2.*W/Bays,Peak=H+2.7+.43*(I%5);
            FSurface& Roof=I%4?Trim:Wall;
            for(int J=0;J<Bays;++J){
                const double X=-W+Pitch*J;
                const FVector A=AtLocal(X,0.,H+.35),B=AtLocal(X+Pitch,0.,Peak);
                const FVector End=AtLocal(X+Pitch,0.,J==Bays-1?H:H+.35);
                Roof.Quad(A-V*D,A+V*D,B+V*D,B-V*D,Z);
                Glass.Quad(End-V*D,End+V*D,B+V*D,B-V*D,U);
                for(double S:{-1.,1.}){
                    const FVector Side=V*(S*D);
                    Wall.Quad(AtLocal(X,0.,H)+Side,AtLocal(X+Pitch,0.,H)+Side,
                              B+Side,A+Side,V*S);
                }
            }
            Wall.Quad(AtLocal(-W,-D,H),AtLocal(-W,D,H),AtLocal(-W,D,H+.35),
                      AtLocal(-W,-D,H+.35),U*(-1.));
        }else{
            Box(Trim,0.,0.,H,W+.61,D+.61,.42);
            Box(Glass,-W*.27,D*.09,H+2.9,W*.57,D*.73,2.6);
            Box(Trim,-W*.27,D*.09,H+5.52,W*.58,D*.76,.29);
            Box(Graphite,W*.56,-D*.24,H+1.52,W*.16,D*.42,1.42);
        }
        // Ribbon glazing, dock awnings and inset doors on the inward face.
        auto Panel=[&](FSurface& M,double X,double L,double Y,double Bottom,double Top){
            M.Quad(AtLocal(X-L,Y,Bottom),AtLocal(X+L,Y,Bottom),
                   AtLocal(X+L,Y,Top),AtLocal(X-L,Y,Top),V);
        };
        Panel(Glass,0.,W-.82,D+.11,H-4.5,H-1.32);
        Box(Trim,-.18*W,D+.85,5.85,W*.69,1.26,.22);
        for(int J=-3;J<=3;++J){
            Panel(Wall,J*W*.25,.53,D+.25,H-4.6,H-1.21);
            Panel(Glass,(J*.19-.18)*W,2.4,D+.09,-.14,5.23);
        }
    }

    inline void Build(const FPlot& P,FSurface& White,FSurface& Graphite,FSurface& Glass,FSurface& Red){
        if(P.Hall){BuildHall(P,White,Graphite,Glass);return;}
        const FVector Base(P.X,P.Y,0.);
        const int I=P.Id;
        // Mid-rise housing and office slabs.
        // Only the two inward elevations get glazing, parapets and floor bands.
        const int32 Floors=I%4 ? 6+(I*23)%13 : 3;
        const double Height=Floors*3.35;
        const double W=P.HalfX-3.,D=P.HalfY-3.;
        Graphite.Box(Base+FVector(0.,0.,-3.58),{W+2.9,D+2.9,4.45});
        FSurface& Frame=I%5==2?Glass:(I%5<2?White:Graphite);
        FSurface& Bands=I%5==2?Graphite:Glass;
        Frame.Box(Base+FVector(0,0,Height*.5-3.9),{W,D,Height*.5+3.9});
        (I%3?White:Graphite).Box(Base+FVector(0,0,Height),{W+.59,D+.59,.39});
        Graphite.Box(Base+FVector(-W*.207,0.,Height+1.15),{W*.617,D*.37,1.42});
        for(int32 Face=0;Face<2;++Face)
        {
            const FVector ToTrack=Face==0 ? FVector(Base.X<0.?1.:-1.,0.,0.)
                                          : FVector(0.,Base.Y<200.?1.:-1.,0.);
            const FVector Tangent(-ToTrack.Y,ToTrack.X,0.);
            const FVector Skin=Base+ToTrack*((Face==0 ? W : D)+.088);
            const FVector Along=Tangent*((Face==0 ? D : W)-.61);
            for(int32 Floor=1;Floor<Floors;++Floor)
            {
                const FVector Low=Skin+FVector::UpVector*(Floor*3.35+.37);
                const FVector High=Low+FVector::UpVector*(I%3 ? 2.31 : 2.68);
                Bands.Quad(Low-Along,Low+Along,High+Along,High-Along,ToTrack);
            }
            for(int32 Bay=-2;Bay<=2;++Bay)
            {
                const FVector Mullion=Skin+ToTrack*.12+Along*(Bay*.336)+FVector::UpVector*3.;
                const FVector Tip=Mullion+FVector::UpVector*(Height-3.);
                const FVector Half=Tangent*(Bay==0 ? 1.12 : .267);
                Frame.Quad(Mullion-Half,Mullion+Half,Tip+Half,Tip-Half,ToTrack);
            }
        }
        if(I%4==2 || I%4==3){
            // A projecting stair core continuing above the parapet.
            const double Sign=Base.X<0.?1.:-1.;
            const FVector Edge=Base+FVector(Sign*W,(I%2?.49:-.49)*D,0.);
            (I%5<2?Graphite:White).Box(Edge+FVector(0,0,Height*.5-1.5),
                                      {1.83,D*.235,Height*.5+6.9});
            Glass.Box(Edge+FVector(Sign*1.86,0,Height*.5+2.),{.09,D*.125,Height*.5+2.6});
        }
        if(I%4==1)
        {
            for(double Sign : {-1.,1.})
            {
                const FVector Mast=Base+FVector(Sign*4.,0.,Height+2.);
                VenueBrace(Graphite,Mast,Mast+FVector(0.,0.,6.),.153);
                Red.Box(Mast+FVector(0.,0.,6.),{.24,.24,.24});
            }
        }
    }
}
