// Vehicle identifiers on the underside of the upper rear flap. Stroke paths
// are original condensed lettering, projected onto the camber of the blade.
template <typename TFlap>
void RearLettering(FSurface& Ink, const TFlap& Tail, int32 Team)
{
    const char* Words[]={"RED BULL","MERCEDES","FERRARI"};
    const char* Word=Words[Team];
    const int32 Count=Team==2?7:8;
    const double Pitch=Tail.halfSpan*1.54/Count;
    for(int32 Char=0;Char<Count;++Char)
    {
        const double Origin=(Char+.5-Count*.5)*Pitch;
        auto Surface=[&](double A,double B){
            const double Y=Origin+(A-3.)*Pitch*.108;
            const double U=Y/Tail.halfSpan;
            const double Chord=Tail.depth*(1.-.22*U*U);
            const double T=.865-.073*B;
            const double Bulge=FMath::Sin(UE_DOUBLE_PI*T);
            const double X=-2.583+.026*U*U+(1.-T)*Chord*.716;
            const double Z=Tail.height-Tail.bowl*(1.-U*U)-(1.-T)*.139
                           -.008*(.15+1.95*Bulge);
            return FVector(X-.002,Y,Z-.002);
        };
        auto Line=[&](double X,double Y,double U,double V) {
            const FVector2D Along=FVector2D(U-X,V-Y).GetSafeNormal();
            const FVector2D Cross(-Along.Y*.76,Along.X*.66);
            const FVector2D A=FVector2D(X,Y)-Along*.34,B=FVector2D(U,V)+Along*.34;
            auto AtLetter=[&](FVector2D P){return Surface(P.X,P.Y);};
            // Split long strokes so they follow the airfoil instead of bridging it.
            const int32 Steps=FMath::Max(1,FMath::CeilToInt((B-A).Size()/2.));
            for (int32 K=0; K<Steps; ++K)
            {
                const auto L=A+(B-A)*(double(K)/Steps),R=A+(B-A)*(double(K+1)/Steps);
                Ink.Quad(AtLetter(L-Cross),AtLetter(L+Cross),AtLetter(R+Cross),AtLetter(R-Cross),{-.7,0,-1.});
            }
        };
        auto Bowl=[&](double Y){
            Line(0,Y,4.6,Y);Line(4.6,Y,6,Y+1.2);Line(6,Y+1.2,6,Y+3.8);
            Line(6,Y+3.8,4.6,Y+5);Line(4.6,Y+5,0,Y+5);
        };
        switch (Word[Char]) {
            case 'A': Line(0,10,2.6,0);Line(3.4,0,6,10);Line(1,6,5,6);break;
            case 'B': Line(0,0,0,10);Bowl(0);Bowl(5);break;
            case 'D': case 'C':
                Line(0,1,0,9);Line(0,1,1,0);Line(0,9,1,10);Line(1,0,4.8,0);
                Line(1,10,4.8,10);Line(4.8,0,6,1.2);Line(4.8,10,6,8.8);
                if(Word[Char]=='D') Line(6,1.2,6,8.8);
                break;
            case 'E': case 'F': Line(0,0,0,10);Line(0,0,6,0);Line(0,5,5,5);
                if(Word[Char]=='E')Line(0,10,6,10);
                break;
            case 'I': Line(3,0,3,10);Line(1,0,5,0);Line(1,10,5,10);break;
            case 'L': Line(0,0,0,10);Line(0,10,6,10);break;
            case 'M': Line(0,10,0,0);Line(0,0,3,5);Line(3,5,6,0);Line(6,0,6,10);break;
            case 'R': Line(0,0,0,10);Bowl(0);Line(2,5,6,10);break;
            case 'S': Line(6,0,1,0);Line(1,0,0,1);Line(0,1,0,4);Line(0,4,6,6);
                Line(6,6,6,9);Line(6,9,5,10);Line(5,10,0,10);break;
            case 'U': Line(0,0,0,9);Line(0,9,1,10);Line(1,10,5,10);
                Line(5,10,6,9);Line(6,9,6,0);break;
            default:break;
        }
    }
}
