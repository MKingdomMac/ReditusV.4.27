-- Aseprite batch. Paint, explicit relief and light mask share a texel grid.
local dir=assert(app.params.dir)
local pc=app.pixelColor
local F,R,abs,min,max,cos,sin,sqrt,pi=math.floor,math.random,math.abs,math.min,math.max,math.cos,math.sin,math.sqrt,math.pi
math.randomseed(72156)
local art=Sprite(1024,1024,ColorMode.RGB)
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
 assert(x+a<=1024 and y+b<=1024,name)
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
-- Setts radiate around the well. A brick border ties the two openings to the lane.
begin('Processional way',0,0,512,512)
for y=0,511 do for x=0,511 do
 local a,b=x-256,y-256
 local n=noise(x/11,y/10); local s=hash(x,y);local t=noise(x/3,y/3)
 local q=4+(noise(x/38,y/42)-.37)*3.7+n*1.9+(t-.5)*2.8+(s>.85 and 1 or 0)
 local c=tone(moss,q)
 if n<.21 or (n<.38 and t<.3) then c=tone(stone,q-1) end
 local z=.07*s
 local rad=sqrt(a*a+b*b);local an=math.atan(b,a)
 local d=rad+(n-.5)*2.4+(t-.5)*.97
 local side=abs(a)+(n-.5)*2
 local edge=max(101-d,44-side)
 local lining=false;local row,col,u,v
 if d<101 and (side>37 or d<94) then
  local bands={0,29,38,49,56,68,81,94,101}
  row=1;while row<8 and d>=bands[row+1] do row=row+1 end
  local lo,hi=bands[row],bands[row+1]
  lining=row==4 or row==8
  local count=({8,22,25,35,25,32,35,56})[row]
  local arc=(an/pi*.5+.5)*count+row*.437+(t-.5)*.12
  col=F(arc)%count;u=(arc%1)*pi*(lo+hi)/count
  u=min(u,pi*(lo+hi)/count-u);v=min(d-lo,hi-d)
 elseif edge>=0 then
  local along=b+300+(t-.5)*1.3+(n-.5)*1.4
  lining=side>37
  if lining then
   row=F(along/13)+135;col=a>0 and 1 or 0;u=3.5-abs(40.5-side);v=6.5-abs(along%13-6.5)
  else
   row=F(along/11)+11;v=5.5-abs(along%11-5.5)
   local across=a+(row%2)*9+72+(n-.5)*2
   col=F(across/18);u=min(37-side,9-abs(across%18-9))
  end
 end
 if row then
  local r=hash(row,col)
  local f=min(u,v,(u+v)*.64-.66)+(s-.5)*.74
  local p=lining and brick or stone
  local j=(lining and 5.2 or 6.25)+r*2+(n-.5)*1.35+(t-.5)*1.45
  if r<.09 then j=j-1.1 end
  if f<.38 then j=2+n*1.7;z=0
  elseif f<1.22 then
   local bright=(s<.59 and (.3+.6*n)>.39)
   j=j+(bright and 1.8 or -1.0);z=.55
  else z=1.01+.16*r end
  if (s<.03 and f>1) or t<.085 then j=j-1.5;z=z-.18 end
  c=tone(p,j)
  if (f<1.2 and n<.26) or (edge<1.4 and t<.4) then c=tone(moss,3.6+t*3) end
 elseif edge>-3 then c=tone(moss,q-1.4) end
 P(x,y,c,z)
end end
for i=1,2450 do
 local x,y=R(0,511),R(0,511);local a,b=x-256,y-256
 if a*a+b*b>101*101 and abs(a)>44 then
  local p=R(1,8)==1 and sand or moss
  local m=R(4,7)
  L(x-2,y,x+1,y,p[m-2],.12);L(x,y,x-1,y-1,p[m+1],.22)
  if i%3==1 then P(x+1,y-2,p[m+1],.29);P(x+2,y-1,p[m],.14) end
 end
end
-- Garden gate, centred on the gap between the piers (world Y = -665).
-- Keep the broad flags upstream. Split the worn ends into smaller setts
-- approaching the lane. Clear pixels reveal the actual road and its relief.
do
 local buff=pal('533a2e 755439 886740 99794c ae8e5c bc9e69 caae7b d4b984 e0c891 ecdaa7')
 local function mix(c,d,k)
  local function lerp(ch) return F(ch(c)+(ch(d)-ch(c))*k+.5) end
  return pc.rgba(lerp(pc.rgbaR),lerp(pc.rgbaG),lerp(pc.rgbaB),255)
 end
 local function sat(v) return max(0,min(1,v)) end
 -- Each course has its own joints. A few short stones run out into the street.
 local rowEnds={140,151,160,168,175,181,187}
 local breaks={
  {-37,-27,-10,8,26,37},
  {-37,-19,-3,13,28,37},
  {-44,-32,-23,-10,4,17,26,39,46},
  {-45,-35,-28,-16,-6,6,15,22,32,43},
  {-41,-31,-22,-10,0,10,20,29,39},
  {-33,-26,-17,-6,5,14,23,34}
 }
 local gaps={{},{},{[1]=true,[8]=true},{[1]=true},{[1]=true,[4]=true,[8]=true},
             {[1]=true,[2]=true,[4]=true,[6]=true,[7]=true}}
 for b=116,255 do for a=-67,67 do
  local x,y=256+a,256+b
  local d=abs(a)
  local s=hash(x,y)
  local n=noise(x/4,y/3)-.5
  local patch=noise(x/9,y/8)-.5
  local worn=sat((b-117+6*patch+2*n)/49)
  local index=y*w+x
  local c,z=im:getPixel(x,y),Z[index]
  local v=b+(noise(x/3,y/3)-.5)*1.3+(noise(x/11,y/10)-.5)*1.4
  local u=a+2*(noise(x/11,y/10)-.5)
  -- Both brick edgings finish just outside the wall. The planting soil
  -- crumbles around them, keeping the grass off the public lane.
  if d>44 then
   local soil=b-141+(d-51)*.24+9*patch+4*n+2*(s-.5)
   if soil>1 then c,z=0,0
   elseif soil>-8 then
    c=mix(c,tone(buff,5+n*3),sat((soil+8)/10))
    z=z*.52
   end
  elseif d>=37 and v<160 then
   local endBrick=(a<0 and 155 or 159)+2.6*n+patch-.53*max(0,d-41)
   if v>endBrick or (d>=44 and v>145+8*patch) then c,z=0,0
   elseif c~=0 then
    local washed=sat((b-141)/22)
    c=mix(c,tone(buff,(z<.48 and 4.1 or 6.5)+n*1.6),.34*worn*worn+.48*washed)
    if d==37 and v>141 then c=tone(buff,3.8+washed+n) end
    z=z*(1-.36*worn)
   end
  elseif v<140 then
   c=mix(c,tone(buff,(z<.45 and 3.6 or 6.8)+n*2+patch),.62*worn)
   z=z*(1-.28*worn)
  else
   -- Bend the last courses to follow the direction of the smaller road stones.
   v=v+sat((v-151)/31)*(.002*a*a-.305*a)
   u=u+sat((b-144)/26)*(n+.29*(b-159))
   local row=1
   while row<#rowEnds and v>=rowEnds[row+1] do row=row+1 end
   local cols=breaks[row]
   c,z=0,0
   if row<=2 and d<=37 and (u<cols[1] or u>=cols[#cols]) then
    c=buff[4]
   elseif cols and u>=cols[1] and u<cols[#cols] then
    local i=1;while u>=cols[i+1] do i=i+1 end
    if not gaps[row][i] then
     local r=hash(i+10,row+3)
     local dx=min(u-cols[i],cols[i+1]-u)
     local dy=min(v-rowEnds[row],rowEnds[row+1]-v)
     local edge=min(dx,dy,.69*(dx+dy)-.53)+.22*(s-.5)
     local fill=sat((row-1+.5*r)/5)
     local height=(1.03+.13*r)*(1-.61*fill)
     local value=6.53+1.68*r+.69*n+.87*patch
     if edge<.51 then
      c=tone(buff,3.39+2.28*fill+.59*patch+.51*n)
     else
      if edge<1.33 then
       value=value+((dy<1.15 and v<rowEnds[row]+1.2 or dx<1.1 and u<cols[i]+1.15) and 1.26 or -.61)
       height=height*.52
      elseif s<.014 then value=value-1.2;height=height*.7 end
      local paving=tone(buff,value)
      if row>2 then paving=mix(paving,buff[7],.12+.16*fill) end
      c=mix(tone(stone,value),paving,.32+.68*worn*worn)
      z=height
     end
    end
   end
  end
  P(x,y,c,z)
 end end
end
finish()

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
local function roof(x,y,a,b,len,row)
 B(x,y,a,b,slate[1],.05)
 for j=math.ceil(b/row)-1,0,-1 do
  local u=0
  while u<a do
   local n=R(len-4,len+4)
   if u==0 and j%2==0 then n=F(n*.53) end
   if a-u-n<7 then n=a-u end
   local h0=min(b-j*row,row+R(0,4))
   local g=R(4,6);local p=slate
   if R(1,24)==1 then p=stone;g=R(4,5) end
   local off=R(3,max(3,n-3))
   for i=0,n-1 do
    local chip=(i<=1 or i>=n-2) and 1 or 0
    if i==off and R(1,3)==1 then chip=2 end
    for k=0,h0-1-chip do
     local edge=h0-1-chip-k
     local q=edge==0 and 1 or i==n-1 and 2 or i==0 and 3 or edge==1 and g+2 or k<3 and g-2 or i==1 and g+1 or g
     local z=(edge==0 or i==n-1) and .08 or .34+.97*k/h0
     P(x+i+u,y+j*row+k,wear(p,q,i+u,j*row+k),z)
    end
   end
   if R(1,3)==1 then
    local xx=x+u+off;local yy=y+j*row+h0-3
    L(xx,yy,xx-2,yy-2,p[2],.35);P(xx-1,yy-3,p[3],.31)
   end
   if R(1,6)==2 then
    for k=1,9 do P(x+u+R(1,n-2),y+j*row+h0-R(2,5),moss[R(4,8)],1.15) end
   end
   u=u+n
  end
 end
end
begin('Slate',520,4,245,152);roof(0,0,w,h,22,15);finish()
begin('Canopy',772,4,146,68);roof(0,0,w,h,21,15)
for _,x in ipairs{0,139} do timber(x,0,7,h,wood,5);for y=5,63,15 do nail(x+3,y) end end;finish()
begin('Ashlar',520,162,302,228);bricks(0,0,w,h,13,stone);finish()
begin('Brick',520,396,225,60);bricks(0,0,w,h,8,brick);finish()
begin('Coping',520,462,225,26);bricks(0,0,w,h,13,sand);finish()
begin('Oak',520,494,225,13);timber(0,0,w,h,wood,5);nail(5,5);nail(w-6,5);finish()
begin('Pillar',751,396,22,82);bricks(0,0,w,h,8,brick);finish()
begin('Iron',779,396,187,46)
for i=0,13 do
 local x=3+F(i*13.8)
 B(x-1,8,3,38,iron[1],.73);L(x-1,9,x-1,41,iron[4],.95)
 for y=0,11 do local r=F(min(y*.61,4,12-y));L(x-r,y,x+r,y,ink,1);if r>=1 then L(x-r+1,y,x,y,iron[7],1.27);P(x+1,y,iron[4],1.3) end end
 B(x-2,11,5,2,iron[6],1.1)
end
for _,y in ipairs{16,37} do timber(0,y,w,5,iron,4) end;finish()
begin('Finial',973,391,24,43)
for y=0,42 do
 local k=F(min(y*.52,10,abs(y-27)*.73+2))
 if y>32 then k=9 end
 for i=-k,k do P(12+i,y,tone(iron,(i==-k or i==k) and 1 or 3),.74) end
 if k>0 then L(13-k,y,12,y,iron[y>32 and 5 or 6],1.1);P(13-k,y,iron[8],1) end
end
for _,y in ipairs{25,31,38} do B(3,y,19,3,ink,.74);L(4,y,20,y,iron[7],1) end;finish()
begin('Bench seat',778,452,120,37)
for i=0,3 do timber(0,i*9,w,10,wood,6);nail(8,4+i*9);nail(111,4+i*9) end;finish()
begin('Bench back',780,79,120,52)
for i=0,2 do timber(0,i*15,w,14,wood,6);nail(8,6+i*15);nail(111,6+i*15) end
for _,x in ipairs{6,109} do for _,y in ipairs{14,29} do B(x,y,5,1,ink,1) end end;finish()
begin('Cast feet',928,4,62,88)
local function sweep(a,b,c,d,r)
 local steps=max(1,math.ceil(max(abs(c-a),abs(d-b))))
 for j=0,steps do disc(a+(c-a)*j/steps,b+(d-b)*j/steps,r,iron[1],.9) end
 L(a,b,c,d,iron[4],1.15);L(a-1,b-1,c-1,d-1,iron[6],1.32)
end
local function curl(x,y,r,dir)
 for i=0,39 do
  local a=i*.17;local s=(1-i/48)*r
  local u=x+s*cos(a)*dir;local v=y+s*sin(a)
  disc(u,v,2,ink,.86);P(u-1,v-1,iron[6],1.12);P(u,v,iron[4],1.14)
 end
end
sweep(4,84,13,46,3);sweep(49,45,54,85,3);sweep(7,46,51,46,4);sweep(51,46,56,5,3)
sweep(7,44,4,27,3);sweep(4,27,19,26,3);sweep(19,26,45,33,3);sweep(45,33,54,24,3)
sweep(9,61,30,47,2);sweep(30,47,52,59,2);curl(20,35,8,1);curl(39,58,8,-1)
for _,x in ipairs{4,54} do B(x-4,84,9,4,iron[1],1) end
for _,p in ipairs{{4,27},{10,45},{50,45},{56,5}} do nail(p[1],p[2]) end; finish()
begin('Ripple',830,165,96,96)
for y=0,95 do for x=0,95 do
 local v=sqrt((x-48)^2+(y-48)^2); local j=6-v/12+sin(v*.91+x*.064)*.47+noise(x*.14,y*.35)
 P(x,y,tone(slate,j),.1*sin(v*.91)) end end
for i=0,33 do local x,y=R(17,79),R(17,78);L(x,y,x+R(2,9),y,slate[R(5,9)],.2) end;finish()
begin('Windlass',824,270,146,22);timber(0,0,w,h,wood,4)
for x=48,96,4 do B(x,1,3,20,wood[7],1.5);L(x,4,x+2,15,wood[9],1.7) end
for _,x in ipairs{14,113} do B(x,0,12,22,iron[2],1.7);L(x+1,1,x+1,20,iron[6],1.93);nail(x+6,4);nail(x+6,17) end;finish()
begin('Pail',929,119,45,52)
for y=16,50 do
 local r=20-F((y-16)/6)
 for u=-r,r do
  local k=(u+r)*.5/r
  local j=(y<20 or y>45 or y==39) and 2 or 4+sin(k*6.5)*1.46
  P(22+u,y,tone(iron,j+(u%6==0 and -1 or 0)),.9)
 end
 if y==17 or y==44 or y==38 then L(3+y/6,y,38,y,iron[8],1.24) end
end
for i=0,60 do local a=i*pi/60;disc(22+cos(a)*18,20-sin(a)*18,1,ink,1.1);P(22+cos(a)*18,19-sin(a)*18,iron[7],1.2) end
for j=-4,4 do local r=F(20*sqrt(1-(j/4.5)^2));L(22-r,j+16,22+r,j+16,iron[1],.31);P(22-r,j+16,iron[8],1) end
L(8,19,34,19,iron[9],1.1);finish()

-- Limewash flaking back to the old masonry, with rust leaking down from the lintels.
local function stucco()
 bricks(0,0,w,h,8,brick)
 for y=0,h-1 do for x=0,w-1 do
  local n=noise(x/16,y/13);local m=noise(x/4,y/5)
  local j=y/h+.28*(n-.5)+.056*(m-.5)
  local peel=noise(x/23,y/15)+.35*m+.13*hash(x,y)
  if j<.817 and peel>.13 then
   local v=7+n*2.9+m*.95-.95*(peel<.31 and 1 or 0)
   if j>.797 then v=10 elseif y<15 then v=v-2 elseif j>.783 then v=7 end
   if peel<.22 then v=5 end
   P(x,y,wear(sand,v,x,y),1.1+m*.11)
  end
 end end
 for k=1,18 do
  local x,y=R(0,w-1),R(1,h-16)
  for i=1,R(4,18) do x=x+R(-1,1);P(x,y+i,stone[4],.42);P(x+1,y+i,sand[9],.94) end
 end
end
local function post(x,y,a,b)
 B(x,y,a,b,ink,.14)
 for i=1,a-2 do
  local v=(i==1 and 7 or i==a-2 and 3 or R(4,6))
  for j=1,b-1 do P(x+i,y+j,wear(wood,v,i,j),1.31) end
 end
 for _,dy in ipairs({2,b-12}) do timber(x-2,y+dy,a+4,9,wood,4);nail(x+F(a/2),y+dy+4) end
end
local roseSun=dofile(dir..'/RoseSun.lua')
local function sun(x,y,r) roseSun(P,x,y,r,false) end
local function arch(x,y,r,H,door,shutters,cold)
 local z=y-H+r
 -- Independent per-pane emission, with non-emissive cames, shutters and keystones.
 for j=-r-7,y-z+2 do for i=-r-7,r+7 do
  local d=sqrt(i*i+min(j,0)^2)
  local u,v=x+i,z+j
  if d<r+7 then
   local a=math.atan(min(j,0),i)
   if d>=r then
    local q=(d>r+5 or d<=r+1) and 1 or d<r+3 and 4 or d>r+4 and 6 or 7
    if j<0 and abs(sin(11*a))<.14 then q=3 end
    P(u,v,wear(wood,q,u,v),q==1 and .46 or 1.69)
   elseif door then
    local k=abs(i)%8
    P(u,v,tone(wood,abs(i)<2 and 1 or k<1 and 2 or k==1 and 6 or 3.4+hash(i,F(j/11))*1.99),.4+k*.062)
   else
    local px,py=i+64,j+62
    local q=hash(F(px/5),F(py/7))
    local lead=(j<0 and abs(sin(a*4))*d<1.02) or (abs(j)<=1) or (j>0 and (i==0 or abs(abs(i)-F(r*.54))<.9 or j%15<2))
    local pale=abs((i+j+22)%11-5)<1 or abs((i-j+22)%11-5)<1
    local n=8.4-abs(i)/r*1.9+j/H-.5+q*1.3
    local c=lead and wood[2] or pale and gold[4] or tone(gold,n)
    if cold and i<0 and j>0 then c=lead and wood[2] or tone(gold,n-1.9) end
    P(u,v,c,lead and 1.11 or .26,lead and 0 or pale and 113 or F(141+q*96))
   end
  end
 end end
 for s=-1,1,2 do
  if shutters then
   local t=x+s*(r+13)-6
   B(t,z,13,y-z,ink,1.22)
   for j=z+1,y-5,5 do timber(t+1,j,11,6,slate,5) end
   B(t+1,z,1,y-z,slate[6],1.6)
  elseif door then
   for _,j in ipairs({z+3,y-12}) do
    B(x+(s==-1 and -r or 2),j,r-1,5,iron[1],1.2)
    for k=7,r-1,11 do nail(x+s*k,j+2) end
   end
   local c=x+s*7;disc(c,y-29,4,ink,1.23);disc(c,y-29,3,gold[6],1.58);P(c-1,y-30,gold[9],1.7)
  end
 end
 if not door then
  B(x-r-10,y+1,r*2+21,8,wood[1],.7)
  timber(x-r-9,y,r*2+19,7,sand,7)
  for dx=-r,r do for sy=1,4 do
   local a=(y+sy)*w+x+dx
   E[a]=F((1-abs(dx)/r)*(5-sy)*15)
  end end
 end
end
for i=0,1 do
 begin(i==0 and 'West wing' or 'East wing',4+i*204,518,198,201)
 stucco()
 for _,x in ipairs{52,145} do
  arch(x,157,18,49,false,true,x<60)
  arch(x,74,19,53,false,true,x>100)
 end
 for _,x in ipairs{4,94,184} do post(x,0,10,201) end
 for _,y in ipairs{0,85} do
  timber(0,y,w,10,wood,5)
  for j=14,195,22 do B(j,y+9,5,5,wood[3],1.24);L(j,y+9,j+4,y+9,wood[6],1.32) end
 end
 finish()
end
begin('Hall',413,517,160,217)
stucco();for _,x in ipairs{4,145} do post(x,0,11,217) end
arch(80,82,27,67,false,false,false)
timber(0,91,160,14,wood,4);arch(80,198,30,78,true,false,false)
for y=197,217,7 do B(0,y,160,6,stone[4],.86);L(0,y,159,y,sand[9],1) end
finish()
begin('Gable',580,517,179,92);stucco()
for x=0,w-1 do
 local top=F(abs(x-89)*.93)
 for y=0,top+9 do
  if y<top then P(x,y,0,0) else P(x,y,wood[({2,2,6,8,8,4,3,4,2,1})[y-top+1]],1.38) end
 end
end
timber(0,83,179,9,wood,5);sun(89,56,24);finish()
begin('Banner',767,712,39,71)
for i=0,w-1 do
 local bot=h-1-F(abs(19-i)*.57)
 for j=0,bot do
  local border=(i==2 or i==36 or j==bot-2)
  P(i,j,border and gold[5] or tone(wine,4.6+sin(i*.48)*.94),.7+.28*cos(i*.48))
 end
end
sun(19,33,14);finish()
begin('Balcony',580,616,178,55)
for i=0,15 do post(i*11+2,0,6,50) end
timber(0,0,178,9,wood,6);timber(0,45,178,10,wood,5);finish()
begin('Limewash',580,678,179,137);stucco();finish()
-- Stained rose. Keep the petals readable against an amber wheel.
begin('Rose',767,518,184,184)
for y=0,183 do for x=0,183 do
 local dx,dy=x-91.5,y-91.5
 local a=math.atan(dy,dx);local r=sqrt(dx*dx+dy*dy)
 if r<=91 then
  if r>71 then
   local q=6+2*hash(F(16*a/pi),3)
   if r>89 or r<75 or abs(sin(16*a))<.11 then q=1 elseif r>87 or r<77 then q=9 end
   P(x,y,wear(sand,q,x,y),q==1 and .3 or 1.62)
  else
   local lead=(r>60 and abs(sin(24*a))<.31) or (r<61 and abs(sin(12*a))*r<1.31) or abs(r-61)<1.46 or r>69
   local g=6.72+hash(F(24*a/pi),F(r/12))*2
   P(x,y,lead and wood[2] or tone(gold,g-(r>60 and 1.75 or 0)),lead and 1 or .23,lead and 0 or 186)
  end
 end
end end
roseSun(P,92,92,60,true);finish()
begin('Lancet',3,747,96,162)
for x=0,95 do for y=0,161 do
 local i=x-47
 local d=abs(i)+max(0,69-y)^1.56*.056
 if d<43 and y<154 then
  if d>25 then
   local q=(d>40 or d<30) and 1 or (y+abs(i)*.26)%22<2 and 3 or 7+(y%3==0 and 1 or 0)
   P(x,y,wear(sand,q,x,y),q==1 and .43 or 1.54)
  else
   local lead=(abs(abs((i+y)%44-22))<1.45 or abs((i-y)%44-22)<1.5 or (abs(i)<1 and y<66) or y==75)
   local q=5.5+hash(F((i+y+22)/44),F((i-y+22)/44))*2.65+noise(x/8,y/8)*.83
   P(x,y,lead and wood[2] or tone(gold,q),lead and 1.09 or .21,lead and 0 or F(113+noise(x/10,y/14)*119))
  end
 end
end end
timber(0,151,w,11,sand,7);finish()
for i=0,1 do
 begin(i==0 and 'Loft' or 'Boarded',104+60*i,747,55,76)
 arch(27,66,17,56,i==1,false,false)
 if i==1 then
  for k=0,6 do L(5,48+k,49,22+k,tone(wood,4+k%3),1.48) end
 end
 finish()
end
begin('Oak door',227,745,72,175)
for j=0,7 do post(j*9,0,9,175) end
for _,y in ipairs({9,44,131,157}) do timber(0,y,72,9,iron,3);for x=6,70,19 do nail(x,y+4) end end
B(49,76,16,20,iron[2],1.47);disc(57,92,10,iron[1],1.7);disc(57,92,8,gold[5],1.8);disc(57,92,5,wood[2],1.1);nail(57,84);finish()
begin('Recess',306,745,138,163)
for y=0,h-1 do for x=0,w-1 do
 local t=y/h*max(.04,1-abs(x-69)/85)
 local v=F(2+t*6+hash(x,y)*.5)
 P(x,y,tone(gold,v),.3,F(t*t*198))
end end
finish()
begin('Lintel',453,749,104,165);bricks(0,0,w,h,18,sand);finish()
begin('Wood rail',5,922,183,40);for i=0,3 do timber(0,i*10,183,11,wood,5) end;finish()
begin('Riser',5,968,179,22);bricks(0,0,w,h,22,stone);finish()
begin('Mooring',959,523,56,131);post(15,1,24,129);finish()
art:saveAs(dir..'/Court.aseprite')
atlas:saveAs(dir..'/T_RC2_Court.png')
norm:saveAs(dir..'/T_RC2_Court_N.png')
light:saveAs(dir..'/T_RC2_Court_E.png')
local f=assert(io.open(dir..'/CourtUV.json','w'))
local keys={};for k in pairs(rects) do keys[#keys+1]=k end;table.sort(keys)
f:write('{');for i,k in ipairs(keys) do f:write((i>1 and ',' or '')..'\n"'..k..'":['..table.concat(rects[k],',')..']') end
f:write('\n}');f:close()
print('Painted',#keys,'regions')

-- The eight residential shells use Town's original pixels. Height is derived
-- from material breaks. The boarded-up panes have their own light mask.
local homes=assert(Image{fromFile=dir..'/T_RC2_Town.png'})
local packed=Image(1024,1024,ColorMode.RGB)
packed:clear(pc.rgba(128,128,0,255))
local function H(x,y)
 local c=homes:getPixel(x,y)
 if pc.rgbaA(c)<24 then return 0 end
 return min(1,(pc.rgbaR(c)*.32+pc.rgbaG(c)*.51+pc.rgbaB(c)*.17)/145)
end
for y=1,918 do if y<513 or (y>=519 and y<630) or y>823 then
 for x=1,(y<630 and 1022 or 298) do
  local c=homes:getPixel(x,y)
  if pc.rgbaA(c)>0 then
   local u,v=x-520,y-4
   local left=u<250;u=u%250;v=v%126
   local j=u-(left and 19 or 160)
   local pane=x>=520 and y>=4 and y<246 and j>=0 and j<42 and v>=52 and v<83
   local m=0
   if pane and pc.rgbaR(c)>149 and pc.rgbaR(c)>pc.rgbaB(c)*1.9 and pc.rgbaR(c)>pc.rgbaG(c)*1.12 then
    m=F(min(249,max(0,(pc.rgbaG(c)-51)*1.8)))
   end
   -- The two lamp jars on each rear wall. Match the glass inside
   -- Town.lua's painted frames. Never illuminate the window between them.
   if y>=519 and y<630 then
    local tx,ty=(x-4)%254,y-519
    if (abs(tx-73)<=3 and ty>=47 and ty<56) or (abs(tx-162)<=3 and ty>=49 and ty<58) then
     m=F(min(255,pc.rgbaG(c)*1.34))
    end
   end
   local dx=(H(x-1,y)-H(x+1,y))*.60
   local dy=(H(x,y-1)-H(x,y+1))*.60
   local k=127/sqrt(1+dx*dx+dy*dy)
   packed:drawPixel(x,y,pc.rgba(F(128+dx*k),F(128+dy*k),m,255))
  end
 end
end end
packed:saveAs(dir..'/T_RC2_DwellingRelief.png')

