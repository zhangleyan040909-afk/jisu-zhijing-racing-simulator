// Clustered crown and grass geometry uses a shared masked texture atlas.
// Vertex normals follow the crown rather than the individual branch planes.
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
            UV.Emplace(X+(Side<0.?.003:.497),Y+(Tip?.003:.497));
            Wind.Emplace(Phase,Tip?Flex:0.);
            const float V=float(L*(Tip?1.:.64));
            Tint.Emplace(V*(.945f+.094f*float(Warmth)),V,V*((Tile==2?1.f:.89f)-.123f*float(Warmth)),1.f);
        }
        Triangles.Append({Start,Start+2,Start+1,Start,Start+3,Start+2});
    }
    void Tree(const FVector& Base,double Height,double Width,double P,double D) {
        shsim::foliage(Height,Width,P,D,[&](const shsim::Spray& B) {
            const FVector Out(FMath::Cos(B.azimuth),FMath::Sin(B.azimuth),0.);
            const FVector Side(-Out.Y,Out.X,0.);
            const FVector Root=Base+FVector(B.x,B.y,B.z);
            Card(Root,Side*B.halfWidth,Out*B.reach+FVector::UpVector*B.lift,
                Out*.83+FVector::UpVector*.43,B.tile,B.halfWidth*B.tilt,
                B.brightness,B.phase,B.flex,B.warmth);
            // Give the upward and low boughs a second plane so they retain
            // their volume near grazing angles. Both share a tip phase.
            // Break the long lateral hedge into small clumps. Tall seed
            // stems grow only on the uncut bank beyond the service verge.
            const double Angle=P*2.39+B.phase*.7;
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
                Card(Root, (Side*.48+Out*.79)*B.halfWidth,Out*(B.reach*.62)+FVector::UpVector*(B.lift*.951),
                     Out*.71-Side*.58+FVector::UpVector*.55,(B.tile+1)%3,-B.halfWidth*B.tilt,
                     B.brightness*.87,B.phase,B.flex,B.warmth);
            }
        });
    }
    void Grass(const shsim::Circuit& Circuit) {
        for(int32 I=0; I<shsim::Circuit::Length;++I) for(int32 Side : {-1,1}) {
            if((Side>0 && shsim::pitPavement(I)) || shsim::hasRunoff(I,Side))continue;
            const auto A=Circuit.at(I), B=Circuit.at(I+1.);
            auto Edge=[&](const shsim::TrackPoint& P,double R) {
                const bool bPlain=shsim::kerbZone(P.station,Side)<.001;
                const double L=bPlain?shsim::surfaceAt(P.station,0.).halfWidth+1.44:10.40;
                return At(P,Side*(L+R),-.012);
            };
            const bool Transition=(shsim::kerbZone(A.station,Side)>.0)!=(shsim::kerbZone(B.station,Side)>.0);
            if(Transition)continue;
            // Mown strip, uneven second row and intermittent groups set
            // back from the track. Keep root wind at zero and vary heights
            // over several metres so they never read as a second white line.
            const double Patch=FMath::Sin(I*.323+Side*4.)+.47*FMath::Sin(I*.147-1.3*Side);
            const int32 Rows=Patch>.36 ? 3 : Patch<-.97 ? 1 : 2;
            for(int32 Row=0;Row<Rows;Row++){
                const double T=I*2.39996+Row*3.59+Side*1.89;
                const double D=.063+(.286+.104*Row)*Row+.097*FMath::Cos(T);
                const FVector L=Edge(A,D),R=Edge(B,D+.14*FMath::Sin(T));
                const FVector Right(-FMath::Sin(A.yaw),FMath::Cos(A.yaw),0.);
                const double Height=.048+.021*Row+.012*Patch+.014*FMath::Cos(T);
                const double Tone=.48+.071*Row+.092*FMath::Sin(T)+.036*Patch;
                const double Reach=.48+.087*FMath::Sin(3.41*T);
                const FVector Mid=L+(R-L)*(.5+.19*FMath::Sin(T));
                Card(Mid,(R-L)*(Reach*Side),FVector::UpVector*Height+Right*(.022*Side),
                    FVector::UpVector-Right*(Side*.19),3,.008*FMath::Cos(T),Tone*.82,FMath::Sin(T)*3.1,.35+.12*Row,.21*FMath::Cos(T));
                // Fan out short tuft clusters on the transverse slope. Each
                // foot is sampled from the road rather than hovering over it.
                if(Row==0 || (Patch>.12 && Row==1)){
                    const FVector Along=(R-L).GetSafeNormal();
                    for(int32 J=0;J<2;++J){
                        const double Seed=T*2.13+J*2.71;
                        const double Azimuth=.35+.61*FMath::Sin(Seed);
                        const double U=.15+.47*J+.115*FMath::Cos(Seed);
                        const auto P=Circuit.at(I+U);
                        const FVector Foot=Edge(P,D+.21+.086*FMath::Sin(Seed*2.17));
                        const FVector Width=Along*FMath::Cos(Azimuth)+Right*FMath::Sin(Azimuth);
                        const double Lush=.7+.19*FMath::Cos(Seed)+.083*Patch;
                        Card(Foot,Width*(.179+.077*Lush),
                            FVector::UpVector*(.023+Height*Lush)+Along*(.019*FMath::Sin(Seed)),
                            FVector::UpVector-Right*(Side*.24),3,.009*FMath::Sin(Seed),
                            Tone*(.55+.28*Lush),T*.81+.35*J,.46,.31*FMath::Sin(Seed));
                    }
                }
                if(Row==Rows-1 && Patch>-.83){
                    const double Outer=Side*(I>5184 || I<277 ? 12.68 : 18.61);
                    const FVector Root=At(Circuit.at(I+.52),Outer,-.024);
                    const FVector Axis=(R-L).GetSafeNormal();
                    const double Bank=.151+.046*FMath::Sin(T*.43)+.039*Patch;
                    Card(Root,Axis*.63,FVector::UpVector*Bank-Right*(Side*.069),
                         FVector::UpVector*.5-Right*Side,3,.019*FMath::Cos(T),
                         Tone*.52,T*.77,.97,.32);
                }
            }
        }
    }
    void Upload(UProceduralMeshComponent* Target,int32 Slot,UMaterialInterface* Material) const {
        if(!Material||!Points.Num())return;
        Target->CreateMeshSection_LinearColor(Slot,Points,Triangles,Normals,UV,Wind,
            TArray<FVector2D>(),TArray<FVector2D>(),Tint,TArray<FProcMeshTangent>(),false,false);
        Target->SetMaterial(Slot,Material);
        UE_LOG(LogTemp,Display,TEXT("Shanghai foliage section %d cards %d"),Slot,Points.Num()/4);
    }
};
