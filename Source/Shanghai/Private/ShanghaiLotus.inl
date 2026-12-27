// Sub-stands on the approach to the hairpin. Taiyo Kogyo reports 26
// overlapping membranes with a 2.5 m high/low cadence. Niponica gives
// the finer 31.6 x 27.6 m plan sizes and 1 m diameter steel post.
namespace ShanghaiLotus
{
    constexpr int32 Count=13;
    constexpr int32 Rings=6, Angles=72;
    constexpr double Major=15.8, Minor=13.8, Length=288.;
    constexpr double SeatPitch=Length/Count;
    constexpr double RoofPitch=(Length-2.*Minor)/(Count-1);
    constexpr double Levels=2.5;
    constexpr double Radii[]={.025,.275,.524,.748,.902,1.};
    constexpr double Gauge=.077;
    struct Cover
    {
        FVector Base,Along,Away;
        int32 Number;
        double Side;
        double Height() const {return 18.79+Levels*(Number%2);}
        // Keep the shaft on the aisle. Taper its offset to the centre
        // of a regular 288 m chain so only the HIGH and LOW lips overlap.
        FVector Leaf(double T,double R) const
        {
            const double AlongShift=(Number-(Count-1)*.5)*(RoofPitch-SeatPitch);
            const double Rib=1.-FMath::Cos(12.*T);
            const double Fold=R*R*Rib;
            const double X=R*(AlongShift+Minor*FMath::Cos(T));
            const double Y=R*Major*FMath::Sin(T);
            // Hoisted centre, shallow middle, scalloped eaves. Each gore
            // falls away between the radial stays, with deeper edge folds.
            const double H=Height()+.097*Y-5.43*R*(1.-R)-.427*Fold;
            return Base+Along*X+Away*Y+FVector::UpVector*H;
        }
        FVector Sample(int32 I,double R) const
        {
            return Leaf((I%Angles)*(2.*UE_DOUBLE_PI/Angles),R);
        }
        void Membrane(FSurface& Mat,bool Upper) const
        {
            const int32 Start=Mat.Positions.Num();
            const double Step=2.*UE_DOUBLE_PI/Angles;
            const double Facing=Upper ? Side : -Side;
            const FVector Fall=FVector::UpVector*(Upper ? 0. : Gauge);
            for(int32 J=0;J<Rings;++J)for(int32 K=0;K<Angles;++K)
            {
                const double R=Radii[J],T=Step*K;
                // Differentiate the tension surface on the actual curved
                // section. Share the angular seam and smooth the rib crown.
                const FVector A=(Leaf(T,R+.0001)-Leaf(T,R-.0001))*5000.;
                const FVector B=(Leaf(T+.0001,R)-Leaf(T-.0001,R))*5000.;
                const FVector N=FVector::CrossProduct(A,B).GetSafeNormal()*Facing;
                Mat.Positions.Add((Sample(K,R)-Fall)*100.);
                Mat.Normals.Add(N);
                if(J==0)continue;
                const int32 L=Start+(J-1)*Angles;
                const int32 P=L+K,Q=L+(K+1)%Angles;
                if(Facing>0.) Mat.Indices.Append({P,Q,Q+Angles,P,Q+Angles,P+Angles});
                else Mat.Indices.Append({P,Q+Angles,Q,P,P+Angles,Q+Angles});
            }
        }
        void Build(FSurface& Metal,FSurface& Pearl,FSurface& Navy,FSurface& Cherry) const
        {
            const FVector Z=FVector::UpVector;
            Membrane(Pearl,true);
            Membrane(Pearl,false);
            const FVector Peak=Base+Z*(Height()+2.75);
            const double ShoulderHeight=Height()-(Number%2 ? 3.34 : 5.31);
            const FVector Shoulder=Base+Z*ShoulderHeight;
            // Circular post, tapered drain collar and a capped tie-rod head.
            constexpr int32 Sides=16;
            auto Radial=[&](int32 K) {
                const double A=K*(2.*UE_DOUBLE_PI/Sides);
                return Along*FMath::Cos(A)+Away*FMath::Sin(A);
            };
            for(int32 K=0;K<Sides;++K)
            {
                const FVector U=Radial(K),V=Radial(K+1);
                auto Band=[&](FSurface& Mat,double R0,double H0,double R1,double H1,FVector N) {
                    Mat.Quad(Base+U*R0+Z*H0,Base+V*R0+Z*H0,
                             Base+V*R1+Z*H1,Base+U*R1+Z*H1,N);
                };
                const double H=Height();
                Band(Metal,.5,7.84,.5,H-.991,U+V);
                Band(Navy,.512,ShoulderHeight-.26,.512,ShoulderHeight+.17,U+V);
                Band(Metal,.5,H-.991,.744,H-.289,U+V-Z);
                Band(Pearl,.744,H-.289,.753,H-.038,U+V);
                Band(Metal,.753,H-.038,.178,H+.126,Z);
                Band(Metal,.178,H+.126,.145,H+2.771,U+V);
                Band(Cherry,.228,H+2.54,.228,H+2.873,U+V);
                Band(Pearl,.228,H+2.873,.008,H+2.933,Z);
            }
            for(int32 K=0;K<Angles;++K) {
                const FVector A=Sample(K,1.),B=Sample(K+1,1.);
                const FVector Out=(A+B)*.5-Base-Z*Height();
                const FVector Lip=Z*.187;
                Metal.Quad(A,B,B-Lip,A-Lip,Out);
                Navy.Quad(A-Lip,B-Lip,B-Lip*1.43,A-Lip*1.43,Out);
                if(K%6!=0)continue;
                // Tangential edge pin and forked compression strut. The
                // stay terminates on a high rib, never in a tension valley.
                const FVector Node=Sample(K,.748)-Z*.14,Tip=A-Z*.155;
                const FVector T=FVector::CrossProduct(Z,Out).GetSafeNormal()*.19;
                VenueBrace(Metal,A-Z*.034,Peak,.035);
                VenueBrace(Metal,Shoulder,Node,.102);
                VenueBrace(Navy,Node,Tip,.067);
                VenueBrace(Metal,Tip-T,Tip+T,.079);
                VenueBrace(Pearl,Base+Z*(Height()-(Number%2 ? 2.12 : 3.04)),Node*.66+Shoulder*.34,.058);
            }
        }
    };
    constexpr double Station(int32 Index,double Side)
    {
        return (Side>0. ? 4398. : 4444.)+(Index+.5)*SeatPitch;
    }

    struct Section
    {
        FVector Along,Away,Anchor;
        double Side,Tread,Half;
        Section(const shsim::TrackPoint& P,double Direction,bool bLotus)
        {
            const bool bInside=bLotus && Direction>0.;
            Along=FVector(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0);
            Away=FVector(-Along.Y*Direction,Along.X*Direction,0);
            Anchor=At(P,Direction*(bInside ? 20.97 : 29.),0.);
            Side=Direction;
            Tread=bInside ? 1.63 : 1.85;
            Half=bLotus ? SeatPitch*.5 : 11.97;
        }
        Cover Roof(int32 Number) const
        {
            return {Anchor+Away*(Tread*4.15),Along,Away,Number,Side};
        }
    };

    // T14 has two rakes of ten and eleven rows. The 0.59 m transfer
    // structure and 0.64-module cross aisle retain the old shaft height,
    // 12.14 m rear landing and footprint nearest the T15 return.
    constexpr int32 Rows=21,Walk=9;
    constexpr double StairHalf=.617;
    constexpr double Pitch=(8.-.64)/Rows;
    constexpr double Level(int32 Row) {return 2.55+.45*Row+(Row>Walk?.59:0.);}
    constexpr double Edge(int32 Row) {return -.5+Row*Pitch+(Row>Walk?.64:0.);}
    constexpr bool Split(int32 Row){return Row>=10 && Row<=12;}

    void Flight(FSurface& Metal,FSurface& Pearl,FSurface& Amber,FVector Origin,
                FVector Along,FVector Away,double Tread,bool Lotus)
    {
        const FVector Z=FVector::UpVector;
        const int32 CountRows=Lotus ? Rows : 8;
        for(int32 I=0;I<CountRows-1;++I) {
            const double Depth=Lotus ? Edge(I) : I-.5;
            const double H=Lotus ? Level(I) : 2.55+I*1.37;
            const int32 Steps=Lotus ? (I==Walk ? 5 : 2) : 7;
            const FVector A=Origin+Away*(Tread*Depth)+Z*H;
            const FVector Rise=Z*((Lotus ? Level(I+1)-H : 1.37)/Steps);
            const FVector Run=Away*((Lotus ? Edge(I+1)-Depth : 1.)*Tread/Steps);
            for(int32 J=0;J<Steps;++J) {
                const FVector Toe=A+(Run+Rise)*J;
                const FVector Top=Toe+Rise;
                auto Step=[&](double X,double W) {
                    const FVector L=Top+Along*(X-W),R=Top+Along*(X+W);
                    (J==0 ? Amber : Metal).Quad(L-Rise,R-Rise,R,L,-Away);
                    Pearl.Quad(L,R,R+Run,L+Run,Z);
                };
                if(Lotus && Split(I)) {
                    for(double Sign:{-1.,1.})Step(.985*Sign,.395);
                } else Step(0.,Lotus?.98:.55);
            }
        }
    }

    // Both faces of the return staircase are visible from T15. The top
    // landing joins the rear aisle through a break in the protective rail.
    void ReturnStair(const Section& Layout,FSurface& Metal,FSurface& Navy,FSurface& Pearl)
    {
        const FVector X=Layout.Along,Y=Layout.Away,Z=FVector::UpVector;
        constexpr double Run=3.48,Rise=(Level(Rows-1)-.14)/6.;
        const FVector Base=Layout.Anchor+Y*(7.5*Layout.Tread)+X*(Run*.5+StairHalf);
        for(double End:{-1.,1.})for(double Face:{.226,2.971}) {
            const FVector Foot=Base+X*(End*2.917)+Y*Face;
            VenueBrace(Navy,Foot-Z*3.4,Foot+Z*(Level(Rows-1)+1.043),.102);
        }
        for(int32 I=0;I<=6;++I) {
            const double S=I%2==0?1.:-1.;
            const FVector Start=Base+Z*(.14+I*Rise)-X*(S*Run*.5);
            const FVector A=Start-X*(S*StairHalf*2.),B=Start+Y*3.006;
            Pearl.Quad(A,Start,B,A+Y*3.006,Z);
            const FVector Under=Z*.196;
            Metal.Quad(A-Under,Start-Under,B-Under,A+Y*3.006-Under,-Z);
            const FVector Out=A+Y*3.006;
            Navy.Quad(B,Out,Out-Z*.196,B-Z*.196,Y);
            Navy.Quad(A,Out,Out-Z*.196,A-Z*.196,-X*S);
            VenueBrace(Metal,A+Z*1.02,Out+Z*1.02,.046);
            VenueBrace(Metal,Out+Z*1.02,B+Z*1.02,.046);
            if(I==6)break;
            const FVector U=X*(S*Run/12.),V=Z*(Rise/12.);
            const FVector StartTread=Start+Y*(I%2==0 ? 1.594 : .238);
            const FVector Span=Y*1.242;
            for(int32 J=0;J<12;++J) {
                const FVector Toe=StartTread+(U+V)*J,Top=Toe+V;
                Metal.Quad(Toe,Toe+Span,Top+Span,Top,-X*S);
                Pearl.Quad(Top,Top+Span,Top+Span+U,Top+U,Z);
            }
            const FVector EndTread=StartTread+(U+V)*12.;
            Navy.Quad(StartTread,EndTread,EndTread+Span,StartTread+Span,-Z);
            const FVector Rail=StartTread+Span;
            VenueBrace(Metal,Rail,EndTread+Span,.093);
            VenueBrace(Metal,Rail+Z*1.03,EndTread+Span+Z*1.03,.043);
            VenueBrace(Navy,Rail,Rail+Z*1.064,.046);
            VenueBrace(Navy,EndTread+Span,EndTread+Span+Z*1.064,.046);
        }
    }

    template<typename TCrowd>
    void Terrace(const Section& Layout,int32 Number,int32 Seed,FSurface& Metal,FSurface& Pearl,
                 FSurface& Navy,FSurface& Amber,FSurface& Cherry,FSurface& Crystal,TCrowd& Crowd)
    {
        const FVector X=Layout.Along,Y=Layout.Away,Z=FVector::UpVector;
        const FVector Centre=Layout.Anchor;
        const double Half=Layout.Half,Tread=Layout.Tread;
        const double Depth=Pitch*Tread;
        for(int32 I=0;I<Rows;++I) {
            const double H=Level(I),Run=(Edge(I+1)-Edge(I))*Tread;
            const FVector Toe=Centre+Y*(Edge(I)*Tread)+Z*H, L=Toe-X*Half, R=Toe+X*Half;
            const FVector Drop=Z*(I==0 ? H+7. : H-Level(I-1));
            Metal.Quad(L,R,R-Drop,L-Drop,-Y);
            Pearl.Quad(L,R,R+Y*Run,L+Y*Run,Z);
            const double Gap=Split(I)||I==Walk ? 1.53 : 1.13;
            for(double S:{-1.,1.}) {
                const double Width=Half-Gap-.43;
                const FVector A=Toe+X*(S*Gap)+Y*.065, B=A+X*(S*Width);
                // Seat pan, curved back and a small shadow under the bank.
                FSurface& Seat=(Number+I/3)%5==0 ? Pearl : (I/3%2 ? Amber : Cherry);
                const FVector Front=Z*.163,Back=Y*(Depth-.216)+Z*.163;
                const FVector Lip=Y*(Depth-.119)+Z*.437;
                Navy.Quad(A,B,B+Front,A+Front,-Y);
                Seat.Quad(A+Front,B+Front,B+Back,A+Back,Z);
                Seat.Quad(A+Back,B+Back,B+Lip,A+Lip,-Y);
                // Spread the former eight continuous crowd strips over all
                // 21 rows in separate groups. Keep near-pose counts stable.
                const int32 Style=Seed+I*79+(S>0. ? 0 : 17);
                const int32 Omit=(Style*53+I*I+Number*11)%3;
                int32 Cluster=0;
                for(int32 Slot=0;Slot<3;++Slot) {
                    if(Slot==Omit)continue;
                    const int32 People=Cluster==0 ? 3 : (I<4 ? 4 : (Style%3==0 ? 3 : 2));
                    const double Shift=(Slot+.5)*Width/3.+.064*((Style+Slot*7)%5-2);
                    const FVector Position=A+X*(S*Shift)+Y*(Depth*.422)+Front;
                    Crowd(Position,X,-Y,People,Style+Cluster*41,I<4);
                    ++Cluster;
                }
                if((Number==0 && S<0.) || (Number==Count-1 && S>0.)) {
                    const FVector End=Toe+X*(S*Half);
                    const FVector Bottom=Z*(H+7.), D=Y*Run,Out=X*S;
                    Navy.Quad(End-Bottom,End+D-Bottom,End+D,End,Out);
                    const FVector Band=End+Out*.047;
                    Cherry.Quad(Band-Z*.14,Band+D-Z*.14,Band+D,Band,Out);
                    if(I>=6) {
                        const FVector Glazing=Band-Z*(H-1.42)+Y*.045;
                        Crystal.Quad(Glazing,Glazing+D*.86,Glazing+D*.86+Z*1.8,Glazing+Z*1.8,Out);
                    }
                }
            }
            if(I==Walk) {
                const FVector Lip=Y*(Depth+.37);
                Amber.Quad(L+Lip+Z*.019,R+Lip+Z*.019,R+Lip+Z*.019+Y*.111,L+Lip+Z*.019+Y*.111,Z);
            }
        }
        Flight(Metal,Pearl,Amber,Centre,X,Y,Tread,true);
        const FVector Rear=Centre+Y*(Tread*Edge(Rows));
        const FVector L=Rear-X*Half,R=Rear+X*Half,Top=Z*Level(Rows-1);
        Navy.Quad(L-Z*7.,R-Z*7.,R+Top,L+Top,Y);
        for(double H:{3.82,7.87,11.76}) {
            const FVector A=L+Z*H+Y*.029,B=R+Z*H+Y*.029;
            Crystal.Quad(A-Z*2.22,B-Z*2.22,B,A,Y);
            Pearl.Quad(A,B,B+Z*.269,A+Z*.269,Y);
        }
        for(int32 I=-3;I<=3;++I){
            const FVector Base=Rear+X*(I*3.51)+Y*.089;
            const double Rise=(I==0 && Number<Count-1) ? -.078 : 1.022;
            VenueBrace(Metal,Base-Z*.4,Base+Top+Z*Rise,.067);
        }
        const FVector Bar=Rear+Top+Z*1.03;
        if(Number<Count-1) {
            VenueBrace(Metal,Bar-X*Half,Bar-X*StairHalf,.056);
            VenueBrace(Metal,Bar+X*StairHalf,Bar+X*Half,.056);
            ReturnStair(Layout,Metal,Navy,Pearl);
        } else VenueBrace(Metal,Bar-X*Half,Bar+X*Half,.056);
        for(double S:{-1.,1.}) {
            auto Rail=[&](int32 I){
                const double Gap=(I>=9 && I<=13) ? 1.394 : 1.013;
                return Centre+Y*(Edge(I)*Tread)+X*(S*Gap)+Z*(Level(I)+1.02);
            };
            int32 Last=0;
            for(int32 I:{0,3,6,8,9,10,13,14,17,20}) {
                const FVector A=Rail(I);
                VenueBrace(Navy,A-Z*1.06,A,.038);
                if(I>0)VenueBrace(Navy,Rail(Last),A,.044);
                Last=I;
            }
        }
    }
}
