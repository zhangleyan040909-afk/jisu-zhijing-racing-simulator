// Exercise the actual close portrait meshes, including UE-style quad
// winding and the fingertip/face normals, for every possible seat hash.
using ShanghaiMesh::FSurface;
#include "../Source/Shanghai/Private/ShanghaiSpectators.inl"
void CheckPortraits(){
    using namespace ShanghaiSpectators;
    int maxVertices=0,maxFaces=0;
    for(int style=0;style<613;++style)for(double sign:{-1.,1.}){
        const FVector up=FVector::UpVector,side(sign,0,0),front(0,sign,0);
        const FVector waist=up*((style%13==3 || style%11==5)?.327:0.);
        const FVector neck=waist+up*(.427+.017*(style%9))+side*(.029*(style%5-2))+front*(.035*(style%6));
        const FVector shoulder=neck-up*.064,head=neck+up*(.171+.009*(style%5))+front*(.024*(style%4));
        const FVector half=side*(.183+.009*(style%6));
        FSurface tee,skin,cap,jeans,trim,lens,hair,lips,white;
        FPortrait close{hair,lips,white};
        Person(tee,skin,cap,waist,shoulder,neck,head,half,front,style,true,&close,&lens);
        Fan(tee,skin,jeans,trim,lens,{0,0,0},waist,shoulder,neck,head,half,front,style,true);
        auto verify=[&](bool ok,const char* message){
            if(!ok){std::fprintf(stderr,"Portrait %d, direction %.0f: %s\n",style,sign,message);std::exit(1);}
        };
        int vertices=0,faces=0;
        for(const auto* m:{&tee,&skin,&cap,&jeans,&trim,&lens,&hair,&lips,&white}){
            const auto& v=m->Positions;
            verify(v.Num()==m->Normals.Num() && m->Indices.Num()%3==0,"mismatched streams");
            for(auto n:m->Normals)verify(std::abs(n.Size()-1.)<1.e-6,"invalid normal");
            for(auto p:v)verify((p-waist*100.).Size()<153. && std::abs(p.X)<39. && p.Z> -55.,"seat bounds");
            for(int k:m->Indices)verify(k>=0 && k<v.Num(),"invalid index");
            for(int i=0;i<m->Indices.Num();i+=3){
                auto a=v[m->Indices[i]],b=v[m->Indices[i+1]],c=v[m->Indices[i+2]];
                verify(FVector::CrossProduct(c-a,b-a).Size()>1.e-7,"collapsed triangle");
            }
            vertices+=v.Num();faces+=m->Indices.Num()/3;
        }
        verify(skin.Positions.Num()>650 && hair.Positions.Num()>40 && lips.Positions.Num()>=24,"missing details");
        verify(vertices<1550 && faces<2400,"portrait budget");
        maxVertices=std::max(vertices,maxVertices);
        maxFaces=std::max(faces,maxFaces);
    }
    std::printf("PASS: 1226 close supporters, peak %d vertices and %d triangles per guest\n",maxVertices,maxFaces);
}
