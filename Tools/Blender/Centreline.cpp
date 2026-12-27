#include "Circuit.h"
#include "Surface.h"
#include <cstdio>
int main(){
   const shsim::Circuit circuit;
   for(int s=0;s<5451;s++){
       auto p=circuit.at(s);
       printf("%d %.3f %.3f %.4f %.3f\n",s,p.x,p.y,p.yaw,shsim::surfaceAt(s).z);
   }
}
