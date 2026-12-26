// Vehicle identifiers on the underside of the upper rear flap. Stroke paths
// are original condensed lettering, projected onto the camber of the blade.
template <typename TProject>
void TeamWord(FSurface& Ink,int32 Team,TProject Surface,FVector Facing)
{
    const char* Words[]={"RED BULL","MERCEDES","FERRARI"};
    const char* Word=Words[Team];
    const int32 Count=Team==2?7:8;
    for(int32 Char=0;Char<Count;++Char)
    {
        auto Line=[&](double X,double Y,double U,double V) {
            const FVector2D Along=FVector2D(U-X,V-Y).GetSafeNormal();
            const FVector2D Cross(-Along.Y*.76,Along.X*.66);
            const FVector2D A=FVector2D(X,Y)-Along*.34,B=FVector2D(U,V)+Along*.34;
            auto AtLetter=[&](FVector2D P){return Surface((Char+.5+(P.X-3.)*.108)/Count,P.Y);};
            // Split long strokes so they follow the airfoil instead of bridging it.
            const int32 Steps=FMath::Max(1,FMath::CeilToInt((B-A).Size()/2.));
            for (int32 K=0; K<Steps; ++K)
            {
                const auto L=A+(B-A)*(double(K)/Steps),R=A+(B-A)*(double(K+1)/Steps);
                Ink.Quad(AtLetter(L-Cross),AtLetter(L+Cross),AtLetter(R+Cross),AtLetter(R-Cross),Facing);
            }
        };
        auto Bowl=[&](double Y){
            Line(0,Y,4.6,Y);Line(4.6,Y,6,Y+1.2);Line(6,Y+1.2,6,Y+3.8);
            Line(6,Y+3.8,4.6,Y+5);Line(4.6,Y+5,0,Y+5);
        };
        switch (Word[Char]) {
            case 'A': Line(0,10,2.6,0);Line(3.4,0,6,10);Line(1,6,5,6);break;
            case 'B': Line(0,0,0,10);Bowl(0);Bowl(5);break;
            case 'D':
                Line(0,0,0,10);Line(0,0,4.1,0);Line(4.1,0,6,1.9);
                Line(6,1.9,6,8.1);Line(6,8.1,4.1,10);Line(4.1,10,0,10);
                break;
            case 'C':
                Line(0,1,0,9);Line(0,1,1,0);Line(0,9,1,10);Line(1,0,4.8,0);
                Line(1,10,4.8,10);Line(4.8,0,6,1.2);Line(4.8,10,6,8.8);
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

void RearLettering(FSurface& Ink,const BodyProfile::RearWing& Tail,int32 Team)
{
    TeamWord(Ink,Team,[&](double A,double B){
        const double U=(A-.5)*1.54;
        const auto Front=Tail.edge(U,true,false),Back=Tail.edge(U,true,true);
        const double T=.865-.073*B;
        const double Z=Front.z+(Back.z-Front.z)*T+Tail.loft(T,-1.,Tail.skin);
        return FVector(Front.x+(Back.x-Front.x)*T-.002,U*Tail.halfSpan,Z-.002);
    },{-.7,0,-1.});
}

void SideLettering(FSurface& Ink,const FPod& Pod,int32 Team,double Side)
{
    // A separate stroke pass, following the actual reverse curvature of the pod.
    if(Team==0)
    {
        // Resolve the nonlinear polar angle against physical height. A narrow
        // vertical stroke should keep its width across the shoulder seam.
        TeamWord(Ink,Team,[&](double A,double B){
            const double Station=5.015+Side*((A-.5)*2.53+.061*(1.-B*.1));
            const auto Top=PodAt(Pod,Station,7.96,Side,.0056);
            const auto End=PodAt(Pod,Station,10.96,Side,.0056);
            const double Height=FMath::Lerp(Top.Z,End.Z,B*.10);
            double L=7.41,H=11.47;
            for(int32 J=0;J<11;++J)
            {
                const double M=(L+H)*.5;
                if(PodAt(Pod,Station,M,Side,.0056).Z>Height)L=M;
                else H=M;
            }
            return PodAt(Pod,Station,(L+H)*.5,Side,.0056);
        },{0.,Side,0.});
        return;
    }
    const double Top=Team==1?8.65:9.48;
    const double H=Team==1?2.81:3.03;
    TeamWord(Ink,Team,[&](double A,double B){
        const double Station=4.945+Side*(A-.5)*3.03+.083*(1.-B*.1);
        return PodAt(Pod,Station,Top+B*.1*H,Side,.007);
    },{0.,Side,0.});
}
