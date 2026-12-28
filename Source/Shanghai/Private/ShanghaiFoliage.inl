// Clustered crown and grass geometry uses a shared masked texture atlas.
// Vertex normals follow the crown rather than the individual branch planes.
using FPlantGround=shsim::PlantGround<FSurface>;
struct FCanopyMesh {
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV,Wind;
    TArray<int32> Triangles;
    TArray<FLinearColor> Tint;
    int32 BentSprays=0;
    void Card(const FVector& Base,const FVector& Across,const FVector& Growth,
              const FVector& Normal,int32 Tile,double Bend,double L,double Phase,double Flex,double Warmth=0.) {
        const int32 Start=Points.Num();
        const double X=(Tile%2)*.5,Y=(Tile/2)*.5;
        const bool bGrass=Tile==3;
        const FVector Tangent=Across.GetSafeNormal();
        const FVector Top=Base+Growth;
        const double Breeze=shsim::ambient::phase(Base.X,Base.Y,Phase);
        const double Patch=shsim::ambient::exposure(Base.X,Base.Y,Phase);
        const bool Mirror=!bGrass && FMath::Sin(Phase*7.36+Across.X*3.17+Growth.Y)<0.;
        for(int32 I=0;I<4;++I) {
            const double Side=(I==0 || I==3)?-1.:1.;
            const bool Tip=I>=2;
            const FVector RootCorner=Base+Across*(Side*(bGrass?1.:.55));
            const FVector Edge=Top+Across*Side+FVector::UpVector*(Side*Bend);
            Points.Add((Tip?Edge:RootCorner)*100.);
            Normals.Add((Normal+Tangent*(.25*Side)+FVector::UpVector*(Tip?.58:.18)).GetSafeNormal());
            UV.Emplace(X+((Side<0.)!=Mirror?.003:.497),Y+(Tip?.003:bGrass?.337:.497));
            Wind.Emplace(Breeze,Tip?Flex:0.);
            const float V=float(L*(Tip?1.:bGrass?.82:.75)*(1.+.083*Patch));
            // Cool the shaded roots and keep the exposed outer leaf clusters warm.
            // The second channel is the common value reference across the atlas.
            const float Bias=float(Warmth+.22*Patch)+(Tip?.09f:-.115f);
            Tint.Emplace(V*(.951f+.175f*Bias),V,V*((Tile==2?1.11f:.965f)-.26f*Bias),1.f);
        }
        // The two-sided foliage shader flips normals on backfaces. Orient
        // the triangles consistently with the crown normal on lit faces.
        const FVector Face=FVector::CrossProduct(Across,Growth);
        if(Face.X*Normal.X+Face.Y*Normal.Y+Face.Z*Normal.Z<0.)
            Triangles.Append({Start,Start+1,Start+2,Start,Start+2,Start+3});
        else
            Triangles.Append({Start,Start+2,Start+1,Start,Start+3,Start+2});
    }
    // A near-field spray is a curved 3 x 3 patch. Its centreline arcs
    // over the twig, the two margins roll away, and the petiole stays
    // anchored to the woody endpoint under wind. Coordinates in metres.
    void LeafSpray(const FVector& Root,const FVector& Across,const FVector& Rise,
                   const FVector& Normal,int32 Tile,double Tone,double Phase,double Flex,double Warm){
        const FVector Up=FVector::UpVector;
        const FVector Side=Across.GetSafeNormal();
        ++BentSprays;
        const double Width=Across.Size();
        const double X=(Tile%2)*.5,Y=(Tile/2)*.5;
        const double Breeze=shsim::ambient::phase(Root.X,Root.Y,Phase);
        const double Light=shsim::ambient::exposure(Root.X,Root.Y,Phase);
        const double Flip=FMath::Sin(Phase*2.84+Rise.X)>0.?1.:-1.;
        const double Curl=.115+.055*FMath::Sin(Phase*2.36);
        const int32 First=Points.Num();
        const bool Reverse=FVector::DotProduct(FVector::CrossProduct(Across,Rise),Normal)>=0.;
        for(int32 J=0;J<3;++J){
            const double T=.5*J;
            const double Arch=.22*Width*T*(1.-T)*4.;
            for(int32 K=-1;K<=1;++K){
                const double U=double(K);
                const double Roll=Width*T*(.105*Flip*U-Curl*U*U);
                const FVector V=Root+Rise*(T-.004)+Across*(U*(.57+.43*T))+Up*(Arch+Roll);
                Points.Add(V*100.);
                Normals.Add((Normal+Side*(.31*U)+Up*(.17+.37*T)).GetSafeNormal());
                // The stem root in T_Bough lands at (256,488) in a 512 tile.
                UV.Emplace(X+.25+Flip*U*.247,Y+.478-.475*T);
                Wind.Emplace(Breeze,Flex*T*(.37+.63*T));
                const float Value=float(FMath::Clamp(Tone*(.65+.43*T+.061*Light-.045*U*U),.20,1.));
                const float Hue=float(Warm+.26*Light+.24*T-.16);
                Tint.Emplace(Value*(.974f+.15f*Hue),Value,Value*(1.008f-.21f*Hue),1.f);
                if(J && K>-1){
                    const int32 D=First+J*3+K+1,C=D-1,B=D-3,A=B-1;
                    if(Reverse)Triangles.Append({A,D,B,A,C,D});
                    else Triangles.Append({A,B,D,A,D,C});
                }
            }
        }
    }

    #include "ShanghaiBankTrees.inl"

    // The caller selects only individually visible specimens. All branches
    // share the existing bark and spray batches; no per-tree components.
    template<class Ground,class Wood>
    void Specimen(const FVector& Base,double Height,double Radius,double P,
                  const Ground& Soil,bool Raised,Wood Stem){
        Avenue<true>(Base,Height,Radius,P,Soil,Raised,Stem);
    }

    // Near the promenade the entire crown is made of cut leaves, without
    // a solid shell behind it. Six shoots emerge from each actual fork.
    template<bool Detailed=false,class Ground,class Wood>
    void Avenue(const FVector& Base,double Height,double Radius,double P,
                const Ground& Soil,bool Raised,Wood Stem){
        const FVector Up=FVector::UpVector;
        auto Point=[&](shsim::TreeJoint V){return Base+FVector(V.x,V.y,V.z);};
        const double Stub=.039*Radius+.027;
        FVector Prior=Base-Up*.43;
        double Thick=Stub*1.89;
        for(double Level:{.071,.279,.494,.744}){
            const FVector End=Point(shsim::leader(Height,Radius,P,Level));
            const double R=Stub*(1.13-1.25*Level);
            Stem(Prior,End,Thick,R,P,Level<.3?(Detailed?12:9):(Detailed?8:6));
            Prior=End;Thick=R;
        }
        // A few flared buttresses prevent a cylindrical trunk meeting a
        // perfectly flat root line. Stop at the grade of each separate toe.
        for(int32 J=0;J<5;++J){
            const double A=P+1.257*J;
            FVector Foot=Base+FVector(FMath::Cos(A),FMath::Sin(A),0.)*(Stub*(2.43+.46*FMath::Sin(A*3.)));
            Foot.Z=(Raised?Base.Z:Soil.Height(Foot.X,Foot.Y))-.084;
            const FVector Heel=Base+Up*(.37+.12*FMath::Cos(A));
            if constexpr(Detailed){
                const FVector Flare=Heel+(Foot-Heel)*.48-Up*.084;
                Stem(Heel,Flare,Stub*.73,Stub*.58,A,6);
                Stem(Flare,Foot,Stub*.60,Stub*.27,A+.31,5);
            } else Stem(Heel,Foot,Stub*.72,.082,A,4);
        }
        const double Warmth=.16+.34*FMath::Sin(P*.79);
        const double Gust=std::fmod(.67*P,6.28318530718);
        shsim::avenueForks(Height,Radius,P,[&](const shsim::ArborFork& B){
            const FVector Joint=Point(B.elbow);
            Stem(Point(B.stem),Joint,Stub*.68,Stub*.38,B.direction,5);
            for(int32 K=0;K<2;++K){
                const FVector End=Point(K?B.inside:B.outside);
                if constexpr(Detailed){
                    // The elbow, knee and end make a tapering scaffold. A
                    // secondary twig grows from the knee toward the gap
                    // between its siblings, below the terminal leaf cloud.
                    const double A=B.direction+(K?.63:-.15);
                    const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                    const FVector Side(-Out.Y,Out.X,0.);
                    const double Turn=K?1.:-1.;
                    const FVector Knee=Joint+(End-Joint)*.53+Side*(.047*Radius*Turn);
                    const FVector Spur=Knee+Side*(Turn*Radius*.18)+Out*(.142*Radius)
                                     +Up*(Height*(.034+.039*FMath::Cos(2.12*A)));
                    Stem(Joint,Knee,Stub*.40,Stub*.266,A,4);
                    Stem(Knee,End,Stub*.275,Stub*.106,A+.43,4);
                    Stem(Knee,Spur,Stub*.191,Stub*.047,A-.48,3);
                    // Place six different sprays across three points on
                    // each scaffold. Keep sky holes between adjacent limbs.
                    const FVector N=(End-Base-Up*(Height*.46)).GetSafeNormal();
                    for(int32 J=0;J<6;++J){
                        const double T=A+J*2.399963+.21*FMath::Sin(A*1.24+J);
                        const FVector Dir(FMath::Cos(T),FMath::Sin(T),0.);
                        const FVector Cross(-Dir.Y,Dir.X,0.);
                        const double Sun=.5+.5*FMath::Sin(T*.89+.4*P);
                        const bool Below=!K && J==1;
                        const FVector Start=(J==1 || J==4)?Spur:J==5?Knee:End;
                        const double Reach=Radius*((J==5?.25:.357)+.088*FMath::Cos(1.49*T));
                        const double Rise=Height*(Below?-.069:.128+.036*K+.061*Sun);
                        const FVector Growth=Dir*Reach+Up*Rise;
                        const double Width=Radius*((J<2?.352:.281)+.082*FMath::Cos(T*1.31));
                        const double GustPhase=Gust+.22*FMath::Sin(T)+.27*K;
                        const double Tone=B.light*(J==5?.82:.91+.17*Sun)*(Below?.87:1.);
                        const double Warm=Warmth+.12*Sun-.13*K;
                        const FVector Facing=N*.67+Dir*.48+Up*(.20+.29*Sun);
                        const int32 Tile=J==4 && FMath::Sin(T*3.12)>.35?2:B.tile;
                        if(J<2)
                            LeafSpray(Start,Cross*Width,Growth,Facing,Tile,Tone,
                                      GustPhase,1.63+1.45*Sun,Warm);
                        else
                            Card(Start-Growth*.044,(Cross+Dir*(.21*FMath::Cos(T)))*Width,
                                 Growth,Facing,Tile,.34*Width*FMath::Sin(T*1.7),Tone,
                                 GustPhase,1.7+1.95*Sun,Warm);
                    }
                } else {
                    Stem(Joint,End,Stub*.395,Stub*.108,B.direction,4);
                    for(int32 J=0;J<6;++J){
                        const double T=B.direction+J*2.399963+K*1.724;
                        const double A=T+.29*FMath::Sin(T*1.11+P);
                        const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                        const FVector Side(-Out.Y,Out.X,0.);
                        // Outboard tips droop along the underside of lateral
                        // boughs. Inner shoots continue upwards into the light.
                        const double Rise=Height*((!K && J==1?-.052:.154)+.054*FMath::Sin(T*.87)+.037*K);
                        const double Reach=Radius*(.358+.125*FMath::Sin(T*1.67));
                        const double Width=Radius*(.307+.077*FMath::Cos(T*1.91));
                        const FVector Growth=Up*Rise+Out*Reach;
                        const FVector Start=J==0?Joint*.55+End*.45:End;
                        const double Bias=.31*FMath::Sin(1.37*A);
                        const double Aloft=.51+.51*FMath::Cos(T*.73);
                        const FVector N=(End-Base-Up*(Height*.45)).GetSafeNormal();
                        Card(Start-Growth*.045,(Side+Out*Bias)*Width,Growth,
                             N*.72+Out*.43+Up*(.21+.38*Aloft),B.tile,
                             Width*(.36*FMath::Cos(T)),B.light*(.87+.22*Aloft),
                             Gust+.27*FMath::Sin(A)+.23*K,1.94+1.97*Aloft,Warmth);
                    }
                }
            }
        });
        if(Raised)return;
        // Low shrubs take their ground height from the base of each stem.
        // Leave the trunk itself visible between the groups.
        for(int32 J=0;J<20;++J){
            const double A=P+(J/5)*1.71+.21*(J%5);
            const double T=P+J*2.399963;
            const FVector Out(FMath::Cos(T),FMath::Sin(T),0.),Side(-Out.Y,Out.X,0.);
            const double R=Radius*(.61+.148*FMath::Cos(T));
            FVector Root=Base+FVector(FMath::Cos(A),FMath::Sin(A),0.)*R;
            Root.Z=Soil.Height(Root.X,Root.Y)-.096;
            if(FMath::Abs(Root.Z-Base.Z)>1.12)continue;
            const double W=.64+.18*FMath::Cos(T*.85);
            const double Rise=.83+.32*FMath::Sin(A*1.54)+.21*FMath::Sin(T);
            Card(Root,Side*W,Up*Rise+Out*.36,Out*.56+Up*.85,J%2,
                 .12*FMath::Sin(T*1.59),.64+.111*FMath::Sin(T),Gust+.18*J,.92,.08);
        }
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
        if(Height<=2.){
            // A clipped hedge beside the approach pavement. Follow the
            // actual ground under each separate plant, not the hedge centre.
            for(int32 J=0;J<16;++J){
                const double A=P+2.399963*J;
                const double R=Width*(.34+.32*FMath::Cos(A*.72));
                FVector Foot=Base+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R*.62,0.);
                const FVector Axis(FMath::Cos(A+.32),FMath::Sin(A+.32),0.);
                Foot.Z=Soil.Height(Foot.X,Foot.Y)-.12;
                if(FMath::Abs(Foot.Z-Base.Z)>.91)continue;
                const FVector Across(-Axis.Y,Axis.X,0.);
                const double Raise=Height*(.96+.21*FMath::Sin(P+J*1.37));
                Card(Foot,Across*(.77+.22*FMath::Cos(A)),FVector::UpVector*Raise+Axis*.54,
                     Axis*.73+FVector::UpVector*.86,J%2,.13*FMath::Cos(A),
                     .64+.116*FMath::Sin(A*1.07),A,.61,.06);
            }
            return;
        }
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
            // Widen distant edge silhouettes in the existing batch. Leave
            // soil-hugging shrubs and the cut hedge on their measured beds.
            const double Spread=B.z>0.?1.+.117*FMath::SmoothStep(60.,119.,D):1.;
            const double Light=B.z>0.?L*(.805+.107*FMath::SmoothStep(.36,.82,B.z/Height)):L;
            Card(Root,Across*Spread,Growth,Normal,Tile,Bend,Light,B.phase,B.flex,B.warmth);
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
            UE_LOG(LogTemp,Display,TEXT("Shanghai foliage section %d cards %d"),Slot,(Points.Num()-9*BentSprays)/4+BentSprays);
        }
    }
};
