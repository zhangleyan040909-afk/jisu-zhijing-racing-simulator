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
  const red=(stem?97:tile===3?100:tile===1?106:tile===2?78:84)*light;
  const green=(stem?82:tile===3?128:tile===1?135:tile===2?121:129)*light;
  const blue=(stem?57:tile===3?49:tile===1?65:tile===2?71:64)*light;
  for(let t=0;t<1;t+=.55/length){
    const half=width*(stem?1.-.48*t:Math.pow(Math.sin(Math.PI*t),.75)*(1.-.38*t));
    for(let h=-half;h<=half;h+=.64){
      const n=h+bend*t*t;
      const vein=tile!==3 && Math.cos(t*32-Math.abs(h)*.71)>.89;
      const k=stem?(1.-.18*h/width):(h>0?.922:1.058)*(.89+.22*t)*(Math.abs(h)<.52?1.21:vein?1.08:1.);
      dot(x+t*dx*length-dy*n,y+t*dy*length+dx*n,red*k,green*k,blue*k);
    }
  }
}
// A leader, alternating secondary limbs and terminal sprays. Each silhouette
// has a separate branching habit so the clear sky between twigs survives
// mip reduction. Origins meet the foot of the card at (256, 488).
function shoot(x,y,a,len,tone) {
  blade(x,y,a,len,1.34,tone,true);
  const slender=tile===2;
  for(let i=0;i<11;i++){
    const t=(i+.33+.38*rand())/11;
    const angle=a+(i%2?-1:1)*(.73+rand()*.76-.31*t);
    const scale=.77+rand()*.55;
    blade(x+Math.cos(a)*len*t,y+Math.sin(a)*len*t,angle,(slender?25:18)*scale,
      (slender?2.98:tile===0?4.05:4.48)*scale,
      tone*(.82+rand()*.38)*(.86+.24*t));
  }
}
function spray(x,y,a,len,tone){
  const dx=Math.cos(a),dy=Math.sin(a);
  blade(x,y,a,len,2.06,tone,true);
  for(let j=0;j<5;j++){
    const t=.18+j*.20,dir=(j%2?-1:1);
    const angle=a+dir*(.64+rand()*.58)*(1.13-.51*t);
    shoot(x+dx*len*t,y+dy*len*t,angle,
          (35+rand()*21)*(tile===2?.86:1.),tone*(.91+rand()*.23));
  }
}
header[2]=2;header.writeUInt16LE(W,12);header.writeUInt16LE(W,14);header[16]=32;header[17]=40;
const silhouettes=[
  [[-150,322],[-72,236],[-139,158],[44,192],[140,299],[124,116],[-12,98]],
  [[-126,273],[128,262],[-117,127],[53,135],[119,183],[-50,315],[-80,199]],
  [[-123,333],[107,297],[-81,232],[83,193],[-44,114],[8,232],[17,106]]
];
for(tile=0;tile<3;tile++){
  const leaders=silhouettes[tile];
  for(const [endX,endY] of leaders){
    const startX=256+rand()*8-4;
    const bendX=256+endX*(.38+rand()*.17),bendY=484+(endY-484)*(.33+.22*rand());
    const T=Math.atan2(bendY-488,bendX-startX);
    blade(startX,488,T,Math.hypot(bendX-startX,bendY-488)+2,3.36,.95,true);
    const angle=Math.atan2(endY-bendY,256+endX-bendX);
    blade(bendX,bendY,angle,Math.hypot(256+endX-bendX,endY-bendY)+1,2.56,1.,true);
    for(let j=0;j<4;j++){
      const t=.17+.27*j;
      const x=bendX+(256+endX-bendX)*t;
      const y=bendY+(endY-bendY)*t;
      const dir=angle+(j%2?1:-1)*(.52+.86*rand())*(1.23-.41*t);
      spray(x,y,dir,37+rand()*27,(.76+.28*(1-y/S)+.14*rand())*(tile===2?.95:1.));
    }
  }
}
tile=3;
for(let j=0;j<65;j++){
  const x=rand()*470+21,scale=(.25+.63*rand())*(.63+.37*Math.sin(Math.PI*x/S)),y=503-rand()*50;
  for(let k=0;k<26;k++){
    const angle=-Math.PI*.5+(rand()-.47)*.68;
    blade(x+rand()*52-26,y,angle,(176+rand()*335)*scale,1.8+3.8*rand(),.61+.51*rand());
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
  if(a<S*S*.22||a>S*S*(tile===3?.76:.46))throw Error('Invalid opacity coverage');
}
const dest=path.join(__dirname,'..','.local','texture-source');
fs.mkdirSync(dest,{recursive:true});
fs.writeFileSync(path.join(dest,'T_Bough.tga'),Buffer.concat([header,data]));
