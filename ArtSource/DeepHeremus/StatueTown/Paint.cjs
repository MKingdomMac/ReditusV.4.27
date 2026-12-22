// Statue Square. Paint at game resolution. Relief is a separate channel, never computed from the lighting.
const fs=require('node:fs'),z=require('node:zlib'),path=require('node:path')
const n=1024,H=512,P=n*H, rgb=Buffer.alloc(P*3), orm=Buffer.alloc(P*3), norm=Buffer.alloc(P*3), height=new Float32Array(P), atlas={}
let seed=2319
function rng(){seed=Math.imul(seed,1664525)+1013904223|0;return (seed>>>0)/4294967296}
let floor=Math.floor, sin=Math.sin, cos=Math.cos,pi=Math.PI, abs=Math.abs
function hash(x,y){let h=Math.imul(x,374761393)+Math.imul(y,668265263)|0;h=Math.imul(h^h>>>13,1274126177);return ((h^h>>>16)>>>0)/4294967296}
function noise(x,y,f){return hash(floor(x/f),floor(y/f))-.5}
function color(c){return typeof c=='string'?c.match(/../g).map(s=>parseInt(s,16)):c}
let X=4,Y=4,row=0,w,h
function clamp(x){return Math.max(0,Math.min(255,Math.round(x)))}
function put(x,y,c,d=.4,k=0,m=0,r=210){
 x=Math.round(x);y=Math.round(y);if(x<0||x>=w||y<0||y>=h)return
 let i=(Y+y)*n+X+x
 c=color(c);height[i]=d
 for(let j=0;j<3;j++)rgb[i*3+j]=clamp(c[j]+k*[1,.85,.73][j])
 orm[i*3]=clamp(235+Math.min(12,(d-.55)*65));orm[i*3+1]=clamp(r+k*.25);orm[i*3+2]=m
}
function rect(x,y,a,b,c,d,k=0,m=0,r=200){for(let j=0;j<b;j++)for(let i=0;i<a;i++)put(x+i,y+j,c,d,k,m,r)}
function line(x,y,a,b,c,d=1,width=1,m=0){let t=Math.max(abs(a-x),abs(b-y),1);for(let i=0;i<=t;i++)rect(x+(a-x)*i/t,y+(b-y)*i/t,width,width,c,d,0,m)}
function disc(x,y,s,c,d=1,m=0,rough=182){for(let j=-s;j<=s;j++)for(let i=-s;i<=s;i++)if(i*i+j*j<=s*s+.3)put(x+i,y+j,c,d,0,m,rough)}
function band(x,y,a,b,c,d=1){rect(x,y,a,b,'37232a',d-.45);rect(x+1,y+1,a-2,b-2,c,d);rect(x+1,y+1,a-2,1,'fad48c',d+.14);rect(x+1,y+1,1,b-2,'e3a15e',d+.1);rect(x+1,y+b-2,a-2,1,'793d30',d-.1)}
function tile(name,a,b,f){
 if(X+a+4>n){Y+=row+8;row=0;X=4}if(Y+b+4>H)throw Error(name)
 w=a;h=b;atlas[name]=[X,Y,w,h];row=Math.max(row,b)
 for(let j=0;j<h;j++)for(let i=0;i<w;i++)put(i,j,'37242a')
 f()
 for(let j=-3;j<h+3;j++)for(let i=-3;i<w+3;i++){
  let t=(j+Y)*n+i+X,q=(Y+Math.max(0,Math.min(h-1,j)))*n+X+Math.max(0,Math.min(w-1,i))
  for(let c=0;c<3;c++){rgb[t*3+c]=rgb[q*3+c];orm[t*3+c]=orm[q*3+c]}height[t]=height[q]
 }
 X+=w+8
}
const ink='231c27',shadow='47272b',gold='d79145',cream='ffe6a7',red='922d36',orange='da5531',dark='14202a',turq='38726d'
function each(fn){for(let y=0;y<h;y++)for(let x=0;x<w;x++)fn(x,y,Math.round((noise(x,y,1)*20+noise(x,y,3)*16+noise(x,y,8)*18)/6)*6)}
function stone(kind=0){
 each((x,y,k)=>{
 let j=floor(y/9),a=x+(j%2?11:0),bx=a%22,by=y%9,i=floor(a/22)
 let edge=bx==0||by==0,lit=by==1||bx==1,burn=by==8||bx==21
 let worn=noise(x+kind*61,y,13)*.67+noise(x,y,5)*.45+noise(x,y,2)*.17+noise(x,y,1)*.14
 let brick=kind==0||kind==1&&worn>.16
 if(brick||kind==2){
 let light=kind==2
 let c=edge?(light?'6f5040':'502c2c'):light?'be9a74':'a95640'
 let v=hash(i,j)-.5
 put(x,y,c,(edge?.08:.6+v*.13)+(lit?.1:0)+k*.003,k*.8+(edge?0:32*v+(lit?28:burn?-25:0)))
 }else put(x,y,worn>.09?'ad7655':kind==3?'f0ce94':'dfb581',1+k*.003,k+(worn<-.05?5:-6)-(x<4||y<3?26:0))
 })
 for(let t=0;t<6;t++){let x=floor(rng()*w),y=floor(rng()*h);for(let i=0;i<4;i++){let a=x+floor(rng()*12-7),b=y+floor(rng()*8);line(x,y,a,b,'664132',.2);x=a;y=b}}
}
for(let [i,v]of ['brick','plaster','stone','ivory'].entries())tile(v,128,128,()=>stone(i))
for(let [i,v]of ['tile','sheet','pave','redpave','tile2'].entries())tile(v,96,96,()=>{
 each((x,y,k)=>{
 let s=i==2||i==3?24:12,u=(x+(floor(y/s)%2)*s*.5)%s,t=y%s
 let q=hash(floor((x-u+s*.5)/s),floor(y/s))-.5
 let base=['b64c32','44716b','ab9381','85393a','813938'][i]
 let bevel=u==1||t==1?27:u>=s-2||t>=s-2?-32:0
 let sn=i==1?sin(x*.56):i==2||i==3?0:sin(pi*u/s)
 let rust=i==1&&noise(x,y,5)+noise(x,y,2)*.63>.34
 let edge=u==0||t==0&&i!=1
 put(x,y,edge?'563637':rust?'a74d31':base,edge?.05:.62+sn*.28+q*.23+k*.003,k+(edge?0:bevel+q*38+sn*21),i==1&&!rust?98:0,i==1?171:220)
 })
})
const paints={oak:'905436',beam:'603337',board:'b67947',teal:'366461',pine:'516842',copper:'bc6335',iron:'524345',brass:'d79447',boot:'342930',lime:'e5bd82',cloth:'992538',green:'416454',blue:'346066',glass:'203137',ash:'554342',ruby:'862237',coal:'251c24',steel:'716260'}
function paint(c,type=0,bolts=false){
 each((x,y,k)=>{
 let wood=type==1,metal=type==2||type==3,frag=wood?noise(x*.19,y,1)*31:noise(x,y,2)*17
 let spot=metal&&(noise(x+10,y,5)+noise(x,y,2)+noise(x,y,1)*.42>.65||((x<3||y<3||y>=h-3||x>=w-3)&&rng()<.48))
 let rim=x==0||y==0||x==w-1||y==h-1?-28:y==1||x==1?23:0
 let l=wood?y%10==0?-40:y%10==1?27:0:0
 put(x,y,spot?(k>0?'ca6533':'743931'):c,.63+rim*.004+(l+frag)*.004+k*.002,rim+l+k*.7+frag,metal&&!spot?(type==3?185:45):0,metal&&!spot?type==3?126:165:215)
 })
 if(bolts)for(let x of [4,w-5])for(let y of [4,h-5]){disc(x,y,2,ink,.1);disc(x,y,1,gold,1,142);put(x,y-1,cream,1.2)}
}
for(let [k,v] of Object.entries(paints))tile(k,64,44,()=>paint(v,['oak','beam','board','teal'].includes(k)?1:['glass','coal','lime','cloth','boot','ash'].includes(k)?0:['iron','brass','steel','copper'].includes(k)?3:2,['pine','green','copper','iron','steel','blue'].includes(k)))
function windowTile(i){
 stone(1);let cx=w/2
 for(let x=6;x<w-6;x++){
 let b=Math.round(i==2?9:31-Math.sqrt(Math.max(0,(cx-6)**2-(cx-x)**2)))
 for(let y=b;y<h-8;y++){
 let a=x-6,t=y-b,d=Math.min(a,w-7-x,t,h-9-y)
 let bar=abs(x-cx)<1.5||y%24<2||i==1&&x%14<2
 let chip=hash(floor(x/12),floor(y/24))<.26
 let glint=(x+y)%44<5
 let shade=(y>40?-7:5)+floor(noise(x,y,2)*10)
 let c=d<1?ink:d<5?(x%9==0?'725041':'d2a06a'):d<7?'4c302e':d<10?(i==2?gold:'38736b'):bar?'8e5b39':chip?'171421':glint?'4c5b57':'283639'
 put(x,y,c,d<1?.24:d<10?1.13:bar?.45:.05,shade,0,bar?164:122)
 }}
 band(2,h-10,w-4,8,'bb8456',1.2)
 if(i==2){for(let j=0;j<6;j++)band(11,12+j*11,42,10,'35706a',.96);line(12,72,48,13,'714530',1.4,5)}
 else{line(16,35,23,49,'9ea692',.12);line(23,49,19,57,'7c8986',.12);line(23,49,30,45,'758982',.12)}
}
for(let i=0;i<3;i++)tile('win'+i,64,96,()=>windowTile(i))
tile('door',64,100,()=>{paint('683733',1)
 band(3,2,58,97,'5a382b');band(8,8,48,30,'204142')
 for(let x of [13,22,31,40,49])rect(x,11,2,25,gold,1.4)
 for(let y of [42,69])for(let x of [9,33])band(x,y,22,25,'904432')
 band(44,50,10,16,'3b2929');disc(49,58,3,cream,1.54,180)
})
const letters={T:[31,4,4,4,4,4,4],A:[4,10,17,17,31,17,17],V:[17,17,17,17,17,10,4],E:[31,16,16,30,16,16,31],R:[30,17,17,30,20,18,17],N:[17,25,25,21,19,19,17],2:[14,17,1,2,4,8,31],9:[14,17,17,15,1,2,12],C:[14,17,16,16,16,17,14],F:[31,16,16,30,16,16,16]}
function words(s,x,y,b,c,d){for(let l of s){letters[l].forEach((v,j)=>{for(let i=0;i<5;i++)if(v&(16>>i))rect(x+i*b,y+j*b,b,b,c,d)});x+=6*b}}
tile('sign',164,48,()=>{band(0,0,w,h,'751d32');band(4,4,w-8,h-8,'752337');words('TAVERN',13,12,4,shadow,1.1);words('TAVERN',12,10,4,cream,1.32)
 for(let x of [8,155])disc(x,23,2,gold,1.3)})
// The same layered five-petal rose as the yard standards, sized for painted metal.
function rosette(cx,cy,s){
 for (let j=0;j<3;j++)for(let b=0;b<5;b++){
   let a=b*2*pi/5-pi/2+j*.65
   let x=cx+cos(a)*[18,12,6][j]*s,y=cy+sin(a)*[18,12,6][j]*s,r=Math.round(s*[14,11,8][j])
   disc(x,y,r+1,ink,.73)
   disc(x,y,r,j==0?cream:'ff9461',.93+j*.13)
   disc(x+.8,y+.7,Math.max(1,r-2),'64182c',.91+j*.13)
   disc(x+.7,y,Math.max(1,r-4),'ce3436',1+j*.14)
 }
 disc(cx,cy,Math.round(9*s),'621732',1.25)
 for(let j=0;j<70;j++){let a=j*.16;disc(cx+cos(a)*j*.1*s,cy+sin(a)*j*.1*s,s>.6?1:0,cream,1.48)}
}
function leaf(x,y,dx,dy){
 let l=Math.hypot(dx,dy)
 for(let t=0;t<=l;t++){
  let a=t/l,r=Math.min(a,1-a)*l*.46
  for(let v=-r;v<=r;v++)put(x+dx*a-dy/l*v,y+dy*a+dx/l*v,v<0?'a6b67a':'4e8370',1.17)
 }
 line(x,y,x+dx,y+dy,'e7bb68',1.29)
}
tile('roseSign',64,76,()=>{
 band(0,0,w,h,'772532');band(3,3,w-6,h-6,'222e35')
 for(let s of [-1,1]){
   for(let y of [7,68])disc(31+s*24,y,1,gold,1.3,160)
   line(31,65,31+s*21,46,gold,1.28,2,166)
   leaf(31+s*6,60,s*17,0)
   leaf(31+s*15,52,s*10,-12)
   leaf(31+s*4,64,s*9,3)
 }
 rosette(31.5,31,.75)
})

tile('stripe',96,64,()=>each((x,y,k)=>put(x,y,x%24<12?'952538':'f9cb90',.6+.03*cos(x*pi/6),k*.65+cos(x*pi/6)*17-(y%58<2?39:0))))
tile('dial',80,80,()=>{disc(40,40,39,gold,1,164);disc(40,40,36,shadow,.7);disc(40,40,33,cream,.6)
for(let j=0;j<12;j++){let a=j*pi/6;line(39+26*cos(a),39+26*sin(a),39+30*cos(a),39+30*sin(a),ink,.81,3)}
line(40,40,22,25,ink,1,3);line(40,40,51,23,ink,1,4);disc(40,40,4,red,1.3,175)})
tile('mug',48,60,()=>{band(0,0,w,h,'5f1c2d');band(27,21,16,20,cream,1.43);rect(29,25,9,11,'5a1d2b',1);band(9,16,23,32,'e49231',1.4)
 for(let x of [12,18,24])rect(x,21,3,23,cream,1.6)
 for(let x of [12,17,23,28])disc(x,x%4+15,5,'fff1b1',1.6)
})
tile('briar',72,48,()=>{
 band(0,0,w,h,'792138');band(3,3,w-6,h-6,'5b2031')
 for(let s of [-1,1]){
   line(35,37,35+s*18,24,gold,1.16,2,145);line(35+s*18,24,35+s*27,13,cream,1.26)
   leaf(35+s*18,24,3*s,-14)
   leaf(35+s*14,28,15*s,-1)
   leaf(35+s*7,34,14*s,2)
   disc(35+s*27,13,4,'ca493a',1.2);disc(35+s*27,12,2,cream,1.43)
 }
 rosette(35.5,21,.41)
})

tile('rose',80,112,()=>{
 each((x,y,k)=>put(x,y,'932235',.61+.11*cos(x*.28),k*.62+cos(x*.28)*19))
 for(let x of [3,74])rect(x,0,3,112,gold,.81)
 for(let x=0;x<w;x++){if(x%18<5)rect(x,103-floor(rng()*9),1,18,'45172b',.18)}
 for(let j=0;j<3;j++){let X0=40,Y0=43
 if(j==0)for(let k of [-1,1]){line(39,89,39+25*k,67,cream,.76,2);for(let t=0;t<3;t++){line(39+k*(7+t*6),82-t*5,39+k*(14+t*6),82-t*5,gold,.88,3)}}
 for(let b=0;b<5;b++){
 let a=b*2*pi/5-pi/2+j*.65
 let x=X0+cos(a)*[18,12,6][j],y=Y0+sin(a)*[18,12,6][j],r=[14,11,8][j]
 disc(x,y,r+1,ink,.73);disc(x,y,r,j==0?cream:'ff9461',.93+j*.13);disc(x+1,y+1,r-3,'64182c',.91+j*.13);disc(x+1,y,r-6,'ca3436',1+j*.14)
 }}
 disc(40,43,9,'621732',1.25)
 for(let j=0;j<72;j++){let a=j*.16;disc(40+cos(a)*j*.1,43+sin(a)*j*.1,1,cream,1.48)}
})
tile('panel',72,72,()=>{paint('436451',2,true);rect(1,43,70,9,'db9035',.7);words('29',20,12,3,'ffe09a',.74)
 for(let i=0;i<115;i++){let x=floor(rng()*72),y=floor(rng()**3*12);rect(x,71-y,2,2,rng()<.5?'ad532d':'67342d',.2)}
 band(4,7,11,4,'eba649')})
tile('vent',80,54,()=>{paint('485f42',2,true)
for(let x=8;x<72;x+=7){rect(x,8,4,33,ink,.11);rect(x+3,8,2,33,'909060',.94,0,90);rect(x+3,8,2,2,cream,1,0,150)}
rect(0,44,80,7,'cd8135',.77)})
tile('grille',72,70,()=>{band(0,0,w,h,'8d522b');rect(4,5,64,60,dark,.1)
for(let x=6;x<69;x+=6){rect(x,6,3,58,'ad6236',.85,0,182);rect(x,6,1,56,cream,1.2,0,175)}
disc(36,8,7,shadow,1.2);disc(36,8,5,gold,1.4,156)})
tile('rim',80,80,()=>{
 each((x,y,k)=>{
  let a=Math.atan2(y-40,x-40),r=Math.hypot(y-40,x-40),split=sin(a*22)>0&&r>32
  let c=r>38?ink:r>24?(split?'3c3335':'26242c'):r>21?'cc8b4a':r>18?'5c3527':r>8?'9a4c2e':'3b2c2a'
  put(x,y,c,r>26?.81:r>21?1.2:.38,k+(split?8:0),r<24?127:0)
 })
 for(let j=0;j<8;j++){let a=j*pi/4;disc(40+14*cos(a),40+14*sin(a),3,ink,.31);disc(40+14*cos(a),40+14*sin(a),2,gold,1.1,142)}
})
tile('rubber',32,48,()=>each((x,y,k)=>{let l=(y+Math.floor(abs(x-16)*.6))%12<4||x%13==1;put(x,y,l?'281e24':'493632',l?.12:.9,k*.51)}))
tile('visor',96,42,()=>{paint('d5aa76',2,true);rect(31,1,35,39,'9e3931',.76)
 for(let i=0;i<135;i++){let x=floor(rng()*96),y=floor(rng()**3*10);rect(x,41-y,2,2,rng()<.5?'ab4827':'603630',.33)}
})
tile('valve',64,64,()=>{paint('814538',3);disc(32,32,31,ink,.17)
 for(let j=0;j<8;j++){let a=pi*j/4;line(31,31,31+26*cos(a),31+26*sin(a),gold,1,4,190)}
 disc(32,32,11,'b6492d',1.2,122);disc(32,32,6,cream,1.4,156)})
X=106;Y=191;row=0;
tile('crate',56,46,()=>{paint('8e522f',1);for(let x of [1,48])band(x,0,7,h,'954c27')
 line(6,36,42,4,'48252b',.4,8);line(6,36,42,4,'de9251',1.1,6);for(let y of [0,39])band(0,y,w,7,'c27e46')})
tile('clockwork',80,40,()=>{paint('844331',3,true);for(let x of [12,60])band(x,0,8,h,gold,1.43);band(34,6,12,27,'793939',1.1)})
// Motorcar parts occupy unused rectangles on the same UV sheet.
function enamel(c){
 each((x,y,k)=>{
   let edge=Math.min(x,y,w-x-1,h-y-1),q=noise(x,y,6)*.72+noise(x,y,2)*.76+noise(x+3,y,1)*.38
   let chip= q>.47 || edge<2 && q>.09 || y>h-8 && q>.29
   let tone=k*.66+(edge==0?-24:y<2?21:0)+(y<h*.21?13:y>h*.61?-13:0)
   put(x,y,chip?q>.6?'58302d':q>.5?'924432':'d17942':c,chip?.24:.74,tone,chip?8:32,chip?230:151)
 })
}
X=258;Y=191;row=0
tile('lacquer',86,44,()=>enamel('9a2932'))
tile('canopy',82,44,()=>enamel('d5ad72'))
tile('wine',66,44,()=>enamel('5c2430'))
tile('louvre',88,44,()=>{
 enamel('9a2932')
 rect(2,3,84,3,'e5ae5b',.88,0,134)
 rect(2,7,84,1,'f6d292',.82)
 for(let i=0;i<8;i++){
   let x=11+i*9
   line(x,14,x-5,36,ink,.24,4)
   line(x+4,14,x-1,36,'d8774a',1.14,2,98)
   line(x+4,14,x+5,14,'ffdb82',1.22)
 }
})
tile('step',78,44,()=>{
 paint('392c33')
 for(let y of [4,12,20,28,36]){rect(0,y,w,3,'775345',1,0,73);rect(0,y,w,1,gold,1.2,0,141)}
})
tile('whitewall',42,44,()=>each((x,y,k)=>put(x,y,'262331',.56,k*.41+(Math.abs(y-21)>15?13:((x+Math.abs(y-22)*.4)%6<2?-7:3)))))
tile('molding',46,44,()=>each((x,y,k)=>put(x,y,'aa673b',.82,k+(y<8?48:y>38?-39:0),181,128)))
X=4;Y=431;row=0
tile('doorRose',94,69,()=>{
 enamel('972633')
 for(let y of [3,9])rect(0,y,w,y==3?4:1,'f6c170',.88,0,91)
 rect(0,60,w,2,'e8a257',.84,0,94)
 for(let s of [-1,1]){
   line(46,53,46+31*s,34,gold,1.18,2)
   leaf(46+s*17,42,19*s,-1)
   leaf(46+s*8,49,17*s,1)
 }
 rosette(46,33,.519)
})
Y=440
tile('quarter',94,65,()=>{
 enamel('9a2932')
 rect(0,3,w,4,'e8b15b',1,0,120)
 rect(0,9,w,1,'ffe5a3',1,0,120)
})
Y=431
tile('lamplens',54,54,()=>{
 each((x,y,k)=>{
    let d=Math.hypot(x-26,y-26)
    put(x,y,d>23?ink:d>20?gold:d>17?'7a4728':d>13?'dd9855':cream,d>21?.58:1.1,k*.43+(x%4==0?14:-8),(d>16&&d<22)?165:12,136)
 })
 line(14,12,21,23,shadow,.24);line(21,23,16,30,shadow,.25);line(21,23,31,26,shadow,.24)
})
X=432;Y=439;row=0
tile('spoke',68,68,()=>{
 each((x,y,k)=>{
    let a=Math.atan2(y-33.5,x-33.5),r=Math.hypot(x-33.5,y-33.5),rib=Math.cos(a*16)>.3
    let c=r>31?'26212b':r>29?'453840':r>25?'c9a877':r>22?'32232d':r>20?gold:r>18?red:r>8?(rib?'af713f':'211e28'):gold
    put(x,y,c,r>23?.76:r>18?1.1:rib?.79:.41,k*.62+(y<23?14:0),r>22?0:124)
 })
 for(let n=0;n<6;n++)disc(33.5+7*cos(n*pi/3),33.5+7*sin(n*pi/3),1,cream,1.35,133)
})
tile('windscreen',93,65,()=>{
 each((x,y,k)=>{
   let u=x+.85*y
   put(x,y,u>44&&u<56||u>60&&u<64?'53878a':u>80&&u<97?'30545c':'1b303d',.55,k*.31+(y<3?-19:0),0,110)
 })
 for(let p of [[.45,0,.52,.24],[.52,.24,.42,.41],[.42,.41,.5,.68],[.5,.68,.23,1],[.42,.41,.15,.35],[.15,.35,0,.48],[.42,.41,.77,.21],[.77,.21,1,.34]]){
    let [x,y,a,b]=p
    line(x*w,y*h,a*w,b*h,'90b3a0',.71)
 }
})
tile('rad',67,64,()=>{
 band(0,0,w,h,'341f28')
 for(let x=5;x<65;x+=5){
  rect(x,4,3,55,'8b513a',.89,0,162)
  rect(x,4,1,55,'d1a26b',1.3,0,169)
 }
 rect(31,0,4,h,'d29b54',1.34,0,176)
 disc(33,12,10,ink,1.32);disc(33,12,9,red,1.47);rosette(33,12,.24)
})

// The street kit fills the spare bands without changing any existing UV islands.
X=689;Y=440;row=0
tile('portico',48,66,()=>{
 each((x,y,k)=>{
   const a=abs(x-23.5),b=Math.max(0,24-y),r=Math.hypot(a,b)
   let c=r>24?'362d31':r>22?'9d7453':r>20?'e4bd80':r>18?'693e34':r>16?'181624':a<1?'151925':x%5===0?'16303a':'24505a'
   put(x,y,c,r>18?.79:.34,k*.54)
 })
 for(let s of [-1,1]){
   function half(x,y,X,Y,c,t=1){line(23.5+s*x,y,23.5+s*X,Y,c,1,t)}
   for(let i=0;i<4;i++){
     let a=i*pi/8;half(19*cos(a),24-19*sin(a),23*cos(a),24-23*sin(a),ink)
   }
   for(let y of [30,48]){
     for(let [x,j,t] of [[8,y,7],[9,y,5],[10,y,3],[11,y,1]])rect(23+s*x,j-t,2,2*t,'346467',.66)
     half(2,y-8,14,y-8,'0f212d');half(2,y-7,14,y-7,'739183');half(2,y+7,14,y+7,'122331')
     half(2,y-7,2,y+7,'0e2028');half(14,y-7,14,y+7,'709280')
   }
   for(let y of [25,54]){half(15,y,8,y,ink,2);disc(24+s*11,y,1,gold,1.2,173)}
   disc(23.5+s*3,39,2,ink);disc(23.5+s*3,39,1,cream,1.45,167)
   half(1,10,13,21,turq,2);half(1,11,13,21,'c9ad79')
   half(19,25,19,60,'bb875b',2)
 }
 rosette(23,15,.17)
 rect(6,59,36,2,ink,.39);rect(5,62,38,3,'af9269',.95)
})
tile('slate',96,64,()=>{
 each((x,y,k)=>{
   const j=y>>3,a=x+6*(j%2),u=a%12,v=y%8,val=hash(floor(a/12),j),lip=v==7||v==6&&(u<=1||u>=10)
   let c=lip||u==0?'1c1c2b':v<=1?'252536':v==5||u==1?'626076':'464354'
   if(val<.085)c=lip?'37222b':v<4?'543337':'945440'
   put(x,y,c,lip?.18:.31+v*.08,k*.49+floor(val*5)*6)
 })
})
tile('tracery',46,66,()=>{
 each((x,y,k)=>{
   let a=abs(x-22.5),r=Math.hypot(a,Math.max(0,20-y)),v=y%14
   let c=r>22?'362632':r>20?'ac805b':r>18?'e4bb75':r>16?'503c35':r>13?'0f1424':a<1||!v?'967346':v<3?'101429':'30314b'
   put(x,y,c,r>16?.8:.12,k*.24+Math.floor(y/17)*6)
 })
 for(let s of [-1,1]){
  line(22,8,22+s*11,20,gold);line(22,21,22+s*9,13,'c88d4d')
  line(22+s*11,28,22+s*4,35,'838299');line(22+s*11,30,22+s*6,35,'59576f')
 }
 rect(5,58,36,6,ink,.81);rect(5,59,36,2,'d2ac77',1.04)
})
tile('sunbleached',80,64,()=>{
 each((x,y,k)=>{
  let j=floor(y/16),a=x+20*(j%2),u=a%40,v=y%16
  put(x,y,u===0||v===0?'403337':u===1||v===1?'b19573':v===15?'523e37':'7b6354',u&&v?.63:.23,k*.56+floor(hash(j,floor(a/40))*4)*5)
 })
})
X=4;Y=296;row=0
tile('roses',84,44,()=>{
 each((x,y,k)=>put(x,y,'152629',.47,k*.4))
 for(let i=0;i<180;i++){
   let x=rng()*w,y=rng()*h,t=rng()*4|0
   line(x,y,x+rng()*9-4,y-rng()*6,['25403a','557546','739c51','314f3f'][t],.6+t*.09,2)
 }
 for(let i=0;i<29;i++){
   let x=rng()*w,y=5+rng()*32,r=i%4?3:4
   disc(x,y,r+1,'402033',.94);disc(x,y,r,i%3?'bd2148':'da673b',1.21)
   line(x-2,y,x,y-2,i%3?'ff8279':'ffce71',1.37,2);put(x+1,y,cream,1.24)
 }
})
tile('frieze',100,44,()=>{
 each((x,y,k)=>{
  let u=x%20,v=abs(y-22),c=v>19?ink:v>16?'d6ad71':v>12?'603736':v>9?'926543':u<4?'483137':'9c794d'
  put(x,y,c,v>19?.3:.8,k*.65,55,171)
 })
 for(let x=10;x<w;x+=20){
  disc(x,22,6,shadow);disc(x,22,4,gold,1.05,76);disc(x,21,2,cream,1.32,85)
 }
})
tile('awningGreen',96,44,()=>{
 each((x,y,k)=>{
  let u=x%16,c=u<=1?'433632':u<7?'e8cb94':u<9?'aa7b52':u<12?'43655b':'2e5248'
  put(x,y,c,.4+sin(x*pi/8)*.1,k*.71+(y<4?-28:0))
 })
})
tile('dusk',88,44,()=>{
 each((x,y,k)=>{
   let u=x%22,v=y%22
   put(x,y,!u||!v?'b1815a':u<4||v<4?'171526':abs(u+v-22)<2?'4c5665':'29283d',u&&v?.21:.73,k*.41)
 })
})

for(let i=0;i<P;i++){
 const x=i%n,y=(i-x)/n
 let dx=1.16*((height[i-1]||0)-(height[i+1]||0)),dy=1.16*((height[i-n]||0)-(height[i+n]||0))
 const a=127/Math.hypot(dx,dy,1)
 norm[3*i]=clamp(128+dx*a);norm[3*i+1]=clamp(128+dy*a);norm[3*i+2]=clamp(128+a)
}
function png(buf,suffix){
 let a=Buffer.alloc(P*3+H),hdr=Buffer.alloc(13)
 hdr.writeUInt32BE(n);hdr.writeUInt32BE(H,4);hdr[8]=8;hdr[9]=2
 for(let i=0;i<H;i++)buf.copy(a,i*(3*n+1)+1,i*n*3,(i+1)*n*3)
 function chunk(t,d){let b=Buffer.alloc(12+d.length);b.writeUInt32BE(d.length);b.write(t,4);d.copy(b,8);b.writeUInt32BE(z.crc32(b.subarray(4,-4)),b.length-4);return b}
 fs.writeFileSync(path.join(__dirname,'T_DH_StatueSquare'+suffix+'.png'),Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',hdr),chunk('IDAT',z.deflateSync(a)),chunk('IEND',Buffer.alloc(0))]))
}
png(rgb,'');png(orm,'_ORM');png(norm,'_N')
fs.writeFileSync(path.join(__dirname,'Tiles.json'),JSON.stringify(atlas))
console.log(Object.keys(atlas).length,Y+row)
