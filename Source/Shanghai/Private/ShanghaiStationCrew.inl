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
    // Tapered, overlapping sleeve sections in a plane normal to each bone.
    auto Sleeve=[&](FSurface& Cloth,FVector A,FVector B,double W,double V) {
        const FVector Bone=(B-A).GetSafeNormal();
        const FVector Across=FVector::CrossProduct(Bone,R).GetSafeNormal();
        const FSection Band[]={{W,0.,nullptr},{V,(B-A).Size(),&Cloth}};
        Turn(A,Across,FVector::CrossProduct(Bone,Across),Bone,Band,8);
    };
    FSurface& Jacket=Duty==2 ? Pearl : Accent;
    const FSection Coverall[]={
        {.158,-.076,nullptr},{.192,.015,&Navy},{.168,.138,&Navy},
        {.175,.183,&Glass},{.177,.206,&Jacket},{.188,.393,&Jacket},
        {.20,.475,&Navy},{.201,.49,&Pearl},{.198,.543,&Jacket},
        {.097,.612,&Jacket},{.087,.634,&Navy}
    };
    Turn(Hip,R*1.159,F*.735,Z*Height+F*.083,Coverall,10);
    const FSection Head[]={
        {.069,-.135,nullptr},{.103,-.064,&Skin},{.112,.023,&Skin},
        {.112,.059,&Navy},{.101,.101,&Navy},{.066,.126,&Navy},{.005,.133,&Navy}
    };
    Turn(Ear,R*.886,F*1.167,Z-F*(Duty==1?-.286:.04),Head,12);
    Panel(Glass,Ear+F*.136+Z*.004,R*.096,Z*.026,F);
    Panel(Jacket,Ear+F*.128+Z*.056,R*.108,F*.069-Z*.011,Z);
    Panel(Pearl,Shoulder-Z*.073+F*.146,R*.033,Z*.01,F);
    const FSection Earmuff[]={
        {.042,.083,nullptr},{.061,.096,&Navy},{.06,.131,&Navy},
        {.049,.14,&Metal},{.029,.145,&Jacket},{.005,.146,&Jacket}
    };
    const FVector Pad=Local(.01,.377,1.223);
    for(double S:{-1.,1.}){
        const auto M=Ear+R*(S*.113);
        Turn(Ear,F,Z*1.271,R*S,Earmuff,8);
        VenueBrace(Navy,M,M+Z*.102-R*(S*.042),.018);
        VenueBrace(Navy,M+Z*.102-R*(S*.042),Ear+Z*.147,.017);
        const auto Toe=Local(S*.143,-.047*S,.0);
        const auto Shin=Local(S*.137,.046-.036*S,.464);
        const FSection Shoe[]={
            {.083,0.,nullptr},{.086,.022,&Metal},{.08,.091,&Navy},{.073,.133,&Navy}
        };
        Turn(Toe+F*.037,R,F*1.846,Z-F*.27,Shoe,8);
        Sleeve(Navy,Toe+Z*.104,Shin+Z*.024,.078,.095);
        Sleeve(Navy,Shin,Hip+R*(S*.098),.096,.117);
        const auto Upper=Shoulder+R*(S*.208)-Z*.011;
        const auto Bend=Local(S*.304,Duty==1?.201:.108,1.181);
        const auto Palm=Duty==0 && S>0. ? M+R*.044-Z*.036 :
            Duty==1 ? Pad+R*(S*.149) : Local(S*.083,.365,Duty==2?1.24:1.032);
        Sleeve(Jacket,Upper,Bend,.094,.083);
        Sleeve(Navy,Bend,Palm,.084,.056);
        const auto Grip=Palm+(Palm-Bend).GetSafeNormal()*.082;
        Sleeve(Navy,Palm,Grip,.064,.048);
        Sleeve(Glass,Grip,Grip+(Grip-Palm)*.366,.049,.003);
    }
    // Boom microphone, telemetry tablet, or a calibrated wheel-gun socket.
    VenueBrace(Navy,Ear-R*.122,Ear+F*.162-R*.068-Z*.073,.009);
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
