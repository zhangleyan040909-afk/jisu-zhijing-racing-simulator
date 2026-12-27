#include "Circuit.h"
#include "Surface.h"
#include <cstdio>
int main(int argc,char**){
   const shsim::Circuit circuit;
   for(int s=0;s<5451;s++){
       auto p=circuit.at(s);
       auto bed=shsim::surfaceAt(s);
       printf("%d %.3f %.3f %.4f %.3f",s,p.x,p.y,p.yaw,bed.z);
       if(argc>1)printf(" %.5f %.5f %.5f",bed.halfWidth,bed.bank,bed.grade);
       std::putchar('\n');
   }
}
