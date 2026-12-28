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
local function bricks(px,py,a,b,row,p)
 B(px,py,a,b,p[1],0)
 for ry=0,F((b-1)/row) do
  local x=0;local y=ry*row
  while x<a do
   local len=R(row+1,row*3)
   if a-x-len<row*.72 then len=a-x end
   local j=R(4,7); local hi=R(1,4)==2
   local bot=min(row,b-y)
   for i=0,len-2 do for l=0,bot-2 do
    local e=min(i,len-2-i); local k=min(l,bot-2-l)
    if e+k>0 or R(1,7)<3 then
     local val=j+(l==0 and 1.9 or (l==bot-2 and -1.5 or (i==0 and 1 or i==len-2 and -1.4 or 0)))
     if l==1 and hi and i<len*.47 then val=val+1 end
     if e==0 and R(0,15)==0 then val=val-2 end
     P(px+x+i,py+y+l,wear(p,val,x+i,l+y),.5+min(1,e,k)*.49+.035*j)
    end
   end end
   if bot>=6 and R(1,6)==1 then
    local u=px+x+F(len*.5)
    L(u,py+y,u-2,py+y+3,p[3],.4);P(u-1,py+y+4,p[3],.43);P(u,py+y+5,p[3],.43)
   end
   x=x+len
  end
 end
end
local function nail(x,y)
 disc(x,y,1,iron[1],1.3);P(x,y,iron[7],1.42);P(x,y-1,iron[9],1.49)
end
local function timber(x,y,a,b,p,j)
 B(x,y,a,b,p[1],.2)
 for l=1,b-2 do
  local q=j+(l==1 and 2 or l==b-2 and -1 or R(-1,1))
  for i=1,a-2 do
   if R(1,11)==1 then q=j+R(-1,1) end
   P(x+i,y+l,tone(p,q+(i==1 and 2 or 0)),l==1 and .67 or .99)
  end
 end
 for i=1,F(a/21) do
  local f,t=R(x+3,x+a-7),R(y+2,max(y+2,y+b-3))
  L(f-2,t,f+R(2,6),t,p[j-2],.75);L(f,t+1,f+3,t+1,tone(p,j+1),.94)
 end
end

-- Rediit south barricade. The three panels share the camp's earth palette.
local bark=pal('160f1b 271927 39212a 512d29 653a2d 82482f 9a603e b87e50 d59c60 e2b878 f9d596')
local ash=pal('191522 2e202a 3e2b32 583b37 6d4d41 886252 9f7759 ba926e d5b280 e0c599 ffe6ac')
local steel=pal('120f1a 1e1b28 302938 3d3843 525059 72707a 959095 b8b1a2 e2cec0')
local teal=pal('111523 182330 20343d 274b53 36656b 477f80 679998 92b9ac c7d3b7')
local rope=pal('291623 4b2826 743f2d 9f5b36 c8844e e8b971 f4d697')
local function binding(x,y,a,dir)
 for j=-1,3 do
  for i=0,a-1 do
   local v=y+2*j+F(dir*3*i/a)
   P(x+i,v,rope[1],1.04)
   P(x+i,v+1,tone(rope,((i+j)%4==0 and 3 or i>a-4 and 4 or 6)),1.45)
  end
 end
 L(x+2,y+7,x+a-3,y-1,ink,1.12);L(x+2,y+8,x+a-3,y,rope[5],1.65)
 B(x+F(a/2),y+3,3,3,rope[3],1.65);P(x+F(a/2),y+3,rope[7],1.75)
end
local function stake(x,y,a,b,lean)
 local p=R(1,3)==1 and ash or bark
 local j=R(5,7);local r=R(10,21);local tip=R(3,a-4);local twist=R(1,4)
 local band=R(2,a-4)
 for v=0,b-1 do
  local l=x+F(lean*(1-v/b))
  local t=min(1,(v+1)/r)
  local left=F(tip*(1-t));local right=F(tip+(a-tip-1)*t)
  for i=left,right do
   local base=i/a
   local z=min(1,(i-left)*.47,(right-i)*.44)
   local val=j+(base<.14 and 0 or base<.34 and 1 or base<.6 and 0 or base<.83 and -1 or -2)
   local cut=v<r+3+3*sin(6*base+twist)+F(2*hash(i,x))
   if cut then val=i<tip and 9 or (i<=tip+2 and 8 or 6);z=z*.78
   elseif v>r then
    val=val+(hash(i,F(v/12))-.42)*2-1.4*(v/b)^3
    if abs(i-band)<1 and v<r+18 then val=val-2 end
    if v>r+10 and (v%37<2 or v>64) and hash(i,v)>.96 then val=val+1 end
   end
   if i==left or i==right or v==0 then val=1;z=.12
   elseif i==left+1 then val=val+1 end
   P(l+i,y+v,tone(cut and ash or p,val),z)
  end
 end
 local u=x+F(a*.46+lean*.39);local v=y+R(28,46)
 if a>11 then
  disc(u,v,2,p[4],.6);disc(u,v,1,p[2],.35)
  L(u-1,v+2,u,v+6,p[4],.75);P(u-1,v+2,p[8],.84)
 end
end
local function metal(x,y,a,b,p,j)
 B(x,y,a,b,p[1],.42)
 for v=1,b-2 do for i=1,a-2 do
  local n=noise((x+i)*.22,(y+v)*.23)
  local t=(v==1 or i==1) and 2 or (v==b-2 or i==a-2) and -2 or 0
  local q=j+t+F(n*1.65)-1
  local rust=n<.21 and v>2
  P(x+i,y+v,wear(rust and brick or p,rust and 5 or q,x+i,y+v),1.18-.25*abs(t))
 end end
end
local function barricade()
 -- Back rails show through splits and notches. Tips have different axe cuts.
 for _,v in ipairs({43,72}) do timber(0,v,w,8,bark,4) end
 local x=-1
 while x<w-2 do
  local a=R(11,19);if w-x-a<9 then a=w-x end
  local y=R(5,22)
  stake(x,y,a,h-y,R(-4,4))
  x=x+a-1
 end
 for _,v in ipairs({39,71}) do
  local j=0
  while j<w do
   local d=R(64,132);if w-j-d<45 then d=w-j end
   local k=v+R(-2,1)
   B(j,k+3,d,9,bark[2],.68)
   timber(j,k,d,9,ash,5);nail(j+5,k+4);nail(j+d-6,k+4)
   for i=20,d-11,19 do nail(j+i,k+4) end
   if j>0 then binding(j-5,k+1,10,R(1,2)==1 and 1 or -1) end
   j=j+d
  end
 end
 for i=0,2 do
  local x=R(14,58)+i*105
  local d=R(24,44);local v=R(49,54)
  metal(x,v,d,18,i==1 and brick or teal,4)
  for a=4,d-4,4 do L(x+a,v+2,x+a,v+15,steel[3],.84) end
  nail(x+3,v+3);nail(x+d-4,v+13)
 end
 for i=1,47 do local x=R(0,w-1);local y=R(84,92);B(x,y,R(1,4),1,ash[R(3,6)],.4) end
end
-- Scavenged sheet ends, crimped ridges, rust blooms and a wire-tied
-- vent grille. Stagger the large silhouettes across the three spans.
local function salvage(n)
 local function tin(x,y,a,b,p,slope)
  for i=0,a-1 do
   local k=(i+x)%7
   local yy=y+F(slope*i/a)+((i%19)<2 and 1 or 0)
   local len=b-F(hash(F(i/4),x)*3)
   for j=0,len-1 do
    local u,v=x+i,yy+j
    local coarse=noise(u*.15,v*.22)
    local q=({4,6,7,5,5,4,3})[k+1]
    local rim=i==0 or i==a-1 or j==0 or j==len-1
    local stain=coarse<.21+.21*(j/len)^3 or j>len-5 or (hash(i,y)<.12 and j<9)
    if j==1 or i==1 then q=q+2 end
    if j<5 and coarse<.18 then q=q-2 end
    if j>len-6 then q=q-1 end
    local c=stain and wear(brick,q,u,v) or wear(p,q,u,v)
    P(u,v,rim and ink or c,rim and .53 or 1.08+q*.083)
   end
  end
  for i=5,a-3,18 do
   local yy=y+F(slope*i/a)
   L(x+i,yy+6,x+i,yy+12,brick[4],1.23)
   nail(x+i,yy+5);nail(x+i,yy+b-8)
  end
 end
 local layouts={
  {{8,37,50,49,teal,-6},{51,31,31,38,steel,4},{165,25,72,57,brick,6},{221,42,25,41,ash,-3},{284,30,35,51,steel,-5}},
  {{22,21,64,60,brick,4},{89,37,42,47,teal,-4},{192,28,61,55,steel,5},{249,24,39,47,teal,-3}},
  {{0,30,44,54,steel,6},{38,43,38,39,brick,3},{130,25,62,52,teal,5},{201,40,29,46,brick,-4},{267,19,51,63,ash,6}}}
 for _,t in ipairs(layouts[n+1]) do tin(table.unpack(t)) end
 local x=({105,144,77})[n+1]
 metal(x,46,48,32,steel,5)
 for i=0,4 do
  B(x+5,51+i*5,37,4,steel[1],.5)
  L(x+6,51+i*5,x+40,51+i*5,steel[7],1.7)
  L(x+7,52+i*5,x+41,52+i*5,steel[4],1.45)
 end
 for _,u in ipairs({x+2,x+45}) do nail(u,49);nail(u,74) end
 -- Bent straps and a small caution stripe on the bolted patch.
 x=({201,30,154})[n+1]
 metal(x,53,31,13,iron,4)
 for j=0,6 do for i=0,24 do
  if (i+j)%9<4 and hash(x+i,j)>.13 then P(x+i+3,j+56,gold[j<2 and 7 or 5],1.47) end
 end end
 for i=0,1 do
  local x0=({6,137,243})[(i+n)%3+1]
  local y0=36+(n+i)%2*4
  local dx=i==0 and 54 or -40
  x0=dx<0 and x0+47 or x0
  for l=0,5 do L(x0,y0+l,x0+dx,y0+40+l,iron[({1,7,5,4,3,1})[l+1]],1.73) end
  for _,f in ipairs({.06,.50,.94}) do nail(x0+dx*f,y0+2+40*f) end
 end
 for k=0,1 do
  local x0=0
  local span=({71,89,102})[(k+n)%3+1]
  while x0<w-1 do
   local a=min(w-x0-1,span)
   local y=25+k*13+n*2
   for i=0,a do
    local v=y+F((4+k*5)*sin(pi*i/a))
    P(x0+i,v,steel[1],1.82);P(x0+i,v+1,steel[1],1.82)
    if (i+x0)%8<6 then P(x0+i,v,steel[7],1.85) end
    if i%21==11 and k==0 then
     L(x0+i-2,v-2,x0+i+1,v+3,ink,1.8)
     L(x0+i+2,v-2,x0+i-1,v+2,ink,1.8);P(x0+i,v-1,steel[8],1.89)
    end
   end
   nail(x0,y); x0=x0+a
  end
 end
end
for i=0,2 do begin('Stockade '..i,0,94*i,320,92);barricade();salvage(i);finish() end

-- A salvaged steel leaf. The grille, joints, bolts and dents are paint.
begin('Outer gate',322,0,162,100)
for i=5,157,8 do
 local y=R(3,6)
 B(i-2,y+3,5,40,ink,.25);B(i-1,y+3,3,40,steel[4],.77)
 L(i-1,y+4,i-1,39,steel[6],.91)
 for j=0,8 do
  local d=F(j*.42)
  B(i-d,y+j,2*d+1,1,ink,.4)
  if d>0 then B(i-d+1,y+j,d*2-1,1,steel[5],1.04);P(i-d+1,y+j,steel[8],1.14) end
 end
end
metal(0,16,w,7,steel,5);metal(0,37,w,63,steel,4)
for j=0,3 do
 local x=7+37*j
 metal(x,42,36,47,teal,5)
 for i=0,6 do
  local a=x+3+4*i
  B(a,47,3,36,teal[3],.88);L(a,47,a,82,teal[6],1.14)
  L(a+1,47,a+1,82,teal[4],.94)
 end
 for i=0,24 do
  local t=(j%2==0 and 24-i or i)+x+4
  B(t,47+F(i*1.4),6,3,ink,1.13)
  B(t,46+F(i*1.4),5,3,steel[4],1.37)
  P(t+1,46+F(i*1.4),steel[7],1.55)
 end
 for i=0,24 do
  local a,b=x+R(2,29),R(45,84)
  if i%4==0 then L(a,b,a,b+R(1,6),brick[4],.8) end
  B(a,b,R(1,4),1,brick[R(3,6)],1.1)
 end
 metal(x+32,24,6,67,steel,5)
end
for _,v in ipairs({22,36,87}) do
 metal(1,v,w-2,7,steel,5)
 for i=7,158,13 do nail(i,v+3) end
end
for i=16,141,11 do
 for j=0,4 do B(i-j,94+j,5,1,gold[5],1.03) end
end
for _,x in ipairs({0,150}) do
 metal(x,9,12,91,steel,5)
 for _,j in ipairs({13,24,43,70,91}) do metal(x-1,j,14,7,steel,5);nail(x+5,j+3) end
end
for _,v in ipairs({29,76}) do
 metal(0,v,31,8,brick,5);metal(0,v-3,8,14,steel,5)
 nail(13,v+3);nail(24,v+3)
end
metal(138,51,21,17,steel,4);disc(146,58,4,ink,1.4);disc(146,58,3,gold[4],1.65)
disc(146,62,5,ink,1.2);disc(146,62,4,gold[5],1.68);disc(146,62,3,steel[2],1.21)
B(143,64,3,1,gold[7],1.71);finish()

local roseSun=dofile(dir..'/RoseSun.lua')
local function sun(x,y,r) roseSun(P,x,y,r,false) end
begin('Gatepost',322,102,54,119)
for x=0,45,9 do
 for j=0,118 do for i=0,8 do
  local v=5+noise(x+i,j/19)*2.25-1.5*(j/114)
  P(x+i,j,tone(bark,i==0 and 1 or i==1 and v+1 or i==8 and v-2 or v),i==0 and .14 or .97)
 end end
end
for _,i in ipairs({0,46}) do metal(i,0,8,h,steel,5) end
for _,j in ipairs({0,14,72,103,112}) do
 metal(0,j,54,8,steel,5)
 for i=4,53,9 do nail(i,j+4) end
end
for _,i in ipairs({13,38}) do
 B(i,11,3,12,ink,1.21);B(i+1,12,1,10,rope[6],1.31)
end
finish()
begin('Sun pennant',378,102,42,82)
for i=1,w-2 do
 local torn=R(0,3)+(i==7 and 11 or i==26 and 7 or 0)
 local edge=h-2-F(abs(i-21)*.43)-torn
 for j=2,edge do
  local k=5.3+sin(i*.44+j*.027)+.56*cos(i*.72)+.49*noise(i/4,j/6)-j/44
  local border=(i==4 or i==37 or j==edge+torn-6)
  local col=border and gold[5] or tone(wine,k)
  if j==edge or i==1 or i==w-2 then col=ink end
  P(i,j,col,1+.18*k)
 end
end
sun(21,32,15)
for _,y in ipairs({12,53,60}) do
 L(18,y,21,y-3,gold[5]);L(21,y-3,24,y,gold[6])
 L(18,y,21,y+3,gold[4]);L(21,y+3,24,y,gold[5])
end
metal(0,0,w,6,iron,5);nail(4,3);nail(37,3);finish()
begin('Pedestal',422,102,64,33)
bricks(0,1,64,31,10,stone);metal(0,0,64,6,iron,6)
nail(5,3);nail(59,3);finish()
begin('Crown',422,137,64,64)
metal(0,0,64,64,steel,5);metal(4,4,56,56,teal,4)
for i=0,3 do timber(8+i,8+12*i,48,12,ash,6) end
for _,x in ipairs({4,59}) do for _,y in ipairs({5,58}) do nail(x,y) end end
finish()
begin('Trim',322,223,64,12)
metal(0,0,w,12,iron,5)
L(1,3,62,3,gold[5],1.24)
for x=4,63,11 do nail(x,7) end
finish()
begin('Brace',390,223,16,98);stake(0,-3,w,h+3,0)
binding(0,33,w,1);binding(0,71,w,-1);finish()
begin('Lantern',408,223,32,32)
local lamp=assert(Image{fromFile=dir..'/T_RC2_Lantern.png'})
for y=0,31 do for x=0,31 do
 local c=lamp:getPixel(x,y)
 if pc.rgbaA(c)>100 then
  local v=pc.rgbaG(c)
  P(x,y,c,.53,v>115 and min(255,F((v-115)*2.3)) or 0)
 end
end end
finish()
begin('Arm',442,223,50,40)
for j=0,2 do L(3,33+j,31,6+j,iron[2+j],.92) end
metal(1,3,48,6,iron,5);metal(1,1,6,38,iron,5)
for i=0,3 do disc(38,10+i*3,2,ink,1.18);P(38,10+i*3,iron[7],1.41) end
nail(4,6);nail(28,6);finish()
begin('Edge',488,0,10,100)
metal(0,0,w,h,steel,5)
for j=8,95,15 do nail(4,j) end
finish()
-- Broken paving, iron pivot shoes and two swept arcs in the sandy lane.
begin('Threshold',0,282,320,228)
local dust=pal('301f26 4e3330 69483a 82593f 936d4f a37f59 b3966b c3a579 d4bb8a e7cd98')
for j=0,h-1 do for i=0,w-1 do
 local a,b=abs(i-159.5),j-113
 local s=hash(i,j);local n=noise(i/6,j/5)-.5
 local rough=noise(i/12,j/11)-.5
 local t=noise(i/22,j/15)-.5
 local d=abs(b+2*n)
 local u=a+2*n
 local edge=min(116-abs(b),125-a)+n*15+t*43
 local band=d<13 or u>90 and u<100
 local fade=min(1,max(0,(edge+4)/38))
 if band then fade=min(1,fade+.35) end
 if abs(b)<110 and (edge>0 or d<16) then
  local x=i+n*1.4;local y=b+1+n
  local row=F(y/9)
  local span=17+F(hash(3,row)*7)
  local X=(x+row*9)%span
  local Y=y%9
  local l=min(X,span-X);local m=min(Y,9-Y)
  local r=hash(F((x+row*9)/span),row)
  local q=6.6+1.8*n+1.9*rough+1.92*(r-.5)
  local z=.78+r*.19
  if min(l,m)<.61 or l+m<1.5 then q=3.5+r;z=.25
  elseif l<1.38 or m<1.42 then q=q+((X<1.4 or Y<1.5) and 1.45 or -1);z=.68 end
  if d<11 then q=q-1.2 end
  if d>10 and d<13 then q=4+r*1.7;z=.37 end
  if (edge>27 or d<16 or hash(F(i/4),F(j/3))<fade+.07) and (abs(b)<88+rough*35+n*8 or abs(b)<96 and s>.8) then
   local color=tone(dust,q+1.2*(1-fade)+.32*(s-.5))
   if u>90 and u<100 then color=tone(brick,q-.5) end
   P(i,j,color,z*fade)
  end
 end
 local dx=154-a
 local arc=sqrt(dx*dx+b*b)
 if b>=0 and arc>150 and arc<156 and i>7 and i<313 and b<107 and n+rough>-.44 then
  P(i,j,tone(dust,(arc<152 and 4 or arc<154 and 5 or 8)+n),.21)
 end
end end
for _,v in ipairs({102,122}) do
 for i=7,300,22 do
  metal(i,v,22,4,iron,5);nail(i+4,v+2)
 end
end
for _,x in ipairs({6,313}) do
 disc(x,113,9,ink,.8);disc(x,113,8,iron[5],1);disc(x,113,5,iron[2],1.05)
end
-- The old camp seal is worn flush with the road.
disc(160,113,19,iron[2],.44);disc(160,113,18,iron[6],.83)
disc(160,113,16,iron[3],.74);disc(160,113,14,iron[4],.77)
sun(160,113,13)
for i=1,63 do local x,y=R(142,178),R(95,131);P(x,y,dust[R(4,7)],.61) end
finish()
begin('Seal',322,324,66,66);sun(33,33,32);finish()
begin('Wing brick',322,392,66,58);bricks(0,0,66,58,10,brick);finish()
begin('Wing flagstone',322,452,66,58);bricks(0,0,66,58,15,stone);finish()
begin('Wing joist',390,469,120,14);timber(0,0,120,14,bark,6)
for _,x in ipairs({3,110}) do metal(x,0,7,14,iron,4);nail(x+3,6) end
finish()
begin('Wing deck',390,485,120,26)
for j=0,1 do
 timber(0,j*13,120,13,ash,7-j)
 for _,x in ipairs({7,111}) do nail(x,j*13+4);nail(x,j*13+9) end
end
finish()
begin('Catch net',323,237,63,82)
for y=1,h-2 do for x=1,w-2 do
 local a,b=(x+y)%13,(x-y)%13
 if min(a,b)<=2 or y<4 or y>h-5 then
  P(x,y,(a==1 or b==1) and bark[6] or ink,1.04)
 end
end end
finish()
-- Carpenter's tackle on the back wall. The sheave, eye and hook are
-- a single cutout. There are no individual hardware meshes.
begin('Hoist',408,266,26,55)
for i=0,1 do
 local x=6+14*i
 B(x-1,0,3,32,ink,.2)
 for y=0,30 do P(x,y,bark[7+y%3],.9) end
end
disc(13,16,10,ink,.2);disc(13,16,9,bark[6],.6)
disc(13,16,8,iron[2],.4);disc(13,16,6,bark[5],.9)
for j=-3,3 do L(12+j,7,13+j,24,j==-3 and iron[7] or iron[4],1.2) end
nail(13,16)
for j=0,2 do
 L(6+j,28,12+j,34,bark[6+j],.55)
 L(19+j,28,12+j,34,bark[6+j],.55)
 B(11,33+j*2,6,2,iron[4+2*(j%2)],1)
end
for j=0,3 do
 local c=iron[({1,6,5,2})[j+1]]
 L(12+j,37,12+j,41,c,.83);L(12+j,41,7+j,45,c,.83)
 L(7+j,45,8+j,49,c,.7);L(8+j,49,14+j,50,c,.7);L(14+j,50,15+j,46,c,.83)
end
finish()
-- Old blue canvas folded over the temporary guard. Faded waxed seams,
-- rust, one repair and a ragged lower edge.
begin('Dustsheet',436,266,74,55)
for x=0,73 do
 local a=sin(x*.36)+.45*cos(x*1.28)
 local n=F(47-10*(x/74)^2+4*sin(x*.21)+2*sin(x*1.3))
 for y=0,n do
  local q=5+1.5*a+sin(x*.24+y*.09)-y*.042
  if y<2 then q=8 elseif y>n-2 or y==7 then q=2 end
  if x%27==3 then q=q-2 elseif x%27==4 then q=q+1.6 end
  P(x,y,wear(slate,q,x,y),a*.35+.55)
 end
 if x%7<4 then P(x,n-3,bark[8],.8) end
end
for x=15,31 do
 local y=17+F((x-15)*.2)
 B(x,y,1,15,iron[1],.9);B(x,y+1,1,12,bark[5+x%2],1.1)
 if x%4==0 then B(x,y-1,1,4,bark[9],1.26);B(x,y+11,1,4,bark[8],1.2) end
end
for _,x in ipairs({3,29,56,70}) do nail(x,4) end
finish()
-- The old arched entrance island now holds four values of salvaged oak.
-- The lower steps fall progressively into shadow inside the masonry shaft.
math.randomseed(60252)
for k=0,3 do
 begin('Tread '..k,390,324+k*16,82,14)
 for y=0,13 do for x=0,81 do
  local side=min(x,81-x)
  local q=7.8-k*1.54+noise(x*.055,y*.8)*2-1
  if y==0 or y==13 then q=1
  elseif y==1 or y==11 then q=q+1.5
  elseif y==12 or side<5 then q=q-2.3
  elseif side<12 then q=q-1 end
  P(x,y,wear(bark,q,x,y),y==0 and .15 or y==11 and 1.4 or .9)
 end end
 for _,x in ipairs({9,71}) do
  B(x,1,3,12,iron[1],1);B(x+1,2,1,9,tone(iron,6-k),1.1)
  for _,y in ipairs({3,9}) do
   B(x,y,2,2,ink,1.2);P(x,y,tone(iron,8-k),1.5)
  end
 end
 for j=1,6 do
  local x,y=R(13,55),R(2,9)
  L(x,y,x+R(3,12),y,tone(ash,7-1.6*k),.75)
 end
 L(13,6,22,6,tone(wood,4-k),.4);L(21,7,27,7,tone(wood,4-k),.4)
 finish()
end
begin('Rods',474,324,36,62)
for n,x in ipairs({3,13,20,32}) do
 local y=({11,22,3,17})[n]
 for j=y,61 do
  local i=x+(j<24 and F((24-j)*(n==1 and -.12 or .14)) or 0)
  B(i-1,j,3,1,ink,.45)
  P(i,j,(j%5<2 and iron[6] or iron[4]),1)
  if j%5==0 then B(i-2,j,4,1,iron[3],1.2);P(i-1,j,iron[7],1.26) end
 end
end
for _,y in ipairs({29,48}) do
 L(2,y,33,y-2,iron[1],1.2);L(3,y,31,y-2,iron[5],1.34)
 for _,x in ipairs({3,13,20,32}) do B(x-1,y-2,2,2,steel[6],1.6) end
end
finish()

-- Mortar hod, a stack of old red brick and a coil of hemp, as a single
-- masked cutout. A chipped, lime-stained top course breaks the silhouette.
begin('Block yard',390,388,64,41)
for j=0,4 do
 local count=({4,4,3,3,2})[j+1]
 for i=0,count-1 do
  local x=i*14+(j%2)*4+1;local y=32-j*7
  local q=R(5,7)
  B(x,y,15,8,ink,.32)
  for ix=1,13 do for iy=1,6 do
   P(x+ix,y+iy,wear(brick,q+(iy==1 and 2 or iy>=6 and -2 or ix==1 and 1 or ix>=12 and -2 or 0),x+ix,y+iy),.91)
  end end
  for ix=0,13 do
   local dy=F(ix*.08)
   B(x+ix+1,y-1-dy,1,2,tone(sand,q+1+R(0,2)),1.03)
  end
  L(x+4,y+1,x+3,y+3,brick[3],.5)
 end
end
local function pail(x,y)
 for j=0,17 do
  local bevel=F(j*.13)
  B(x+bevel,y+j,20-2*bevel,1,ink,.45)
  for i=bevel+1,18-bevel do
   P(x+i,y+j,tone(steel,(j==0 or j==15) and 7 or i<=4 and 6 or i<10 and 5 or i<14 and 4 or 3),1.1)
  end
 end
 for i=0,17 do
  B(x+i,y-1,1,1+F(2.9*hash(i,1)),stone[7],1.4)
  P(x+i,y-2,tone(stone,7+hash(i,4)*3),1.5)
 end
 B(x+6,y+1,2,7,stone[8],1.5);B(x+8,y+1,1,3,stone[9],1.5)
 for j=0,3 do L(x+10+j,y-1,x+16+j,y-13,bark[({2,8,6,1})[j+1]],1.5) end
end
pail(43,22);finish()
begin('Coil',390,431,64,36)
for j=4,0,-1 do
 for a=0,170 do
  local c=cos(a*.037);local s=sin(a*.037)
  local x,y=26+22*c,9+4*j+7*s
  disc(F(x),F(y),2,ink,.54)
 end
 for a=0,170 do
  local x,y=26+22*cos(a*.037),9+4*j+7*sin(a*.037)
  disc(F(x),F(y),1,rope[a%5<2 and 4 or 5],1.2)
  P(x,y-1,rope[a%5<2 and 4 or 7],1.4)
 end
end
for j=0,3 do
 L(34,16+j,57,24+j,rope[({1,6,5,2})[j+1]],1.35)
 L(57,24+j,60,33+j,rope[({1,6,5,2})[j+1]],1.35)
end
finish()
begin('Well lining',456,388,54,79)
bricks(0,0,54,79,10,brick)
local soot=pal('0d0b15 16121e 231925 31212b 3e282c 4e312e 624035 794e3a 906348')
for j=0,78 do for i=0,53 do
 local k=j*54+i
 local val=pc.rgbaR(im:getPixel(i,j))
 local q=1+(val*.038)*(max(0,1-j/81)^1.35)
 P(i,j,tone(soot,q),Z[k]*max(.02,1-j/85))
end end
finish()
begin('Shaft dark',378,187,42,33)
B(0,0,w,h,soot[1],.01)
for j=0,32 do
 local n=F(max(0,12-j*.38))
 for i=0,n do
  local v=1+(n-i)*.22
  P(i,j,tone(soot,v),.19)
  P(41-i,j,tone(soot,v+.55),.21)
 end
end
for j=0,2 do B(0,1+j*4,w,3,soot[4-j],.2) end
for _,x in ipairs({4,33}) do
 B(x,3,5,h,ink,.56);B(x+1,4,3,h,soot[3],.7)
 B(x+1,4,1,19,soot[5],.78)
 for j=0,2 do
  local u=x==4 and 1 or -1
  L(x+2,15+j,x+12*u+2,5+j,soot[4-j],.8)
 end
end
finish()
-- A loose builder's ladder rests against the far staging.
begin('Ladder',488,103,24,90)
for _,x in ipairs({1,18}) do
 for j=0,89 do
  B(x,j,5,1,ink,.3)
  B(x+1,j,3,1,wear(bark,6,x,j),.82)
  P(x+1,j,wear(bark,9,x,j),.88)
 end
 for _,y in ipairs({5,69}) do
  for t=0,2 do
   L(x-1,y+t*2,x+5,y-1+t*2,ink,.9)
   L(x-1,y+1+t*2,x+5,y+t*2,rope[6-t%2],1.1)
  end
 end
end
for j=0,6 do
 local y=12+j*11
 B(2,y,20,5,ink,1);B(3,y+1,18,3,bark[6],1.15)
 B(3,y+1,18,1,ash[10],1.3);B(4,y+3,16,1,bark[4],1.1)
 nail(4,y+2);nail(19,y+2)
end
finish()
art:saveAs(dir..'/SouthGate.aseprite')
atlas:saveAs(dir..'/T_RC2_SouthGate.png')
norm:saveAs(dir..'/T_RC2_SouthGate_N.png')
light:saveAs(dir..'/T_RC2_SouthGate_E.png')
local f=assert(io.open(dir..'/SouthGateUV.json','w'))
local keys={};for k in pairs(rects) do keys[#keys+1]=k end;table.sort(keys)
f:write('{');for i,k in ipairs(keys) do f:write((i>1 and ',' or '')..'\n"'..k..'":['..table.concat(rects[k],',')..']') end
f:write('\n}');f:close()
print('Painted',#keys,'regions')
