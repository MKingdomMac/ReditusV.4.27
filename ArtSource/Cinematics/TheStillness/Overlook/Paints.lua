local dir=app.params.dir.."/"
local pc=app.pixelColor
local W,H=512,512
local floor,sin,cos,rand,abs,min,max,sqrt=math.floor,math.sin,math.cos,math.random,math.abs,math.min,math.max,math.sqrt
math.randomseed(17813)
local function rgb(v) return pc.rgba((v>>16)&255,(v>>8)&255,v&255,255) end
local function mix(a,b,w)
 w=min(1,max(0,w))
 return pc.rgba(floor(pc.rgbaR(a)*(1-w)+pc.rgbaR(b)*w),floor(pc.rgbaG(a)*(1-w)+pc.rgbaG(b)*w),floor(pc.rgbaB(a)*(1-w)+pc.rgbaB(b)*w),255)
end
local function palette(t)for i,v in ipairs(t) do t[i]=rgb(v)end return t end
local s,im,rect
local function start(w,h)W,H=w,h;s=Sprite(w,h,ColorMode.RGB);rect={0,0,W,H};im=Image(w,h,ColorMode.RGB)end
local function save(name)
 s:newCel(s:newLayer(),s.frames[1],im)
 s:saveAs(dir..name..".aseprite");im:saveAs(dir.."T_"..name..".png")
end
local function p(x,y,c)
 x=floor(x);y=floor(y);if x>=rect[1] and y>=rect[2] and x<rect[3] and y<rect[4] then im:drawPixel(x,y,c)end
end
local function line(x,y,X,Y,c)
 local n=max(1,floor(max(abs(X-x),abs(Y-y))))
 for i=0,n do p(x+i*(X-x)/n,y+i*(Y-y)/n,c) end
end
local function blob(x,y,r,h,c)
 for v=-h,h do local k=floor(r*sqrt(1-v*v/(h*h))) line(x-k,y+v,x+k,y+v,c)end
end
local function smooth(a,b,t)return a+(b-a)*t end
local fir=palette{0x102025,0x183135,0x234638,0x36593b,0x516a3d,0x7d8b45,0xa7aa52,0xd1c967,0xffdf8b}
local g=palette{0x14272a,0x263831,0x32492b,0x485e30,0x637532,0x879539,0xaeb541,0xd5cc56,0xf9df7a}
local b=palette{0x181824,0x252129,0x3d3031,0x53392c,0x77503b,0x966642,0xc2884a,0xe7b560,0xffdf8b}
local f=palette{0xf7b87d,0xe57e83,0xc95364,0xffdfaa,0xf9f4cf,0xffc858,0xf8edd1,0xffb1b4}
start(512,512)
local function branch(x,y,X,Y,r,R)
 local n=math.ceil(max(abs(X-x),abs(Y-y)))
 local phi=math.atan(Y-y,X-x)
 for i=0,n do
  local t=i/n;local q=smooth(r,R,t);local u=smooth(x,X,t);local v=smooth(y,Y,t)
  for j=-q,q,.55 do
   local k=.5+.5*j/max(q,.1)
   local a=floor(1+5*k+sin(j*.9+x*.1+sin(i*.09))*.76+sin(j*.4+i*.03)*.7+rand()*.52)
   if k>.94 then a=7 end
   p(u-sin(phi)*j,v+cos(phi)*j,b[min(9,max(1,a))])
  end
 end
end
local function clump(x,y,r,n,h,sh,pal)
 for j=1,n do
  local a=rand()*6.283;local z=sqrt(rand())
  local u=x+cos(a)*r*z;local v=y+sin(a)*r*z*h
  local k=floor(sh+sin(a*2.1+z)*.75+(y-v)/max(2,r*.21)+(u-x)/r+rand(-1,1))
  local size=rand(2,4)
  blob(u,v,size,math.ceil(size*.62),pal[min(9,max(1,k))])
  for q=1,4 do
   local xx=u+rand(-5,3);local yy=v+rand(-3,1)
   local col=pal[min(9,max(1,k+rand(0,2)))]
   p(xx,yy,col);p(xx+1,yy-1,col);p(xx+2,yy-1,col)
  end
 end
end
-- Broad oak, with a flared continuous trunk, buried heel and climbing ivy
rect={2,2,254,254}
for _,v in ipairs{{121,249,119,211,22,15},{119,217,109,177,16,13},{109,182,130,136,14,9},{130,144,116,93,10,6},{116,97,104,39,7,2},{114,195,67,154,8,5},{67,155,44,110,6,2},{67,155,16,142,5,2},{22,141,8,116,2,1},{111,182,162,156,8,5},{159,157,212,148,5,2},{210,149,234,123,2,1},{169,156,192,114,4,2},{122,149,84,109,7,3},{130,137,167,78,7,1},{109,173,99,145,4,1}}do branch(table.unpack(v))end
for i=1,7 do
 local x=rand(90,151)
 branch(x,252,118+rand(-9,9),217+rand(-4,15),4,rand(2,6))
end
for i=1,68 do local x=rand(97,135);local y=rand(201,245); if pc.rgbaA(im:getPixel(x,y))>0 then blob(x,y,rand(1,2),1,g[rand(2,5)])end end
for i=1,24 do local x=rand(43,210);local y=rand(99,117)-abs(148-x)*.05
 clump(x,y,rand(15,29),68,.69,rand(1,3),g)
end
for i=1,35 do local x=rand(49,209);local y=rand(29,98)+abs(110-x)*.09
 clump(x,y,rand(19,41),130,.57,rand(2,5),g)
end
for i=1,14 do local x=rand(56,201);clump(x,rand(19,45),rand(18,35),94,.57,rand(4,6),g)end
-- Lower foliage cascading over branch tips. Keep every cluster clear of the atlas border.
for _,v in ipairs{{106,128,15,2},{149,119,16,3},{67,137,12,2},{53,123,18,2},{30,129,20,3},{21,139,13,2},{190,121,21,4},{211,112,24,3},{227,121,19,3},{218,133,13,4},{172,105,14,4},{55,100,27,4},{107,101,25,2},{15,111,9,4},{239,107,8,5},{204,101,18,4}} do
 clump(v[1],v[2],v[3],82,.62,v[4],g)
end
for _,v in ipairs{{175,151,201,130,4,1},{133,144,161,125,3,1},{34,145,48,135,3,1},{83,168,58,142,4,1},{123,155,144,126,3,1},{211,148,221,136,2,1}} do branch(table.unpack(v)) end
for i=1,10 do
 local x=({22,62,72,98,157,182,200,218,221,227})[i]
 local y=({135,135,130,122,116,114,118,127,134,120})[i]
 for j=0,rand(10,22) do
  local xx=x+sin(j*.4)*1.1
  p(xx,y+j,g[3])
  if j%3==1 then
   local k=(j%2==0 and -1 or 1)
   line(xx,y+j,xx+3*k,y+j-2,g[rand(3,7)])
   line(xx+2*k,y+j-1,xx+3*k,y+j-1,g[rand(4,6)])
  end
 end
end
for i=1,54 do
 local f=rand(0,1)
 local x=114+f*18+sin(f*15)*3+rand(-4,4)
 local y=192+f*52
 local a=rand(3,6)
 p(x,y,g[a]);p(x+1,y,g[a+1]);p(x+1,y+1,g[a])
end
-- Close single-pixel gaps between angled strokes of the limbs.
for pass=1,2 do
 local src=Image(im)
 for y=107,245 do for x=9,243 do
  if pc.rgbaA(src:getPixel(x,y))==0 then
   local count=0;local ink
   for j=-1,1 do for i=-1,1 do
    local c=src:getPixel(x+i,y+j)
    if pc.rgbaA(c)>0 and pc.rgbaR(c)>pc.rgbaG(c) then
     count=count+1;ink=c
    end
   end end
   if count>=4 then p(x,y,ink)end
  end
 end end
end
math.randomseed(643)
-- Evergreen silhouettes
for k=0,5 do
 local x,y=41+82*k,468
 rect={x-39,260,x+40,y+2}
 local h=rand(179,201)
 branch(x,y,x-1,y-h,3,1)
 for j=1,62 do
  local a=j/62;local v=y-h+a*(h-31)
  local width=(2+a*(k%3==1 and 28 or 36))*(.68+.33*rand())
  for side=-1,1,2 do
   local dy=rand(-2,3)
   for i=0,width do
    local u=x+side*i
    local yy=v+dy+i*(.45+.16*sin(j*2))+2*sin(i*.15)
    local l=rand(1,6)+floor(width*.13)
    local sun=(side>0 and 2 or 0)+rand(-1,1)
    local ix=min(8,3+floor(i/width*2)+sun)
    for t=l,0,-1 do p(u,yy+t,fir[max(1,ix-floor(t/l*4.2))]) end
    if rand()>.42 then line(u,yy+2,u+side*2,yy-1,fir[min(9,ix+1)])end
   end
  end
 end
end
-- Bushes
for k=0,8 do
 local x=298+(k%3)*84;local y=84+floor(k/3)*84
 rect={x-39,y-78,x+40,y-1}
 for i=1,9 do
  local xx=x+rand(-24,23);local yy=y-rand(12,32)+abs(x-xx)*.44
  branch(x,y,xx,yy,2,1)
  clump(xx,yy,rand(10,19),29,.91,rand(2,5),k%3==0 and fir or g)
 end
 for i=1,5 do clump(x+rand(-21,21),y-10,10,17,.66,rand(2,4),g)end
 if k%3==2 then for i=1,21 do local u=x+rand(-27,25);local v=y-rand(8,25)
 if pc.rgbaA(im:getPixel(u,v))>0 then blob(u,v,1,1,f[3]);p(u+1,v-1,f[2])end end end
end
for k=0,9 do
 local x=25+k*51;local y=510
 rect={x-23,473,x+24,511}
 for j=1,36 do
  local u=x+rand(-19,19);local v=y-rand(0,2)
  local h=rand(3,k<5 and 13 or 20);local dx=rand(-5,4)
  local ix=rand(3,6)
  line(u,v,u+dx,v-h,g[ix-1]);line(u+1,v,u+dx+1,v-h,g[ix])
  line(u+dx+1,v-h,u+dx+1,v-h+2,g[ix+2])
 end
 if k>4 then for i=1,rand(4,8) do
  local u=x+rand(-19,18);local v=y-rand(11,31);local xx=u+rand(-5,5)
  line(xx,y,u,v,g[3]);line(u,v+6,u+rand(-3,4),v+4,g[6])
  local c=({f[5],f[1],f[8],f[2],f[6]})[k-4]
  blob(u,v+1,1,1,b[4]);line(u-2,v,u+1,v,c);p(u+1,v-1,f[5]);p(u-1,v-1,c);p(u,v+1,f[6])
 end end
end
save("HeremusFlora")
-- Clouds and distant peaks. The treeline in front of this is placed on terrain.
start(768,384)
local sky=palette{0x6bafbf,0xffefce,0xfff6d3,0xfff8ee}
local function haze(x,y)return math.exp(-((x-510)/132)^2-((y-73)/108)^2)end
local function ridge(x,a)
 return sin(x*.012+a)*16+sin(x*.031-a)*7+sin(x*.071+a)*3+sin(x*.16+a)*2+sin(x*.39-a)*1.1+sin(x*1.3)*.6
end
for y=0,H-1 do for x=0,W-1 do
 local c=mix(sky[1],sky[2],floor(y/3)/55)
 p(x,y,mix(c,sky[3],haze(x,y)*1.48))
end end
for j=1,41 do local x,y=rand(0,W),rand(9,104)
 for i=1,24 do local k=max(0,min(W-1,x+rand(-57,52)));local yy=y+rand(-4,3)
  blob(k,yy,rand(6,51),rand(1,3),mix(im:getPixel(k,yy),sky[4],.22))end end
blob(510,73,12,12,sky[4])
for i,c in ipairs(palette{0xa8ac9b,0x8f9f99,0x768e89,0x557d72,0x36675b,0x31574e})do
 for x=0,W-1 do
  local r=floor(87+i*24+ridge(x,i*6.88)-abs(410-x)*.107)
  local side=ridge(x+6,i*6.88)-ridge(x,i*6.88)
  for y=r,383 do
   local w=(y-r)/100+.66*haze(x,y)+max(0,side)*.018
   if (sin((x+y)*.065+i*.12)+sin((x+y)*.183))>.84 then w=w+.065 end
   if i<=2 and y<r+4+ridge(x,i)*.41 and side>0 then w=w+.24 end
   p(x,y,mix(c,sky[3],w))
  end
 end
end
save("HighCountry")
