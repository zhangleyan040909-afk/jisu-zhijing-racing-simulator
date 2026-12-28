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

#include "ShanghaiPortrait.inl"
#include "ShanghaiSupporterClothes.inl"
#include "ShanghaiAudience.inl"

    // First rows and the pit balcony are visible from a low, oblique camera.
    // Keep the articulated poses in the same material batches as the terraces.
    void Fan(FSurface& Shirt,FSurface& Skin,FSurface& Trousers,FSurface& Trim,FSurface& Shades,
             FVector Root,FVector Waist,FVector Shoulder,FVector Neck,FVector Head,
             FVector Half,FVector Front,int32 Style,bool bClose=false,bool bStaff=false)
    {
        const FVector Right=Half.GetSafeNormal(), Z=FVector::UpVector;
        const bool bStands=(Waist-Root).Z>.2;
        const bool bPhone=Style%7==4 || Style%11==6 || (bClose && Style%11==0);
        const bool bCheer=!bPhone && !bStaff && (Style%4==3 || bStands);
        const double PhoneHeight=bClose?.026+.024*(Style%5):.123;
        const bool bClap=!bPhone && !bCheer && !bStaff && (Style%5==2 || Style%5==4);
        auto Limb=[&](FSurface& Fabric,FVector A,FVector B,double R0,double R1,FVector Start=FVector(0,0,0),
                      FVector End=FVector(0,0,0),FVector Hinge=FVector(0,0,0),int32 Seam=-1) {
            const FVector Axis=(B-A).GetSafeNormal();
            // A paired joint shares its actual hexagonal contour. Formerly
            // each segment used a different plane, leaving wedge-shaped holes.
            if(Start.Size()<.5)Start=Axis;
            if(End.Size()<.5)End=Axis;
            const FVector U=Hinge.Size()>.5?Hinge:
                FVector::CrossProduct(Axis,FMath::Abs(Axis.Z)>.81?Front:Z).GetSafeNormal();
            const FVector V0=FVector::CrossProduct(Start,U),V1=FVector::CrossProduct(End,U);
            // Continuous elbows and knees can share all six ring vertices.
            // Duplicate the boundary only when the material changes.
            const int32 Base=Seam<0?Fabric.Positions.Num():Seam;
            const int32 Tip=Fabric.Positions.Num()+(Seam<0?6:0);
            const double Taper=(R0-R1)/(B-A).Size();
            for(int32 Ring=Seam<0?0:1;Ring<2;++Ring)for(int32 J=0;J<6;++J){
                const double T=J*UE_DOUBLE_PI/3.;
                const FVector Radial=U*FMath::Cos(T)+(Ring?V1:V0)*FMath::Sin(T);
                Fabric.Positions.Add(((Ring?B:A)+Radial*(Ring?R1:R0))*100.);
                Fabric.Normals.Add((Radial+(Ring?End:Start)*Taper).GetSafeNormal());
                if(Ring){
                    const int32 K=(J+1)%6;
                    Fabric.Indices.Append({Base+J,Tip+J,Tip+K,Base+J,Tip+K,Base+K});
                }
            }
            return Tip;
        };
        const double Angle=(Style%13-6)*.135;
        const FVector Look=Front*FMath::Cos(Angle)+Right*FMath::Sin(Angle);
        const FVector Lateral=Right*FMath::Cos(Angle)-Front*FMath::Sin(Angle);
        const FVector Jaw=Neck-Front*.063+Look*.022;
        const FVector Brow=Jaw+Z*((Head-Neck).Z*.81);
        const FVector Nose=Brow-Z*.052+Look*.106;
        const FVector Chin=Jaw+Look*.083;
        const FVector Bridge=Nose+Look*.021;
        // Angle the lenses at the temples. Some guests have uncovered eyes.
        for(double S:{-1.,1.}){
            const FVector Side=Lateral*S;
            if(!bClose){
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
                Skin.Quad(Ear+Look*.013,Ear-Look*.014+Z*.004,Ear-Look*.01-Z*.042,Ear+Look*.012-Z*.049,Side);
                Skin.Quad(Bridge,Bridge-Z*.017,Chin+Side*.024,Nose+Side*.016,Look+Side*.5);
            }
            const FVector Arm=Half*S;
            const FVector Joint=Shoulder+Arm*.87-Front*.065;
            FVector Elbow=Joint+Arm*.21+Front*.109-Z*.238;
            FVector Wrist=Waist+Arm*.46+Front*.286+Z*.116;
            FVector Palm=Wrist-Arm*.30+Front*.055;
            const bool Wave=bCheer && (!bClose || Style%3==0 || (Style%2==0?S<0.:S>0.));
            if(bStaff){
                Elbow=Joint+Arm*.43+Front*.13-Z*.195;
                Wrist=Neck+Arm*.67+Front*.178+Z*.004;
                Palm=Wrist+Z*.082-Arm*.15-Front*.106;
                if(S>0.){
                    Elbow=Joint+Arm*.14+Front*.056-Z*.228;
                    Wrist=Waist+Arm*.14+Front*.19+Z*.104;
                    Palm=Wrist-Arm*.29+Z*.036;
                }
            }else if(bClose && !bPhone && !bClap && !Wave){
                // Relax the free arm over the thigh or rest the hand near
                // the opposite elbow. Avoid identical V silhouettes.
                Elbow=Joint+Arm*.14+Front*(.018+.006*(Style%7))-Z*.241;
                Wrist=Waist+Arm*.535+Front*.286+Z*(bStands?.093:.124);
                Palm=Wrist-Arm*.174+Front*.068-Z*.021;
            }else if(bPhone || bClap){
                Elbow=Elbow+Front*.081+Z*.062;
                const double Level=bClose && !bPhone?.018*(Style%7-3):0.;
                const FVector Aim=Neck+Front*.295+Z*((bPhone?PhoneHeight:-.091)+Level);
                Wrist=Aim+Arm*(bPhone?.52:.34)-Z*.053;
                Palm=Aim+Arm*(bPhone?.36:.12)+Z*.024;
                if(bClose && bPhone){
                    Wrist=Aim+Right*(S*.105)-Z*.063-Front*.007;
                    Palm=Aim+Right*(S*.086)+Z*.004;
                }
                if(bClose && bClap){
                    const FVector Drift=Right*(.012*(Style%5-2))+Z*(S*.016);
                    Wrist=Wrist+Drift;
                    Palm=Palm+Drift+Arm*(.033*(Style%5));
                }
            }else if(bCheer){
                Elbow=Joint+Arm*.24+Front*.134+Z*(S>0.?.203:.168);
                Wrist=Elbow-Arm*.15+Front*.055+Z*(.205+.012*(Style%5));
                if(bClose){
                    Elbow=Elbow+Front*(.012*(Style%7-3));
                    Wrist=Wrist+Front*(.023*(Style%7-3))+Z*(.012*(Style%5-2));
                    if(Style%3==2){
                        Elbow=Elbow+Front*.083;
                        Wrist=Wrist-Arm*.054+Front*.132;
                    }
                }
                Palm=Wrist+Z*.085+Arm*.051;
            }
            const double Length=Style%4==0?.52:Style%4==1?.64:Style%4==2?.46:.59;
            if(bClose){
                const FVector Facing=bClap?Right*(-S):Wave||bPhone?Front:-Z;
                FPortrait::Arm(Shirt,Trim,Skin,Joint,Elbow,Wrist,Palm,Facing,Style,Length);
                FPortrait::Fingers(Skin,Wrist,Palm,Right*S,Facing,Wave,bClap,bPhone,Style);
            }else{
                const FVector Cuff=Joint*(1.-Length)+Elbow*Length;
                const FVector Forearm=Elbow*.43+Wrist*.57;
                const FVector Upper=(Elbow-Joint).GetSafeNormal(),Lower=(Wrist-Elbow).GetSafeNormal();
                const FVector Hinge=FVector::CrossProduct(Upper,Lower).GetSafeNormal();
                const FVector Bend=(Upper+Lower).GetSafeNormal();
                const int32 CuffEdge=Limb(Shirt,Joint,Cuff,.079,.066,Upper,Upper,Hinge);
                FSurface& Sleeve=Style%3==0?Shirt:Skin;
                const int32 UpperEdge=Limb(Sleeve,Cuff,Elbow,.066,.05,Upper,Bend,Hinge,Style%3==0?CuffEdge:-1);
                const int32 LowerEdge=Limb(Sleeve,Elbow,Forearm,.05,.051,Bend,Lower,Hinge,UpperEdge);
                Limb(Sleeve,Forearm,Wrist,.051,.032,Lower,Lower,Hinge,LowerEdge);
                // Raglan tape and a folded cuff, lifted clear of the cloth.
                const FVector Seam=Joint+Front*.034+Side*.077;
                const FVector Tape=Cuff+Front*.031+Side*.064;
                Trim.Quad(Seam,Seam+Front*.015-Side*.009,Tape+Front*.014-Side*.009,Tape,Side+Front);
                Trim.Quad(Tape,Tape+Front*.04-Side*.058,Tape+Front*.04-Side*.058-Upper*.019,
                    Tape-Upper*.019,Side+Front);
                const FVector Hem=Joint+Front*.072-Side*.008;
                Shirt.Quad(Hem,Hem+Side*.017+Z*.012,Joint+Side*.018+Z*.066,Joint-Side*.036+Z*.065,Front);
                Limb(Skin,Wrist,Palm,.032,.038);
                const FVector Thumb=Wrist*.36+Palm*.64-Side*.022+Front*.021;
                Limb(Skin,Thumb,Thumb+Front*.031-Side*.014+Z*.02,.018,.011);
                const FVector PalmSide=Right*.033;
                Skin.Quad(Palm-PalmSide-Z*.019,Palm+PalmSide-Z*.019,Palm+PalmSide+Z*.029,Palm-PalmSide+Z*.029,Front);
            }
            if(Style%3==1 && S<0.)Limb(Trim,Wrist*.83+Elbow*.17,Wrist*.94+Elbow*.06,.041,.037);
            const FVector Knee=Root+Arm*.66+Front*(bStands?.029:.293)+Z*(bStands?.026:.032);
            const FVector Foot=Knee+Front*.031-Z*.402;
            const FVector Hip=Waist+Arm*.57-Front*.033;
            if(bClose){
                TrousersLeg(Trousers,Trim,Hip,Knee,Foot,Right,Front);
                continue;
            }
            const FVector Thigh=(Knee-Hip).GetSafeNormal(),Shin=(Foot-Knee).GetSafeNormal();
            const FVector Pin=FVector::CrossProduct(Thigh,Shin).GetSafeNormal();
            const FVector JointPlane=(Thigh+Shin).GetSafeNormal();
            const int32 KneeEdge=Limb(Trousers,Hip,Knee,.094,.075,Thigh,JointPlane,Pin);
            Limb(Trousers,Knee,Foot,.075,.044,JointPlane,Shin,Pin,KneeEdge);
            const FVector Toe=Foot+Front*.136;
            Trim.Quad(Foot-Right*.065,Foot+Right*.065,Toe+Right*.057-Z*.045,Toe-Right*.057-Z*.045,Z);
            Trim.Quad(Toe-Right*.057,Toe+Right*.057,Toe+Right*.057-Z*.057,Toe-Right*.057-Z*.057,Front);
        }
        const FVector Lip=Jaw+Look*.101+Z*.029;
        if(!bClose)Trousers.Quad(Lip-Lateral*.026,Lip+Lateral*.026,Lip+Lateral*.017-Z*.005,Lip-Lateral*.017-Z*.005,Look);
        if(bPhone){
            const FVector C=Neck+Front*(bClose?.319:.312)+Z*PhoneHeight,R=Right*.081,H=Z*.043;
            if(bClose){
                const FVector Back=Front*.01;
                Shades.Quad(C-R-H-Back,C+R-H-Back,C+R+H-Back,C-R+H-Back,-Front);
                for(double S:{-1.,1.}){
                    const FVector T=C+R*S,U=C+H*S;
                    Trousers.Quad(T-H,T+H,T+H-Back,T-H-Back,Right*S);
                    Trousers.Quad(U-R,U+R,U+R-Back,U-R-Back,Z*S);
                }
                for(int32 K=0;K<2;++K){
                    const FVector V=C+R*.74+H*(.066+.55*K)+Front*.006;
                    const FVector HalfWidth=Right*.008,HalfHeight=Z*.008;
                    Trim.Quad(V-HalfWidth-HalfHeight,V+HalfWidth-HalfHeight,
                        V+HalfWidth+HalfHeight,V-HalfWidth+HalfHeight,Front);
                    const FVector A=V+Front*.001;
                    Shades.Quad(A-HalfWidth*.81-HalfHeight*.81,A+HalfWidth*.81-HalfHeight*.81,
                        A+HalfWidth*.81+HalfHeight*.81,A-HalfWidth*.81+HalfHeight*.81,Front);
                }
            }
            Trousers.Quad(C-R-H,C+R-H,C+R+H,C-R+H,Front);
            const FVector O=C+Front*.004+R*.74+H*.4;
            Shades.Quad(O-R*.14-H*.23,O+R*.14-H*.23,O+R*.14+H*.23,O-R*.14+H*.23,Front);
        }
        if(bClose){
            Jersey(Shirt,Trim,Trousers,Skin,Waist,Neck,Half,Front,Style);
            return;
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
                FVector Span,FVector Front,int32 Style,bool bPortrait=false,FPortrait* Close=nullptr,FSurface* Lenses=nullptr)
    {
        const FVector Z=FVector::UpVector;
        const FVector Right=Span.GetSafeNormal();
        const double Width=Span.Size();
        const FRing Sweater[]={
            {Waist-Front*.085,Width*.84,.102,0.},
            {Shoulder-Front*.085,Width*1.12,.127,.14},
            {Neck-Front*.072,Width*.59,.102,.8}
        };
        if(bPortrait && !Close)
        {
            const FRing Folds[]={{Waist-Front*.085,Width*.84,.115,-.12},
                {Waist-Front*.084+Z*.073,Width*.90,.12,.1},
                {Waist*.58+Shoulder*.42-Front*.078,Width*.85,.103,-.095},
                {Shoulder-Front*.079-Z*.057,Width*1.04,.136,.016},
                {Shoulder-Front*.081+Z*.008,Width*1.075,.117,.36},
                {Neck-Front*.069-Z*.015,Width*.51,.09,.92}};
            Shell(Shirt,Right,Front,Folds,6,true,9);
        }
        else if(!bPortrait)Shell(Shirt,Right,Front,Sweater,3,false);

        // Keep the neck attached, turning the head to follow passing cars.
        const double Angle=(Style%13-6)*.135;
        const FVector Look=Front*FMath::Cos(Angle)+Right*FMath::Sin(Angle);
        const FVector Side=Right*FMath::Cos(Angle)-Front*FMath::Sin(Angle);
        const FVector Jaw=Neck-Front*.063+Look*.022;
        const FVector Brow=Jaw+Z*((Head-Neck).Z*.81);
        if(bPortrait)
        {
            if(Close && Lenses){
                const FRing Throat[]={{Neck-Front*.063-Z*.065,.063,.065,-.14},
                    {Jaw-Look*.032,.054,.059,-.03},
                    {Jaw-Look*.038+Z*.063,.057,.06,.17}};
                Shell(Face,Side,Look,Throat,3,false,12);
                Close->Head(Face,Cap,*Lenses,Jaw,Side,Look,Style);
                return;
            }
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
            Shell(Face,Side,Look,SkullRings,2,false,9);
            Shell(Face,Side,Look,SkullRings+2,6,true,9);
            const bool Hair=Style%5<2;
            const double Lift=Hair?.003+.004*(Style%4):.012;
            const FRing CapRings[]={{Brow-Look*.005-Z*.006,.096,.112,-.09},
                {Brow-Look*.006+Z*(Lift+.026),.095,.109,.23},
                {Brow-Look*.01+Z*(Lift+.066),.074,.088,.81},
                {Brow-Look*.013+Z*(Lift+.084),.035,.048,1.7}};
            Shell(Cap,Side,Look,CapRings,4,true,9);
            for(double S:{-1.,1.}){
                const FVector Outer=Side*S;
                const FVector Hairline=Brow+Outer*.09+Look*.034;
                const FVector Back=Brow-Look*.096+Outer*.049;
                Cap.Quad(Hairline,Back,Back-Z*(Hair && Style%2?.246:.098),
                    Hairline-Look*.016-Z*(Hair?.099:.045),Outer);
                if(Hair){
                    const FVector Fringe=Brow+Look*.112;
                    Cap.Quad(Fringe+Z*.011,Hairline+Z*.009,Hairline-Z*.051,
                        Fringe+Outer*.036-Z*(.006+.003*(Style%3)),Look+Outer);
                }else{
                    const FVector Edge=Brow+Look*.108+Z*.013;
                    const FVector Tip=Brow+Look*(.162+.006*(Style%4))-Z*(.008+.002*(Style%3));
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
