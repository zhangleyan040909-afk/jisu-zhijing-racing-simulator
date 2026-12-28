// Hide only the selected wheel skin during a paused mechanical inspection.
// Do not detach it, alter suspension state, or override a pit crew's visibility.
void AShanghaiCar::SetInspection(int32 Index)
{
    if(InspectWheel==Index)return;
    if(Wheels.IsValidIndex(InspectWheel))
        Wheels[InspectWheel]->SetVisibility(bInspectVisible);
    InspectWheel=INDEX_NONE;
    if((Index==0 || Index==2) && Wheels.IsValidIndex(Index) && bPhoto)
    {
        InspectWheel=Index;
        bInspectVisible=Wheels[Index]->IsVisible();
        Wheels[Index]->SetVisibility(false);
    }
}

// A still shot uses the real game camera, not a second scene or a UI overlay.
void AShanghaiCar::SetPhotoView(double Yaw,double Lift,double Magnification)
{
    PhotoYaw=FMath::UnwindDegrees(Yaw);
    PhotoLift=FMath::Clamp(Lift,29.,510.);
    PhotoZoom=FMath::Clamp(Magnification,.54,1.65);
    const double A=FMath::DegreesToRadians(PhotoYaw);
    if(Wheels.IsValidIndex(InspectWheel))
    {
        const FVector Hub=Calipers[InspectWheel]->GetRelativeLocation();
        const double B=FMath::DegreesToRadians(FMath::Clamp(PhotoYaw,-76.,40.)+33.);
        const FVector Aim=Hub+FVector(0.,1.,0.);
        const FVector Eye=Aim+FVector(84.*FMath::Sin(B),-84.*FMath::Cos(B),12.+(PhotoLift-120.)*.115);
        Camera->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
        Camera->SetFieldOfView(float(52./PhotoZoom));
        return;
    }
    if(PhotoSite==-8 && Calipers.IsValidIndex(0))
    {
        // Ground-level inspection. Follow the upright, never the spinning
        // rim, so the loaded shoulder does not rotate the camera.
        const FTransform Hub=Calipers[0]->GetRelativeTransform();
        const FVector Aim=Hub.TransformPosition(FVector(0.,-9.,-24.));
        const FVector Boom=FRotator(0.,FMath::Clamp(PhotoYaw,-50.,52.),0.).RotateVector(
            FVector(53.,-124.,1.+(PhotoLift-120.)*.085));
        const FVector Eye=Aim+Hub.TransformVectorNoScale(Boom);
        Camera->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
        Camera->SetFieldOfView(float(37./PhotoZoom));
        return;
    }
    if(PhotoSite<=-4 && PhotoSite>=-7)
    {
        // J cycles through four live, vehicle-relative inspection angles.
        struct FContactAngle { FVector Eye,Aim;double Lens; };
        static const FContactAngle Views[]={
            {{338.,-180.,66.},{182.,-80.,38.},31.},
            {{415.,-565.,115.},{-25.,0.,33.},53.},
            {{-832.,-225.,78.},{-246.,0.,33.},49.},
            {{-498.,-293.,95.},{-109.,5.,27.},58.}
        };
        const auto& V=Views[-PhotoSite-4];
        const FVector Eye=V.Aim+FRotator(0.,PhotoYaw,0.).RotateVector(V.Eye-V.Aim)+FVector(0.,0.,(PhotoLift-120.)*.4);
        Camera->SetRelativeLocationAndRotation(Eye,(V.Aim-Eye).Rotation());
        Camera->SetFieldOfView(float(V.Lens/PhotoZoom));
        return;
    }
    if(PhotoSite==-2 || PhotoSite==-3) {
        // Low left rear contact patch, then the helmet restraint.
        const bool bRoad=PhotoSite==-2;
        const FVector Aim=bRoad?FVector(-173.,-92.,8.):FVector(-8.,-6.,85.);
        const double B=FMath::DegreesToRadians(FMath::Clamp(PhotoYaw,-49.,49.)+(bRoad?-27.:31.));
        const double Range=bRoad?151.:172.;
        const FVector Eye=Aim+FVector(Range*FMath::Sin(B),-Range*FMath::Cos(B),
            (bRoad?15.:51.)+(PhotoLift-120.)*.18);
        Camera->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
        Camera->SetFieldOfView(float((bRoad?53.:41.)/PhotoZoom));
        return;
    }
    if(PhotoSite==-1) {
        // Vehicle-relative oblique detail view, also usable on a banked turn.
        const double B=FMath::DegreesToRadians(FMath::Clamp(PhotoYaw,-65.,65.)+23.);
        const FVector Aim(-28.,-39.,55.);
        const FVector Eye=Aim+FVector(287.*FMath::Sin(B),-287.*FMath::Cos(B),63.+(PhotoLift-120.)*.52);
        Camera->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
        Camera->SetFieldOfView(float(54./PhotoZoom));
        return;
    }
    if(PhotoSite>=42 && PhotoSite<42+int32(UE_ARRAY_COUNT(ShanghaiAtlas::Views))){
        const auto& Site=ShanghaiAtlas::Views[PhotoSite-42];
        const FVector Ray=Site.Eye-Site.Target;
        const FVector Eye=Site.Target+FVector(Ray.X*FMath::Cos(A)-Ray.Y*FMath::Sin(A),
            Ray.X*FMath::Sin(A)+Ray.Y*FMath::Cos(A),Ray.Z+(PhotoLift-120.)*.006);
        Camera->SetWorldLocationAndRotation(Eye*100.,(Site.Target-Eye).Rotation());
        Camera->SetFieldOfView(float(Site.Fov/PhotoZoom));
        return;
    }
    if(PhotoSite>=30 && PhotoSite<=41){
        struct FStop {double S,D,H,LookS,LookD,LookH,Lens;};
        static constexpr FStop Stops[]={
            {664.4,10.25,.15,665.55,10.55,.045,40.},
            {662.2,11.38,.21,665.8,10.11,.24,57.},
            {447.,-5.6,1.23,479.,-11.6,1.98,69.},
            {610.,3.3,1.3,615.1,16.,1.18,71.},
            {815.,-4.2,1.02,822.,-14.,1.13,69.},
            {932.52,-10.37,.187,935.3,-10.42,.129,51.},
            {933.,-11.8,.66,982.,-4.,1.52,65.},
            {396.,-61.6,5.2,414.,-73.1,5.5,64.},
            {555.,-8.,4.2,609.,-29.,2.41,66.},
            {3110.,-7.1,.49,3128.,-11.,1.02,62.},
            {199.,-257.,18.,113.,-95.,11.,61.},
            {616.,234.,99.,498.,110.,2.6,70.}};
        const auto& V=Stops[PhotoSite-30];
        auto WorldPoint=[&](double S,double D,double H){
            if(PhotoSite==37 || PhotoSite>=40)return FVector(S,D,H);
            const auto P=Drive.track.at(S);
            return FVector(P.x-FMath::Sin(P.yaw)*D,P.y+FMath::Cos(P.yaw)*D,shsim::surfaceAt(S,D).z+H);
        };
        const FVector Target=WorldPoint(V.LookS,V.LookD,V.LookH);
        const FVector Base=WorldPoint(V.S,V.D,V.H),Ray=Base-Target;
        FVector Eye=Target+FVector(Ray.X*FMath::Cos(A)-Ray.Y*FMath::Sin(A),
                                   Ray.X*FMath::Sin(A)+Ray.Y*FMath::Cos(A),Ray.Z);
        Eye.Z+=(PhotoLift-120.)*FMath::Clamp(V.H*.004,.001,.045);
        Camera->SetWorldLocationAndRotation(Eye*100.,(Target-Eye).Rotation());
        Camera->SetFieldOfView(float(V.Lens/PhotoZoom));
        return;
    }
    if(PhotoSite>=13 && PhotoSite<=29){
        struct FDetailView { FVector Eye,Focus; double Lens; };
        static const FDetailView Views[]={
            {{165.,-460.,1490.},{56.,134.,0.},77.},
            {{322.,-547.,147.},{141.,-362.,4.3},67.},
            {{199.,-257.,18.},{113.,-95.,11.},61.},
            {{140.,944.,312.},{405.,699.,1.},73.},
            {{-302.,-42.,11.},{-208.,2.,25.},61.},
            {{168.,-102.,5.6},{101.,-54.,8.5},68.},
            {{-31.52,-14.53,3.04},{-29.,-15.98,3.04},45.},
            {{93.,-2.81,.42},{114.,-1.46,.72},68.},
            {{-165.,0.,13.},{-143.,-22.,29.},60.},
            {{-51.,16.,6.3},{-21.,30.,8.6},60.},
            {{477.,153.,9.18},{481.,109.,4.91},68.},
            {{616.,234.,99.},{498.,110.,2.6},70.},
            {{-39.8,11.5,2.05},{-39.,23.,1.84},77.},
            {{-36.55,17.05,1.57},{-35.75,25.3,1.67},72.},
            {{-42.7,17.35,1.66},{-41.75,26.2,1.76},71.},
            {{-58.5,2.5,3.45},{-23.,-17.5,11.3},61.},
            {{-61.,-2.4,2.27},{8.,1.,5.9},56.}
        };
        static_assert(UE_ARRAY_COUNT(Views)==17);
        const auto& Shot=Views[PhotoSite-13];
        const FVector Ray=Shot.Eye-Shot.Focus;
        FVector Eye=Shot.Focus+FVector(Ray.X*FMath::Cos(A)-Ray.Y*FMath::Sin(A),
            Ray.X*FMath::Sin(A)+Ray.Y*FMath::Cos(A),0.);
        Eye.Z=Shot.Eye.Z*(.64+PhotoLift*.003);
        Camera->SetWorldLocationAndRotation(Eye*100.,(Shot.Focus-Eye).Rotation());
        Camera->SetFieldOfView(float(Shot.Lens/PhotoZoom));
        return;
    }
    if(PhotoSite>=9 && PhotoSite<=12){
        // Eye and aim in metres along, away from and above the track at S.
        // All four views share the camera and the live time of day.
        struct FSurvey {double S,Side; FVector Focus,Eye; double Lens;};
        static const FSurvey Stops[]={
            {3930.,1.,{1.,25.9,6.91},{-19.,9.,10.6},67.},
            {435.,-1.,{-1.9,25.4,2.12},{9.,13.3,7.26},66.},
            {1592.,-1.,{6.,-3.,3.},{-66.,-49.,42.},76.},
            {4532.,-1.,{36.,16.,3.6},{0.,17.65,2.2},63.}
        };
        static_assert(UE_ARRAY_COUNT(Stops)==4);
        const auto& Site=Stops[PhotoSite-9];
        const auto Axis=Drive.track.at(Site.S);
        const FVector X=FVector(FMath::Cos(Axis.yaw),FMath::Sin(Axis.yaw),0.)*Site.Side;
        const FVector Y(-X.Y,X.X,0.);
        const FVector Base(Axis.x,Axis.y,shsim::surfaceAt(Axis.station,Site.Side*Site.Focus.Y).z);
        const FVector Aim=Base+X*Site.Focus.X+Y*Site.Focus.Y+FVector::UpVector*Site.Focus.Z;
        const FVector Ray=Site.Eye-Site.Focus;
        FVector Eye=Aim+X*(Ray.X*FMath::Cos(A)-Ray.Y*FMath::Sin(A))
            +Y*(Ray.X*FMath::Sin(A)+Ray.Y*FMath::Cos(A));
        Eye.Z=Base.Z+Site.Eye.Z*(.64+PhotoLift*.003);
        Camera->SetWorldLocationAndRotation(Eye*100.,(Aim-Eye).Rotation());
        Camera->SetFieldOfView(float(Site.Lens/PhotoZoom));
        return;
    }
    if(PhotoSite>0 && PhotoSite<=8) {
        // Paddock landmarks in world metres. Orbit around a fixed architectural
        // feature independent of the frozen car's orientation or session mode.
        struct FLocation { FVector Eye,Focus; double Lens; };
        static const FLocation Sites[]={
            {{210.,260.,66.},{0.,85.,12.},68.},
            {{65.,169.,12.},{15.,147.,8.},66.},
            {{-169.,-5.,21.},{-21.,1.4,8.},72.},
            {{35.,-102.,24.},{-15.,-53.,14.},73.},
            {{-72.,7.,6.},{-14.,-27.,22.},79.},
            {{-36.,-13.65,3.26},{-29.,-15.98,2.95},55.},
            {{-40.4,13.9,2.28},{-35.8,21.1,2.47},69.},
            {{-84.,8.2,11.8},{-20.,21.1,8.9},66.}
        };
        static_assert(UE_ARRAY_COUNT(Sites)==8);
        const FLocation& Place=Sites[PhotoSite-1];
        const FVector Ray=Place.Eye-Place.Focus;
        FVector Station=Place.Focus+FVector(Ray.X*FMath::Cos(A)-Ray.Y*FMath::Sin(A),
            Ray.X*FMath::Sin(A)+Ray.Y*FMath::Cos(A),Ray.Z*(.64+PhotoLift*.003));
        Station.Z=FMath::Max(Station.Z,PhotoSite>3?1.25:8.);
        Camera->SetWorldLocationAndRotation(Station*100.,(Place.Focus-Station).Rotation());
        Camera->SetFieldOfView(float(Place.Lens/PhotoZoom));
        return;
    }
    const double Radius=bGarage?(635.+126.*FMath::Abs(FMath::Sin(A))):(770.+124.*FMath::Abs(FMath::Sin(A)));
    const FVector Target(15.,0.,49.);
    const FVector Eye(Radius*FMath::Cos(A),Radius*FMath::Sin(A),PhotoLift);
    Camera->SetRelativeLocationAndRotation(Eye,(Target-Eye).Rotation());
    Camera->SetFieldOfView(float((bGarage?49.:43.)/PhotoZoom));
}
bool AShanghaiCar::PhotoInput(APlayerController* PC,float Dt)
{
    if(bSettings || (Screen!=EDriveScreen::Racing && Screen!=EDriveScreen::Select))return false;
    const auto Press=[PC](const FKey& K){return PC->WasInputKeyJustPressed(K);};
    if(Press(EKeys::F3) || (bPhoto && (Press(EKeys::Escape)||Press(EKeys::RightMouseButton)))) {
        SetInspection(INDEX_NONE);
        bPhoto=!bPhoto;
        FreezeSprays(bPhoto || bHolding || bSettings);
        PhotoSite=0;
        ReleaseControls();
        AdjustCamera();
        if(bPhoto)SetPhotoView(bGarage?42.:145.,123.,1.);
        return true;
    }
    if(!bPhoto)return false;
    if(Press(EKeys::F5)) {
        PhotoSite=0;
        SetInspection(InspectWheel==0?2:InspectWheel==2?INDEX_NONE:0);
        SetPhotoView(InspectWheel==INDEX_NONE?(bGarage?42.:145.):0.,120.,1.);
        return true;
    }
    if(Press(EKeys::I)){
        SetInspection(INDEX_NONE);
        constexpr int32 LastAtlas=41+int32(UE_ARRAY_COUNT(ShanghaiAtlas::Views));
        PhotoSite=PhotoSite>=42 && PhotoSite<LastAtlas?PhotoSite+1:PhotoSite==LastAtlas?0:42;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    if(Press(EKeys::U)){
        SetInspection(INDEX_NONE);
        PhotoSite=PhotoSite>=30 && PhotoSite<41?PhotoSite+1:PhotoSite==41?0:30;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    if(Press(EKeys::K)) {
        SetInspection(INDEX_NONE);
        PhotoSite=PhotoSite>=25 && PhotoSite<29?PhotoSite+1:PhotoSite==29?0:25;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    if(Press(EKeys::F10)) {
        SetInspection(INDEX_NONE);
        PhotoSite=PhotoSite>=13 && PhotoSite<24?PhotoSite+1:PhotoSite==24?0:13;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    if(Press(EKeys::F8)) {
        SetInspection(INDEX_NONE);
        PhotoSite=PhotoSite>=9 && PhotoSite<12?PhotoSite+1:PhotoSite==12?0:9;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    if(Press(EKeys::J)) {
        SetInspection(INDEX_NONE);
        PhotoSite=PhotoSite<=-4 && PhotoSite>-8?PhotoSite-1:PhotoSite==-8?0:-4;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    if(Press(EKeys::F7)) {
        SetInspection(INDEX_NONE);
        PhotoSite=PhotoSite==-2?-3:PhotoSite==-3?7:PhotoSite==7?8:PhotoSite==8?0:-2;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    if(Press(EKeys::F6)) {
        SetInspection(INDEX_NONE);
        PhotoSite=PhotoSite==-1?4:PhotoSite>=4 && PhotoSite<6?PhotoSite+1:PhotoSite==6?0:-1;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    if(Press(EKeys::F4)) {
        SetInspection(INDEX_NONE);
        PhotoSite=PhotoSite<0 || PhotoSite>3?1:(PhotoSite+1)%4;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    const auto Down=[PC](const FKey& K){return int32(PC->IsInputKeyDown(K));};
    const double Rate=FMath::Min(.05f,Dt)*(Down(EKeys::LeftShift)?.26:1.);
    const double Orbit=Rate*60.*(Down(EKeys::E)-Down(EKeys::Q));
    const double Rise=Rate*155.*(Down(EKeys::Up)-Down(EKeys::Down));
    const int Step=int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown));
    const double AimYaw=InspectWheel!=INDEX_NONE?FMath::Clamp(PhotoYaw+Orbit,-76.,40.):
        PhotoSite<0?FMath::Clamp(PhotoYaw+Orbit,-65.,65.):PhotoYaw+Orbit;
    SetPhotoView(AimYaw,PhotoLift+Rise,PhotoZoom+.065*Step);
    if(Press(EKeys::F9) && !FScreenshotRequest::IsScreenshotRequested()) {
        const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Photos"));
        IFileManager::Get().MakeDirectory(*Dir,true);
        const FString File=FDateTime::Now().ToString(TEXT("Shanghai-%Y%m%d-%H%M%S-%s.png"));
        FScreenshotRequest::RequestScreenshot(Dir/File,false,false);
    }
    return true;
}
