// Offline deterministic branch and grass atlas. Run "node Tools/Foliage.cjs" before MakeFinishes.py.
// Four 512 px tiles in RGBA, 8 px of local padding. UE builds the mip chain.
const fs=require('node:fs'),path=require('node:path');
const S=512,W=S*2,header=Buffer.alloc(18),data=Buffer.alloc(W*W*4);
let state=4313161,tile=0;
function rand(){state=(Math.imul(1664525,state)+1013904223)>>>0;return state/4294967296}
const clamp=v=>Math.min(255,Math.max(0,Math.round(v)));
function dot(x,y,r,g,b) {
  x=Math.floor(x);y=Math.floor(y);
  if(x<7||y<7||x>=S-7||y>=S-7)return;
  const k=4*(x+(tile%2)*S+(y+(tile>>1)*S)*W);
  data[k]=clamp(b);data[k+1]=clamp(g);data[k+2]=clamp(r);data[k+3]=255;
}
function blade(x,y,angle,length,width,light,stem=false) {
  const dx=Math.cos(angle),dy=Math.sin(angle),bend=(rand()-.5)*width;
  const red=(stem?82:tile===3?100:tile===1?98:81)*light;
  const green=(stem?72:tile===3?128:tile===1?126:115)*light;
  const blue=(stem?47:tile===3?49:tile===2?50:43)*light;
  for(let t=0;t<1;t+=.55/length){
    const half=width*(stem?1.-.48*t:Math.pow(Math.sin(Math.PI*t),.75)*(1.-.38*t));
    for(let h=-half;h<=half;h+=.64){
      const n=h+bend*t*t,k=stem?1.:(h>0?.91:1.08)*(.84+.32*t)*(Math.abs(h)<.62?1.18:1.);
      dot(x+t*dx*length-dy*n,y+t*dy*length+dx*n,red*k,green*k,blue*k);
    }
  }
}
function twig(x,y,a,len,depth,tone){
  const u=Math.cos(a)*len,v=Math.sin(a)*len;
  blade(x,y,a,len+2,depth*1.04+1,tone,true);
  if(depth>0){
    for(let i=0;i<4;i++){
      const t=.33+.21*i,side=i%2?-1:1;
      twig(x+u*t,y+v*t,a+side*(.29+rand()*.66),len*(.53+.19*rand()),depth-1,tone*(.93+.22*rand()));
    }
    return;
  }
  for(let i=0;i<18;i++){
    const t=rand()*1.34,angle=a+(rand()-.5)*3.9;
    const scale=.58+.7*rand();
    blade(x+t*u+rand()*18-9,y+t*v+rand()*18-9,angle,(tile===2?28:20)*scale,
      (tile===2?4.3:7.4)*scale,tone*(.62+rand()*.63)*(.8+.35*t));
  }
}
header[2]=2;header.writeUInt16LE(W,12);header.writeUInt16LE(W,14);header[16]=32;header[17]=40;
for(tile=0;tile<3;++tile){
  const base=tile===1?.14:tile===2?-.12:0;
  for(let k=0;k<9;k++){
    const a=-Math.PI/2+base+((k*5)%9-4)*.224;
    twig(251+rand()*10,477,a,(157-35*Math.abs(Math.cos(a)))*(.85+.22*rand()),3,.62+.039*k);
  }
}
tile=3;
for(let j=0;j<75;j++){
  const x=rand()*470+21,scale=.25+.63*rand(),y=503-rand()*50;
  for(let k=0;k<26;k++){
    const angle=-Math.PI*.5+(rand()-.47)*.68;
    blade(x+rand()*52-26,y,angle,(176+rand()*335)*scale,2+5*rand(),.61+.51*rand());
  }
}
// Bleed the colour outside the mask to avoid dark fringes under filtering.
const memo=Buffer.alloc(W*W);
for(let i=0;i<W*W;i++)memo[i]=data[i*4+3]?1:0;
for(let pass=1;pass<=5;pass++)for(let i=W;i<W*(W-1);i++){
  if(memo[i])continue;
  for(const j of [i-W,i+W,i-1,i+1]){
    if(!memo[j]||memo[j]>pass)continue;
    memo[i]=pass+1;
    for(let c=0;c<3;c++)data[4*i+c]=data[4*j+c];
    break;
  }
}
for(tile=0;tile<4;tile++){
  let a=0;
  for(let y=0;y<S;y++)for(let x=0;x<S;x++)a+=data[4*(x+(tile%2)*S+(y+(tile>>1)*S)*W)+3]===255;
  console.log('Canopy tile',tile,'coverage',(a/(S*S)).toFixed(3));
  if(a<S*S*.10||a>S*S*.89)throw Error('Invalid opacity coverage');
}
const dest=path.join(__dirname,'..','.local','texture-source');
fs.mkdirSync(dest,{recursive:true});
fs.writeFileSync(path.join(dest,'T_Bough.tga'),Buffer.concat([header,data]));
