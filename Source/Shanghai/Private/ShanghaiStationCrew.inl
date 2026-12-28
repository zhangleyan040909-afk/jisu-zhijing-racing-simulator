// Included by FWorkshop. A free corridor of 2.46 m remains between
// the wheeled equipment and the crew. All dimensions in metres.
void Engineer(int32 Duty,FSurface& Skin)
{
    const double U=Duty==1 ? 1.814 : -1.814;
    const double D=Duty==0 ? 20.535 : Duty==1 ? 20.463 : 20.805;
    const FVector Sole=Pt(U,D,.137);
    const double Height=Duty==1 ? .968 : Duty==2 ? .937 : 1.;
    const double Yaw=Duty==1 ? -.267 : Duty==2 ? .341 : .118;
    const FVector R=X*FMath::Cos(Yaw)+Y*FMath::Sin(Yaw);
    const FVector F=X*FMath::Sin(Yaw)-Y*FMath::Cos(Yaw);
    auto Local=[&](double A,double B,double H){return Sole+R*A+F*B+Z*(H*Height);};
    const auto Hip=Local(0.,.0,.902);
    const auto Shoulder=Local(0.,.046,1.439);
    const auto Ear=Local(0.,.092,1.657);
    // Blender local coordinates are +X right, +Y forward. Reflecting
    // into the pit frame also turns CCW source faces into UE winding.
    // Reuse the existing room batches and avoid per-person components.
    FSurface& Jacket=Duty==2 ? Pearl : Accent;
    FSurface* Cloth[]={&Navy,&Pearl,&Jacket,&Skin,&Glass};
    struct FStitch {short U,V,H; signed char Nx,Ny,Nz,Head;};
    struct FPanel {unsigned short A,B,C,D,Layer;};
    #include "ShanghaiTailorBake.inl"
    // The operator looks down at the telemetry slate, while the team
    // principal turns towards the incoming car and raises a gloved hand.
    const double Pitch=Duty==1?.357:Duty==2?.188:-.046;
    const double TurnHead=Duty==0?-.265:Duty==1?.068:-.085;
    const FVector ProfileRight=R*FMath::Cos(TurnHead)+F*FMath::Sin(TurnHead);
    const FVector Aim=F*FMath::Cos(TurnHead)-R*FMath::Sin(TurnHead);
    const FVector Gaze=Aim*FMath::Cos(Pitch)-Z*FMath::Sin(Pitch);
    const FVector CrownAxis=Z*FMath::Cos(Pitch)+Aim*FMath::Sin(Pitch);
    const double Fit=Duty==1?.917:Duty==2?1.034:.981;
    const double Cheek=Duty==1?.942:Duty==2?1.046:1.;
    struct FSample {FVector Point,N;};
    FSample Cut[sizeof(Seams)/sizeof(Seams[0])];
    for(int32 I=0;I<int32(sizeof(Seams)/sizeof(Seams[0]));++I){
        const FStitch& Pin=Seams[I];
        const double Wide=(Pin.Head?Cheek:Fit);
        const FVector& Right=Pin.Head?ProfileRight:R;
        const FVector& Out=Pin.Head?Gaze:F;
        const FVector& Up=Pin.Head?CrownAxis:Z;
        const double Tall=Pin.Head?1.:Height;
        Cut[I].Point=(Pin.Head?Ear:Sole)+(Right*(Pin.U*Wide)+Out*Pin.V+Up*(Pin.H*Tall))*.0001;
        Cut[I].N=(Right*(Pin.Nx/Wide)+Out*Pin.Ny+Up*(Pin.Nz/Tall)).GetSafeNormal();
    }
    for(const auto& Quad:Facets){
        auto& Fabric=*Cloth[Quad.Layer];
        const int32 Start=Fabric.Positions.Num();
        const auto& A=Cut[Quad.A];const auto& B=Cut[Quad.B];
        const auto& C=Cut[Quad.C];const auto& End=Cut[Quad.D];
        // Passing the geometric normal avoids swapping corners before
        // attaching the individually smoothed Blender vertex normals.
        const FVector FaceNormal=FVector::CrossProduct(End.Point-A.Point,B.Point-A.Point);
        Fabric.Quad(A.Point,B.Point,C.Point,End.Point,FaceNormal);
        Fabric.Normals[Start]=A.N;
        Fabric.Normals[Start+1]=B.N;
        Fabric.Normals[Start+2]=C.N;
        Fabric.Normals[Start+3]=End.N;
    }
    // Shape the cloth around actual joints. Add fullness at the muscle,
    // then draw the material into an ankle or wrist cuff.
    auto Sleeve=[&](FSurface& Fabric,FVector A,FVector B,double W,double V) {
        const FVector Bone=(B-A).GetSafeNormal();
        const FVector Across=FVector::CrossProduct(Bone,R).GetSafeNormal();
        const double Length=(B-A).Size();
        const FSection Band[]={{.85*W,-.12*Length,nullptr},{1.06*W,.30*Length,&Fabric},
            {1.01*V,.87*Length,&Fabric},{.9*V,1.106*Length,&Fabric}};
        Turn(A,Across,FVector::CrossProduct(Bone,Across)*.892,Bone,Band,8);
    };
    // Embroidered name bar and radio pocket sit on either side of
    // the sewn central zip. Keep both close to the chest curve.
    Panel(Pearl,Local(-.072,.175,1.312),R*.036-F*.009,Z*.009,F);
    Panel(Navy,Local(.090,.160,1.292),R*.039-F*.014,Z*.052,F);
    Panel(Glass,Local(.09,.167,1.312),R*.032-F*.013,Z*.015,F);
    const FSection Earmuff[]={
        {.042,.083,nullptr},{.061,.096,&Navy},{.06,.131,&Navy},
        {.049,.14,&Metal},{.029,.145,&Jacket},{.005,.146,&Jacket}
    };
    const FVector Pad=Local(.01,.377,1.223);
    for(double S:{-1.,1.}){
        const auto M=Ear+ProfileRight*(S*.113);
        Turn(Ear,Gaze,CrownAxis*1.271,ProfileRight*S,Earmuff,8);
        VenueBrace(Navy,M,M+CrownAxis*.102-ProfileRight*(S*.042),.018);
        VenueBrace(Navy,M+CrownAxis*.102-ProfileRight*(S*.042),Ear+CrownAxis*.147,.017);
        const auto Toe=Local(S*(Duty==2?.177:.133),-(Duty==1?.091:.052)*S,.0);
        const auto Shin=Local(S*.137,.046-.036*S,.464);
        const FSection Shoe[]={
            {.083,0.,nullptr},{.086,.022,&Metal},{.08,.091,&Navy},{.073,.133,&Navy}
        };
        Turn(Toe+F*.037,R,F*1.846,Z-F*.27,Shoe,8);
        Sleeve(Navy,Toe+Z*.104,Shin+Z*.024,.078,.095);
        Sleeve(Navy,Shin,Hip+R*(S*.098),.096,.117);
        const auto Upper=Shoulder+R*(S*.195*Fit)-Z*.008;
        const auto Bend=Duty==0 && S>0.?Local(.383,.121,1.369):
            Local(S*(Duty==1?.257:.274),Duty==1?.184:.108,1.181);
        const auto Palm=Duty==0 && S>0. ? M+R*.044-Z*.036 :
            Duty==1 ? Pad+R*(S*.155) : Duty==2 ? Local(S*.069,.346,S>0.?1.203:1.315):
            Local(-.213,.172,.943);
        Sleeve(Jacket,Upper,Bend,.084,.069);
        Sleeve(Navy,Bend,Palm,.071,.046);
        const auto Curl=Duty==0 && S>0. ? CrownAxis : Duty==0 ? -Z :
            Duty==1 ? -R*S : S>0.?F:-R*S;
        const auto Grip=Palm+Curl*.065;
        const auto Seam=FVector::CrossProduct(Curl,Duty==1?F:R+F*.25).GetSafeNormal();
        const FSection Glove[]={{.044,-.012,nullptr},{.05,.035,&Navy},
            {.038,.076,&Navy},{.012,.091,&Glass}};
        Turn(Palm,Seam,FVector::CrossProduct(Curl,Seam)*.75,Curl,Glove,6);
        VenueBrace(Navy,Palm+F*.018,Grip+F*.039,.014);
    }
    // Boom microphone, telemetry tablet, or a calibrated wheel-gun socket.
    const auto Capsule=Ear+Gaze*.137-ProfileRight*.041-CrownAxis*.074;
    VenueBrace(Navy,Ear-ProfileRight*.122,Capsule,.006);
    VenueBrace(Navy,Capsule-ProfileRight*.006,Capsule+ProfileRight*.024,.013);
    if(Duty==1){
        const auto V=Z*.095+F*.067;
        Panel(Navy,Pad,R*.168,V,F-Z*.71);
        Panel(Metal,Pad+F*.008,R*.159,V*.91,F-Z*.71);
        Panel(Glass,Pad+F*.013,R*.041,V*.4,F-Z*.71);
    }
    if(Duty==2){
        const FSection Pistol[]={
            {.024,-.111,nullptr},{.077,-.092,&Navy},{.079,.036,&Metal},
            {.056,.076,&Amber},{.034,.082,&Navy},{.034,.142,&Metal},
            {.027,.152,&Metal},{.002,.153,&Glass}
        };
        const FVector Socket=Local(0.,.367,1.314);
        Turn(Socket,R,Z,F,Pistol,10);
        VenueBrace(Navy,Socket,Socket-Z*.199-F*.042,.039);
        VenueBrace(Metal,Socket-Z*.189-F*.041,Socket-Z*.243-F*.052,.021);
    }
}

// The third bay holds a rolling wing cradle. Four cambered sections
// sit on exposed foam blocks, the long axis parallel to the side wall.
void Cradle()
{
    const double U=1.828,D=21.479;
    const FSection Hub[]={
        {.012,-.032,nullptr},{.035,-.035,&Metal},{.078,-.03,&Navy},
        {.078,.03,&Navy},{.017,.032,&Navy}
    };
    Block(Navy,U,D,.339,.455,1.137,.052);
    for(double S:{-1.,1.}){
        for(double T:{-1.,1.})
            Turn(Pt(U+.332*S,D+.932*T,.215),X,Z,Y,Hub,8);
        const double A=D+.651*S;
        for(double T:{-1.,1.}){
            VenueBrace(Metal,Pt(U+.338*T,A,.373),Pt(U-.307*T,A,1.052),.025);
            Block(Navy,U+T*.167,A,1.064,.151,.053,.059);
        }
        Block(Metal,U,A,.964,.363,.046,.039);
        const double B=D+S*.949;
        auto Tip=[&](double V,double H){return Pt(U+V,B,H);};
        Glass.Quad(Tip(-.37,1.178),Tip(.321,1.147),Tip(.304,1.39),Tip(-.351,1.572),Y*S);
        Navy.Quad(Tip(-.351,1.572),Tip(.304,1.39),Tip(.179,1.519),Tip(-.339,1.667),Y*S);
        const FVector Ink=Y*(.009*S);
        Amber.Quad(Tip(-.372,1.178)+Ink,Tip(.321,1.147)+Ink,
                   Tip(.321,1.197)+Ink,Tip(-.371,1.244)+Ink,Y*S);
        for(int32 I=0;I<3;++I){
            const FVector L=Tip(-.261+.096*I,1.328)+Ink;
            const FVector T=Z*.132+X*.078;
            Pearl.Quad(L,L+X*.039,L+T+X*.039,L+T,Y*S);
        }
    }
    for(int32 I=0;I<4;++I){
        auto Sample=[&](int32 K,double T){
            const double V=(K-6)/6.;
            return Pt(U+.278-I*.142-T*.215,D+V*.948,
                1.117+.046*V*V+I*.081+T*(.062+I*.044)+.022*FMath::Sin(UE_DOUBLE_PI*T));
        };
        for(int32 K=0;K<12;++K){
            for(int32 J=0;J<3;++J){
                const double A=J/3.,B=(J+1)/3.;
                (I==3 && J==2?Amber:Navy).Quad(Sample(K,A),Sample(K+1,A),Sample(K+1,B),Sample(K,B),Z);
            }
            const auto L=Sample(K,0.),H=Sample(K+1,0.);
            Glass.Quad(L,H,H-Z*.017,L-Z*.017,X);
        }
    }
}
