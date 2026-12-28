// Bank tree close-up. Reuse the bark batch, the 3 x 3 leaf surface and
// the wind channels of the promenade, with a different branching habit.
template<class Ground,class Wood>
void BankTree(const FVector& Base,double Height,double Radius,double P,const Ground& Soil,Wood Stem){
    const FVector Up=FVector::UpVector;
    auto Direction=[](double A){return FVector(FMath::Cos(A),FMath::Sin(A),0.);};
    const FVector Lean=Direction(P+.63)*(.13*Radius*FMath::Sin(P*1.37));
    auto Point=[&](shsim::TreeJoint V){
        return Base+FVector(V.x,V.y,V.z)+Lean*(V.z/Height);
    };
    const double Stub=.039*Radius+.029;
    // Narrow trees keep the tall leader; soften the horizontal silhouette
    // of their outermost whorls without increasing the number of sprays.
    const double Slender=1.-FMath::SmoothStep(.17,.30,Radius/Height);
    const double Spread=1.04+.21*Slender+.042*FMath::Sin(P*.81);
    FVector Prior=Base-Up*.39;
    double Thick=Stub*1.86;
    for(double Level:{.071,.279,.494,.744}){
        const FVector End=Point(shsim::leader(Height,Radius,P,Level));
        const double R=Stub*(1.13-1.25*Level);
        Stem(Prior,End,Thick,R,P,Level<.3?10:7);
        Prior=End;Thick=R;
    }
    for(int32 J=0;J<5;++J){
        const double A=P+J*1.25664+.11*FMath::Cos(P+J);
        FVector Toe=Base+Direction(A)*(Stub*(3.2+.61*FMath::Sin(A*1.73)));
        Toe.Z=Soil.Height(Toe.X,Toe.Y)-.057;
        if(FMath::Abs(Toe.Z-Base.Z)>.85)continue;
        const FVector Heel=Base+Up*(.49+.15*FMath::Sin(A));
        const FVector Flare=Heel+(Toe-Heel)*.46-Up*.092;
        Stem(Heel,Flare,Stub*.74,Stub*.54,A,5);
        Stem(Flare,Toe,Stub*.57,Stub*.17,A+.38,4);
    }
    // Older broken shoots remain on the shaded section of the trunk.
    // Small triangular tapers keep these in the same draw as the forks.
    for(int32 J=0;J<2;++J){
        const double A=P+J*2.18+.43;
        const FVector Neck=Point(shsim::leader(Height,Radius,P,.213+.137*J));
        const FVector Scar=Neck+Direction(A)*(.23*Radius)+Up*(.053*Height);
        const FVector Snap=Scar+Direction(A-.54)*(.20*Radius)-Up*(.036*Height);
        Stem(Neck,Scar,Stub*.32,Stub*.169,A,4);
        Stem(Scar,Snap,Stub*.18,Stub*.048,A,3);
        const FVector Bud=Scar+Direction(A+.58)*(.135*Radius)+Up*.23;
        Stem(Scar,Bud,Stub*.116,Stub*.016,A+.4,3);
        // Epicormic shoots at the living spur. Leave the snapped tip bare.
        for(int32 K=0;K<3;++K){
            const FVector Ray=Direction(A-.67+K*1.14);
            const FVector Lateral(-Ray.Y,Ray.X,0.);
            const FVector Tip=(Ray*(.25+.07*K)+Up*(K==0?-.126:.167+.16*FMath::Sin(A)))*Radius;
            Card(Bud-Tip*.044,Lateral*(.195*Radius),Tip,Ray*.44+Up*.82,K%2,
                 Radius*.104*FMath::Cos(A+K),.39+.036*K,A+.31*K,1.27,.31);
        }
    }
    const double Hue=.36+.27*FMath::Sin(P*.67);
    const double Openness=FMath::Cos(1.53*P);
    const bool Fan=shsim::crownShape(Height,Radius,P)==shsim::CrownShape::Fan;
    const double G=std::fmod(.67*P,6.28318530718);
    shsim::avenueForks(Height,Radius,P,[&](const shsim::ArborFork& B){
        const FVector Joint=Point(B.elbow);
        const double Layer=B.stem.z/Height;
        Stem(Point(B.stem),Joint,Stub*.62,Stub*.353,B.direction,5);
        for(int32 K=0;K<2;++K){
            const double A=B.direction+(K?.59:-.16);
            const FVector Out=Direction(A),Side(-Out.Y,Out.X,0.);
            const FVector End=Point(K?B.inside:B.outside);
            const FVector Knee=Joint+(End-Joint)*.53+Side*(.069*Radius*(K?1.:-1.));
            const FVector Spur=Knee+Side*(Radius*(K?.24:-.22))+Out*(.15*Radius)
                              +Up*(.10*Radius*FMath::Sin(1.71*A));
            Stem(Joint,Knee,Stub*.37,Stub*.23,A,4);
            Stem(Knee,End,Stub*.245,Stub*.072,A+.43,3);
            Stem(Knee,Spur,Stub*.18,Stub*.037,A-.48,3);
            // Lateral fans with a drooping rim. Set reach and rise from
            // crown radius so even the slender trunks do not grow tall
            // vertical planes. Inner fans fill the gaps between tiers.
            const FVector Shell=(End-Base-Up*(.52*Height)).GetSafeNormal();
            // Short diagonal shoots close the gap at the upper fork viewed
            // edge-on, without recreating the former vertical fans.
            const FVector Shoot=Direction(A+.22*FMath::Sin(2.47*A));
            const FVector Bud=Shoot*(.368*Spread*Radius)+Up*(Radius*(.261+.14*K+.059*FMath::Sin(A)));
            Card(End-Bud*.044,FVector(-Shoot.Y,Shoot.X,0.)*(.318*Spread*Radius),Bud,
                 Up*.74+Shell*.44+Shoot*.17,1-B.tile,.079*Radius*FMath::Sin(A),
                 .433+.241*Layer,G+.19*K,1.8,Hue+.11);
            for(int32 J=0;J<3;++J){
                const double T=A+(J==0?-.74:J==1?.81:2.79)+.31*FMath::Sin(A*1.78+J);
                const FVector Dir=Direction(T),Across(-Dir.Y,Dir.X,0.);
                const double Sun=.5+.5*FMath::Sin(1.33*T+.81*P);
                const double Reach=Spread*Radius*((J==2?.456:.537)+.075*Openness+.082*Sun);
                const double Lift=(J==1?-.337:.103)+.16*K+.42*(Layer-.28)
                    +.196*FMath::Cos(2.23*T)+(Fan?-.102:.082*Slender);
                const double Rise=FMath::Clamp(Radius*Lift,-1.18*Reach,1.18*Reach);
                const double Span=Spread*Radius*(.371+.093*FMath::Sin(1.87*T)+.043*Openness);
                const FVector Arc=Dir*Reach+Up*Rise;
                const FVector Roll=Across+Up*(.46*FMath::Sin(T*1.61)+.11*(K?1.:-1.));
                const FVector N=Shell*.64+Up*(.58+.16*Layer)+Dir*.24;
                // Occlusion follows the inner spur and the undersides of
                // lower tiers. Keep the rim brighter without a white top.
                const double Shade=J==2?.745:J==1?.893:1.;
                const double Tone=(.426+.316*Layer+.073*Sun+.046*K)*Shade;
                const int32 Tile=J==1 && Sun<.3?2:B.tile;
                LeafSpray(J==2?Spur:End,Roll*Span,Arc,N,Tile,Tone,
                          G+.18*FMath::Sin(T)+K*.21,1.42+1.43*Sun,Hue+.19*Sun);
            }
        }
    });
    // A few low colonies leave clear ground between trunks. Sample both
    // sides of the root line and the far end of each fallen spray on the bank.
    for(int32 J=0;J<30;++J){
        const bool Fallen=J>=18;
        const double T=P+J*2.399963;
        const double A=Fallen?T:P+(J/6)*2.17+.18*FMath::Sin(T*1.25);
        const double Distance=Fallen?.29+.22*FMath::Cos(T*1.68):.60+.084*FMath::Cos(T*.67);
        const FVector Out=Direction(T);
        FVector Root=Base+Direction(A)*(Radius*Distance);
        const double W=Fallen?.23+.073*FMath::Cos(T):.47+.14*FMath::Sin(T*1.83);
        FVector Side(-Out.Y*W,Out.X*W,0.);
        const FVector Left=Root-Side*.55,Right=Root+Side*.55;
        const double L=Soil.Height(Left.X,Left.Y),R=Soil.Height(Right.X,Right.Y);
        if(FMath::Abs(L-R)>.56 || FMath::Abs(.5*(L+R)-Base.Z)>1.52)continue;
        Root.Z=.5*(L+R)+(Fallen?.016:-.075);
        Side.Z=(R-L)/1.1;
        FVector Growth=Out*(W*(Fallen?1.36:1.22));
        double Bend=-.45*Side.Z;
        if(Fallen){
            const FVector Far=Root+Growth;
            const double Low=Soil.Height(Far.X-Side.X,Far.Y-Side.Y);
            const double High=Soil.Height(Far.X+Side.X,Far.Y+Side.Y);
            Growth.Z=.5*(Low+High)+.019-Root.Z;
            Bend=.5*(High-Low)-Side.Z;
            if(FMath::Abs(Growth.Z)>.32 || FMath::Abs(Low-High)>.32)continue;
            // The bank can fold away between perfectly grounded corners.
            // Sample both triangles as drawn (the diagonal runs from the
            // left root to the right tip), not a bilinear approximation.
            auto Supported=[&](){
                // The shared diagonal can cut through the crest even
                // where the centreline and both edges clear it.
                const FVector Start=Root-Side*.55;
                const FVector Diagonal=Growth+Side*1.55+Up*Bend;
                for(double F:{.2,.4,.6,.8}){
                    const FVector V=Start+Diagonal*F;
                    if(FMath::Abs(V.Z-Soil.Height(V.X,V.Y))>.04)return false;
                }
                for(double F:{0.,.5,1.,.25,.75}){
                    for(double U:{0.,-.8,.8,-1.,1.}){
                        if((F==0. || F==1.) && FMath::Abs(U)==1.)continue;
                        const double Q=U*(.55+.45*F);
                        const double Twist=(std::min)(F,Q+.55*(1.-F));
                        const FVector V=Root+Growth*F+Side*Q+Up*(Bend*Twist);
                        if(FMath::Abs(V.Z-Soil.Height(V.X,V.Y))>.04)return false;
                    }
                }
                return true;
            };
            if(!Supported())continue;
        }else{
            // The bottom seam of a shrub must remain in the bank even
            // where the centre of the strip dips below its endpoints.
            if(Root.Z>Soil.Height(Root.X,Root.Y)-.012)continue;
            bool Planted=true;
            for(double U:{-.44,-.33,-.22,-.11,.11,.22,.33,.44}){
                const FVector V=Root+Side*U;
                if(V.Z>Soil.Height(V.X,V.Y)-.012){Planted=false;break;}
            }
            if(!Planted)continue;
            Growth.Z=.68+.24*FMath::Sin(2.19*A)+.19*FMath::Cos(T*1.37);
        }
        const double Tone=Fallen?.33:.423+.102*FMath::Sin(P+J*.97);
        Card(Root,Side,Growth,Up+Out*(Fallen?.04:.48),J%2,Bend,Tone,
             G+.31*J,Fallen?.01:.64,Fallen?2.49:1.24+.56*FMath::Sin(A));
    }
}
