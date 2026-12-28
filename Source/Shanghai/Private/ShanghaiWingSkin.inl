// Inside ShanghaiCoachwork. Build only at model selection. The grid, normals
// and four paint masks are the actual baked Blender surfaces, mirrored on Y.
namespace WingSkin
{
    namespace Grid=shsim::coachwork::wing;
    FVector Seat(int32 Team,int32 Blade,double Span,int32 Edge,double Side)
    {
        const auto P=Grid::attach(Grid::skins[Team][Blade],Span,Edge);
        return FVector(P.x,P.y*Side,P.z);
    }

    void Plate(FSurface& Carbon,FSurface& Shell,FSurface& Accent,FSurface& Fairings,
               int32 Team,double Side)
    {
        const auto& Tip=Grid::tips[Team];
        FSurface* Paint[]={&Carbon,&Shell,&Accent,&Fairings};
        auto Vertex=[&](int32 I,int32 J)
        {
            const auto& P=Tip[I][Side>0.?J:(Grid::rim-J)%Grid::rim];
            return Grid::Mount{P.forward(),P.outward()*Side,P.height()};
        };
        // Reverse the ring and the material lookup together on the opposite
        // endplate. ClosedRings also caps both ends and unrolls the return.
        ClosedRings(Grid::stations-1,Grid::rim,false,Vertex,
            [&](int32 I,int32 J)->FSurface&
            {
                const int32 K=Side>0.?J:Grid::rim-1-J;
                return *Paint[Tip[I][K].finish];
            });
    }

    void Emit(FSurface& Carbon,FSurface& Shell,FSurface& Accent,FSurface& Fairings,
              int32 Team,int32 Blade,double Side)
    {
        const auto& Mould=Grid::skins[Team][Blade];
        FSurface* Finish[]={&Carbon,&Shell,&Accent,&Fairings};
        struct FRib
        {
            std::array<FVector,Grid::around> Pos,N;
            std::array<FVector2D,Grid::around> UV;
        };
        FRib Rows[2];
        double SpanLength=0.;
        for(int32 I=0;I<Grid::rows;++I)
        {
            FRib& Current=Rows[I%2];
            const FRib& Prev=Rows[(I+1)%2];
            for(int32 J=0;J<Grid::around;++J)
            {
                const auto& P=Mould[I][J];
                Current.Pos[J]=FVector(P.forward(),P.outward()*Side,P.height());
                Current.N[J]=FVector(P.nx,P.ny*Side,P.nz).GetSafeNormal();
            }
            // The only UV seam is the sharp 1 mm trailing cap. Physical
            // distances in both directions keep the resin weave in scale.
            if(I)SpanLength+=100.*(Current.Pos[0]-Prev.Pos[0]).Size();
            Current.UV[0]=FVector2D(SpanLength,0.);
            for(int32 Sign:{-1,1})
            {
                double Chord=0.;
                for(int32 J=1;J<=Grid::back;++J)
                {
                    const int32 K=(Grid::around+Sign*J)%Grid::around;
                    const int32 L=(Grid::around+Sign*(J-1))%Grid::around;
                    Chord+=Sign*100.*(Current.Pos[K]-Current.Pos[L]).Size();
                    Current.UV[K]=FVector2D(SpanLength,Chord);
                }
            }
            if(!I)continue;
            for(int32 J=0;J<Grid::around;++J)
            {
                const int32 K=(J+1)%Grid::around;
                const int32 A=Side>0.?J:K,B=Side>0.?K:J;
                FSurface& Face=*Finish[Mould[I-1][J].finish];
                const auto Out=FVector::CrossProduct(Current.Pos[A]-Prev.Pos[A],Prev.Pos[B]-Prev.Pos[A]);
                Face.Quad(Prev.Pos[A],Prev.Pos[B],Current.Pos[B],Current.Pos[A],Out);
                if(J==Grid::back)continue;
                const int32 First=Face.Positions.Num()-4;
                Face.Normals[First]=Prev.N[A];
                Face.Normals[First+1]=Prev.N[B];
                Face.Normals[First+2]=Current.N[B];
                Face.Normals[First+3]=Current.N[A];
                if(Face.Layout.Enabled)
                    Face.Layout.Patches.push_back({First,
                        {Prev.UV[A],Prev.UV[B],Current.UV[B],Current.UV[A]}});
            }
            if(Blade==3 && I>=12 && I<=38)
            {
                const auto& A=Prev.Pos[Grid::back];
                const auto& B=Current.Pos[Grid::back];
                const FVector Fold(-.0035,0.,.0105);
                Carbon.Quad(A,B,B+Fold,A+Fold,{1,0.,.2});
                Carbon.Quad(A,B,B+Fold,A+Fold,{-1,0.,-.2});
                const FVector Hem(-.006,0.,0.);
                (Team==0?Fairings:Accent).Quad(A+Fold,B+Fold,B+Fold+Hem,A+Fold+Hem,{0,0,1});
            }
        }
    }
}
