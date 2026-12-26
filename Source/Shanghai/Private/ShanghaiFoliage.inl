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
            for(int32 Row=0;Row<2;Row++){
                const double T=I*2.39996+Row*3.59+Side*1.89;
                const double D=.29*Row+.043*FMath::Cos(T);
                const FVector L=Edge(A,D),R=Edge(B,D+.073*FMath::Sin(T));
                const FVector Right(-FMath::Sin(A.yaw),FMath::Cos(A.yaw),0.);
                Card((L+R)*.5,(R-L)*(.69*Side),FVector::UpVector*(.078+.018*FMath::Cos(T))+Right*(.029*Side),
                    FVector::UpVector-Right*(Side*.19),3,.006*FMath::Cos(T),.71+.09*FMath::Sin(T),FMath::Sin(T)*3.1,.44);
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
