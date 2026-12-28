// Doors 29-31. Three non-player workstations upstream of the timing podium.
// Metres in the 13 m pit frame. Furniture, light coves and equipment are
// shared material sections. Only the task lights are scene components.
namespace ShanghaiPitStudios
{
    struct FWorkshop
    {
        const shsim::TrackPoint& P;
        FSurface &Navy,&Pearl,&Metal,&Glass,&Accent,&Amber;
        double Side;
        FVector X,Y,Z;

        FVector Pt(double U,double D,double H)const
        {
            return At(P,D,H)+X*(3.*Side+U);
        }
        void Panel(FSurface& M,FVector C,FVector A,FVector B,FVector N)
        {
            M.Quad(C-A-B,C+A-B,C+A+B,C-A+B,N);
        }
        void Face(FSurface& M,double U,double D,double H,double W,double V)
        {
            Panel(M,Pt(U,D,H),X*W,Z*V,-Y);
        }
        void Block(FSurface& M,double U,double D,double H,double W,double R,double V)
        {
            M.Box(Pt(U,D,H),{W,R,V},P.yaw);
        }
        // Turn a connected lathe profile. In the local ring frame the
        // first value is the radius, the second the distance along the axle.
        struct FSection {double Radius,Run; FSurface* Finish;};
        template<int N>
        void Turn(FVector C,FVector Across,FVector Up,FVector Axle,
                  const FSection (&Profile)[N],int32 Count)
        {
            auto Axis=[&](int32 K) {
                const double T=K*2.*UE_DOUBLE_PI/Count;
                return Across*FMath::Cos(T)+Up*FMath::Sin(T);
            };
            for(int32 K=0;K<Count;++K)
            {
                const FVector A=Axis(K),B=Axis(K+1);
                for(int32 J=1;J<N;++J)
                {
                    const auto& L=Profile[J-1];
                    const auto& R=Profile[J];
                    const FVector Normal=(A+B)*(.5*(R.Run-L.Run))+Axle*(L.Radius-R.Radius);
                    R.Finish->Quad(C+A*L.Radius+Axle*L.Run,C+B*L.Radius+Axle*L.Run,
                                   C+B*R.Radius+Axle*R.Run,C+A*R.Radius+Axle*R.Run,Normal);
                }
            }
        }
        void EndWall()
        {
            // Cabinet doors, recessed power rail, mitred splashback and twin
            // screens. Under-bench fronts stop short of a shadowed plinth.
            Block(Navy,0.,31.12,.79,2.439,.44,.648);
            Block(Metal,0.,31.09,1.462,2.45,.501,.041);
            Face(Pearl,0.,31.59,2.488,2.461,.948);
            Face(Accent,0.,31.572,2.98,2.46,.122);
            Face(Navy,0.,31.552,1.699,2.44,.085);
            for(int K=-2;K<=2;++K)
            {
                const double U=K*.953;
                Face(Metal,U,30.649,.851,.457,.517);
                for(int J=0;J<(K==0?5:3);++J)
                {
                    const double H=1.294-J*(K==0?.2:.332);
                    Face(Navy,U,30.631,H,.422,.045);
                    Face(Pearl,U,30.615,H+.014,.267,.015);
                }
                Block(Metal,U,31.336,3.524,.468,.245,.318);
                Face(Navy,U,31.064,3.451,.291,.032);
            }
            for(double Sign:{-1.,1.})
            {
                const double U=Sign*1.043;
                Block(Navy,U,31.353,2.296,.907,.162,.483);
                Face(Glass,U,31.177,2.296,.847,.425);
                Face(Accent,U,31.149,2.639,.817,.052);
                // Four motor channels and a separate status column.
                for(int32 K=0;K<4;++K)
                {
                    const double H=2.464-K*.16;
                    const double W=.219+.043*((K*5+int32(Side)+int32(Sign)+7)%7);
                    Face(Pearl,U-.61,31.146,H,.128,.023);
                    Face(K==1?Amber:Pearl,U-.375+W,31.147,H,W,.039);
                    Face(K==3?Amber:Accent,U+.71,31.149,H,.077,.052);
                }
            }
        }
        void Store()
        {
            // A staging rack in one garage and a pneumatic station in the
            // other. Both leave clear sight down the middle of the work bay.
            const double U=1.851*Side;
            for(double End:{-1.,1.})
            {
                const double V=U+End*.463;
                Block(Metal,V,22.157,1.327,.044,.044,1.19);
                Block(Navy,V,22.761,1.327,.044,.044,1.19);
                VenueBrace(Metal,Pt(V,22.157,.25),Pt(V,22.761,2.464),.037);
            }
            for(double H:{.237,2.47})
                Block(Metal,U,22.456,H,.51,.35,.048);
            if(Side<0.)
            {
                // Race-ready spares on stub axles. Form the rolled rim lip
                // and dished aero cover in front of the barrel. Conceal the
                // rear bracing in the wheel aperture from all approach angles.
                const FSection Belt[]={
                    {.044,-.206,nullptr},{.066,-.215,&Metal},{.198,-.189,&Navy},
                    {.218,-.21,&Glass},{.231,-.213,&Metal},{.301,-.221,&Navy},
                    {.314,-.22,&Amber},{.343,-.202,&Navy},{.36,-.148,&Navy},
                    {.36,.166,&Navy},{.044,.207,&Navy}
                };
                const FSection Nut[]={
                    {.018,-.238,nullptr},{.036,-.239,&Pearl},{.048,-.228,&Metal},
                    {.048,-.192,&Navy}
                };
                for(int32 K=0;K<3;++K)
                {
                    const double H=.645+K*.728;
                    const FVector Hub=Pt(U,22.436,H);
                    Turn(Hub,X,Z,Y,Belt,24);
                    Turn(Hub,X,Z,Y,Nut,6);
                    Block(Navy,U,22.438,H,.021,.239,.021);
                    Block(Navy,U,22.686,H,.42,.037,.039);
                    VenueBrace(Metal,Hub+Y*.183,Hub+Y*.271,.049);
                    // Short opposing factory marks on the tyre and a painted
                    // index tab on each rack post identify individual sets.
                    for(double Sign:{-1.,1.})for(int J=0;J<3;++J)
                    {
                        const double A=.37+.793*K+J*.17;
                        const FVector Out=(X*FMath::Cos(A)+Z*FMath::Sin(A))*Sign;
                        const FVector Tan=(Z*FMath::Cos(A)-X*FMath::Sin(A))*Sign;
                        Panel(J==0?Amber:Pearl,Hub+Out*.281-Y*.225,Tan*.019,Out*.009,-Y);
                    }
                    Face(Accent,U-.463,22.099,H,.048,.089);
                    for(int J=0;J<=K;++J)
                        Face(Pearl,U-.463,22.091,H-.046+J*.045,.03,.009);
                }
            }
            else
            {
                const FSection Bottle[]={
                    {.132,.29,nullptr},{.183,.344,&Navy},{.183,1.321,&Metal},
                    {.187,1.456,&Accent},{.183,1.85,&Metal},{.142,1.968,&Pearl},
                    {.063,2.014,&Metal},{.063,2.125,&Navy}
                };
                for(double Sign:{-1.,1.})
                {
                    const double V=U+Sign*.211;
                    Turn(Pt(V,22.445,0.),X,Y,Z,Bottle,12);
                    Block(Amber,V,22.445,2.13,.098,.085,.039);
                    Block(Navy,V,22.284,2.013,.096,.063,.098);
                    Face(Pearl,V,22.214,2.013,.078,.081);
                    VenueBrace(Navy,Pt(V,22.202,2.013),Pt(V+Sign*.044,22.202,2.066),.012);
                }
                for(double H:{.737,1.738}) Block(Navy,U,22.242,H,.439,.043,.048);
            }
        }
        void Trolley()
        {
            // The outer runner can park alongside the pit apron without
            // blocking either door. Other equipment stays in the work bay.
            const double U=-1.897*Side,D=Side<0. ? 20.414 : 21.217;
            const FSection Caster[]={
                {.021,-.044,nullptr},{.055,-.044,&Metal},{.089,-.039,&Navy},
                {.089,.039,&Navy},{.021,.044,&Navy}
            };
            for(double S:{-1.,1.})
                for(double T:{-1.,1.})
                    Turn(Pt(U+.342*S,D+.278*T,.223),X,Z,Y,Caster,8);
            Block(Navy,U,D,.701,.449,.387,.402);
            Block(Metal,U,D,1.134,.463,.412,.039);
            for(int32 K=0;K<4;++K)
            {
                const double H=.431+.185*K;
                Face(Accent,U,D-.394,H,.399,.086);
                Face(Pearl,U,D-.411,H+.045,.286,.02);
            }
            for(double S:{-1.,1.})
                Block(Metal,U+S*.411,D,1.227,.038,.362,.069);
            if(Side>0.)
            {
                Block(Navy,U,D,1.529,.054,.051,.361);
                Block(Navy,U,D,1.873,.446,.088,.293);
                Face(Glass,U,D-.094,1.88,.416,.258);
                for(int32 K=0;K<5;++K)
                {
                    const double H=1.697+K*.081;
                    Face(Pearl,U-.267,D-.122,H,.101,.014);
                    Face(K==3?Amber:Accent,U+.061,D-.122,H,.106+.046*(K%3),.017);
                }
            }
            else
            {
                Block(Accent,U,D+.074,1.279,.29,.178,.11);
                Block(Navy,U,D+.074,1.4,.3,.19,.031);
                for(double S:{-1.,1.})
                    Block(Metal,U+S*.164,D-.123,1.36,.038,.022,.071);
            }
            // A crew towel falls over the front lip of one trolley. Keep
            // the upper return flat and fold the hanging strip in depth.
            if(Side<0.)
            {
                auto Cloth=[&](int32 I,int32 J){
                    const double F=FMath::Sin(I*2.46);
                    const double Drape=J==0?-.202:J==1?-.434:-.451-.028*F;
                    const double H=J<2?1.181:1.179-(J==2?.302:.347)-.024*F;
                    return Pt(U-.32+.045*I,D+Drape,H);
                };
                for(int32 I=0;I<7;++I)for(int32 J=0;J<3;++J)
                    (J==2?Navy:Pearl).Quad(Cloth(I,J),Cloth(I+1,J),Cloth(I+1,J+1),
                                              Cloth(I,J+1),J==0?Z:-Y);
            }
            else
            {
                const FSection Flask[]={
                    {.045,1.174,nullptr},{.051,1.197,&Navy},{.051,1.307,&Pearl},
                    {.051,1.375,&Accent},{.029,1.409,&Metal},{.029,1.448,&Navy}
                };
                Turn(Pt(U-.231,D-.233,0.),X,Y,Z,Flask,9);
                Block(Navy,U-.231,D-.233,1.451,.029,.029,.009);
                const FVector Q=Pt(U+.156,D-.26,1.18);
                const FVector A=X*.124+Y*.032,B=Y*.085-X*.023;
                Panel(Pearl,Q,A,B,Z);
                Panel(Glass,Q+Z*.004,A*.917,B*.873,Z);
            }
        }
        void Shutter()
        {
            // Recess the rolled shutter behind a folded housing. Two
            // end-gear covers carry a guided pull chain clear of the cars.
            Block(Metal,0.,20.223,3.656,2.288,.302,.251);
            for(int32 K=0;K<3;++K)
            {
                const double H=3.389+.134*K;
                Face(Navy,0.,19.894,H,2.293,.064);
                Face(Metal,0.,19.881,H+.017,2.267,.041);
            }
            Face(Amber,0.,19.855,3.283,2.336,.043);
            for(double S:{-1.,1.})
            {
                Block(Navy,S*2.311,20.18,3.582,.135,.313,.276);
                Face(Pearl,S*2.311,19.851,3.583,.091,.148);
                Block(Metal,S*2.352,19.99,1.71,.036,.079,1.562);
            }
            const double U=Side*2.284;
            for(double S:{-1.,1.})
                VenueBrace(Navy,Pt(U+S*.038,19.837,1.871),Pt(U+S*.038,19.837,3.491),.011);
            Block(Amber,U,19.837,1.844,.059,.037,.041);
        }
        #include "ShanghaiStationCrew.inl"
        void Build(bool bAero=false)
        {
            // Bright returned lining panels with a continuous accent band,
            // replaceable kick plates and wall-side conduit below the coves.
            for(double S:{-1.,1.})
            {
                for(int32 J=0;J<7;++J)
                {
                    const double D=20.562+1.55*J;
                    Panel(Pearl,Pt(2.466*S,D,1.928),Y*.761,Z*1.713,-X*S);
                    Panel(Metal,Pt(2.439*S,D,.693),Y*.755,Z*.387,-X*S);
                    Panel(Accent,Pt(2.427*S,D,2.351),Y*.761,Z*.141,-X*S);
                    if(J%2==1)
                    {
                        Panel(Navy,Pt(2.409*S,D,1.531),Y*.426,Z*.207,-X*S);
                        for(int K=-2;K<=2;++K)
                            Panel(Metal,Pt(2.387*S,D+.142*K,1.532),Y*.042,Z*.066,-X*S);
                    }
                }
                for(double H:{2.92,3.06})
                    VenueBrace(Metal,Pt(S*2.398,19.882,H),Pt(S*2.398,31.581,H),.044);
                // Painted jacking datum. Let the polished floor show between
                // the twin guide lines rather than stacking additional decals.
                Panel(Navy,Pt(S*1.149,24.91,.141),X*.066,Y*5.183,Z);
                Panel(Amber,Pt(S*1.149,24.91,.145),X*.042,Y*5.183,Z);
                for(double D:{21.2,24.8,28.4})
                    Panel(Pearl,Pt(S*.94,D,.143),X*.125,Y*.035,Z);
                for(int32 J=0;J<4;++J)
                {
                    const double D=20.786+2.943*J;
                    Block(Navy,S*1.466,D,3.719,.183,1.356,.091);
                    const FVector C=Pt(S*1.466,D,3.61);
                    Panel(Pearl,C,X*.142,Y*1.301,-Z);
                    for(double End:{-1.,1.})
                        VenueBrace(Metal,C+Y*(End*1.202),C+Y*(End*1.202)+Z*.331,.025);
                }
            }
            // Rigid ceiling boom and handpiece on a coiled airline. Keep
            // the vertical drops outside the central vehicle envelope.
            for(double D:{20.21,23.56,26.328,29.285})
            {
                Block(Metal,0.,D,3.487,2.412,.142,.086);
                Block(Pearl,0.,D-.018,3.397,1.691,.082,.014);
                for(double S:{-1.,1.})
                    VenueBrace(Metal,Pt(S*1.981,D,3.486),Pt(S*1.981,D,3.915),.048);
            }
            const double U=-Side*1.777;
            Block(Navy,U,23.56,3.32,.23,.183,.096);
            auto Coil=[&](int32 K) {
                const double A=K*UE_DOUBLE_PI*.25;
                return Pt(U+.102*FMath::Cos(A),23.51+.102*FMath::Sin(A),3.25-.023*K);
            };
            for(int32 K=0;K<48;++K) VenueBrace(Amber,Coil(K),Coil(K+1),.012);
            VenueBrace(Navy,Coil(48),Pt(U+.102,23.51,1.431),.014);
            Block(Metal,U+.102,23.51,1.376,.143,.073,.071);
            Block(Navy,U+.102,23.51,1.203,.052,.052,.139);
            // Louvered equipment lockers further along the side walls.
            for(double S:{-1.,1.})for(int32 I=0;I<2;++I)
            {
                const double D=25.83+2.16*I;
                Block(Metal,S*2.035,D,1.37,.337,1.002,1.233);
                Panel(Navy,Pt(S*1.683,D,1.82),Y*.914,Z*.637,-X*S);
                for(int32 K=0;K<9;++K)
                    Panel(Metal,Pt(S*1.652,D,1.316+K*.123),Y*.797,Z*.035-X*(S*.037),-X*S+Z);
                Panel(Accent,Pt(S*1.687,D,1.071),Y*.976,Z*.046,-X*S);
            }
            Shutter();
            EndWall();
            if(bAero) Cradle();
            else
            {
                Store();
                Trolley();
            }
        }
#if defined(WITH_ENGINE) && WITH_ENGINE
        void Illuminate(UProceduralMeshComponent* Pavement)
        {
            // Align the source with the front service rail. The 3.8 m
            // attenuation sphere ends behind the doors. No dynamic shadows.
            auto* Lamp=NewObject<URectLightComponent>(Pavement->GetOwner());
            Lamp->SetupAttachment(Pavement);
            Lamp->SetMobility(EComponentMobility::Movable);
            const FVector Source=Pt(0.,23.56,3.357);
            Lamp->SetRelativeLocationAndRotation(Source*100.,(-Z+Y*.15).Rotation());
            Lamp->SetIntensityUnits(ELightUnits::Lumens);
            Lamp->SetIntensity(Side<0. ? 704.f : 646.f);
            Lamp->SetLightColor(Side<0.?FLinearColor(.88f,.921f,1.f):FLinearColor(1.f,.959f,.849f));
            Lamp->SetSourceWidth(336.f);
            Lamp->SetSourceHeight(18.f);
            Lamp->SetAttenuationRadius(380.f);
            Lamp->SetCastShadows(false);
            Lamp->SetSpecularScale(.35f);
            Lamp->SetMaxDrawDistance(3900.f);
            Lamp->SetMaxDistanceFadeRange(1200.f);
            Lamp->RegisterComponent();
        }
#endif
    };

    // Keep the mechanics and apron identifiers separate from furniture
    // so both can be probed independently for vehicle clearance.
    void Team(const shsim::TrackPoint& P,int32 Bay,FSurface& Navy,FSurface& Pearl,
              FSurface& Metal,FSurface& Glass,FSurface& Red,FSurface& Jade,FSurface& Amber,
              FSurface& Skin,UProceduralMeshComponent* Pavement)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        for(double S:{-1.,1.})
        {
            if(!ShanghaiPitShell::FullDepth(Bay,S))continue;
            const int32 Duty=Bay!=ShanghaiPitShell::StudioBay?2:S<0.?0:1;
            FWorkshop Shop{P,Navy,Pearl,Metal,Glass,Duty==2?Amber:Duty==0?Red:Jade,Amber,S,X,
                           FVector(-X.Y,X.X,0.),FVector::UpVector};
            if(Duty==2)
            {
                Shop.Build(true);
#if defined(WITH_ENGINE) && WITH_ENGINE
                if(Pavement)Shop.Illuminate(Pavement);
#else
                (void)Pavement;
#endif
            }
            Shop.Engineer(Duty,Skin);
            // A cantilevered service blade visible along the pit lane,
            // with a folded hem and an illuminated race-team index band.
            const double U=2.253;
            Shop.Block(Navy,U,19.586,4.395,.071,.499,.499);
            for(double Side:{-1.,1.})
            {
                const auto Centre=Shop.Pt(U+Side*.078,19.533,4.384);
                Shop.Panel(Shop.Accent,Centre,Shop.Y*.433,Shop.Z*.456,X*Side);
                for(int32 J=0;J<=Duty;++J)
                {
                    const auto Bar=Centre+X*(Side*.009)+Shop.Y*((J-.5*Duty)*.204);
                    Shop.Panel(Pearl,Bar,Shop.Y*.047,Shop.Z*.252-Shop.Y*.119,X*Side);
                }
            }
        }
    }

    void Pair(const shsim::TrackPoint& P,FSurface& Navy,FSurface& Pearl,FSurface& Metal,
              FSurface& Glass,FSurface& Red,FSurface& Jade,FSurface& Amber,
              UProceduralMeshComponent* Pavement)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        for(double S:{-1.,1.})
        {
            FWorkshop Shop{P,Navy,Pearl,Metal,Glass,S<0.?Red:Jade,Amber,S,X,
                           FVector(-X.Y,X.X,0.),FVector::UpVector};
            Shop.Build();
#if defined(WITH_ENGINE) && WITH_ENGINE
            if(Pavement) Shop.Illuminate(Pavement);
#else
            (void)Pavement;
#endif
        }
    }
}
