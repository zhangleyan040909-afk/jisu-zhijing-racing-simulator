// Per-corner sky access, first return and rain masks from the three-bay
// Blender assembly. Light direction and sky intensity remain dynamic.
#include "ShanghaiFacadeBake.inl"

namespace ShanghaiFacade
{
    constexpr bool Tinted(int32 Finish)
    {
        return Finish==0 || Finish==2 || Finish==3;
    }

    template<class Faces> constexpr int32 Samples(const Faces& Panels)
    {
        int32 N=0;
        for(const auto& F:Panels) if(Tinted(F.Finish))N+=4;
        return N;
    }
    // Make a stale bake fail at compile time, before indexing any stream.
    using namespace ShanghaiFacadeData;
    static_assert(Samples(ClerestoryVentFaces)==sizeof(ClerestoryVentTint)/sizeof(FSample));
    static_assert(Samples(PitVisorFaces)==sizeof(PitVisorTint)/sizeof(FSample));
    static_assert(Samples(StraightBake::GrandEaveFaces)==sizeof(GrandEaveTint)/sizeof(FSample));
    static_assert(Samples(StraightBake::PitTerraceFaces)==sizeof(PitTerraceTint)/sizeof(FSample));

    struct FCladding
    {
        FSurface* Layers[4];
        int32 Cursor[4];

        FCladding(FSurface& Metal,FSurface& Pearl,FSurface& Glass)
            : Layers{&Metal,nullptr,&Pearl,&Glass},
              Cursor{Metal.Positions.Num(),0,Pearl.Positions.Num(),Glass.Positions.Num()} {}

        // Start cursors are captured immediately before the unmirrored
        // module. Each panel emits four ordered, unshared corner attributes.
        template<class Faces>
        void Apply(const Faces& Panels,const FSample* Data)
        {
            for(int32 K:{0,2,3})
                ShanghaiPitLight::WhiteTo(*Layers[K],Layers[K]->Positions.Num());
            for(const auto& F:Panels)
            {
                const auto Mat=F.Finish;
                if(!Tinted(Mat))continue;
                for(int32 I=0;I<4;++I)
                {
                    const auto& T=*Data++;
                    Layers[Mat]->Swatches[Cursor[Mat]++]=FLinearColor{
                        T.Open/255.f,T.InverseBounce/255.f,T.Rain/255.f,1.f};
                }
            }
        }
    };

    void AirIntakes(const shsim::TrackPoint& P,int32 Bay,FSurface& Metal,FSurface& Navy,FSurface& Pearl,
                    FSurface& Glass,FSurface& Accent,FSurface& Amber)
    {
        // Registration against the canted upper panes in PitShell::Deck.
        // Omit panes under the diagonal outriggers. Plant rooms use two
        // pairs of intakes; intermittent suites need a single pair.
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.);
        const FVector Datum=At(P,24.4,0.);
        FSurface* Palette[]={&Metal,&Navy,&Pearl,&Glass,&Accent,&Amber};
        for(int32 K:{1,5})
        {
            if(Bay%4!=1 && (K==5)!=(Bay%3==0))continue;
            for(double Side:{-1.,1.}){
                const double Centre=Side*.8075*K;
                FCladding Casing(Metal,Pearl,Glass);
                StraightBake::Instance(ClerestoryVentNodes,ClerestoryVentFaces,Palette,
                    [&](double U,double D,double H){
                        return Datum+X*(U+Centre)+Y*(D-24.4)+FVector::UpVector*H;
                    });
                Casing.Apply(ClerestoryVentFaces,ClerestoryVentTint);
            }
        }
    }

    void Visor(const shsim::TrackPoint& P,FSurface& Metal,FSurface& Navy,FSurface& Pearl,
               FSurface& Glass,FSurface& Accent,FSurface& Amber)
    {
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const FVector Y(-X.Y,X.X,0.);
        const FVector Datum=At(P,18.,0.);
        FSurface* Palette[]={&Metal,&Navy,&Pearl,&Glass,&Accent,&Amber};
        FCladding Skin(Metal,Pearl,Glass);
        StraightBake::Instance(PitVisorNodes,PitVisorFaces,Palette,
            [&](double U,double D,double H){
                return Datum+X*U+Y*(D-18.)+FVector::UpVector*H;
            });
        Skin.Apply(PitVisorFaces,PitVisorTint);
    }
}
