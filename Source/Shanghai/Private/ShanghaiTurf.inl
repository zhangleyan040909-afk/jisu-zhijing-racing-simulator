// The camera can fly far from the vehicle. Centre the local contact map on
// the car during play and keep the last map visible during photo inspection.
void AShanghaiCircuit::TrackTraffic(const shsim::Drive& Drive,const shsim::RaceControl& Race,bool bDriving)
{
    const auto& Player=Drive.car;
    static const FName Watch(TEXT("CrowdCar"));
    if(CrowdWeather)CrowdWeather->SetVectorParameterValue(Watch,
        FLinearColor(float(Player.x*100.),float(Player.y*100.),bDriving?float(FMath::Abs(Player.speed)):0.f,1.f));

    // Nearest *moving* rival supplies an immediate slipstream gust.
    // All five can leave independent wheel marks, including behind the car.
    double Best=58.*58.;
    FLinearColor Leader(0.f,0.f,0.f,0.f);
    if(bDriving && Race.showField())for(const auto& Rival:Race.bots){
        const auto& Car=Rival.car;
        const double Dist=FMath::Square(Car.x-Player.x)+FMath::Square(Car.y-Player.y);
        if(Dist<Best && Car.speed>2.){
            Best=Dist;Leader=FLinearColor(float(Car.x),float(Car.y),float(Car.yaw+7.),1.f);
        }
    }
    static const FName Passing(TEXT("VergePassing"));
    if(bActiveVerge)for(auto* Layer:{BladeWeather.Get(),TuftWeather.Get()})
        if(Layer)Layer->SetVectorParameterValue(Passing,Leader);

    const auto& History=Drive.history;
    const double Now=History.elapsed();
    if(TurfSession!=History.session){TurfNext=-1.;TurfSession=History.session;}
    if(TurfNext>Now || (!History.sward.count() && !bTurfBound))return;
    TurfNext=Now+.08;
    constexpr int32 N=8,Size=shsim::Sward::Size*N;
    const int32 X=FMath::FloorToInt(Player.x/8.)-N/2,Y=FMath::FloorToInt(Player.y/8.)-N/2;
    const bool bActive=History.sward.nearby(X,Y,N);
    if(!bActive && !bTurfBound)return;
    if(bActive){
        if(!TurfTexture){
            TurfTexture=UTexture2D::CreateTransient(Size,Size,PF_G8);
            if(!TurfTexture)return;
            TurfTexture->SRGB=false;TurfTexture->Filter=TF_Bilinear;
            TurfTexture->AddressX=TA_Clamp;TurfTexture->AddressY=TA_Clamp;
            TurfTexture->NeverStream=true;
            TurfTexture->UpdateResource();
        }
        auto* Pixels=new uint8[Size*Size];
        History.sward.raster(X,Y,N,Now,Pixels);
        auto* Region=new FUpdateTextureRegion2D(0,0,0,0,Size,Size);
        TurfTexture->UpdateTextureRegions(0,1,Region,Size,1,Pixels,
            [](uint8* Data,const FUpdateTextureRegion2D* R){delete[] Data;delete R;});
    }
    const FLinearColor Rect(float(X*8),float(Y*8),bActive?1.f/64.f:0.f,1.f);
    static const FName Tile(TEXT("SwardMap")),Bounds(TEXT("SwardRect"));
    for(auto* Layer:{BladeWeather.Get(),TuftWeather.Get(),
            Cast<UMaterialInstanceDynamic>(Pavement->GetMaterial(0)),
            Cast<UMaterialInstanceDynamic>(Pavement->GetMaterial(15))})if(Layer){
        if(bActive)Layer->SetTextureParameterValue(Tile,TurfTexture);
        Layer->SetVectorParameterValue(Bounds,Rect);
    }
    bTurfBound=bActive;
}
