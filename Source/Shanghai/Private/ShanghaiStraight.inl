// Architectural details keyed to the same 13 m bays as the grandstand.
// Use the existing cladding batches and exclude the three working garages.
namespace ShanghaiStraight
{
    // An extruded U-shaped pressure cap. Through points into the support.
    void Cap(FSurface& Skin,FVector Centre,FVector Half,FVector Length,FVector Through)
    {
        Skin.Quad(Centre-Half-Length,Centre+Half-Length,Centre+Half+Length,Centre-Half+Length,-Through);
        for(double Sign:{-1.,1.}) {
            const FVector A=Centre+Half*Sign-Length, B=A+Length*2.;
            Skin.Quad(A,B,B+Through,A+Through,Half*Sign);
        }
    }

    void Facades(const shsim::TrackPoint& P,int32 Bay,FSurface& Navy,FSurface& Pearl,
                 FSurface& Cherry,FSurface& Aluminium,FSurface& Crystal,FSurface& Amber)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.), Z=FVector::UpVector;
        auto Point=[&](double U,double D,double H){return At(P,D,H)+X*U;};
        auto Face=[&](FSurface& Mat,FVector C,double W,double H,FVector Out) {
            const FVector R=X*(W*.5), U=Z*(H*.5);
            Mat.Quad(C-R-U,C+R-U,C+R+U,C-R+U,Out);
        };

        // Mirror the terminal frames about their bay centre. Preserve
        // the positive Z datum and the existing backlit building lettering.
        if(Bay==0 || Bay==30){
            FSurface* ReturnFinish[]={&Aluminium,&Navy,&Pearl,&Crystal,&Cherry,&Amber};
            const double End=Bay==0?-1.:1.;
            StraightBake::Instance(StraightBake::EndFrameNodes,StraightBake::EndFrameFaces,ReturnFinish,
                [&](double Along,double D,double H){return Point(End*Along,D,H);},End);
        }

        // Tinted front guard on the stand's raised front row. Leave every
        // stair clear and allow for the existing knee rail at 2.54 m.
        for(int32 I=-2;I<=2;++I) {
            Face(Crystal,Point(I*2.29,-15.13,2.304),2.257,.344,Y);
            const FVector Foot=Point(I*2.29-1.142,-15.106,1.98);
            Face(Aluminium,Foot+Z*.277,.046,.554,Y);
        }
        // On the upper tier the empty shoulder of the aisle carries the
        // alternating section colours. Track-facing stair cheeks follow the rake.
        for(int32 I=0;I<14;++I)
            Face(I%4==0?Amber:Pearl,Point(6.105,-25.393-I*1.48,11.485+1.14*I),.71,.123,Y);
        // The concourse service corridor sits behind the lift towers. Its
        // glass is lit from the courtyard side in the elevated camera view.
        Face(Aluminium,Point(0.,32.542,12.31),12.94,.31,Y);
        Face(Cherry,Point(0.,32.562,12.21),12.94,.102,Y);
        for(int32 I=-2;I<=2;++I)
            Cap(Aluminium,Point(I*2.53,32.13,10.21),X*.069,Z*1.82,-Y*.32);
        if(Bay>=8 && Bay<=10)return;

        // Courtyard-facing delivery shutters. The floor and rear return
        // of the active workshop use distinct dimensions and stay untouched.
        Face(Aluminium,Point(0.,32.027,6.43),11.47,.18,Y);
        for (double Sign:{-1.,1.}) {
            const double Door=3.12*Sign;
            Face(Aluminium,Point(Door,32.032,2.41),5.18,4.78,Y);
            Face(Crystal,Point(Door,32.057,3.14),4.91,.79,Y);
            for(int32 I=-1;I<=1;++I)Face(Navy,Point(Door+I*1.24,32.079,3.14),.059,.80,Y);
            Face(Cherry,Point(Door,32.061,4.91),5.26,.134,Y);

            // Pit-side safety glass in the existing rolling shutters. Set
            // into dark rubber gaskets between the ribs at 1.63 and 2.25 m.
            if(!ShanghaiPitShell::Raised(Bay,Sign)) for (int32 I=-1;I<=1;++I) {
                const double U=Sign*3.+I*1.39;
                Face(Navy,Point(U,20.383,1.937),1.254,.453,-Y);
                Face(Crystal,Point(U,20.357,1.937),1.163,.357,-Y);
                Face(Aluminium,Point(U,20.332,1.761),1.17,.038,-Y);
            }
            // Angled inspection lamps on either side of the door number.
            const FVector Lamp=Point(Sign*4.62,19.55,4.321);
            Face(Navy,Lamp,.762,.303,-Y);
            for(int32 I=-1;I<=1;++I)
                Face(I==0?Amber:Pearl,Lamp+X*(I*.202)-Y*.017,.153,.152,-Y);
        }
        // Recessed extinguisher cabinet at the central structural jamb.
        Cap(Cherry,Point(0.,19.174,1.091),X*.184,Z*.411,Y*.212);
        Face(Navy,Point(0.,19.155,1.104),.254,.493,-Y);
        Face(Pearl,Point(0.,19.137,1.391),.225,.04,-Y);
        Face(Amber,Point(.132,19.13,1.094),.04,.116,-Y);
    }
}
