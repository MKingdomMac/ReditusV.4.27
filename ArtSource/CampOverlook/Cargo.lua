-- Aseprite batch. Paint, explicit relief and light mask share a texel grid.
local dir=app.params.dir or app.fs.filePath(app.scriptPath)
local pc=app.pixelColor
local F,R,abs,min,max,cos,sin,sqrt,pi=math.floor,math.random,math.abs,math.min,math.max,math.cos,math.sin,math.sqrt,math.pi
math.randomseed(93226)
local art=Sprite(512,512,ColorMode.RGB)
local atlas,norm,light=Image(art.spec),Image(art.spec),Image(art.spec)
local black=pc.rgba(0,0,0,255)
norm:clear(pc.rgba(128,128,255,255));light:clear(black)
local function pal(s)
 local t={}
 for c in s:gmatch('%x%x%x%x%x%x') do t[#t+1]=pc.rgba(tonumber(c:sub(1,2),16),tonumber(c:sub(3,4),16),tonumber(c:sub(5,6),16),255) end
 return t
end
local ink=pal('180f1c')[1]
local sand=pal('291c27 493039 65423f 81564b 946651 ab785b bf8f67 d6a878 e6ba88 f1d19c fce3b6')
local stone=pal('271e2a 433139 5a4041 70504a 805f52 987461 ae896b c6a47f dabc95 eacc9e ffe3ac')
local brick=pal('221723 41232b 582c2b 70362d 944636 ab593c be6f49 d48a58 e3a16c f3bf80')
local wood=pal('160f1c 291826 40202a 5b2a28 753927 94492b b16232 cb8041 e8a95a f5cd83')
local slate=pal('131321 17212c 1f313c 28434e 335764 45727a 64888a 85a39a b6c2a2 dbce9f')
local iron=pal('130f1d 211b29 322837 473b41 655153 977664 c3986c e5b976 fce4a4')
local gold=pal('351524 693127 90442c b96a2c df9137 f3ba47 ffda66 fff39a ffffd9')
local moss=pal('30232a 39332a 49442a 54562a 62682e 767832 89913e a09f47 c3b659 d6c674')
local wine=pal('260e20 441025 68132b 92152a b11d2b d53931 f45632 ff9743')
local ox,oy,w,h,im,Z,E,layer
local rects={}
local function begin(name,x,y,a,b)
 for k,r in pairs(rects) do assert(x+a<=r[1] or y+b<=r[2] or x>=r[1]+r[3] or y>=r[2]+r[4],name..' overlaps '..k) end
 assert(x+a<=512 and y+b<=512,name)
 ox,oy,w,h=x,y,a,b
 layer=not next(rects) and art.layers[1] or art:newLayer()
 layer.name=name; im=Image(a,b,ColorMode.RGB); Z={};E={}
 rects[name]={x,y,a,b}
end
local function P(x,y,c,z,e)
 x=F(x+.5);y=F(y+.5)
 if x<0 or y<0 or x>=w or y>=h then return end
 local k=y*w+x
 im:drawPixel(x,y,c)
 Z[k]=z or Z[k] or 0;E[k]=e or 0
end
local function B(x,y,a,b,c,z,e)
 for j=0,b-1 do for i=0,a-1 do P(x+i,y+j,c,z,e) end end
end
local function L(x,y,a,b,c,z,e)
 local len=max(1,math.ceil(max(abs(a-x),abs(b-y))))
 for i=0,len do P(x+(a-x)*i/len,y+(b-y)*i/len,c,z,e) end
end
local function disc(x,y,r,c,z,e)
 for j=-r,r do local m=F(sqrt(r*r-j*j)+.25);B(x-m,y+j,2*m+1,1,c,z,e) end
end
local function finish()
 if #layer.cels==0 then art:newCel(layer,1,im,Point(ox,oy)) else layer:cel(1).image=im;layer:cel(1).position=Point(ox,oy) end
 atlas:drawImage(im,Point(ox,oy))
 for y=0,h-1 do for x=0,w-1 do
  local k=y*w+x; local t=Z[k]
  if t then
   local dx=((x>0 and Z[k-1] or t)-(x<w-1 and Z[k+1] or t))*.47
   local dy=((y>0 and Z[k-w] or t)-(y<h-1 and Z[k+w] or t))*.47
   local len=127/sqrt(1+dx*dx+dy*dy)
   norm:drawPixel(x+ox,y+oy,pc.rgba(F(128+dx*len),F(128+dy*len),F(128+len),255))
   local v=E[k]; if v and v>0 then light:drawPixel(x+ox,y+oy,pc.rgba(v,v,v,255)) end
  end
 end end
end
local function hash(x,y) return (sin(x*73.238+y*152.214)*43147.311)%1 end
local function tone(p,i) return p[max(1,min(#p,F(i)))] end
local function noise(x,y)
 local a,b=F(x),F(y); local u,v=x-a,y-b
 return (1-v)*((1-u)*hash(a,b)+u*hash(a+1,b))+v*((1-u)*hash(a,b+1)+u*hash(a+1,b+1))
end
local function wear(p,q,x,y)
 local v=hash(F(x/3),F(y/2))+.4*hash(x,y)
 return tone(p,q+(v<.24 and -1 or v>1.11 and 1 or 0))
end
-- Rediit salvage yard. Each layer is painted at roughly 1.7 cm per texel.
local brass=pal('20131b 522629 8c4323 be6931 e5a64a f7d881 fff2b3')
local steel=pal('16121e 272030 423445 675261 866969 ac8e7c d6ba8c f5d593')
local oak=pal('190f1b 301a22 4a2021 632b23 82402a a8592e c5793d dd9751 f1ba72 ffe09b')
local pine=pal('180f19 38202b 502b2a 703d2c 995534 bd7847 d89758 e6b467 ffe1a2')
local tin=pal('131524 222333 2f3746 495062 697380 879994 b8c1ac fbe4aa')
local copper=pal('2a1323 53212c 813028 a34430 bd5e38 d78045 eea564 ffcd86 ffe8b8')
local sea=pal('16131e 1d232b 223135 254448 2a5c5e 377774 5f9284 9bb99a e4d5a5')
local function pin(x,y,p)
 p=p or brass
 B(x-1,y,3,2,ink,0);B(x,y-1,1,3,p[3],1);P(x,y,p[6],1.6)
end
local function timber(a,b,p,n)
 for y=0,b-1 do for x=0,a-1 do
  local j=F(y/n);local t=y%n
  local r=hash(F(x/5),j+12)
  local v=5+F(hash(j,3)*2.1)+(r<.17 and -1 or 0)
  local g=hash(F(x/7),y+F(x/23)*11)
  if g<.17 then v=v-1 elseif g>.84 then v=v+1 end
  if t==0 then v=1 elseif t==1 then v=8-(r<.3 and 1 or 0) elseif t==n-1 then v=3 end
  P(x,y,tone(p,v),t==0 and 0 or t==n-1 and .4 or .95)
 end end
 for j=0,F(b/n)-1 do
  local x,y=R(5,a-7),j*n+F(n*.53)
  L(x-4,y+1,x-1,y,p[4],.8);B(x-1,y,4,2,p[3],.6);B(x-1,y-1,4,1,p[4],.7)
  L(x+2,y,x+5,y-1,p[4],.6);L(x-1,y+2,x+4,y+1,p[7],1.2)
 end
end
local function band(x,y,n,b,p)
 B(x,y,n,b,p[1],.6);B(x+1,y+1,n-2,b-2,p[3],1.25)
 L(x+1,y+1,x+n-2,y+1,p[5],1.4);L(x+1,y+1,x+1,y+b-3,p[4],1.35)
 for i=2,b-2,4 do P(x+1,y+i,p[6],1.32) end
end
local function crate(x,y,key,rev)
 begin(key,x,y,32,32)
 timber(w,h,rev and pine or oak,8)
 for i=1,30 do
  local u=rev and 31-i or i
  L(i,u-3,i,u+4,ink,0);L(i,u-2,i,u+2,pine[6],1.2)
  P(i,u-2,pine[8],1.4);P(i,u+2,oak[4],1.15)
  if i%7<4 then P(i,u,pine[5],1.1) end
 end
 for i=0,3 do
  L(i,0,i,31,oak[({2,7,6,4})[i+1]],1.6);L(31-i,0,31-i,31,oak[({1,4,5,6})[i+1]],1.6)
  L(1,i,30,i,pine[({2,8,6,3})[i+1]],1.6);L(1,31-i,30,31-i,oak[({1,4,6,7})[i+1]],1.6)
 end
 for _,u in ipairs({0,26}) do for _,v in ipairs({0,27}) do band(u,v,6,5,steel);pin(u+2,v+2) end end
 finish()
end
crate(0,0,'Slats',false);crate(34,0,'Lid',true)
begin('Wagon',68,0,68,32)
timber(w,h,oak,10)
for _,x in ipairs({0,14,48,62}) do
 band(x,0,6,32,steel)
 for j=0,2 do pin(x+3,5+j*10) end
end
L(0,0,67,0,ink,1);B(1,1,66,2,pine[7],1.4);L(1,1,66,1,pine[9],1.6)
B(0,29,68,3,ink,0);L(1,29,66,29,steel[4],1.6)
finish()
begin('Shaft',138,0,62,7);timber(w,h,pine,7)
for _,x in ipairs({0,10,44,55}) do band(x,0,5,7,steel);pin(x+2,3) end
finish()
begin('Rim',202,0,68,6);timber(w,h,pine,6);L(0,5,67,5,ink,0)
for _,x in ipairs({0,14,48,62}) do band(x,0,6,6,steel);pin(x+2,2) end
finish()
local function wheel(cx,cy,rad,n)
 for i=0,n-1 do
  local t=i*2*pi/n+.11
  for j=0,rad-2 do
   local x=cx+cos(t)*j;local y=cy+sin(t)*j
   disc(x,y,j<10 and 2 or 1,ink,.5)
  end
 end
 for i=0,n-1 do
  local t=i*2*pi/n+.11
  L(cx,cy,cx+cos(t)*(rad-2),cy+sin(t)*(rad-2),oak[7],1.1)
  L(cx-1,cy-1,cx-1+cos(t)*9,cy-1+sin(t)*9,pine[8],1.26)
 end
 for y=-rad,rad do for x=-rad,rad do
  local d=sqrt(x*x+y*y);local a=math.atan(y,x)
  local q=F(1.6*(-x-y)/rad)
  if d<=rad+.15 and d>rad-5.55 then
   local v=d>rad-.85 and ink or d>rad-1.9 and tone(tin,5+q) or d>rad-3.65 and tone(oak,6+q) or d>rad-4.5 and oak[4] or ink
   P(cx+x,cy+y,v,d<rad-4.5 and .6 or 1.6)
  end
 end end
 for i=0,n-1 do local a=i*2*pi/n+.11;P(cx+(rad-3)*cos(a),cy+(rad-3)*sin(a),brass[6],1.7) end
 disc(cx,cy,6,ink,1);disc(cx,cy,5,oak[4],1.6);disc(cx,cy-1,4,pine[7],1.7)
 disc(cx,cy,3,ink,1.5);disc(cx,cy,2,steel[4],2);B(cx-1,cy-1,2,2,brass[6],2.4)
end
begin('Spokes',272,0,43,43);wheel(21,21,21,10);finish()
-- Broken ore with warm mineral seams. Cards and the top view share the same facets.
local function ore(x,y,a,b,p,seed)
 for i=-a,a do
  local k=abs(i)/a
  local top=F(b*(.62*k^2+.12*sin(i*.72+seed)+.12*k))
  local bot=F(b*(1.09-.42*k*k))
  for j=top,bot do
   local u=i/a;local v=j/b;local d=u-.13*sin(seed)
   local t=(v<.34-d*.46 and 6 or v<.74-abs(u)*.24 and 4 or 3)
   if d>.45-v*.15 then t=t-1 end
   if abs(v-.53-.25*u)<.051 and seed%3==1 then t=7 end
   if j==top+1 then t=7 end
   local c=(j==top or j==bot or abs(i)==a) and ink or tone(p,t+(hash(i,j)>.91 and 1 or 0))
   P(x+i,y+j,c,1+min(1,(j-top)/2))
  end
 end
end
for j=0,2 do
 begin(({'Ore A','Ore B','Ore bed'})[j+1],j*70,46,68,j==2 and 44 or 22)
 if j==2 then B(0,0,w,h,ink,0) end
 for row=0,(j==2 and 5 or 1) do
  for i=0,6 do
   local depth=j==2 and row*8-3 or (row==0 and 1 or 10)+F(abs(i-3)*2)
   ore(3+10*i+R(-2,2),depth+R(-2,2),R(5,9),R(10,16),({tin,slate,steel,tin,sea,copper,tin})[(i+row*2+j)%7+1],R(1,8))
  end
 end
 finish()
end
-- Continuous staves. UV joins fall in the grooves under the iron hoops.
local function cooper(key,x0,y0,a,b,p,step)
 begin(key,x0,y0,a,b)
 for x=0,w-1 do for y=0,h-1 do
  local t=x%step; local s=F(x/step)
  local v=4.1+hash(s,33)*1.9+1.15*sin(pi*y/h)+hash(x,F(y/6))*.82
  local d=hash(x,F(y/8))
  if t==0 then v=1 elseif t==1 then v=v+1 elseif t==step-1 then v=v-2 elseif d<.18 then v=v-1 end
  if y<1 or y==h-1 then v=1 elseif y>h-4 then v=v-1 end
  P(x,y,tone(p,v),t==0 and 0 or .85)
 end end
 for x=2,w-4,step*3 do
  local y=R(5,h-5)
  L(x,y+3,x+2,y-4,p[4],.47);L(x+1,y,x+2,y+5,p[3],.57)
 end
 for _,y in ipairs({2,F(h*.50)-2,h-6}) do
  for x=0,w-1 do
   local j=F(1.45*sin(x*pi*6/w)+.48+hash(F(x/3),y))
   P(x,y-1,ink,.8);P(x,y,tone(tin,5+j),1.28);P(x,y+1,tone(tin,3+j),1.3)
   P(x,y+2,steel[3],1.24);P(x,y+3,ink,.35)
   if x%(step*2)==3 then P(x,y+1,brass[5],1.8);P(x,y+2,ink,1.36) end
  end
 end
 finish()
end
cooper('Cask',0,92,112,40,oak,7)
cooper('Bucket',115,92,60,22,pine,6)
begin('Boards',177,92,36,36);timber(w,h,pine,7)
for i=0,35 do for j=0,35 do
 local q=sqrt((i-17.5)^2+(j-17.5)^2)
 if q>15.5 then P(i,j,q>17 and ink or oak[7],1.6) elseif q>14.45 then P(i,j,oak[2],.15) end
end end
disc(24,11,2,ink,.7);disc(24,11,1,oak[5],.9);P(24,10,oak[8],1)
finish()
begin('Aged clay',216,92,108,43)
for y=0,h-1 do for x=0,w-1 do
 local side=abs(x-w*.5)/(w*.5)
 local v=6.5+.86*sin(5*x/w*pi)+.7*noise(x/3,y/4)-2.8*(y/h)^2
 if y<=1 or y==6 or y==12 or y>=40 then v=3 end
 if y==2 or y==7 or y==13 then v=8 end
 if y>15 and y<22 then v=3 end
 if y==16 or y==21 then v=7 end
 if (x+y)%9==3 and y>16 and y<21 then v=6 end
 local c=tone(copper,v)
 if y>=17 and y<=20 and (x+y)%9~=3 then c=sea[4] end
 if hash(F(x/2),F(y/2))<.065 and y>14 then c=copper[4] end
 P(x,y,c,(y==2 or y==7 or y==12 or y==16) and 1.2 or .55)
end end
finish()
begin('Mouth',326,92,28,28)
disc(14,14,21,ink,.1);disc(14,14,13,copper[5],1.2);disc(14,14,12,copper[8],1.5)
disc(14,14,10,ink,.25);disc(14,12,9,copper[2],.2);disc(14,15,8,ink,.1)
finish()
begin('Handle',356,92,24,24)
for j=0,70 do local t=pi*j/70
 local x,y=11-10*cos(t),18-16*sin(t)
 disc(x,y,1.5,ink,.8);P(x,y,tin[6],1.1)
end
B(7,0,9,5,ink,0);B(8,1,7,3,oak[5],.8);B(8,1,7,1,oak[8],1.1)
finish()
-- A salvage windpump. The shaft, vanes and generator pulley have distinct pivots.
local linen=pal('301821 563129 874527 a8663b c48a58 dfad75 eac590 f6d99d fbe5bb fff4ce')
local function shaft(x,y,a,b,t,p)
 local len=sqrt((x-a)^2+(y-b)^2); local dx=(b-y)/len;local dy=(x-a)/len
 for i=-t,t do
  local col=i==-t or i==t
  L(x+i*dx,y+i*dy,a+i*dx,b+i*dy,col and ink or tone(p,6.1+2*i/t),col and .2 or 1)
 end
end
begin('Wind rotor',0,142,149,149)
local m=74
for i=0,9 do
 local t=i*pi/5
 local u,v=sin(t),-cos(t)
 shaft(m,m,m+u*69,m+v*69,2,tin)
end
for j=0,148 do for i=0,148 do
 local x,y=i-m,j-m
 local r=sqrt(x*x+y*y)
 if r>=68 and r<71.5 then P(i,j,r>=69 and r<70 and steel[6] or ink,1) end
 local a=math.atan(x,-y)*5/pi
 local n=F(a+.5)%10
 local k=(a-F(a+.5))*pi/5
 local d=sin(k)*r;local q=cos(k)*r
 local dist=abs(d-.4)-(.112*q+6.2)
 if q>=29 and q<70 and dist<=0 then
  local p=n==1 or n==6
  local board=p and copper or (n%2==0 and sea or linen)
  local fleck=noise(F(x/2)/2,F(y/2)/1.6)
  local stain=hash(x,y)
  local rib=F(d+52)%7
  local value=5.8+F(1.3*cos(n*pi/5))+fleck*1.6+.75*(q-30)/40
  if rib==0 then value=value-1.4 elseif rib==1 then value=value+.9 end
  if stain<.055 then value=value-1.5 end
  local c=tone(board,value)
  if (fleck<.33 and (q<37 or q>64 or dist>-2)) or fleck<.155 then c=tone(copper,4+stain*3) end
  if q<30.3 or q>68.7 or dist>-1.3 then c=ink elseif d<0 and dist>-2 then c=linen[8] end
  if q>64 and q<=66 then c=tone(board,3+stain*3) end
  P(i,j,c,rib==0 and .65 or 1.05)
 end
end end
for i=0,9 do
 local a=i*pi/5;local u,v=sin(a),-cos(a)
 for _,k in ipairs({-6,6}) do pin(m+32*u-v*k,m+32*v+u*k,steel) end
 pin(m+70*u,m+70*v)
end
disc(m,m,13,ink,.4);disc(m,m,11,brass[3],1.2);disc(m,m-1,10,brass[5],1.8)
for i=0,7 do pin(m+9*cos(i*pi/4),m+9*sin(i*pi/4)) end
disc(m,m,7,ink,1.4);disc(m,m,6,brass[3],2);disc(m,m-1,5,brass[5],2.3)
disc(m-1,m-2,3,brass[6],2.4);B(m-3,m-4,3,2,brass[7],2.6)
finish()
begin('Trestle',152,142,90,151)
for j=0,3 do
 local y=146-34*j;local x=13+7*j
 shaft(x,y,83-x,y-34,3,oak);shaft(89-x,y,x+6,y-34,3,pine);pin(44,y-18)
 shaft(x-1,y,89-x,y,4,oak)
end
for _,s in ipairs({-1,1}) do
 local function leg(y)return 44+s*(4+.204*y) end
 local x=leg(149)
 shaft(x,148,leg(2),2,6,pine)
 for i=0,16 do local y=R(8,135);local d=R(-3,3);L(leg(y)+d,y,leg(y+9)+d,y+9,oak[i%2==0 and 4 or 7],1) end
 band(x-8,133,17,18,tin)
 for _,j in ipairs({x-4,x+4}) do pin(j,139);pin(j,146) end
 for y=42,124,35 do
  local xx=leg(y);B(xx-8,y-3,17,10,ink,.4)
  for a=-2,4,3 do L(xx-7,y+a,xx+7,y+a+1,oak[6],1.4);L(xx-7,y+a-1,xx+7,y+a,pine[8],1.6) end
  pin(xx,y+1)
 end
end
finish()
begin('Vane',246,142,115,40)
shaft(0,17,95,17,3,tin);shaft(0,25,89,25,2,pine)
for x=78,113 do
 local a=F((x-78)*.27)
 for y=12-a,28+a do
  local c=sea[6+(x%9==0 and 1 or 0)];if y>=25+a or hash(x,y)<.09 then c=copper[5] end
  P(x,y,(y==12-a or y==28+a or x==78 or x==113) and ink or c,1)
 end
end
pin(81,15);pin(81,25);finish()
begin('Belts',246,184,76,132)
for _,x in ipairs({1,14}) do shaft(x+3,2,x+57,128,2,steel) end
finish()
begin('Alternator',324,184,76,52)
local function enamel()
 for x=0,w-1 do for y=0,h-1 do
  local r=hash(x,y);local v=6+noise(x/5,y/5)-2.7*y/h
  local c=tone(sea,v)
  if (x<5 or y<5 or x>w-6 or y>h-5 or y==14) and noise(x/2,y/2)<.4 then c=tone(copper,4+r*3) end
  P(x,y,c,.8)
 end end
 L(1,1,w-2,1,sea[8],1.2);L(1,1,1,h-2,sea[8],1.2)
 L(0,0,w-1,0,ink,0);L(0,h-1,w-1,h-1,ink,0);L(0,0,0,h-1,ink,0);L(w-1,0,w-1,h-1,ink,0)
end
enamel()
for _,x in ipairs({4,29,53,71}) do pin(x,4);pin(x,48) end
band(4,13,25,29,tin);B(6,15,21,24,ink,.2)
for y=16,38,5 do B(6,y,21,3,sea[5],1.2);B(6,y,20,1,sea[8],1.4) end
band(31,13,40,30,steel);B(33,15,36,24,ink,.35)
for i=0,2 do
 local k=35+i*11
 B(k,16,9,21,oak[4],.6)
 for x=k+1,k+8,2 do
  L(x,17,x,36,copper[6],1.1);L(x,21,x,27,copper[8],1.4,39);P(x,22,linen[10],1.4,95)
 end
end
for i=0,1 do
 local x=41+i*13
 band(x,2,11,10,steel);B(x+2,4,7,6,gold[5],1.3,131);B(x+3,5,5,4,gold[9],1.7,249)
end
finish()
begin('Panel',402,184,48,46);enamel()
for _,x in ipairs({4,43}) do pin(x,4);pin(x,41) end
for y=12,32,4 do B(8,y,31,3,sea[3],.14);B(8,y,31,1,sea[7],1.14) end
finish()
begin('Flywheel',326,240,33,33);wheel(16,16,16,8);finish()
begin('Footing',0,319,128,17)
for i=0,3 do
 local x=i*32
 B(x,0,32,17,ink,0);B(x+1,1,30,15,stone[5],.45)
 B(x+1,1,30,13,stone[7+(i%2)],.9);B(x+1,1,29,2,stone[10],1.2)
 for j=1,30 do
  local xx=x+R(1,29);local y=R(2,14)
  L(xx,y,min(x+30,xx+R(1,3)),y,stone[R(5,9)],.8)
 end
 L(x+21,1,x+17,7,stone[3],.16);L(x+17,7,x+18,9,stone[4],.24)
end
finish()
begin('Plinth',0,338,128,55)
for y=0,h-1 do for x=0,w-1 do
 local k=F(y/28);local d=(x+k*13)%32;local c=tone(stone,7+noise(x/3,y/2)*2+hash(x,y)*.6)
 if d==0 or y%28==0 then c=stone[3] elseif d==1 or y%28==1 then c=stone[10] end
 P(x,y,c,d==0 and .1 or 1)
end end
finish()
-- The feeders and cabinets are single flat Aseprite layers. Two dark
-- strands, intermittent glints and a few tape repairs keep the arcs legible.
do
 local function pair(key,offset,length,dip)
  begin(key,offset,400,length,60)
  for wire=0,1 do
   local function path(i)
    local t=i/(w-1)
    return F(7+wire*8+(dip+wire*7)*4*t*(1-t)+.5)
   end
   for i=0,w-1 do
    local y=path(i)
    B(i,y,1,3,ink,.25)
    if hash(F(i/8),wire)>.24 then P(i,y,wire==1 and steel[3] or tin[4],.45) end
    if (i+wire*15)%47<6 then P(i,y,wire==1 and copper[6] or tin[6],.65) end
   end
   for _,t in ipairs({.19+.26*wire,.75+.09*wire}) do
    local x=F(t*w)
    for i=x-3,x+3 do
     local y=path(i)
     B(i,y-1,1,5,ink,.25)
     if i>x-3 and i<x+3 then
      B(i,y,1,3,wood[4],.6)
      if i%2==0 then B(i,y,1,2,copper[7],.8) end
     end
    end
   end
  end
  finish()
 end
 pair('Twin service line',0,117,14)
 pair('Long service line',120,281,25)
 local function porcelain(x,y)
  B(x-2,y-5,5,11,tin[1],.2);B(x-1,y-4,3,9,tin[5],.55)
  for j=-3,3,3 do
   B(x-4,y+j-1,9,3,ink,.35);B(x-3,y+j-1,7,2,tin[5],.82)
   B(x-3,y+j-1,6,1,tin[7],1.15);P(x-2,y+j-1,tin[8],1.35)
  end
 end
 local function spar(x,y,height)
  B(x-3,y,7,height,ink,.15)
  for i=1,height-1 do
   for j=-2,2 do
    P(x+j,y+i,tone(pine,5-j+hash(j,F(i/7))-.25),1.2-.3*abs(j))
   end
  end
  for i=10,height-6,23 do band(x-4,y+i,9,5,steel);pin(x,y+i+2) end
 end
 begin('Feeder mast',455,126,30,90)
 spar(15,1,89)
 for _,x in ipairs({7,23}) do
  B(x-1,7,3,78,ink,.1);L(x,9,x,79,iron[4],.4)
  L(x,80,15,84,ink,.1)
 end
 for y=8,16,8 do
  band(3,y-2,25,5,steel);porcelain(15,y)
 end
 for y=31,69,19 do
  band(5,y,21,4,steel);pin(15,y+1)
 end
 finish()

 begin('Relay station',365,240,78,144)
 -- Reclaimed timber frame with two porcelain service heads.
 for _,x in ipairs({16,61}) do
  spar(x,2,139)
  band(x-6,130,13,12,steel);band(x-9,138,19,6,stone)
  for i=-7,7,3 do P(x+i,140,stone[8],1.1) end
 end
 for s=-1,1,2 do
  for y=22,49 do
   local x=F(38+s*(5+(y-22)*.67))
   B(x-3,y,7,1,ink,.1);B(x-2,y,5,1,oak[4],.55);B(x-1,y,2,1,oak[6],.83)
  end
 end
 for j=8,16,8 do
  band(3,j-2,72,5,oak)
  for _,x in ipairs({16,61}) do porcelain(x,j);pin(x-7,j,steel) end
 end
 for _,x in ipairs({9,24,53,68}) do
  B(x-1,8,3,51,ink,.2)
  for y=21,51 do P(x,y,wear(copper,4,x,y),.8) end
  band(x-2,36,5,6,steel)
 end
 -- Coiled copper, missing turns, salvaged metal housing.
 for _,x in ipairs({25,49}) do
  band(x-4,36,9,29,steel)
  for y=40,57,3 do
   B(x-8,y,17,3,ink,0);B(x-7,y,15,2,copper[4],.48)
   B(x-6,y,10,1,copper[6],.8);B(x-4,y,3,1,copper[8],1.1)
   if y==46 then B(x+1,y,2,2,ink,.2) end
  end
 end
 -- Two loops of slack cable peek out below the switchbox.
 for j=0,1 do
  for i=0,70 do
   local a=i*pi/70
   local x=36+cos(a)*(13+j*5);local y=116+sin(a)*(12+j*5)
   B(F(x)-1,F(y),3,3,ink,.2);P(x,y+1,steel[3],.5)
  end
 end
 for y=59,119 do for x=7,70 do
  local v=4+F(noise(x/8,y/9)*2.3)
  if y<69 or x>62 then v=v-2 end
  if hash(F(x/3),F(y/5))<.12 and y>96 then P(x,y,wear(copper,4,x,y),.25)
  else P(x,y,wear(sea,v,x,y),.64) end
 end end
 band(3,57,72,9,steel)
 B(5,57,67,2,tin[6],1.4);B(7,59,64,3,copper[4],1.2)
 for i=0,10 do B(6+i*6,59,3,2,copper[6],1.3) end
 for _,x in ipairs({7,63}) do
  band(x,65,8,53,steel)
  for y=68,114,9 do pin(x+3,y,tin) end
 end
 band(5,115,68,7,steel)
 for x=10,68,11 do pin(x,118) end
 -- Cream instrument face, needle, live jewel and red cut-out handle.
 band(18,69,28,21,iron);band(20,71,24,17,tin)
 B(22,73,20,12,stone[6],1)
 for y=-9,0 do
  local r=F(sqrt(85-y*y))
  B(32-r,83+y,max(1,2*r),1,tin[8],1.2)
 end
 for j=-3,3 do local a=j*.39
  L(32+sin(a)*6,83-cos(a)*6,32+sin(a)*9,83-cos(a)*9,tin[2],1.3)
 end
 L(32,83,37,77,copper[3],1.6);pin(32,83)
 band(49,69,11,21,tin)
 for _,y in ipairs({75,84}) do
  disc(54,y,4,ink,.25);disc(54,y,3,y==75 and sea[7] or copper[3],.7)
  if y==75 then disc(54,y,2,sea[8],1.35,244);P(53,y-1,gold[8],1.52,255)
  else P(53,y-2,copper[6],1.38) end
 end
 band(48,94,13,17,steel);B(52,97,5,12,ink,.28)
 band(46,99,17,7,copper);B(48,100,13,2,copper[6],1.6)
 for y=95,108,4 do
  B(20,y,21,2,ink,.2);B(20,y-1,20,1,sea[7],1.23)
 end
 for i=1,18 do local x=R(17,58)
  B(x,112,R(1,2),R(1,3),copper[R(3,6)],.28)
 end
 finish()
end
art:saveAs(dir..'/Cargo.aseprite')
atlas:saveAs(dir..'/T_RC2_Cargo.png')
norm:saveAs(dir..'/T_RC2_Cargo_N.png')
light:saveAs(dir..'/T_RC2_Cargo_E.png')
local f=assert(io.open(dir..'/CargoUV.json','w'))
local keys={};for k in pairs(rects) do keys[#keys+1]=k end;table.sort(keys)
f:write('{');for i,k in ipairs(keys) do f:write((i>1 and ',' or '')..'\n"'..k..'":['..table.concat(rects[k],',')..']') end
f:write('\n}');f:close()
print('Painted',#keys,'regions')
