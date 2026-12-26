// A still shot uses the real game camera, not a second scene or a UI overlay.
void AShanghaiCar::SetPhotoView(double Yaw,double Lift,double Magnification)
{
    PhotoYaw=FMath::UnwindDegrees(Yaw);
    PhotoLift=FMath::Clamp(Lift,29.,510.);
    PhotoZoom=FMath::Clamp(Magnification,.54,1.65);
    const double A=FMath::DegreesToRadians(PhotoYaw);
    if(PhotoSite!=0) {
        // Paddock landmarks in world metres. Orbit around a fixed architectural
        // feature independent of the frozen car's orientation or session mode.
        struct FLocation { FVector Eye,Focus; double Lens; };
        static const FLocation Sites[]={
            {{210.,260.,66.},{0.,85.,12.},68.},
            {{65.,169.,12.},{15.,147.,8.},66.},
            {{-169.,-5.,21.},{-21.,1.4,8.},72.}
        };
        const FLocation& Place=Sites[PhotoSite-1];
        const FVector Ray=Place.Eye-Place.Focus;
        FVector Station=Place.Focus+FVector(Ray.X*FMath::Cos(A)-Ray.Y*FMath::Sin(A),
            Ray.X*FMath::Sin(A)+Ray.Y*FMath::Cos(A),Ray.Z*(.64+PhotoLift*.003));
        Station.Z=FMath::Max(Station.Z,8.);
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
    if(Press(EKeys::F3) || (bPhoto && Press(EKeys::Escape))) {
        bPhoto=!bPhoto;
        PhotoSite=0;
        ReleaseControls();
        AdjustCamera();
        if(bPhoto)SetPhotoView(bGarage?42.:145.,123.,1.);
        return true;
    }
    if(!bPhoto)return false;
    if(Press(EKeys::F4)) {
        PhotoSite=(PhotoSite+1)%4;
        SetPhotoView(PhotoSite?0.:bGarage?42.:145.,120.,1.);
        return true;
    }
    const auto Down=[PC](const FKey& K){return int32(PC->IsInputKeyDown(K));};
    const double Rate=FMath::Min(.05f,Dt)*(Down(EKeys::LeftShift)?.26:1.);
    const double Orbit=Rate*60.*(Down(EKeys::E)-Down(EKeys::Q));
    const double Rise=Rate*155.*(Down(EKeys::Up)-Down(EKeys::Down));
    const int Step=int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown));
    SetPhotoView(PhotoYaw+Orbit,PhotoLift+Rise,PhotoZoom+.065*Step);
    if(Press(EKeys::F9) && !FScreenshotRequest::IsScreenshotRequested()) {
        const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Photos"));
        IFileManager::Get().MakeDirectory(*Dir,true);
        const FString File=FDateTime::Now().ToString(TEXT("Shanghai-%Y%m%d-%H%M%S-%s.png"));
        FScreenshotRequest::RequestScreenshot(Dir/File,false,false);
    }
    return true;
}
