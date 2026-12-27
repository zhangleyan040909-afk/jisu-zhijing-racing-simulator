// Near spectators must read in profile when the car passes the first rows.
// Three short indexed shells per seated person. No per-person UE components.
namespace ShanghaiSpectators
{
    struct FRing
    {
        FVector Centre;
        double Width;
        double Depth;
        double Slope;
    };

    void Shell(FSurface& Batch,const FVector& Right,const FVector& Look,
               const FRing* Rings,int32 Count,bool bTop,int32 Steps=6)
    {
        const int32 First=Batch.Positions.Num();
        for(int32 J=0;J<Steps;++J)
        {
            const double A=J*2.*UE_DOUBLE_PI/Steps;
            const double X=FMath::Sin(A), Y=FMath::Cos(A);
            for(int32 K=0;K<Count;++K)
            {
                const FRing& Ring=Rings[K];
                const FVector V=Ring.Centre+Right*(X*Ring.Width)+Look*(Y*Ring.Depth);
                const FVector N=Right*(X*Ring.Depth/Ring.Width)+Look*Y+FVector::UpVector*Ring.Slope;
                Batch.Positions.Add(V*100.);
                Batch.Normals.Add(N.GetSafeNormal());
            }
        }
        for(int32 J=0;J<Steps;++J)
        {
            for(int32 K=0;K<Count-1;++K)
            {
                const int32 A=First+J*Count+K, B=First+((J+1)%Steps)*Count+K;
                Batch.Indices.Append({A,B,B+1,A,B+1,A+1});
            }
        }
        if(bTop)
        {
            const int32 A=First+Count-1;
            for(int32 J=1;J<Steps-1;++J)
                Batch.Indices.Append({A,A+J*Count,A+(J+1)*Count});
        }
    }

    // First rows and the pit balcony are visible from a low, oblique camera.
    // Keep the articulated poses in the same material batches as the terraces.
    void Fan(FSurface& Shirt,FSurface& Skin,FSurface& Trousers,FSurface& Trim,FSurface& Shades,
             FVector Root,FVector Waist,FVector Shoulder,FVector Neck,FVector Head,
             FVector Half,FVector Front,int32 Style)
    {
        const FVector Right=Half.GetSafeNormal(), Z=FVector::UpVector;
        const bool bStands=(Waist-Root).Z>.2;
        const bool bPhone=Style%7==4 || Style%11==6;
        const bool bCheer=!bPhone && (Style%4==3 || bStands);
        const bool bClap=!bPhone && !bCheer && (Style%5==2 || Style%5==4);
        auto Limb=[&](FSurface& Fabric,FVector A,FVector B,double R0,double R1) {
            const FVector Axis=(B-A).GetSafeNormal();
            const FVector U=FVector::CrossProduct(Axis,FMath::Abs(Axis.Z)>.81?Front:Z).GetSafeNormal();
            const FVector V=FVector::CrossProduct(Axis,U);
            const int32 Base=Fabric.Positions.Num();
            const double Taper=(R0-R1)/(B-A).Size();
            for(int32 J=0;J<6;++J){
                const double T=J*UE_DOUBLE_PI/3.;
                const FVector Radial=U*FMath::Cos(T)+V*FMath::Sin(T);
                const FVector Normal=(Radial+Axis*Taper).GetSafeNormal();
                Fabric.Positions.Add((A+Radial*R0)*100.);
                Fabric.Positions.Add((B+Radial*R1)*100.);
                Fabric.Normals.Add(Normal);
                Fabric.Normals.Add(Normal);
                const int32 I=Base+J*2,K=Base+((J+1)%6)*2;
                Fabric.Indices.Append({I,I+1,K+1,I,K+1,K});
            }
        };
        const double Angle=(Style%13-6)*.135;
        const FVector Look=Front*FMath::Cos(Angle)+Right*FMath::Sin(Angle);
        const FVector Lateral=Right*FMath::Cos(Angle)-Front*FMath::Sin(Angle);
        const FVector Jaw=Neck-Front*.063+Look*.022;
        const FVector Brow=Jaw+(Head-Neck)*.81;
        const FVector Nose=Brow-Z*.052+Look*.106;
        const FVector Chin=Jaw+Look*.083;
        const FVector Bridge=Nose+Look*.021;
        // Angle the lenses at the temples. Some guests have uncovered eyes.
        for(double S:{-1.,1.}){
            const FVector Side=Lateral*S;
            const FVector Inner=Brow+Look*.12-Z*.019;
            const FVector Outer=Brow+Look*.054+Side*.093-Z*.019;
            FSurface& Lens=Style%4==0?Shades:Trousers;
            const FVector Temple=Outer-Side*.005;
            const FVector Ear=Brow+Side*.089-Look*.008-Z*.027;
            if(Style%3!=1) {
                Lens.Quad(Inner,Outer,Outer-Z*.037,Inner-Z*.043,Look+Side*.3);
                Lens.Quad(Temple,Temple-Z*.014,Ear-Z*.012,Ear,Side);
            } else {
                const FVector Eye=Brow+Look*.101+Side*.034-Z*.042;
                const FVector Across=Side*.012-Look*.005;
                Trousers.Quad(Eye-Across,Eye+Across,Eye+Across-Z*.004,Eye-Across-Z*.005,Look);
                const FVector Ridge=Eye+Z*.016;
                Trousers.Quad(Ridge-Across*1.3,Ridge+Across*1.55-Z*.003,
                    Ridge+Across*1.4-Z*.009,Ridge-Across*1.3-Z*.006,Look);
            }
            Skin.Quad(Ear+Look*.013,Ear-Look*.014,Ear-Look*.014-Z*.052,Ear+Look*.018-Z*.049,Side);
            Skin.Quad(Bridge,Bridge-Z*.017,Chin+Side*.024,Nose+Side*.016,Look+Side*.5);
            const FVector Arm=Half*S;
            const FVector Joint=Shoulder+Arm*.87-Front*.065;
            FVector Elbow=Joint+Arm*.21+Front*.109-Z*.238;
            FVector Wrist=Waist+Arm*.61+Front*.211+Z*.13;
            FVector Palm=Wrist-Arm*.30+Front*.055;
            if(bPhone || bClap){
                Elbow=Elbow+Front*.081+Z*.062;
                const FVector Aim=Neck+Front*.295+Z*(bPhone?.123:-.091);
                Wrist=Aim+Arm*(bPhone?.52:.34)-Z*.053;
                Palm=Aim+Arm*(bPhone?.36:.12)+Z*.024;
            }else if(bCheer){
                Elbow=Joint+Arm*.24+Front*.134+Z*(S>0.?.203:.168);
                Wrist=Elbow-Arm*.15+Front*.055+Z*(.205+.012*(Style%5));
                Palm=Wrist+Z*.085+Arm*.051;
            }
            const FVector Cuff=Joint*.3+Elbow*.7;
            const FVector Forearm=Elbow*.71+Wrist*.29;
            Limb(Shirt,Joint,Cuff,.079,.068);
            Limb(Style%3==0?Shirt:Skin,Cuff,Elbow,.061,.051);
            Limb(Style%3==0?Shirt:Skin,Elbow,Forearm,.052,.055);
            Limb(Style%3==0?Shirt:Skin,Forearm,Wrist,.055,.032);
            Limb(Skin,Wrist,Palm,.032,.038);
            const FVector Thumb=Wrist*.36+Palm*.64-Side*.022+Front*.021;
            Limb(Skin,Thumb,Thumb+Front*.031-Side*.014+Z*.02,.018,.011);
            if(Style%3==1 && S<0.)Limb(Trim,Wrist*.83+Elbow*.17,Wrist*.94+Elbow*.06,.041,.037);
            const FVector PalmSide=Right*.033;
            Skin.Quad(Palm-PalmSide-Z*.019,Palm+PalmSide-Z*.019,Palm+PalmSide+Z*.029,Palm-PalmSide+Z*.029,Front);
            const FVector Knee=Root+Arm*.66+Front*(bStands?.029:.293)+Z*(bStands?.026:.032);
            const FVector Foot=Knee+Front*.031-Z*.402;
            Limb(Trousers,Waist+Arm*.57-Front*.033,Knee,.094,.074);
            Limb(Trousers,Knee,Foot,.074,.049);
            const FVector Toe=Foot+Front*.136;
            Trim.Quad(Foot-Right*.065,Foot+Right*.065,Toe+Right*.057-Z*.045,Toe-Right*.057-Z*.045,Z);
            Trim.Quad(Toe-Right*.057,Toe+Right*.057,Toe+Right*.057-Z*.057,Toe-Right*.057-Z*.057,Front);
        }
        const FVector Lip=Jaw+Look*.101+Z*.029;
        Trousers.Quad(Lip-Lateral*.026,Lip+Lateral*.026,Lip+Lateral*.017-Z*.005,Lip-Lateral*.017-Z*.005,Look);
        if(bPhone){
            const FVector C=Neck+Front*.312+Z*.123,R=Right*.081,H=Z*.043;
            Trousers.Quad(C-R-H,C+R-H,C+R+H,C-R+H,Front);
            const FVector O=C+Front*.004+R*.74+H*.4;
            Shades.Quad(O-R*.14-H*.23,O+R*.14-H*.23,O+R*.14+H*.23,O-R*.14+H*.23,Front);
        }
        // Contrast collar, zipper tape and woven wrist-height credential.
        const FVector A=Neck+Front*.057-Z*.083,B=Waist+Front*.047+Z*.117;
        for(double S:{-1.,1.}){
            const FVector C=Neck+Right*(S*.099)+Front*.032-Z*.026;
            Trim.Quad(C,C-Z*.022,A-Z*.022,A,Front);
        }
        if(Style%3!=0){
            Trim.Quad(A-Right*.006,A+Right*.006,B+Right*.006,B-Right*.006,Front);
            const FVector Badge=B+Z*.018+Front*.009;
            Shades.Quad(Badge-Right*.031,Badge+Right*.031,Badge+Right*.031-Z*.084,Badge-Right*.031-Z*.084,Front);
        }
    }

    void Person(FSurface& Shirt,FSurface& Face,FSurface& Cap,
                FVector Waist,FVector Shoulder,FVector Neck,FVector Head,
                FVector Span,FVector Front,int32 Style,bool bPortrait=false)
    {
        const FVector Z=FVector::UpVector;
        const FVector Right=Span.GetSafeNormal();
        const double Width=Span.Size();
        const FRing Sweater[]={
            {Waist-Front*.085,Width*.84,.102,0.},
            {Shoulder-Front*.085,Width*1.12,.127,.14},
            {Neck-Front*.072,Width*.59,.102,.8}
        };
        if(bPortrait)
        {
            const FRing Folds[]={{Waist-Front*.085,Width*.84,.115,-.12},
                {Waist-Front*.084+Z*.073,Width*.90,.12,.1},
                {Waist*.58+Shoulder*.42-Front*.078,Width*.85,.103,-.095},
                {Shoulder-Front*.079-Z*.057,Width*1.04,.136,.016},
                {Shoulder-Front*.081+Z*.008,Width*1.075,.117,.36},
                {Neck-Front*.069-Z*.015,Width*.51,.09,.92}};
            Shell(Shirt,Right,Front,Folds,6,true,12);
        }
        else Shell(Shirt,Right,Front,Sweater,3,false);

        // Keep the neck attached, turning the head to follow passing cars.
        const double Angle=(Style%13-6)*.135;
        const FVector Look=Front*FMath::Cos(Angle)+Right*FMath::Sin(Angle);
        const FVector Side=Right*FMath::Cos(Angle)-Front*FMath::Sin(Angle);
        const FVector Jaw=Neck-Front*.063+Look*.022;
        const FVector Brow=Jaw+(Head-Neck)*.81;
        if(bPortrait)
        {
            const FRing SkullRings[]={
                {Neck-Front*.063-Z*.061,.058,.059,-.06},
                {Jaw-Look*.019+Z*.013,.056,.061,-.28},
                {Jaw+Look*.024-Z*.004,.048,.064,-.62},
                {Jaw+Look*.006+Z*.042,.078,.093,-.22},
                {Brow-Z*.064,.087,.104,-.04},
                {Brow-Z*.028,.088,.103,.05},
                {Brow+Z*.015,.089,.101,.11},
                {Brow+Z*.045,.078,.089,.55}};
            // The chin overhangs the throat. Isolate the two contours so
            // that the downward-facing chin has a closed silhouette.
            Shell(Face,Side,Look,SkullRings,2,false,12);
            Shell(Face,Side,Look,SkullRings+2,6,true,12);
            const bool Hair=Style%5<2;
            const double Lift=Hair?.003:.012;
            const FRing CapRings[]={{Brow-Look*.005-Z*.006,.096,.112,-.09},
                {Brow-Look*.006+Z*(Lift+.026),.095,.109,.23},
                {Brow-Look*.01+Z*(Lift+.066),.074,.088,.81},
                {Brow-Look*.013+Z*(Lift+.084),.035,.048,1.7}};
            Shell(Cap,Side,Look,CapRings,4,true,12);
            for(double S:{-1.,1.}){
                const FVector Outer=Side*S;
                const FVector Hairline=Brow+Outer*.09+Look*.034;
                const FVector Back=Brow-Look*.096+Outer*.049;
                Cap.Quad(Hairline,Back,Back-Z*(Hair && Style%2?.246:.098),
                    Hairline-Look*.016-Z*(Hair?.099:.045),Outer);
                if(!Hair){
                    const FVector Edge=Brow+Look*.108+Z*.013;
                    const FVector Tip=Brow+Look*.177-Z*.009;
                    Cap.Quad(Edge,Edge+Outer*.079-Look*.046,
                        Tip+Outer*.076-Look*.026-Z*.017,Tip,Z);
                    Cap.Quad(Tip,Tip+Outer*.076-Look*.026-Z*.017,
                        Tip+Outer*.076-Look*.026-Z*.023,Tip-Z*.006,Look);
                }
            }
            return;
        }
        const FRing Skull[]={{Jaw-Z*.01,.076,.078,-.17},{Brow,.101,.113,.08}};
        Shell(Face,Side,Look,Skull,2,false);
        const FRing Crown[]={{Brow,.105,.116,.08},{Brow+Z*.088,.072,.076,1.23}};
        Shell(Cap,Side,Look,Crown,2,true);
        if(Style%5!=0)
        {
            const FVector Brim=Brow+Look*.091+Z*.012;
            const FVector Tip=Brim+Look*.088-Z*.017;
            Cap.Quad(Brim-Side*.086,Brim+Side*.086,Tip+Side*.07,Tip-Side*.07,Z);
        }
    }
}
