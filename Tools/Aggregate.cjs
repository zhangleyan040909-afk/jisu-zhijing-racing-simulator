// Metric surface swatch, one pixel per millimetre. RG = height slopes,
// B = grey reflectance, A = lobe roughness. All channels are linear.
// Periodic crushed-stone stamps cut facets into fine aggregate and binder.
'use strict';
const fs=require('node:fs'), path=require('node:path');
const W=1024, N=W*W, mask=W-1;
let seed=0x53170461;
function random(){
    seed^=seed<<13;seed^=seed>>>17;seed^=seed<<5;
    return (seed>>>0)/4294967296;
}
const at=(x,y)=>(x&mask)+W*(y&mask);
const height=new Float32Array(N), value=new Float32Array(N), rough=new Float32Array(N);
for(let i=0;i<N;i++){
    const grit=random()-.5;
    height[i]=.23*grit;
    value[i]=.29+.16*grit+.09*random();
    rough[i]=.63+.21*random();
}
// Loose fines are overlaid with coarser, partly embedded stone. Clip a
// rotated ellipse with irregular planes, then blend a worn lip around it.
function distribute(count,lo,hi) {
    for(let i=0;i<count;i++){
        const x=W*random(), y=W*random(), a=lo+random()*(hi-lo), b=a*(.39+.6*random());
        const t=random()*Math.PI, c=Math.cos(t),s=Math.sin(t);
        const h=.24+Math.min(.72,.17*a)*random();
        const pitch=.35*(random()-.5), roll=.35*(random()-.5);
        const l=.26+.48*random()+.12*random(), finish=.5+.33*random();
        const sides=.68+.31*random(), bevel=.73+.25*random();
        for(let j=Math.floor(y-a);j<=y+a;j++)for(let k=Math.floor(x-a);k<=x+a;k++){
            const u=((k-x)*c+(j-y)*s)/a, v=((j-y)*c-(k-x)*s)/b;
            const r=Math.max(u*u+v*v,Math.abs(u+.63*v)*sides,Math.abs(v-.56*u)*bevel,.96*u-.34*v);
            if(r>=1)continue;
            const edge=Math.min(1,(1-r)*3.1), m=at(k,j), noise=random()-.5;
            const z=(h+pitch*u+roll*v)*edge+.16*noise;
            if(z<=height[m])continue;
            height[m]=z;
            value[m]=.175+edge*(l-.175)+noise*.139;
            rough[m]=.85+edge*(finish-.85)+noise*.13;
        }
    }
}
distribute(190000,.76,1.92);
distribute(41000,1.95,3.96);
distribute(10600,4.,7.45);
const header=Buffer.alloc(18), data=Buffer.alloc(N*4);
header[2]=2;header.writeUInt16LE(W,12);header.writeUInt16LE(W,14);header[16]=32;header[17]=40;
function byte(v){return Math.round(Math.max(0,Math.min(1,v))*255);}
let mean=0, power=0;
for(let y=0;y<W;y++)for(let x=0;x<W;x++){
    const i=at(x,y), dx=height[at(x-1,y)]-height[at(x+1,y)],dy=height[at(x,y-1)]-height[at(x,y+1)];
    const occlusion=Math.max(0,height[at(x,y+2)]+height[at(x,y-2)]+height[at(x-2,y)]+height[at(x+2,y)]-4*height[i]);
    data[4*i]=byte(value[i]*(1-.068*occlusion));
    data[4*i+1]=byte(.5+dy*.44);
    data[4*i+2]=byte(.5+dx*.44);
    data[4*i+3]=byte(rough[i]+.039*occlusion);
    mean+=data[4*i]/255;power+=dx*dx+dy*dy;
}
mean/=N;power=Math.sqrt(power/N);
console.log('Reflectance mean',mean.toFixed(4),'gradient RMS',power.toFixed(4));
if(mean<.32||mean>.61||power<.15||power>.8)throw Error('Swatch outside calibration');
const dest=path.join(__dirname,'..','.local','texture-source');
fs.mkdirSync(dest,{recursive:true});
fs.writeFileSync(path.join(dest,'T_Aggregate.tga'),Buffer.concat([header,data]));
