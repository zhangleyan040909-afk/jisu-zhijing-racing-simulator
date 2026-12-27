// Included in ShanghaiSpectators. A single fitted torso drives the seams,
// ribbed neckline, shoulder insets and lanyard. No separate scene objects.
void Jersey(FSurface& Shirt,FSurface& Tape,FSurface& Label,FSurface& Skin,
            FVector Waist,FVector Neck,FVector Half,FVector Front,int32 Style)
{
    const FVector Side=Half.GetSafeNormal(),Z=FVector::UpVector;
    const double Breadth=Half.Size();
    const FVector Base=Waist-Front*.076,Top=Neck-Front*.066;
    const double Phase=Style*.349;
    const bool Polo=Style%4==0 || Style%4==2;
    const bool Pass=Style%4==2 || Style%7==1;
    struct FCourse {double T,W,D,Fold;};
    const FCourse Courses[]={
        {-.037,.82,.113,.003},{.018,.92,.125,.005},{.057,.88,.119,.006},
        {.102,.901,.123,.008},{.167,.845,.114,.008},{.236,.884,.123,.009},
        {.299,.843,.11,.006},{.408,.849,.115,.004},{.57,.923,.128,.006},
        {.704,.996,.141,.005},{.79,1.043,.138,.003},{.861,1.003,.125,.003},
        {.913,.829,.108,.002},{.95,.554,.092,.001},{.971,.357,.071,0.}};
    constexpr int32 Steps=24;
    auto At=[&](int32 I,int32 J,double Lift=0.){
        const FCourse& R=Courses[J];
        const double A=I*2.*UE_DOUBLE_PI/Steps;
        const double C=FMath::Cos(A),S=FMath::Sin(A);
        const double Fold=R.Fold*(.68*FMath::Sin(5.*A+Phase+1.7*R.T)
            +.45*FMath::Cos(8.*A-Phase+10.*R.T));
        const double Bias=.87*FMath::Sin(3.*A+Phase)+.56*FMath::Cos(2.*A+5.*R.T);
        // The neckline dips toward the sternum. Lower rings bunch over
        // the hips while upper ones follow the clavicles and chest.
        const double Dip=(J==14?.029:J==13?.02:J==12?.009:0.)*(1.+C)*.5;
        const double Drop=J>10?.012*S*S:0.;
        return Base+(Top-Base)*R.T+Side*(S*(Breadth*R.W+Fold+Lift))
            +Front*(C*(R.D+Fold+Lift))+Z*(R.Fold*1.75*Bias-Dip-Drop+Lift*(J>11?.81:0.));
    };
    const int32 First=Shirt.Positions.Num();
    for(int32 I=0;I<Steps;++I)for(int32 J=0;J<15;++J){
        const FVector V=At(I,J==14?14:J+1)-At(I,J==0?0:J-1);
        const FVector U=At(I+1,J)-At(I-1,J);
        Shirt.Positions.Add(At(I,J)*100.);
        Shirt.Normals.Add((FVector::CrossProduct(V,U)*1000.).GetSafeNormal());
        const int32 A=First+I*15+J,B=First+((I+1)%Steps)*15+J;
        if(J<14)Shirt.Indices.Append({A,B,B+1,A,B+1,A+1});
    }
    for(int32 I=0;I<Steps;++I){
        const FVector N=Side*FMath::Sin(I*2.*UE_DOUBLE_PI/Steps)+Front*FMath::Cos(I*2.*UE_DOUBLE_PI/Steps);
        auto Collar=[&](int32 K){
            const double A=K*2.*UE_DOUBLE_PI/Steps;
            return Top+Side*(.063*FMath::Sin(A))+Front*(.064*FMath::Cos(A))
                -Z*(.011+(Polo?.007:.014)*(1.+FMath::Cos(A)));
        };
        const FVector A=At(I,14),B=At(I+1,14),C=Collar(I+1),D=Collar(I);
        (Style%4==1?Shirt:Tape).Quad(A,B,C,D,N+Z);
        Skin.Quad(D,C,Top+(C-Top)*.68-Z*.015,Top+(D-Top)*.68-Z*.015,Z);
    }
    auto Mix=[](FVector A,FVector B,double T){return A+(B-A)*T;};
    for(int32 S:{-1,1}){
        const FVector Out=Side*double(S);
        if(Polo){
            const FVector A=At(S,14,.004),B=At(S*6,14,.004);
            const FVector Tip=At(S*2,11,.012),Fold=At(S*4,13,.006);
            Shirt.Quad(A,B,Fold,Tip,Front+Z);
            Tape.Quad(A,Tip,Mix(Tip,Fold,.09)+Z*.001,Mix(A,B,.048)+Z*.001,Front+Z);
        }
        // Contrasting yoke seam, then the shoulder and side panel.
        for(int32 J=7;J<13;++J){
            auto Stitch=[&](int32 K,double T){
                return Mix(At(S*3,K,.002),At(S*4,K,.002),T);
            };
            const double Width=Style%3==0?.56:.16;
            (Style%3==1?Shirt:Tape).Quad(Stitch(J,.19),Stitch(J,.19+Width),
                Stitch(J+1,.19+Width),Stitch(J+1,.19),Out+Front);
        }
        if(Pass){
            auto Cord=[&](int32 J,double T){
                const double Shift=J<8?.06:J==8?.12:J==9?.39:J==10?.68:J==11?.86:1.;
                return Mix(At(0,J,.007),At(S*2,J,.007),Shift+T);
            };
            for(int32 J=7;J<13;++J)
                Label.Quad(Cord(J,-.06),Cord(J,.07),Cord(J+1,.07),Cord(J+1,-.06),Front+Z);
        }
    }
    if(Pass){
        const FVector C=At(0,7,.015);
        auto Badge=[&](double X,double Y){return C+Side*X-Z*Y+Front*(Y*.114);};
        Label.Quad(Badge(-.032,0),Badge(.032,0),Badge(.032,.086),Badge(-.032,.086),Front);
        const FVector G=Front*.001;
        Tape.Quad(Badge(-.028,.016)+G,Badge(.028,.016)+G,Badge(.028,.078)+G,Badge(-.028,.078)+G,Front);
        Label.Quad(Badge(-.024,.028)+G*2.,Badge(-.004,.028)+G*2.,
            Badge(-.004,.052)+G*2.,Badge(-.024,.052)+G*2.,Front);
    }
    // Three stitched chevrons conform to the upper chest.
    for(int32 I=0;I<3;++I){
        const FVector A=At(-2,10,.004),B=At(-1,10,.004);
        const FVector P=Mix(A,B,.11+.28*I),Q=Mix(A,B,.26+.28*I);
        const FVector Rise=Z*(.009+.004*I)+Side*.009-Front*.004;
        Tape.Quad(P,Q,Q+Rise,P+Rise,Front);
    }
}

// Knee fabric follows the bent leg. Slimmer folds at the ankle sit over
// a separate shoe upper and rubber sole instead of two floating cards.
void TrousersLeg(FSurface& Fabric,FSurface& Trim,FVector Hip,FVector Knee,
                 FVector Foot,FVector Right,FVector Front)
{
    const FVector Z=FVector::UpVector;
    const FVector Thigh=(Knee-Hip).GetSafeNormal(),Shin=(Foot-Knee).GetSafeNormal();
    const FVector Pin=FVector::CrossProduct(Thigh,Shin).GetSafeNormal();
    const double Angle=Thigh.X*Shin.X+Thigh.Y*Shin.Y+Thigh.Z*Shin.Z;
    const double Inset=.101*FVector::CrossProduct(Thigh,Shin).Size()/(1.+Angle);
    const FVector A=Knee-Thigh*Inset,B=Knee+Shin*Inset;
    const FVector Pivot=A-FVector::CrossProduct(Thigh,Pin)*.101;
    const FVector Bend=(Thigh+Shin).GetSafeNormal();
    struct FSection {FVector P,Axis; double Width,Depth;};
    const FSection Loop[]={{Hip-Thigh*.046,Thigh,.092,.091},
        {Hip*.72+A*.28,Thigh,.102,.09},{A,Thigh,.084,.074},
        {Pivot+FVector::CrossProduct(Bend,Pin)*.101,Bend,.077,.073},
        {B,Shin,.075,.069},{B*.72+Foot*.28,Shin,.074,.077},
        {B*.25+Foot*.75,Shin,.052,.061},{Foot-Shin*.039,Shin,.055,.055},
        {Foot,Shin,.046,.045}};
    const int32 First=Fabric.Positions.Num();
    for(int32 I=0;I<8;++I){
        const double X=FMath::Cos(I*2.*UE_DOUBLE_PI/8.),Y=FMath::Sin(I*2.*UE_DOUBLE_PI/8.);
        for(int32 J=0;J<9;++J){
            const auto& L=Loop[J];
            const FVector V=FVector::CrossProduct(L.Axis,Pin);
            Fabric.Positions.Add((L.P+Pin*(X*L.Width)+V*(Y*L.Depth))*100.);
            Fabric.Normals.Add((Pin*(X*L.Depth)+V*(Y*L.Width)).GetSafeNormal());
            const int32 U=First+9*I+J,W=First+9*((I+1)%8)+J;
            if(J<8)Fabric.Indices.Append({U,U+1,W+1,U,W+1,W});
        }
    }
    const FVector Heel=Foot+Front*.048;
    const FRing Sole[]={{Heel-Z*.054,.061,.118,-.3},{Heel-Z*.036,.065,.123,.06}};
    const FRing Shoe[]={{Heel-Z*.036,.065,.123,.06},{Foot+Front*.037-Z*.008,.059,.111,.5},
        {Foot+Z*.026,.049,.061,1.2}};
    Shell(Trim,Right,Front,Sole,2,false,6);
    Shell(Fabric,Right,Front,Shoe,3,true,6);
}
