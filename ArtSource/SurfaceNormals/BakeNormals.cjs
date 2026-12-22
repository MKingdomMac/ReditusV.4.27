// Build DirectX tangent-space data from UE's original uncompressed TGA surface exports.
// node BakeNormals.cjs <export directory> [output directory]   (Node 22+)
const fs = require('node:fs'), path = require('node:path'), zlib = require('node:zlib');
const input = process.argv[2], out = process.argv[3] || __dirname;
const manifest = [];
const clamp = (x, a=0, b=1) => Math.max(a, Math.min(b, x));
const fract = x => x-Math.floor(x);
const hash = (x,y) => fract(Math.sin(x*33.918+y*71.51)*7331.4)-.5;
function chunk(id, bytes) {
  const n=Buffer.alloc(4), crc=Buffer.alloc(4), payload=Buffer.concat([Buffer.from(id),bytes]);
  n.writeUInt32BE(bytes.length);
  crc.writeUInt32BE(zlib.crc32(payload));
  return Buffer.concat([n,payload,crc]);
}
function png(name,w,h,buf) {
  const hdr=Buffer.alloc(13);
  hdr.writeUInt32BE(w); hdr.writeUInt32BE(h,4); hdr[8]=8; hdr[9]=2;
  fs.writeFileSync(path.join(out,name+'.png'),Buffer.concat([
    Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',hdr),chunk('IDAT',zlib.deflateSync(buf,{level:9})),chunk('IEND',Buffer.alloc(0))
  ]));
}
function atlas(file) {
  const src=fs.readFileSync(path.join(input,file+'.tga'));
  const w=src.readUInt16LE(12),h=src.readUInt16LE(14),bpp=src[16]/8;
  if(src[2]!==2 || ![3,4].includes(bpp)) throw Error(file);
  const start=18+src[0], data=new Float32Array(w*h);
  for(let y=0;y<h;y++) for(let x=0;x<w;x++) {
    const i=start+((src[17]&32?y:h-1-y)*w+x)*bpp;
    const b=src[i],g=src[i+1],r=src[i+2];
    // Keep the black recesses and mortar. Compress highlights and ignore holes.
    const l=(.25*r+.625*g+.125*b)/255;
    let z=clamp((l-.075)*1.38);
    if(bpp===4 && !src[i+3]) z=0;
    if(/Roofs|Wrecks/.test(file) && g>r*1.22+20) z=.15;
    if(file.endsWith('SandFlow')) z=g/255;
    data[y*w+x]=z;
  }
  return {w,h,data};
}
function relief(name,field,gain,opt={}) {
  const {w,h,data}=field, stride=1+3*w, pixels=Buffer.alloc(h*stride);
  const step=opt.step || 1, tw=opt.tile || w;
  let sum=0,largest=0;
  for(let y=0;y<h;y++) for(let x=0;x<w;x++) {
    const col=Math.floor(x/tw)*tw;
    function at(i,j) {
      const u=opt.wrapX?(i+w)%w:clamp(i,col,col+tw-1);
      const v=opt.wrapY?(j+h)%h:clamp(j,0,h-1);
      return data[v*w+u];
    }
    // Sobel bevels, confined to each UV strip. Damp sub-pixel highlights at grazing angles.
    const A=at(x-step,y-step),B=at(x,y-step),C=at(x+step,y-step),
          D=at(x-step,y),F=at(x+step,y),
          G=at(x-step,y+step),H=at(x,y+step),I=at(x+step,y+step);
    const k=(typeof gain==='function'?gain(x,y):gain)*.125;
    let nx=k*(A+2*D+G-C-2*F-I),ny=k*(A+2*B+C-G-2*H-I);
    const s=Math.min(1,(opt.limit||.39)/(Math.hypot(nx,ny)||1));
    nx*=s; ny*=s;
    const nz=1/Math.hypot(nx,ny,1), off=y*stride+1+3*x;
    pixels[off]=Math.round((1+nx*nz)*127.5);
    pixels[off+1]=Math.round((1+ny*nz)*127.5);
    pixels[off+2]=Math.round((1+nz)*127.5);
    sum+=1-nz*nz; largest=Math.max(largest,Math.acos(nz)*180/Math.PI);
  }
  if(!sum || !Number.isFinite(sum))throw Error('No relief: '+name);
  png(name,w,h,pixels);
  manifest.push([name,w,h,Math.sqrt(sum/(w*h)).toFixed(4),largest.toFixed(2)]);
}
// Height masks follow the original UV layouts. Do not emboss printed text,
// reflected sky, lamp bloom or the painted stripe on the glass.
function building(field,name) {
  const {w,h,data}=field;
  if(name==='DH_MagiciaTower') {
    const islands=JSON.parse(fs.readFileSync(path.join(__dirname,'../DeepHeremus/MagiciaTower/Islands.json'),'utf8'));
    const mask=new Float32Array(w*h);
    for(const [part,[l,t,bw,bh]] of Object.entries(islands)){
      for(let yy=-2;yy<bh+2;yy++)for(let xx=-2;xx<bw+2;xx++){
        const x=clamp(xx,0,bw-1),y=clamp(yy,0,bh-1),tone=data[(t+y)*w+l+x];
        let z=tone*.62;
        if(part==='sign')z=(y<11||y>=bh-10||x<8||x>=bw-8)?tone*.32:.14;
        if(part.startsWith('bay')){
          const u=x%44,win=x>=7&&x<87&&u>=7&&u<42&&y>=10&&y<57;
          const mullion=(Math.abs(u-24)<2||Math.abs(y-28)<1.5);
          z=win?(mullion?.36:.07+tone*.12):.45+tone*.19;
          if(y>=57&&y<61)z+=.15;
        }
        if(part.startsWith('reed'))z=.28*Math.sin(2*Math.PI*(x+2)/12)+.15*tone;
        if(part==='door')z=(x%22<9?.44:.035)+tone*.18;
        if(part==='steel'||part==='trim'||part==='pipe'||part==='cable'){
          z=.20*tone+.36*Math.sin(Math.PI*(y+.5)/bh);
          if(tone>.66)z+=.12;
        }
        if(part==='dust')z*=.22;
        mask[(t+yy)*w+l+xx]=z;
      }
    }
    return {w,h,data:mask};
  }
  if(name==='WestWorks'||name==='WW_Masonry'){
    for(let y=0;y<h;y++)for(let x=0;x<w;x++){
      const tile=(x>>8)+8*(y>>8), i=y*w+x;
      const u=clamp((x%256)-18,0,219),v=clamp((y%256)-18,0,219);
      if([8,19,30].includes(tile)){
        // Walls, brick and patch stock. Recess the joints on alternate rows.
        const step=tile===30?20:11, mx=(u+(Math.floor(v/step)%2)*step)%(2*step),my=v%step;
        const edge=Math.min(mx,2*step-3-mx,my,step-2-my);
        data[i]=.52*clamp((edge+1)/3)+.25*data[i];
      }else if([6,16,26].includes(tile)){
        const period=tile===16?22:44,xp=u%period;
        const bolt=xp>=6&&xp<10&&[4,112,209].some(y0=>v>=y0&&v<y0+5);
        data[i]=.37*clamp(Math.min(xp,period-3-xp)/3)+.1*data[i]+(bolt?.28:0);
      }else if([9,14,22,24,27].includes(tile))data[i]=.04*data[i];
      else data[i]*=.65;
    }
  }
  return field;
}
const sheets=[
 ['BanditCave_T_DrillTrain','DrillTrain',1.12],
 ['QuickSand_T_QS_Cableway','QS_Cableway',1.04],
 ['DeepHeremus_T_DH_NorthBank','DH_NorthBank',.55,{step:2,limit:.16}],
 ['DeepHeremus_T_DH_Waterworks','DH_Waterworks',1.22],
 ['DeepHeremus_T_DH_Spillway','DH_Spillway',1.26],
 ['DeepHeremus_T_DH_SpringFlow','DH_SpringFlow',.91,{wrapY:true,limit:.27}],
 ['DeepHeremus_T_DH_RidgeRoad','DH_RidgeRoad',x=>x<256?.48:1.3,{tile:256,wrapY:true}],
 ['DeepHeremus_MagiciaTower_T_DH_MagiciaTower','DH_MagiciaTower',1.2],
 ['DeepHeremus_Highway_T_DH_Wrecks','DH_Wrecks',.94,{step:2,limit:.26}],
 ['DeepHeremus_Highway_T_DH_Roofs','DH_Roofs',.94,{step:2,limit:.26}],
 ['DeepHeremus_Sirocco_T_DH_SandFlow','DH_SandFlow',2.35,{step:3,wrapX:true,wrapY:true}],
 ['Heremus_WestWorks_T_WestWorks','WestWorks',1.18,{step:2}],
 ['Heremus_WestWorks_Refit_T_WestWorks','WW_Masonry',1.18,{step:2}],
 ['Heremus_WestWorks_Refit_T_WW_Scree','WW_Scree',1.13],
 ['Heremus_WestWorks_Refit_T_WW_DryGrass','WW_DryGrass',.69,{limit:.18}],
 ['RediitBazaar_Textures_T_RediitBazaar_Color','RediitBazaar',1.04],
 ...['Ochre','Oxide','Sage'].map(f=>['T_CampCanvas_'+f,'CampCanvas_'+f,.81,{wrapX:true,wrapY:true,limit:.21}]),
 ...['VehereA','VehereB','VehereTavern','FelnisRefuge'].map(f=>['Vehere_T_'+f,f,.64,{step:3,limit:.19}])
];
for(const [file,name,g,opts] of sheets) relief('T_'+name+'_N',building(atlas(file),name),g,opts);
function surface(w,h,fn) {
  return {w,h,data:Float32Array.from({length:w*h},(_,i)=>fn(i%w,Math.floor(i/w)))};
}
// The original lorry shader uses integer U to choose a part, in 32 pixel cells.
relief('T_DH_Salvage_N',surface(512,32,(x,y)=>{
  const part=x>>5,u=((x%32)+.5)/32-.5,v=(y+.5)/32-.5;
  const d=Math.hypot(u,v),edge=Math.max(Math.abs(u),Math.abs(v));
  if(part===6) return d<.137?.72:Math.abs(d-.364)<.026?.54:d<.39?Math.abs(fract(Math.atan2(v,u)*1.59155+.5)-.5)<.098?.41:0:.25;
  if(part===7) return x%4<2?.04:.47;
  if(part===4) return .13*hash(0,y)+.05*hash(x>>2,y);
  if(part===5||part===8) return .45-d*d*.5;
  if((part===1||part===2)&&Math.min(Math.abs(u),Math.abs(v))>.38&&edge<.445)return .71;
  return (edge>.45?.08:.41)+.06*hash(x,y);
}),1.34,{tile:32});
relief('T_DH_SandGrain_N',surface(128,128,(x,y)=>{
  const a=Math.PI/64;
  return .21*hash(x>>1,y>>1)+.12*hash(x,y)+.22*Math.sin(a*(x*2+y*5)+1.4*Math.cos(a*(x*3-y)));
}),.82,{wrapX:true,wrapY:true,limit:.13});
console.table(manifest);
