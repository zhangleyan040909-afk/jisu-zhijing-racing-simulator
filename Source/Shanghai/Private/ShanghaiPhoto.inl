// A still shot uses the real game camera, not a second scene or a UI overlay.
void AShanghaiCar::SetPhotoView(double Yaw,double Lift,double Magnification)
{
    PhotoYaw=FMath::UnwindDegrees(Yaw);
    PhotoLift=FMath::Clamp(Lift,29.,510.);
    PhotoZoom=FMath::Clamp(Magnification,.54,1.65);
    const double A=FMath::DegreesToRadians(PhotoYaw);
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
        ReleaseControls();
        AdjustCamera();
        if(bPhoto)SetPhotoView(bGarage?42.:145.,123.,1.);
        return true;
    }
    if(!bPhoto)return false;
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
