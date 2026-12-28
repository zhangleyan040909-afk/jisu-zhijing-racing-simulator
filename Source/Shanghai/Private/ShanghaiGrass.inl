    // Metres, before the canopy uploader converts to centimetres.
    // Rebuild the visible verge triangles locally. A second height-field
    // lookup would miss the diagonal interpolation on the banked bends.
    struct FGrassCell
    {
        struct FStrip
        {
            FVector A,B,C,D;
            FVector Sample(double T,double V) const
            {
                return T<V ? A*(1.-V)+B*(V-T)+C*T : A*(1.-T)+C*V+D*(T-V);
            }
        };
        struct FBand
        {
            FStrip Parts[4];
            double Left[5]{},Right[5]{};
            int32 Count=0;
            void Build(const shsim::Circuit& Circuit,const FStrip& Patch,
                       double ToeA,double ToeB,bool Inside,bool AfterKerb)
            {
                const double HeelA=ToeA/(Patch.B-Patch.A).Size();
                const double HeelB=ToeB/(Patch.C-Patch.D).Size();
                Count=Inside?2:AfterKerb?4:3;
                FVector A=Patch.A,D=Patch.D;
                for(int32 I=1;I<=Count;++I)
                {
                    Left[I]=shsim::sward::fraction(HeelA,I,Inside,AfterKerb);
                    Right[I]=shsim::sward::fraction(HeelB,I,Inside,AfterKerb);
                    FVector B=Patch.Sample(0.,Left[I]),C=Patch.Sample(1.,Right[I]);
                    if(!Inside)
                    {
                        shsim::sward::reproject(Circuit,B);
                        shsim::sward::reproject(Circuit,C);
                    }
                    Parts[I-1]={A,B,C,D};
                    A=B;D=C;
                }
            }
            FVector Sample(double T,double V) const
            {
                double Lo=0.;
                for(int32 I=1;I<=Count;++I)
                {
                    const double Hi=Left[I]+(Right[I]-Left[I])*T;
                    if(V<=Hi || I==Count)
                        return Parts[I-1].Sample(T,std::clamp((V-Lo)/std::max(.000001,Hi-Lo),0.,1.));
                    Lo=Hi;
                }
                return FVector::UpVector*0.;
            }
        };
        FBand Inner,Outer;
        double Start,Step,KerbA,KerbB,Edge;
        bool Clear;
        explicit FGrassCell(const shsim::Circuit& Circuit,int32 I,int32 Side)
        {
            const int32 Block=I-I%3;
            const auto P=Circuit.at(Block),Q=Circuit.at(Block+3.);
            Step=std::abs(std::sin(Q.yaw-P.yaw))>.04?1.:3.;
            Start=Step==3.?Block:I;
            const auto L=Circuit.at(Start),R=Circuit.at(Start+Step);
            KerbA=shsim::surfaceAt(L.station).halfWidth+1.10;
            KerbB=shsim::surfaceAt(R.station).halfWidth+1.10;
            Edge=std::max({KerbA,KerbB,shsim::vergeEdge(I+.5,Side)});
            const bool AfterKerb=shsim::kerbZone(Start+Step*.5,Side)>.06;
            if(AfterKerb)Edge=10.;
            Clear=!shsim::hasRunoff(Start,Side) && !(Side>0 && shsim::pitPavement(Start));
            if(!Clear)return;
            const double ToeA=shsim::sward::toeWidth(Start,Side),ToeB=shsim::sward::toeWidth(Start+Step,Side);
            const auto A=At(L,10.*Side,0.),B=At(R,10.*Side,0.);
            if(!AfterKerb)
                Inner.Build(Circuit,{At(L,KerbA*Side,0.),A,B,At(R,KerbB*Side,0.)},ToeA,ToeB,true,false);
            const double Rim=shsim::sward::active(Start)?19.:13.;
            const auto U=At(P,Rim*Side,0.),V=At(Q,Rim*Side,0.);
            auto End=[&](double S){const double T=(S-Block)/3.;return U*(1.-T)+V*T;};
            Outer.Build(Circuit,{A,End(Start),End(Start+Step),B},ToeA,ToeB,false,AfterKerb);
            OuterWidth=Rim-10.;
        }
        double OuterWidth;
        FVector Sample(double Station,double Distance) const
        {
            const double T=std::clamp((Station-Start)/Step,0.,1.);
            const double Kerb=KerbA+(KerbB-KerbA)*T;
            if(!Inner.Count || Distance>=10. || Kerb>=10.)return Outer.Sample(T,(Distance-10.)/OuterWidth);
            return Inner.Sample(T,std::clamp((Distance-Kerb)/(10.-Kerb),0.,1.));
        }
    };
    static double LawnFocus(double S,int32 Side)
    {
        // Long, soft transitions across two inside kerb complexes.
        const double X=std::clamp((8.-std::abs(S-(Side>0?665.5:934.5)))/5.,0.,1.);
        const double Hairpin=Side>0?std::clamp((6.-std::min(std::abs(S-4696.),std::abs(S-4861.)))/4.,0.,1.):0.;
        return X*X*(3.-2.*X)+.36*Hairpin*Hairpin*(3.-2.*Hairpin);
    }
    static double GrassNoise(double Seed)
    {
        const double V=std::sin(Seed*12.9898+7.21)*43758.5453;
        return V-std::floor(V);
    }

    void Tufts(const shsim::Circuit& Circuit,int32 Begin=0,int32 End=int32(shsim::Circuit::Length)){
        std::optional<FGrassCell> Cached;
        int32 Previous=-1;
        shsim::vergeClusters([&](const shsim::GrassCluster& C){
            const auto P=Circuit.at(C.station);
            const int32 Side=C.offset>0.?1:-1;
            if(shsim::sward::active(C.station,Side))
            {
                const int32 Key=int32(C.station)*2+(Side>0);
                if(Key!=Previous)
                {
                    Cached.emplace(Circuit,int32(C.station),Side);
                    Previous=Key;
                }
                const auto& Ground=*Cached;
                if(!Ground.Clear)return;
                const double D=std::abs(C.offset);
                const double X=D-Ground.Edge;
                if(X<std::abs(C.lateral)+.045)return;
                // Keep the low understorey, but remove the billboard directly
                // behind the nearest rows of individually bent blades.
                const double Focus=LawnFocus(C.station,Side);
                // A discontinuous low layer feathers the outer field. The two
                // ends of each tuft rest on the same terrain as the blades.
                const FVector Sideways(-std::sin(P.yaw),std::cos(P.yaw),0.);
                if(X>.65)for(int32 K=0;K<3;++K)
                {
                    const double Seed=C.station*17.1+Side*22.7+K*2.62;
                    const double V=GrassNoise(Seed);
                    const double Far=Ground.Edge+.81+(K+.99*V)*(1.46+.78*V);
                    const double S=C.station+.26*(GrassNoise(Seed+11.)-.5);
                    const double W=.12+.18*GrassNoise(Seed+13.);
                    const double L=.28*std::sin(Seed);
                    const auto Left=Ground.Sample(S-W,Far-L),Right=Ground.Sample(S+W,Far+L);
                    const auto Rise=(FVector::UpVector+Sideways*(.27*std::sin(Seed*.64)))*
                                    (.032+.046*GrassNoise(Seed+.13));
                    Card((Left+Right)*.5-FVector::UpVector*.004,(Right-Left)*.49,
                         Rise,FVector::UpVector,3,.004,C.tone*.82,C.phase+K,.27,C.warmth-.20);
                }
                if(X<1.15 && Focus>.56)return;
                const auto A=Ground.Sample(C.station-C.along,D-C.lateral*Side);
                const auto B=Ground.Sample(C.station+C.along,D+C.lateral*Side);
                const double Cut=std::clamp((X-.32)/.51,0.,1.);
                const double Height=C.height*(.52+.21*Cut);
                const FVector Tip=(FVector::UpVector+Sideways*(.18*std::sin(C.phase)))*Height;
                Card((A+B)*.5-FVector::UpVector*.004,(B-A)*.48,Tip,FVector::UpVector,3,
                     .093*Height*std::sin(C.phase),C.tone,C.phase,.40,C.warmth);
                return;
            }
            // A flat ribbon on a cambered shoulder floats at one end.
            // Sample its two roots against the actual crossfall and grade.
            const FVector A=At(Circuit.at(C.station-C.along),C.offset-C.lateral,-.006);
            const FVector B=At(Circuit.at(C.station+C.along),C.offset+C.lateral,-.006);
            const FVector Right(-FMath::Sin(P.yaw),FMath::Cos(P.yaw),0.);
            const FVector Tip=(FVector::UpVector+Right*(.21*FMath::Sin(C.phase)))*C.height;
            const FVector Root=(A+B)*.5;
            const FVector Span=(B-A)*(.439+.05*FMath::Cos(C.phase));
            Card(Root,Span,Tip*.97,FVector::UpVector,3,
                 .11*C.height*FMath::Sin(C.phase),C.tone,C.phase,.47,C.warmth);
            // Stagger a second low clump in the verge, varying its axis so it
            // still reads as grass looking along the racing line at speed.
            shsim::GrassCluster Fill;
            if(shsim::vergeFill(C,Fill)){
                const FVector E=At(Circuit.at(Fill.station-Fill.along),Fill.offset-Fill.lateral,-.008);
                const FVector F=At(Circuit.at(Fill.station+Fill.along),Fill.offset+Fill.lateral,-.008);
                Card((E+F)*.5,(F-E)*.48,Tip*.89,FVector::UpVector,3,
                     -.06*C.height,Fill.tone,Fill.phase,.38,Fill.warmth);
            }
        },Begin,End);
    }
    // Individual pointed blades break the tuft outlines at low camera angles.
    void Blade(const FVector& Base,const FVector& Span,const FVector& Tip,
               double Bright,double Phase,double Hue,double Curl=0.,double Detail=0.)
    {
        const int32 First=Points.Num();
        if(Detail>0.)
        {
            const bool Near=Detail>.5;
            const FVector Vertical=FVector::UpVector*Tip.Z;
            const FVector Lean=Tip-Vertical;
            const int32 Levels=Near?3:2;
            for(int32 K=0;K<=Levels;++K)
            {
                const bool End=K==Levels;
                const double U=End?1.:K==0?0.:Near?(K==1?.44:.786):.59;
                const double Flex=U*U*(.82+.18*U);
                const double Width=1.-.78*U*U;
                const FVector Centre=Base+Vertical*(U*(1.16-.16*U))+Lean*Flex+Span*(Curl*U*U);
                const FVector Half=(Span+Lean*(.047*U*Curl))*Width;
                const auto Axis=(FVector::UpVector-Lean*(U*13.)).GetSafeNormal();
                const float T=float(Bright*(.32+.80*U));
                const double Age=std::clamp((Hue-.38)*1.73,0.,1.);
                const float Dry=float(Age*Age*(3.-2.*Age)*U*(.34+.66*U));
                for(int32 J=0;J<(End?1:2);++J)
                {
                    const double Sign=End?0.:J==0?-1.:1.;
                    Points.Add((Centre+Half*Sign)*100.);
                    Normals.Add((Axis+Half*(Sign*43.)).GetSafeNormal());
                    UV.Emplace(.5+.5*Sign,U);
                    Wind.Emplace(Phase,.58*Flex);
                    const float Vein=J==0?T:T*.928f;
                    Tint.Emplace(Vein*(float(.039+.016*Hue)+.129f*Dry),
                                 Vein*(.123f-.021f*Dry),Vein*(float(.021-.004*Hue)+.017f*Dry),1.f);
                }
                if(K>0)
                {
                    const int32 I=First+2*(K-1);
                    Triangles.Append({I,I+2,I+1});
                    if(!End)Triangles.Append({I+1,I+2,I+3});
                }
            }
            return;
        }
        for(int32 J=0;J<3;++J)
        {
            const bool bTip=J==2;
            Points.Add((Base+(bTip?Tip:Span*(J==0?-1.:1.)))*100.);
            Normals.Add((FVector::UpVector+(bTip?Tip*3.:Span*double(J==0?-14:14))).GetSafeNormal());
            UV.Emplace(J==0?0.:J==1?1.:.5,bTip?1.:0.);
            Wind.Emplace(Phase,bTip?.58:0.);
            const float T=float(Bright*(bTip?1.12:.34));
            // Straw-coloured tips occur in groups, not as an even tint
            // over the whole verge. Keep the basal leaf sheath greener.
            const float Dry=bTip?float(FMath::SmoothStep(.48,1.,Hue)):0.f;
            Tint.Emplace(T*(float(.042+.017*Hue)+.111f*Dry),T*(.123f-.019f*Dry),
                         T*(float(.034-.008*Hue)+.009f*Dry),1.f);
        }
        Triangles.Append({First,First+2,First+1});
    }
    // One randomised crown has short, recently mown outer leaves and a
    // fresher centre. Wind phase and yellowing are correlated across crowns.
    void GrassStrip(const shsim::Circuit& Circuit,int32 I,int32 Side)
    {
        const FGrassCell Ground(Circuit,I,Side);
        if(!Ground.Clear)return;
        const auto Frame=Circuit.at(I+.5);
        const FVector Along(std::cos(Frame.yaw),std::sin(Frame.yaw),0.);
        const FVector Right(-Along.Y,Along.X,0.);
        const double Focus=LawnFocus(I+.5,Side);
        const double Patch=.53+.24*std::sin(I*.231+Side)+.18*std::cos(I*.879);
        const double Verge=shsim::kerbZone(I+.5,Side);
        const bool Close=(I>=380 && I<1060) || (I>=4650 && I<4761) || (I>=4827 && I<4875);
        // Reassign one distant group per four metres to the slow hairpin.
        // Keep the inner bank, blade spacing and deterministic cell cuts.
        const int32 Groups=Close?7+int32(3.*Patch+6.*Verge+230.*Focus):
            5+int32(1.9*Patch+Verge)-int32((I+Side)%4==0 && Verge<.08);
        for(int32 K=0;K<Groups;++K)
        {
            const double Seed=I*529.+Side*218.7+K*1.618034;
            const double S=I+.003+.994*(K+GrassNoise(Seed))/Groups;
            const double R=GrassNoise(Seed+.72);
            const double Tail=GrassNoise(Seed+2.14);
            const double Reach=Tail<.13?7.8:Tail<.43?3.85:.95+.92*GrassNoise(Seed+.91);
            const double Offset=.093+Reach*R*(.66+.34*R);
            const double D=Ground.Edge+Offset;
            if(D>18.45)continue;
            const double Edge=.41+.05*std::sin(S*2.17)+.027*std::cos(.49*S);
            const double Cut=std::clamp((Offset-Edge+.078)/.156,0.,1.);
            const double Fray=std::clamp((Offset-.77-.24*std::sin(1.23*S)+.38*Tail)*.72,0.,1.);
            const double Length=(.042+.068*Cut)*(.67+.31*Patch+.42*GrassNoise(Seed+3.41))*
                                (1.-Fray*(.35+.42*GrassNoise(Seed+1.22)));
            const double Hue=.09+.27*std::sin(S*.82+D*2.1)+.16*std::sin(S*3.1)
                             +.25*GrassNoise(Seed+6.);
            const double Phase=2.39*std::sin(1.7*S+D*.87)+.24*GrassNoise(Seed+7.);
            // Adjacent mowing passes lean in opposite directions. Fade
            // the effect beyond the maintained shoulder.
            const double Grain=std::sin(4.83*Offset+.21*std::sin(.24*S));
            const double Flow=.53*std::sin(.29*S)+.45*Grain*(1.-.60*Cut);
            const int32 Leaves=(Close?4:3)+int32((Close?3.:2.7)*GrassNoise(Seed+5.8));
            for(int32 J=0;J<Leaves;++J)
            {
                const double U=double(J)/(Leaves-1),V=GrassNoise(Seed+2.3*J);
                const double A=Seed+J*2.39996323+.38*V;
                const double C=std::cos(A),L=std::sin(A);
                const double Foot=.004+.017*U;
                const auto Root=Ground.Sample(std::clamp(S+Foot*C,I+.001,I+.999),D+Side*Foot*L)-FVector::UpVector*.0027;
                const bool Straw=V>.946 && Cut>.1;
                const bool Soft=V<.155;
                const double H=std::clamp(Length*(1.04-.36*U+.19*V)*(Soft?1.28:1.),.016,.178);
                const FVector Direction=Along*C+Right*L;
                const FVector Width=(Right*C-Along*L)*((Straw?.31:1.)*(.0017+.0025*V+.0006*Cut));
                const auto Tip=(FVector::UpVector+Direction*(Straw?.19:Soft?.72+.64*U:.19+.53*U)+Along*Flow)*H;
                Blade(Root,Width,Tip,.69+.34*Patch+.21*V+.056*Grain,Phase+.19*U,
                      Straw?1.14:Hue+.095*U,(Soft?2.3:1.33)*(V-.5),
                      Focus>.13?1.:(Close || J==0 || (J==1 && Verge>.5))?.4:0.);
            }
        }
    }
    void Grass(const shsim::Circuit& Circuit,int32 Begin=0,int32 End=int32(shsim::Circuit::Length)) {
        for(int32 I=std::max(0,Begin);I<std::min(End,int32(shsim::Circuit::Length));++I)for(int32 Side:{-1,1}){
            if((Side>0 && shsim::pitPavement(I)) || shsim::hasRunoff(I,Side))continue;
            if(shsim::sward::active(I,Side)){GrassStrip(Circuit,I,Side);continue;}
            const auto Frame=Circuit.at(I+.5);
            const FVector Along(FMath::Cos(Frame.yaw),FMath::Sin(Frame.yaw),0.);
            const FVector Right(-Along.Y,Along.X,0.);
            const double Density=.5+.28*FMath::Sin(I*.33+Side)+.19*FMath::Cos(I*.093);
            const int32 Groups=3+int32(Density*4.);
            const bool EndCut=shsim::hasRunoff(I-1,Side) || shsim::hasRunoff(I+1,Side) ||
                (Side>0 && (shsim::pitPavement(I-1) || shsim::pitPavement(I+1)));
            for(int32 K=0; K<Groups; ++K){
                const double T=I*5.093+Side*1.873+K*2.399963;
                const double U=(K+.51+.416*FMath::Sin(1.27*T))/Groups;
                // Keep the swept tips inside the cut at a gravel or pit transition.
                const auto P=Circuit.at(I+(EndCut?.17+.66*U:U));
                const double Inside=shsim::vergeEdge(P.station,Side)+.08;
                const double Band=.5+.5*FMath::Sin(T*.759);
                const double D=Inside+.05+Band*Band*2.7;
                const double Height=(.026+.054*Band)*(.88+.292*Density+.164*FMath::Cos(T));
                const FVector Root=At(P,Side*D,-.009);
                const double Hue=FMath::Cos(T*.737);
                for(int32 J=0;J<3;++J){
                    const double A=T+J*2.09;
                    const FVector Axis=Along*FMath::Cos(A)+Right*FMath::Sin(A);
                    const FVector Span=Along*(-FMath::Sin(A))+Right*FMath::Cos(A);
                    const double Reach=.48+.37*FMath::Sin(T*.322+J);
                    const double Length=Height*(.95+.25*FMath::Cos(T*.83+J*2.47));
                    const FVector Tip=(FVector::UpVector*(1.+.21*FMath::Sin(A))+Axis*Reach)*Length;
                    Blade(Root+Axis*(.009+.01*Band),Span*(.003+.0023*Band),Tip,
                          .79+.16*Density+.126*FMath::Sin(T),3.14*FMath::Sin(T*.44),Hue);
                }
            }
        }
    }
