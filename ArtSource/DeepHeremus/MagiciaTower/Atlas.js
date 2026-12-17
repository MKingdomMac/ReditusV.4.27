// Original pixel atlas for the Magicia tower. Run with Node.js. No source images.
const fs=require('fs'), z=require('zlib'), path=require('path')
let seed=12816
function rand(n){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return Math.floor(seed/4294967296*n)}
const W=512, atlas=Buffer.alloc(W*W*3), tiles={}
let sx,sy,w,h
function paint(x,y,c){
    if (x<0||x>=w||y<0||y>=h)return
    atlas.writeUIntBE(c,3*((sy+y)*W+sx+x),3)
}
function rgb(x,y){return atlas.readUIntBE(3*((sy+y)*W+sx+x),3)}
function shade(c,n){
    let v=0
    for(let k of [16,8,0])v=v*256+Math.min(255,Math.max(0,((c>>k)&255)+n))
    return v
}
function rect(x,y,a,b,c){for(let i=x;i<x+a;i++)for(let j=y;j<y+b;j++)paint(i,j,c)}
function line(x,y,a,b,c,r=1){
    let d=Math.max(Math.abs(a-x),Math.abs(b-y),1)
    for(let i=0;i<=d;i++)rect(Math.round(x+(a-x)*i/d),Math.round(y+(b-y)*i/d),r,r,c)
}
function tile(key,x,y,a,b,c){
    sx=x; sy=y; w=a;h=b;tiles[key]=[x,y,a,b];rect(0,0,w,h,c)
}
function wear(count,amp=12,sz=4){
    for(let i=0;i<count;i++){
        let x=rand(w),y=rand(h)
        rect(x,y,1+rand(sz),1+rand(sz),shade(rgb(x,y),rand(amp*2)-amp))
    }
}
function bevel(x,y,a,b,c){
    rect(x,y,a,b,shade(c,-38)); rect(x,y,a-2,b-2,c)
    rect(x,y,a-2,2,shade(c,45));rect(x,y,1,b-2,shade(c,27))
}
const umber=0x502d2a,night=0x20151f,shale=0x342029,cream=0xffd38a,red=0x91452a
function rivet(x,y){
    rect(x-3,y-3,7,8,umber);rect(x-2,y-3,5,6,0xe89651);rect(x-1,y-2,4,4,night)
    rect(x-1,y+1,2,1,0x754033);paint(x-2,y-3,cream)
}
tile('sign',8,8,496,136,0xd7a065)
// Stained enamel and negative lettering left when the glass fell away.
wear(810,10,13)
for(let x=9;x<488;x+=48){
    rect(x,1,1,133,0xb87a4d);rect(x+1,1,1,133,0xf4be7d)
    for(let y=12;y<132;y+=25){rect(x,y,2,2,0x9d5740);paint(x,y,cream)}
}
for(let i=0;i<240;i++){
    let x=rand(w),top=rand(6)>1,len=rand(17)+(i%6===0?rand(39):0)
    for(let j=0;j<len;j++)rect(x,top?7+j:127-j,rand(3)+1,1,[0x863e26,0xb46136,0xc97d48,0xd89154][Math.min(3,Math.floor(3*j/len)+rand(2))])
}
const font={
 M:['1000001','1100011','1100011','1010101','1010101','1001001','1000001','1000001','1000001','1000001'],
 a:['000000','000000','000000','011100','000010','011110','100010','100010','100010','011101'],
 g:['000000','000000','000000','011101','100011','100001','100001','100001','100011','011101','000001','100001','011110'],
 i:['0','1','0','1','1','1','1','1','1','1'],
 c:['00000','00000','00000','01110','10001','10000','10000','10000','10001','01110'],
 '=':['000000','000000','000000','000000','111111','000000','000000','111111'],
 h:['10000','10000','10000','10110','11001','10001','10001','10001','10001','10001'],
 t:['0000','0100','0100','1111','0100','0100','0100','0100','0101','0010'],
 ' ':['00']
}
const text='Magicia = Might', step=5, px=[],bolts=[]
let x0=Math.floor((w-([...text].reduce((n,c)=>n+font[c][0].length+2,0)-2)*step)/2)
for(let c of text){
    let rows=font[c]
    rows.forEach((row,y)=>[...row].forEach((b,x)=>{
        if(b==='1'){
            let a=x0+x*step,v=27+y*6
            px.push([a,v])
            if((y===0||y===3||y===9||y===12)&&(x===0||x===row.length-1))bolts.push([a+3,v+3])
        }
    }))
    x0+=step*(rows[0].length+2)
}
for(let [x,y] of bolts)for(let j=-2;j<3;j++)rect(x+j,y,1,rand(26)+7,rand(2)?0x9c4827:0xb66539)
for(let [r,c] of [[6,0xc5824e],[4,0x975237],[2,0x5e3025],[1,0x371d1f],[0,0x2b191a]])
    for(let [x,y] of px)rect(x-r,y-r,5+r*2,6+r*2,c)
for(let [x,y] of bolts)rivet(x,y)
for(let i=0;i<2;i++){
    bevel(0,i*125,496,11,0x964326);bevel(i*484,0,12,136,0x9b492b)
    for(let x of [10,58,148,237,329,432,485]){
        bevel(x-7,i*119,15,17,0x783324);rivet(x,8+i*119)
    }
}
wear(2300,13,3);wear(1550,32,2)
for(let [x,y,d] of [[22,33,1],[97,102,-1],[289,34,1],[377,104,-1],[470,84,1]]){
    line(x,y,x+5,y-6*d,umber,5);line(x+5,y-6*d,x+9,y-6*d,umber,5)
    line(x,y,x+5,y-6*d,0xa58264,3);line(x+5,y-6*d,x+9,y-6*d,0xe4c395,2)
}

function stone(c,size=15){
    for(let y=0;y<h;y+=size)
        for(let x=-(Math.floor(y/size)%2)*size;x<w;x+=size*2){
            let v=shade(c,rand(23)-11)
            rect(x,y,size*2,size,shade(v,-18));rect(x+1,y+1,size*2-1,size-1,v)
            rect(x+1,y+1,rand(size*2),1,shade(v,14))
        }
    wear(w*h/11,13);wear(w*h/26,35,2)
}
for(let i=0;i<8;i++){
    tile('bay'+i,8+(i%4)*104,152+Math.floor(i/4)*88,96,80,red)
    let rock=[0xb56b45,0x975138,0x874630,0xbf794d][i%4]
    stone(rock,10)
    for(let x of [7,52]){
        rect(x-2,8,40,54,0x663322)
        rect(x,10,36,49,shale)
        for(let p of [x+1,x+19]){
            rect(p,12,16,43,night)
            if(rand(5)>1)rect(p,22,16,33,[0x282029,0x35232a,0x211821][rand(3)])
            if(rand(2)){
                let n=rand(9)+2
                for(let j=0;j<10;j++)rect(p+rand(n),25+j*2,rand(6)+2,2,night)
            }
            rect(p,12,16,9,0x170f18)
        }
        rect(x,28,36,3,0x613428);rect(x,28,36,1,0x9e603e)
        bevel(x+15,10,5,48,0x884a30)
        if(i>3){
            rect(x,16,36,38,night)
            for(let j=0;j<10;j++)rect(x+rand(32),13,rand(4)+1,rand(15),0x311d20)
            if(i%2)line(x,41,x+33,26,0x59322a,3)
        }
        bevel(x-2,56,40,6,shade(rock,9))
        rect(x-1,62,39,4,shade(rock,-32))
        for(let j=0;j<8;j++)rect(x+rand(34),64,rand(3)+1,rand(14),shade(rock,-22))
    }
    for(let x of [-3,42,87])bevel(x,0,11,80,shade(rock,12))
    bevel(0,0,98,7,shade(rock,-12))
    rect(0,7,96,3,shade(rock,-40));wear(310)
}
for(let i=0;i<4;i++){
    tile('reed'+i,424+i%2*44,152+Math.floor(i/2)*88,36,80,umber)
    let c=[0xc67a48,0x9e5735,0xdd995c,0x783d2c][i]
    stone(c,16)
    for(let x of [3,14,25]){
        rect(x,0,2,80,shade(c,-45));rect(x+2,0,1,80,shade(c,-24))
        rect(x+3,0,2,80,shade(c,24));rect(x-1,0,1,80,shade(c,5))
    }
    wear(140,21)
}
tile('fan',8,328,160,132,night);stone(0x5a2b25,11)
for(let side of [-1,1])for(let k=0;k<5;k++){
    let a=k*.263,x=80+side*Math.round(Math.sin(a)*87),y=125-Math.round(Math.cos(a)*124)
    for(let j=0;j<8;j++){
        let c=[0xf6b967,0xeb9754,0xd88245,0xce763b,0xb45732,0x8d462d,0x602f29,0x492425][j]
        line(76+j,130,x-4+j,y,c,2)
    }
}
for(let i=0;i<5;i++)bevel(64+i*7,0,7,133,0xe58f50)
wear(500,24)
tile('door',176,328,88,132,umber)
stone(0x98563c)
for(let x of [4,27,50,73])bevel(x,0,11,132,0xd98d54)
for(let x of [15,38,61]){rect(x,11,12,121,night);rect(x,16,12,30,shale);rect(x,42,12,3,0xac6744)}
wear(300)
;['sandstone','terra','dark','dust'].forEach((key,i)=>{
    tile(key,272+(i%2)*120,328+Math.floor(i/2)*72,112,64,red)
    stone([0xcb8554,0x965139,0x4d2925,0xad6d50][i],16)
    if(i<2)for(let j=0;j<9;j++)rect(rand(112),0,rand(4)+1,rand(28),i?0x743522:0xb96e42)
})
;['trim','steel','pipe','cable'].forEach((key,i)=>{
    tile(key,8+i*126,468,118,36,umber)
    if(i===3){rect(0,0,118,36,0x301c20);return}
    let c=[0xd98948,0x823c28,0xb4572d][i]
    stone(c,18)
    rect(0,0,118,4,shade(c,45));rect(0,4,118,3,shade(c,-8));rect(0,24,118,5,shade(c,-31))
    rect(0,29,118,7,shade(c,-49))
    if(i===2)rect(0,10,118,5,0xe19454)
    else for(let x=7;x<118;x+=34)rivet(x,17)
    wear(140)
})
// Dilate each island to prevent bleeding at distant mip levels.
for(let [x,y,a,b] of Object.values(tiles)){
    for(let i=-4;i<a+4;i++)for(let j=-4;j<b+4;j++)
        if(i<0||j<0||i>=a||j>=b)
            atlas.writeUIntBE(atlas.readUIntBE(3*((y+Math.max(0,Math.min(b-1,j)))*W+x+Math.max(0,Math.min(a-1,i))),3),3*((y+j)*W+x+i),3)
}
function uint(n){const v=Buffer.alloc(4);v.writeUInt32BE(n>>>0);return v}
function chunk(name,pixels){
    let body=Buffer.concat([Buffer.from(name),pixels]),crc=-1
    for(let b of body){
        crc^=b
        for(let i=0;i<8;i++)crc=(crc>>>1)^((crc&1)?0xedb88320:0)
    }
    return Buffer.concat([uint(pixels.length),body,uint(~crc)])
}
let rows=[]
for(let y=0;y<W;y++)rows.push(Buffer.from([0]),atlas.subarray(3*y*W,3*(y+1)*W))
fs.writeFileSync(path.join(__dirname,'T_DH_MagiciaTower.png'),Buffer.concat([
    Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',Buffer.concat([uint(W),uint(W),Buffer.from([8,2,0,0,0])])),
    chunk('IDAT',z.deflateSync(Buffer.concat(rows))),chunk('IEND',Buffer.alloc(0))]))
fs.writeFileSync(path.join(__dirname,'Islands.json'),JSON.stringify(tiles,null,1)+'\n')

