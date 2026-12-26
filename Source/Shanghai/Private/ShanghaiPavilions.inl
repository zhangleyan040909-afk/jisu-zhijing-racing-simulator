// Pond and hospitality decks, in metres in the start-line frame. This is an
// architectural interpretation of the villa courtyards in Tilke's portfolio.
namespace ShanghaiPavilions
{
    constexpr double LakeZ=3.36;
    void Garden(FSurface& Water,FSurface& Navy,FSurface& Pearl,FSurface& Cherry,
                FSurface& Aluminium,FSurface& Crystal,FSurface& Amber)
    {
        const FVector X(1.,0.,0.), Y(0.,1.,0.), Z=FVector::UpVector;
        // The highest theoretical surrounding procedural ground is 3.23 m.
        // Behind the retaining wall the skirt drops below the distant field.
        auto Shore=[&](int32 I,double Side)
        {
            const double X0=(I-12)*12.;
            const double D=34.-3.5*FMath::Cos(I*.64+Side*.21)-.038*FMath::Abs(X0);
            return FVector(X0,170.+Side*D,LakeZ);
        };
        for(int32 I=0;I<24;++I)
        {
            Water.Quad(Shore(I,-1.),Shore(I+1,-1.),Shore(I+1,1.),Shore(I,1.),Z);
            auto Wall=[&](FVector A,FVector B,FVector Out)
            {
                const FVector Back=Out*1.44, Top=Z*.36;
                Aluminium.Quad(A-Z*.1,B-Z*.1,B+Top,A+Top,-Out);
                Pearl.Quad(A+Top,B+Top,B+Back+Top,A+Back+Top,Z);
                Navy.Quad(A+Back+Top,B+Back+Top,B+Back-Z*11.,A+Back-Z*11.,Out);
            };
            for(double Side:{-1.,1.})
            {
                Wall(Shore(I,Side),Shore(I+1,Side),Y*Side);
                if(!I) Wall(Shore(Side<0.?0:24,-1.),Shore(Side<0.?0:24,1.),X*Side);
            }
        }
        auto Walk=[&](FVector A,FVector B,double Half)
        {
            const FVector Across=FVector::CrossProduct(Z,B-A).GetSafeNormal();
            const FVector R=Across*Half;
            Pearl.Quad(A-R,A+R,B+R,B-R,Z);
            for(double Side:{-1.,1.})
            {
                const FVector U=A+R*Side,V=B+R*Side;
                Navy.Quad(U,V,V-Z*.29,U-Z*.29,Across*Side);
                const FVector End=(B-A).GetSafeNormal()*.13;
                VenueBrace(Aluminium,U+Z*.95+End,V+Z*.95-End,.041);
                Crystal.Quad(U+Z*.16,V+Z*.16,V+Z*.87,U+Z*.87,Across*Side);
                for(int32 K=0;K<4;++K)
                {
                    const FVector Post=U+(V-U)*((K+.25)*.25);
                    VenueBrace(Navy,Post,Post+Z*.97,.037);
                }
            }
            Navy.Box(A-Z*1.2,{.21,.21,1.15});
        };
        auto Path=[&](double Pos)
        {
            return FVector(Pos,170.+2.12*FMath::Sin(Pos*.055),LakeZ+1.17);
        };
        for(int32 I=0;I<12;++I)
        {
            const double Pos=I*24.-144.;
            Walk(Path(Pos+1.61),Path(Pos+22.39),1.63);
            Pearl.Box(Path(Pos+24.)-Z*.16,{1.75,1.94,.155});
        }
        Pearl.Box(Path(-144.)-Z*.16,{1.75,1.94,.155});
        // Two abutments carry the footbridge onto the perimeter paths.
        for(double Sign:{-1.,1.})
        {
            const FVector End=Path(144.*Sign);
            for(int32 J=0;J<5;++J)
            {
                const FVector Step=End+X*(Sign*(1.94+J*.42))-Z*(.16*(J+1));
                Aluminium.Box(Step-Z*.141,{.212,1.95,.141});
                Navy.Box(Step-Z*5.6,{.194,1.88,5.34});
            }
            for(double Side:{-1.,1.})
            {
                const FVector L=End+X*(1.62*Sign)+Y*(1.84*Side);
                const FVector R=L+X*(2.04*Sign)-Z*.8;
                VenueBrace(Navy,L,L+Z*1.02,.052);
                VenueBrace(Navy,R,R+Z*1.02,.052);
                VenueBrace(Pearl,L+Z,R+Z,.046);
            }
        }

        for(int32 I=0;I<6;++I)
        {
            const double Pos=I*48.-120.;
            for(double Side:{-1.,1.})
            {
                const FVector Face=Y*(-Side);
                const FVector C(Pos,170.+Side*(I%2?17.7:18.88),LakeZ+1.17);
                const double W=I%3==1?14.2:12.31;
                const double D=6.72;
                auto Box=[&](FSurface& Batch,double A,double B,double H,double DX,double DY,double DZ)
                {
                    Batch.Box(C+X*A+Face*B+Z*H,{DX,DY,DZ});
                };
                Walk(Path(Pos)-Face*1.72,C+Face*9.41,1.2);
                // Pavilion base set on piers, with a projecting terrace over the water.
                for(double A:{-W-.91,-W*.55,0.,W*.55,W+.91})
                    for(double B:{-7.1,5.,9.1}) Box(Navy,A,B,-.84,.25,.25,.79);
                Box(Pearl,0.,.94,-.154,W+1.42,8.63,.154);
                Box(Navy,0.,0.,.19,W+.19,D+.19,.19);
                for(int32 Floor=0;Floor<2;++Floor)
                {
                    const double Base=Floor*3.49+.31;
                    const double R=W-Floor*1.43;
                    const double H=D-Floor*1.82;
                    Box(Crystal,0.,0.,Base+1.51,R,H,1.51);
                    Box(Navy,0.,0.,Base+3.16,R+1.61,H+1.34,.17);
                    Box(Aluminium,0.,0.,Base+3.38,R+1.68,H+1.47,.054);
                    for(double Sign:{-1.,1.})
                    {
                        for(int32 K=-6;K<=6;++K)
                        {
                            const FVector M=C+X*(R*K/6.)+Face*(Sign*(H+.082))+Z*Base;
                            const FVector U=X*(K%3?.041:.117);
                            (K%3?Aluminium:Pearl).Quad(M-U,M+U,M+U+Z*3.,M-U+Z*3.,Face*Sign);
                        }
                        for(int32 K=-3;K<=3;++K)
                        {
                            const FVector M=C+X*(Sign*(R+.086))+Face*(H*K/3.)+Z*Base;
                            const FVector U=Face*.071;
                            Pearl.Quad(M-U,M+U,M+U+Z*3.,M-U+Z*3.,X*Sign);
                        }
                        Box(Pearl,Sign*R,H+.93,Base+1.49,.103,.103,1.52);
                    }
                    // Offset timber sun screens keep alternating units distinct.
                    for(int32 K=-5;K<=5;++K)
                        Box(I%3==2?Amber:Cherry,K*.354+(I%2?-.57:.57)*R,H+.18,Base+1.54,.058,.13,1.46);
                }
                Box(Crystal,1.7,-.49,7.44,3.49,1.89,.28);
                Box(Pearl,1.7,-.49,7.73,3.75,2.15,.061);
                for(double S:{-1.,1.})
                {
                    // Patio shading, centre poles and small standing tables sit on
                    // the deck, outside the glazed rooms and clear of each door.
                    const double Aisle=S*(W*.72);
                    const FVector Table=C+X*Aisle+Face*8.35;
                    Box(Aluminium,Aisle,8.35,.47,.095,.095,.47);
                    Box(Pearl,Aisle,8.35,.99,.58,.56,.057);
                    Box(Navy,Aisle,8.35,1.8,.047,.047,.93);
                    auto Canopy=[&](int32 K,double R)
                    {
                        const double T=K*UE_DOUBLE_PI/6.;
                        return Table+(X*FMath::Cos(T)+Face*FMath::Sin(T))*R+Z*(2.86-.356*R);
                    };
                    for(int32 K=0;K<12;++K)
                    {
                        FSurface& Canvas=(I%3==1&&K%3==0)?Amber:Pearl;
                        const FVector L=Canopy(K,1.36),R=Canopy(K+1,1.36);
                        Canvas.Quad(L,R,Canopy(K+1,.028),Canopy(K,.028),Z);
                        Aluminium.Quad(L-Z*.036,R-Z*.036,Canopy(K+1,.028)-Z*.036,
                                      Canopy(K,.028)-Z*.036,-Z);
                        (K%2?Canvas:Navy).Quad(L,R,R-Z*.104,L-Z*.104,L-Table-Z*2.4);
                    }
                    const FVector A=C+X*(S*1.4)+Face*9.48,B=A+X*(W*S);
                    Crystal.Quad(A,B,B+Z*.9,A+Z*.9,Face);
                    VenueBrace(Pearl,A+Z*.94,B+Z*.94,.037);
                    for(int32 K=0;K<6;++K)
                    {
                        const FVector P=A+(B-A)*(K/5.);
                        VenueBrace(Navy,P,P+Z*.96,.045);
                    }
                }
            }
        }
    }
}
