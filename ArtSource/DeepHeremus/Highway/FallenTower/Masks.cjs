// Packed material IDs for the existing Magicia atlas. R cavity, G roughness, B metal.
const fs=require('node:fs'), path=require('node:path'), z=require('node:zlib');
const islands=require('../../MagiciaTower/Islands.json');
const n=512,s=3*n+1,buf=Buffer.alloc(n*s);
for(let y=0;y<n;y++)for(let x=0;x<n;x++){
 const p=y*s+x*3+1;
 buf[p]=238;buf[p+1]=217;
}
for(const [type,[x,y,w,h]] of Object.entries(islands)){
 for(let j=-4;j<h+4;j++)for(let i=-4;i<w+4;i++){
  const u=Math.max(0,Math.min(i,w-1)),v=Math.max(0,Math.min(j,h-1));
  const p=(y+j)*s+(x+i)*3+1;
  let ao=244,rough=215,metal=0;
  if(type.startsWith('bay')){
    let a=u%44;
    if(u>=7&&u<87&&v>=10&&v<57){
       if(Math.abs(a-24)<2||Math.abs(v-28)<2){ao=174;rough=164;metal=110}
       else {ao=112;rough=type.replace('bay','')<4?114:178}
    }
  }
  if(type.startsWith('reed')){ao=190+Math.round(58*Math.abs(Math.sin(u*.28)));rough=193}
  if(type==='trim'){rough=138;metal=185}
  if(type==='pipe'){rough=146;metal=162}
  if(type==='steel'){rough=163;metal=151}
  if(type==='cable'){rough=193;metal=60;ao=165}
  if(type==='dark'){rough=237;ao=158}
  if(type==='dust'){rough=246}
  if(type==='fan'&&Math.abs(u-80)<9){metal=156;rough=148}
  buf.set([ao,rough,metal],p);
 }
}
function chunk(id,b) {
 const head=Buffer.alloc(8),crc=Buffer.alloc(4);head.writeUInt32BE(b.length);head.write(id,4);
 crc.writeUInt32BE(z.crc32(b,z.crc32(head.subarray(4))));
 return Buffer.concat([head,b,crc]);
}
let hdr=Buffer.alloc(13);hdr.writeUInt32BE(n);hdr.writeUInt32BE(n,4);hdr[8]=8;hdr[9]=2;
fs.writeFileSync(path.join(__dirname,'T_DH_FallenTower_ORM.png'),Buffer.concat([
 Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',hdr),chunk('IDAT',z.deflateSync(buf)),chunk('IEND',Buffer.alloc(0))]));

