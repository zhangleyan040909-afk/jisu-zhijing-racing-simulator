// The same local head frame is used to build eyes, headset, hair and
// the pivot carried by UV2. UV3 still contains seat phase and sway.
struct FGuest {
    FVector Jaw,Look,Side;
    bool Phone,Clap,Cheer,Staff;
    FGuest(FVector Neck,FVector Right,FVector Front,int32 Style,bool Close,bool Standing,bool Worker)
    {
        const double Angle=(Style%13-6)*.135;
        Look=Front*FMath::Cos(Angle)+Right*FMath::Sin(Angle);
        Side=Right*FMath::Cos(Angle)-Front*FMath::Sin(Angle);
        Jaw=Neck-Front*.063+Look*.022;
        Staff=Worker;
        Phone=Style%7==4 || Style%11==6 || (Close && Style%11==0);
        Cheer=!Phone && !Staff && (Style%4==3 || Standing);
        Clap=!Phone && !Cheer && !Staff && (Style%5==2 || Style%5==4);
    }

    void Detail(FSurface& Locks,FSurface& Mouth,FSurface& Eye,FSurface& Glass,
                FSurface& Trim,FVector Waist,FVector Neck,FVector Head,FVector Front,
                int32 Style,bool Close,bool Balcony)const
    {
        const FVector Up=FVector::UpVector;
        const FVector Brow=Jaw+Up*((Head-Neck).Z*.81);
        if(!Close){
            // Visible sclera, pupil and a tapered lower lip on uncovered
            // faces. These sit on the local tangent to the cheek contour.
            if(Style%3==1)for(double S:{-1.,1.}){
                const FVector Axis=Side*S*.013-Look*.005;
                const FVector C=Brow+Look*.102+Side*(S*.034)-Up*.044;
                Eye.Quad(C-Axis,C+Axis,C+Axis-Up*.005,C-Axis-Up*.005,Look);
                const FVector V=C+Look*.0015+Axis*(.055*(Style%5-2));
                Locks.Quad(V-Axis*.32,V+Axis*.32,V+Axis*.32-Up*.006,V-Axis*.32-Up*.006,Look);
            }
            const FVector Chin=Jaw+Look*.102+Up*.026;
            Mouth.Quad(Chin-Side*.021,Chin+Side*.021,Chin+Side*.014-Up*.006,Chin-Side*.014-Up*.006,Look);
            if(Style%5<2)for(double S:{-1.,1.}){
                const FVector A=Brow+Side*(S*.084)+Look*.058;
                const FVector B=Brow+Side*(S*.098)-Look*.008;
                const double Drop=.066+.019*(Style%4);
                Locks.Quad(A,B,B-Up*Drop+Look*.016,A-Up*(.39*Drop),Side*S+Look*.14);
            }
        }
        if(Balcony || Staff){
            // A two-tone chest pass on a narrow fabric lanyard.
            const FVector Right=FVector::CrossProduct(Front,Up);
            const FVector C=Waist*.50+Neck*.50+Front*.075;
            for(double S:{-1.,1.}){
                const FVector A=Neck+Right*(S*.068)+Front*.036-Up*.04;
                Trim.Quad(A,A+Right*.008,C+Right*.008,C,Front);
            }
            const FVector X=Right*.031;
            Glass.Quad(C-X,C+X,C+X-Up*.088,C-X-Up*.088,Front);
            const FVector D=C+Front*.002-Up*.018;
            Eye.Quad(D-X*.86,D+X*.86,D+X*.86-Up*.048,D-X*.86-Up*.048,Front);
            Trim.Quad(D-X*.72+Front*.001,D+X*.25+Front*.001,
                      D+X*.25+Front*.001-Up*.011,D-X*.72+Front*.001-Up*.011,Front);
        }
        if(Staff){
            // Track-facing communications staff wear cups and a boom mic.
            for(double S:{-1.,1.}){
                const FVector Out=Side*S;
                const FVector C=Brow+Out*.101-Look*.006-Up*.037;
                const FRing Pad[]={{C-Up*.047,.016,.024,-.5},{C,.022,.042,0.},
                                   {C+Up*.046,.017,.029,.48}};
                Shell(Glass,Side,Look,Pad,3,true,6);
                const FVector A=C+Out*.023;
                Trim.Quad(A-Look*.017-Up*.012,A+Look*.017-Up*.012,
                          A+Look*.017+Up*.013,A-Look*.017+Up*.013,Out);
            }
            const FVector A=Brow-Side*.114-Up*.056;
            const FVector B=Jaw+Look*.127-Side*.041+Up*.049;
            Glass.Quad(A,A+Up*.005,B+Up*.005,B,Look-Side);
            Glass.Quad(B-Side*.015,B+Side*.015,B+Side*.015-Up*.012,B-Side*.015-Up*.012,Look);
        }
    }

    // Encode signed centimetres from the neck axis, or an action code
    // outside the head's extent and a continuous arm weight. The motion
    // shader rotates every face layer together including eyes and eyewear.
    template<class Batch>
    void Rig(Batch& Mesh,int32 Begin,FVector Front,FVector Right)const {
        for(int32 I=Begin;I<Mesh.Positions.Num();++I){
            const FVector D=Mesh.Positions[I]-Jaw*100.;
            const double Across=D.X*Right.X+D.Y*Right.Y;
            const double Ahead=D.X*Front.X+D.Y*Front.Y;
            const double Radius2=D.X*D.X+D.Y*D.Y;
            if(D.Z> -6. && D.Z<30. && Radius2<21.*21.){
                const double Mask=FMath::SmoothStep(-6.,-.4,D.Z);
                Mesh.LineUV.Emplace(D.X*Mask,D.Y*Mask);
                continue;
            }
            // Gestures travel in world X. Preserve the inward clap direction
            // when the far-side balcony faces the opposite grandstand.
            const double SideSign=Across*Right.X<0.?-1.:1.;
            const double Hands=FMath::SmoothStep(15.,31.,Ahead);
            if(Phone)Mesh.LineUV.Emplace(64.,Hands*FMath::SmoothStep(-23.,-8.,D.Z));
            else if(Clap)Mesh.LineUV.Emplace(128.*SideSign,Hands*FMath::SmoothStep(-28.,-12.,D.Z));
            else if(Cheer)Mesh.LineUV.Emplace(192.*SideSign,FMath::SmoothStep(-4.,33.,D.Z));
            else Mesh.LineUV.Emplace(0.,0.);
        }
    }
};
