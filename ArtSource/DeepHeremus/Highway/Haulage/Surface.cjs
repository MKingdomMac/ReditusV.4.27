// Node 22+. The material ID masks follow the UV islands in Haulage.py.
// Linear packed masks are R occlusion, G roughness and B metalness.
const fs=require('node:fs'), path=require('node:path'), z=require('node:zlib');
function block(id,b) {
 const a=Buffer.alloc(8),c=Buffer.alloc(4);
 a.writeUInt32BE(b.length); a.write(id,4);
 c.writeUInt32BE(z.crc32(b,z.crc32(a.subarray(4))));
 return Buffer.concat([a,b,c]);
}
function save(name,w,h,rgb){
 const b=Buffer.alloc(13);b.writeUInt32BE(w);b.writeUInt32BE(h,4);b[8]=8;b[9]=2;
 fs.writeFileSync(path.join(__dirname,name+'.png'),Buffer.concat([
  Buffer.from('89504e470d0a1a0a','hex'),block('IHDR',b),block('IDAT',z.deflateSync(rgb,{level:9})),block('IEND',Buffer.alloc(0))]));
}
function read(name){
 const f=fs.readFileSync(path.join(__dirname,name+'.png')),w=f.readUInt32BE(16),h=f.readUInt32BE(20);
 if(w!==1536||h!==1024||f[24]!==8||f[25]!==2||f[28])throw Error('Expected 1536x1024 RGB8 '+name);
 let dat=[];
 for(let i=8;i<f.length;){let l=f.readUInt32BE(i);
 if(f.toString('ascii',i+4,i+8)==='IDAT')dat.push(f.subarray(i+8,i+8+l));i+=l+12}
 const src=z.inflateSync(Buffer.concat(dat)),s=3*w,px=Buffer.alloc(h*s);
 for(let j=0;j<h;j++){
  let t=src[j*(s+1)];
  for(let k=0;k<s;k++){
   let i=j*s+k, a=k>=3?px[i-3]:0,b=j?px[i-s]:0,c=j&&k>=3?px[i-s-3]:0;
   const pa=Math.abs(b-c),pb=Math.abs(a-c),pc=Math.abs(a+b-2*c);
   px[i]=src[i+1+j]+[0,a,b,(a+b)>>1,pa<=pb&&pa<=pc?a:pb<=pc?b:c][t];
  }
 }
 return {w,h,px}
}
const sat=x=>Math.max(0,Math.min(1,x));
const fields={ // pure metal fraction, roughness, sculpted depth, maximum slope
 paint:[0,.62,.71,.245], iron:[.83,.46,.9,.32], brass:[.92,.37,.91,.32],
 steel:[.8,.47,.66,.22], rubber:[0,.88,1.24,.38], leather:[0,.79,.63,.21],
 glass:[0,.27,.085,.06],wood:[0,.86,.87,.28],chalk:[0,.93,.63,.2],
 tin:[0,.66,1.23,.34], rag:[0,.91,.33,.14], dark:[0,.92,.11,.09]
};
for(const id of ['Hauler','Barricade']){
 const name='T_DH_'+id,{w,h,px}=read(name),s=w*3+1,N=Buffer.alloc(s*h),M=Buffer.alloc(s*h);
 const height=new Float32Array(w*h),limit=new Float32Array(w*h);
 let metals=0,dist=0,peak=0;
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const i=y*w+x,k=y*s+1+x*3,r=px[3*i],g=px[3*i+1],b=px[3*i+2],a=(.24*r+.62*g+.14*b)/255;
   const box=(l,t,u,v)=>x>=l&&x<=u&&y>=t&&y<=v, disk=(u,v,d)=>((x-u)**2+(y-v)**2)<d*d;
   let mat='paint',extra=0;
   if(id==='Hauler'){
    if(y>530 && x<1098){
     if(y<646&&x>370&&x<786) mat=(y>586&&y<641&&a<.3)?'glass':'steel';
     else if(box(504,754,790,858)&&a<.24)mat='glass';
     else if(box(266,634,324,964)||box(816,634,878,964))mat=(y>857&&y<924&&r>g*1.13&&g>80)?'brass':'leather';
     else if(y<794&&b>g*.91&&g>r*.82)mat='steel';
     else if(r>b*1.4&&g>99)mat='brass';
    }else if(y<515){
     if(disk(373,425,49)||disk(700,375,91))mat='brass';
     else if(disk(373,425,77)||disk(700,375,154)||box(726,389,926,510)||box(1078,372,1150,494)||box(1360,372,1438,494))mat='rubber';
     else if((box(495,89,804,171)||box(1150,93,1365,165))&&a<.4)mat='glass';
     else if(box(343,69,392,129))mat='iron';
     else if(box(322,20,410,77)||box(558,17,803,53)||box(1161,197,1342,352)||box(411,207,515,325)||box(1217,395,1298,454)||box(127,381,174,439))mat='brass';
    }else if(box(1108,738,1345,843))mat='wood';
    else if(box(1216,860,1326,988))mat='steel';
    else if(x>1331&&y>782)mat=disk(1429,897,60)?'brass':'rubber';
    else if(box(1117,674,1467,714)&&g>93)mat='brass';
   }else{
    if(y<316&&x<776){mat='tin';extra=.15*Math.cos((x-38)*Math.PI/24);}
    else if(box(1097,103,1467,207))mat='iron';
    else if(box(9,356,647,566))mat=y<392&&(disk(119,375,30)||disk(551,375,30))?'iron':'chalk';
    else if(box(1030,318,1535,568))mat='rubber';
    else if(box(568,574,990,740))mat='rag';
    else if(box(986,571,1535,790))mat='wood';
    else if(box(5,831,980,915))mat=(x>173&&x<280||x>599&&x<655)?'leather':'brass';
    else if(x>986&&y>798||x>816&&y>=917||box(537,755,975,822))mat='iron';
    if(y<79 && x>776&&g>90)mat='brass';
   }
   if(a<.075&&b>=g&&r<26)mat='dark';
   let [metal,rough,dep,lim]=fields[mat];
   // Rust through bare metal; wear is confined to the metal pieces.
   const oxide=sat((r-g-22)/60)*sat((168-g)/82)*(mat==='brass'?.48:1);
   metal*=sat((a-.08)*6)*(1-oxide);
   const roughness=sat(rough+.15*oxide+.1*(.46-a));
   const ao=1-.23*sat((.24-a)*5);
   M[k]=Math.round(255*ao);M[k+1]=Math.round(255*roughness);M[k+2]=Math.round(255*metal);
   height[i]=dep*sat((a-.065)*1.29)+extra;limit[i]=lim;
   if(metal>.5)metals++;
 }
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const i=y*w+x,k=y*s+1+3*x;
   function p(dx,dy){return height[Math.min(h-1,Math.max(0,y+dy))*w+Math.min(w-1,Math.max(0,x+dx))]}
   // DirectX tangent basis. Blend the two Sobel radii to follow pixel clusters.
   let u=0,v=0;
   for(let q of [1,2]){
    u+=(2*(p(-q,0)-p(q,0))+p(-q,-q)+p(-q,q)-p(q,-q)-p(q,q))/16;
    v+=(2*(p(0,-q)-p(0,q))+p(-q,-q)+p(q,-q)-p(-q,q)-p(q,q))/16;
   }
   const m=Math.min(1,limit[i]/(Math.hypot(u,v)||1));u*=m;v*=m;
   const n=1/Math.hypot(1,u,v);
   N[k]=Math.round(127.5*(1+u*n));N[k+1]=Math.round(127.5*(1+v*n));N[k+2]=Math.round(127.5*(1+n));
   peak=Math.max(peak,Math.acos(n));dist+=1-n*n;
 }
 if(metals<5000||peak<.1)throw Error('Missing map data');
 save(name+'_N',w,h,N);save(name+'_ORM',w,h,M);
 console.log(name,'metal texels',metals,'normal rms',Math.sqrt(dist/(w*h)).toFixed(4),'max degrees',(peak*180/Math.PI).toFixed(2));
}
