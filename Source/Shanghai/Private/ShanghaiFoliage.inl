// Clustered crown and grass geometry uses a shared masked texture atlas.
// Vertex normals follow the crown rather than the individual branch planes.
using FPlantGround=shsim::PlantGround<FSurface>;
struct FCanopyMesh {
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV,Wind;
    TArray<int32> Triangles;
    TArray<FLinearColor> Tint;
    void Card(const FVector& Base,const FVector& Across,const FVector& Growth,
              const FVector& Normal,int32 Tile,double Bend,double L,double Phase,double Flex,double Warmth=0.) {
        const int32 Start=Points.Num();
        const double X=(Tile%2)*.5,Y=(Tile/2)*.5;
        const bool bGrass=Tile==3;
        const FVector Tangent=Across.GetSafeNormal();
        const FVector Top=Base+Growth;
        for(int32 I=0;I<4;++I) {
            const double Side=(I==0 || I==3)?-1.:1.;
            const bool Tip=I>=2;
            const FVector RootCorner=Base+Across*(Side*(bGrass?1.:.55));
            const FVector Edge=Top+Across*Side+FVector::UpVector*(Side*Bend);
            Points.Add((Tip?Edge:RootCorner)*100.);
            Normals.Add((Normal+Tangent*(.25*Side)+FVector::UpVector*(Tip?.58:.18)).GetSafeNormal());
            UV.Emplace(X+(Side<0.?.003:.497),Y+(Tip?.003:bGrass?.337:.497));
            Wind.Emplace(Phase,Tip?Flex:0.);
            const float V=float(L*(Tip?1.:bGrass?.82:.61));
            // Cool the shaded roots and keep the exposed outer leaf clusters warm.
            // The second channel is the common value reference across the atlas.
            const float Bias=float(Warmth)+(Tip?.09f:-.115f);
            Tint.Emplace(V*(.951f+.175f*Bias),V,V*((Tile==2?1.11f:.965f)-.26f*Bias),1.f);
        }
        Triangles.Append({Start,Start+2,Start+1,Start,Start+3,Start+2});
    }
    struct FFlatPatch {
        double Height(double,double)const{return Z;}
        double Z;
    };
    void Tree(const FVector& Base,double Height,double Width,double P,double D){
        Tree(Base,Height,Width,P,D,FFlatPatch{Base.Z});
    }
    template<class Ground>
    void Tree(const FVector& Base,double Height,double Width,double P,double D,const Ground& Soil) {
        // Drape each low shrub over the slope independently of the parent
        // tree. Card roots are 55% as wide as tips. Preserve their own
        // crossfall at both ends, even where the bank drops into a ditch.
        auto Spray=[&](const shsim::Spray& B,FVector Root,FVector Across,const FVector& Growth,
                       const FVector& Normal,int32 Tile,double Bend,double L){
            if(B.z<0.){
                const FVector A=Root-Across*.55,C=Root+Across*.55;
                const double Left=Soil.Height(A.X,A.Y),Right=Soil.Height(C.X,C.Y);
                if(FMath::Abs(Left-Right)>1.74)return;
                Root.Z=(Left+Right)*.5+B.z;
                Across.Z=(Right-Left)/1.1;
                Bend-=.45*Across.Z;
            }
            Card(Root,Across,Growth,Normal,Tile,Bend,L,B.phase,B.flex,B.warmth);
        };
        shsim::foliage(Height,Width,P,D,[&](const shsim::Spray& B) {
            const FVector Out(FMath::Cos(B.azimuth),FMath::Sin(B.azimuth),0.);
            const FVector Side(-Out.Y,Out.X,0.);
            const FVector Root=Base+FVector(B.x,B.y,B.z);
            Spray(B,Root,Side*B.halfWidth,Out*B.reach+FVector::UpVector*B.lift,
                Out*.83+FVector::UpVector*.43,B.tile,B.halfWidth*B.tilt,
                B.brightness);
            // Give the upward and low boughs a second plane so they retain
            // their volume near grazing angles. Both share a tip phase.
            const double Angle=P*2.39+B.phase*.7+B.azimuth*.73;
            // Finely divided branch ends break the coarse planes of the upper crown.
            if(D<96. && B.z>Height*.58 && FMath::Cos(Angle*3.787)>.015) {
                const FVector Start=Root+Out*(B.reach*.61)+FVector::UpVector*(B.lift*.62);
                const double WidthTip=B.halfWidth*(.26+.083*FMath::Cos(Angle));
                for (double S:{-1.,1.}){
                    const FVector Ax=Out*.72+Side*(S*.54);
                    Card(Start+Side*(S*WidthTip*.39),(Side*.78-Out*(S*.63))*WidthTip,
                         Ax*(B.reach*.41)+FVector::UpVector*(B.lift*(.34+.11*S)),
                         Ax+FVector::UpVector*.73,(B.tile+1)%3,WidthTip*B.tilt,
                         B.brightness*(1.03+S*.078),B.phase+.18*S,B.flex*1.16,B.warmth+.06*S);
                }
            }
            if(B.crossed && D<104. && B.z>Height*.36) {
                const FVector Outer=Root+Out*(B.reach*.62)+FVector::UpVector*(B.lift*.28);
                const FVector Tangent=Side*FMath::Cos(Angle)+Out*FMath::Sin(Angle);
                Card(Outer,Tangent*(B.halfWidth*.59),
                    Out*(.33*B.reach)+FVector::UpVector*(B.lift*.71),
                    Out*.74+Side*.38+FVector::UpVector*.63,(B.tile+2)%3,
                    B.halfWidth*B.tilt*.48,B.brightness*(.84+.14*FMath::Sin(Angle)),
                    B.phase+.13,B.flex*1.07,B.warmth+.1);
            }
            if(B.crossed) {
                Spray(B,Root,(Side*.48+Out*.79)*B.halfWidth,Out*(B.reach*.62)+FVector::UpVector*(B.lift*.951),
                     Out*.71-Side*.58+FVector::UpVector*.55,(B.tile+1)%3,-B.halfWidth*B.tilt,
                     B.brightness*.87);
            }
        });
        shsim::crownEdge(Height,Width,P,D,[&](const shsim::Spray& B){
            const FVector Out(FMath::Cos(B.azimuth),FMath::Sin(B.azimuth),0.);
            const FVector Side(-Out.Y,Out.X,0.);
            // Roll paired sprays in opposite directions to make an open fork.
            // Let the ends catch the sky rather than shading them edge-on.
            const FVector Across=(Side+Out*(B.tilt*.74))*B.halfWidth;
            Spray(B,Base+FVector(B.x,B.y,B.z),Across,
                 Out*B.reach+FVector::UpVector*B.lift,
                 Out*.62+FVector::UpVector*(B.z<0.?.58:.94),B.tile,
                 B.tilt*B.halfWidth,B.brightness);
        });
    }
    void Tufts(const shsim::Circuit& Circuit){
        shsim::vergeClusters([&](const shsim::GrassCluster& C){
            const auto P=Circuit.at(C.station);
            // A flat ribbon on a cambered shoulder floats at one end.
            // Sample its two roots against the actual crossfall and grade.
            const FVector A=At(Circuit.at(C.station-C.along),C.offset-C.lateral,-.006);
            const FVector B=At(Circuit.at(C.station+C.along),C.offset+C.lateral,-.006);
            const FVector Right(-FMath::Sin(P.yaw),FMath::Cos(P.yaw),0.);
            const FVector Tip=(FVector::UpVector+Right*(.21*FMath::Sin(C.phase)))*C.height;
            const FVector Root=(A+B)*.5;
            const FVector Span=(B-A)*(.439+.05*FMath::Cos(C.phase));
            Card(Root,Span,Tip*.97,FVector::UpVector,3,
                 .11*C.height*FMath::Sin(C.phase),C.tone,C.phase,.47,C.warmth);
            // Stagger a second low clump in the verge, varying its axis so it
            // still reads as grass looking along the racing line at speed.
            shsim::GrassCluster Fill;
            if(shsim::vergeFill(C,Fill)){
                const FVector E=At(Circuit.at(Fill.station-Fill.along),Fill.offset-Fill.lateral,-.008);
                const FVector F=At(Circuit.at(Fill.station+Fill.along),Fill.offset+Fill.lateral,-.008);
                Card((E+F)*.5,(F-E)*.48,Tip*.89,FVector::UpVector,3,
                     -.06*C.height,Fill.tone,Fill.phase,.38,Fill.warmth);
            }
        });
    }
    // Individual pointed blades break the tuft outlines at low camera angles.
    void Blade(const FVector& Base,const FVector& Span,const FVector& Tip,
               double Bright,double Phase,double Hue)
    {
        const int32 First=Points.Num();
        for(int32 J=0;J<3;++J)
        {
            const bool bTip=J==2;
            Points.Add((Base+(bTip?Tip:Span*(J==0?-1.:1.)))*100.);
            Normals.Add((FVector::UpVector+(bTip?Tip*3.:Span*double(J==0?-14:14))).GetSafeNormal());
            UV.Emplace(J==0?0.:J==1?1.:.5,bTip?1.:0.);
            Wind.Emplace(Phase,bTip?.58:0.);
            const float T=float(Bright*(bTip?1.34:.68));
            // Straw-coloured tips occur in groups, not as an even tint
            // over the whole verge. Keep the basal leaf sheath greener.
            const float Dry=bTip?float(FMath::SmoothStep(.48,1.,Hue)):0.f;
            Tint.Emplace(T*(float(.078+.024*Hue)+.052f*Dry),T*(.14f-.012f*Dry),
                         T*(float(.034-.008*Hue)+.009f*Dry),1.f);
        }
        Triangles.Append({First,First+2,First+1});
    }
    void Grass(const shsim::Circuit& Circuit) {
        for(int32 I=0;I<shsim::Circuit::Length;++I)for(int32 Side:{-1,1}){
            if((Side>0 && shsim::pitPavement(I)) || shsim::hasRunoff(I,Side))continue;
            const auto Frame=Circuit.at(I+.5);
            const FVector Along(FMath::Cos(Frame.yaw),FMath::Sin(Frame.yaw),0.);
            const FVector Right(-Along.Y,Along.X,0.);
            const double Density=.5+.28*FMath::Sin(I*.33+Side)+.19*FMath::Cos(I*.093);
            const int32 Groups=3+int32(Density*4.);
            const bool EndCut=shsim::hasRunoff(I-1,Side) || shsim::hasRunoff(I+1,Side) ||
                (Side>0 && (shsim::pitPavement(I-1) || shsim::pitPavement(I+1)));
            for(int32 K=0; K<Groups; ++K){
                const double T=I*5.093+Side*1.873+K*2.399963;
                const double U=(K+.51+.416*FMath::Sin(1.27*T))/Groups;
                // Keep the swept tips inside the cut at a gravel or pit transition.
                const auto P=Circuit.at(I+(EndCut?.17+.66*U:U));
                const double Inside=shsim::vergeEdge(P.station,Side)+.08;
                const double Band=.5+.5*FMath::Sin(T*.759);
                const double D=Inside+.05+Band*Band*2.7;
                const double Height=(.026+.054*Band)*(.88+.292*Density+.164*FMath::Cos(T));
                const FVector Root=At(P,Side*D,-.009);
                const double Hue=FMath::Cos(T*.737);
                for(int32 J=0;J<3;++J){
                    const double A=T+J*2.09;
                    const FVector Axis=Along*FMath::Cos(A)+Right*FMath::Sin(A);
                    const FVector Span=Along*(-FMath::Sin(A))+Right*FMath::Cos(A);
                    const double Reach=.48+.37*FMath::Sin(T*.322+J);
                    const double Length=Height*(.95+.25*FMath::Cos(T*.83+J*2.47));
                    const FVector Tip=(FVector::UpVector*(1.+.21*FMath::Sin(A))+Axis*Reach)*Length;
                    Blade(Root+Axis*(.009+.01*Band),Span*(.003+.0023*Band),Tip,
                          .79+.16*Density+.126*FMath::Sin(T),3.14*FMath::Sin(T*.44),Hue);
                }
            }
        }
    }
    void Upload(UProceduralMeshComponent* Target,int32 Slot,UMaterialInterface* Material) const {
        if(Slot==33)
            Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finishes/M_GrassBlade.M_GrassBlade"));
        if(!Material||!Points.Num())return;
        Target->CreateMeshSection_LinearColor(Slot,Points,Triangles,Normals,UV,Wind,
            TArray<FVector2D>(),TArray<FVector2D>(),Tint,TArray<FProcMeshTangent>(),false,false);
        Target->SetMaterial(Slot,Material);
        if(Slot==33) {
            UE_LOG(LogTemp,Display,TEXT("Shanghai verge blades %d"),Points.Num()/3);
        } else {
            UE_LOG(LogTemp,Display,TEXT("Shanghai foliage section %d cards %d"),Slot,Points.Num()/4);
        }
    }
};
