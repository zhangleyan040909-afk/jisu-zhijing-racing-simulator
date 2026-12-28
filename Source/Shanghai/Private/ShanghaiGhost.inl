#include "Components/SceneCaptureComponent2D.h"
// Depth-tested, unlit wire silhouette. It never becomes a racing actor.
void AShanghaiCar::BuildGhost()
{
    using ShanghaiCoachwork::Tube;
    GhostMesh=NewObject<UProceduralMeshComponent>(this);
    GhostMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GhostMesh->SetCastShadow(false);
    GhostMesh->SetCanEverAffectNavigation(false);
    GhostMesh->RegisterComponent();
    RearCamera->HideComponent(GhostMesh);
    RightMirrorCamera->HideComponent(GhostMesh);
    ShanghaiMesh::FSurface Shell;
    for(double Side : {-1.,1.}) {
        for(double X : {Drive.car.setup.frontArm,-Drive.car.setup.rearArm}){
            for(int32 I=0;I<20;++I) {
                auto Ring=[&](int32 J){const double A=UE_DOUBLE_PI*J/10.;
                    return FVector(X+.35*FMath::Cos(A),Side*.86,.37+.35*FMath::Sin(A));};
                Tube(Shell,Ring(I),Ring(I+1),.012);
            }
            Tube(Shell,{X,0,.31},{X,Side*.86,.37},.012);
        }
        Tube(Shell,{-2.24,.52*Side,.93},{-1.77,.5*Side,.19},.012);
        Tube(Shell,{-1.77,.5*Side,.19},{.66,.74*Side,.16},.011);
        Tube(Shell,{.66,.74*Side,.16},{2.52,.12*Side,.21},.011);
        Tube(Shell,{-1.77,.14*Side,.61},{-1.02,.12*Side,1.06},.012);
        Tube(Shell,{-1.02,.12*Side,1.06},{.41,.24*Side,.68},.012);
        Tube(Shell,{.41,.24*Side,.68},{2.52,.12*Side,.21},.011);
    }
    Tube(Shell,{-2.24,-.53,.93},{-2.24,.53,.93},.02);
    Tube(Shell,{2.52,-.95,.21},{2.52,.95,.21},.014);
    Shell.Upload(GhostMesh,0,DisplayPaint,{.08f,1.35f,1.65f});
}
