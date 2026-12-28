// Trackside references follow the simulation's apex and speed-limit stations.
// Placement and graphics are authored aids, not field-surveyed sign positions.
// Shared static enamel, graphite and red batches; no independent actors.
namespace ShanghaiBoards
{
    struct FFace
    {
        FVector Centre,Right,Front;
        void Stroke(FSurface& Layer,double X,double Y,double U,double V,double HalfWidth)const
        {
            const auto A=Centre+Right*X+FVector::UpVector*Y;
            const auto B=Centre+Right*U+FVector::UpVector*V;
            const auto Across=FVector::CrossProduct(Front,B-A).GetSafeNormal()*HalfWidth;
            Layer.Quad(A-Across,A+Across,B+Across,B-Across,Front);
        }
        void Chevron(FSurface& Ink,double Direction,double Offset,double Span)const
        {
            for(double Sign:{-1.,1.})
                Stroke(Ink,Offset-.5*Direction*Span,Sign*Span*.78,
                       Offset+.5*Direction*Span,0.,Span*.19);
        }
    };

    void Pit(const shsim::Circuit& Circuit,FSurface& White,FSurface& Red,FSurface& Dark)
    {
        const auto Up=FVector::UpVector;
        for(double S:{5022.,5160.,150.})
        {
            const bool Entry=S==5022.,End=S==150.;
            const auto Axis=Circuit.at(S);
            const FVector Foot=At(Axis,Entry?19.52:18.76,0.);
            const FVector Aim=At(Circuit.at(S-(Entry?55.:30.)),Entry?4.:14.,0.)-Foot;
            const double Yaw=FMath::Atan2(-Aim.Y,-Aim.X);
            const FVector Face(-FMath::Cos(Yaw),-FMath::Sin(Yaw),0.),Right(Face.Y,-Face.X,0.);
            const double Height=Entry?5.02:2.43;
            const FVector C=Foot+Up*Height;
            Dark.Box(Foot+Up*(Height*.5),{.047,.047,.5*Height+.09},Yaw);
            if(Entry)
            {
                Dark.Box(C,{.089,1.78,.78},Yaw);
                const FFace Board{C+Face*.108,Right,Face};
                Board.Stroke(White,-1.40,-.45,-1.40,.46,.09);
                Board.Stroke(White,-1.47,.42,-.86,.42,.09);
                Board.Stroke(White,-.90,.42,-.90,-.01,.09);
                Board.Stroke(White,-1.45,.02,-.88,.02,.09);
                Board.Stroke(White,-.53,-.45,-.53,.48,.09);
                Board.Stroke(White,-.22,.42,.51,.42,.09);
                Board.Stroke(White,.145,-.45,.145,.47,.09);
                Board.Chevron(Red,1.,1.06,.65);
                continue;
            }
            // Circular 80 at the red entry stripe. The struck-through grey
            // sign sits exactly at the exit stripe, upstream of the merge.
            const FVector Centre=C+Face*.085;
            auto Rim=[&](int32 I,double Radius){
                const double A=I*UE_DOUBLE_PI/12.;
                return Centre+Right*(Radius*FMath::Cos(A))+Up*(Radius*FMath::Sin(A));
            };
            for(int32 I=0;I<24;++I)
            {
                const auto A=Rim(I,.565),B=Rim(I+1,.565);
                (End?Dark:Red).Quad(A,B,Rim(I+1,.466),Rim(I,.466),Face);
                if(I%2==0)White.Quad(Centre,Rim(I,.466),Rim(I+1,.466),Rim(I+2,.466),Face);
                Dark.Quad(A,B,B-Face*.095,A-Face*.095,A+B-Centre*2.);
                if(I%2==0)Dark.Quad(Centre-Face*.095,A-Face*.095,B-Face*.095,Rim(I+2,.565)-Face*.095,-Face);
            }
            const FFace Plate{Centre+Face*.009,Right,Face};
            for(double X:{-.164,.164})
            {
                for(double Sign:{-1.,1.})
                {
                    Plate.Stroke(Dark,X+Sign*.104,-.224,X+Sign*.104,.224,.034);
                    Plate.Stroke(Dark,X-.137,Sign*.22,X+.137,Sign*.22,.035);
                }
                if(X<0.)Plate.Stroke(Dark,X-.105,0.,X+.105,0.,.032);
            }
            if(End)FFace{Centre+Face*.022,Right,Face}.Stroke(Dark,-.329,-.329,.329,.329,.048);
        }
    }
}
