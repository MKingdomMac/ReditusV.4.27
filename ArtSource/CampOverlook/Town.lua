-- Aseprite batch script. One source layer per UV island. All coordinates in texels.
local dir=app.params.dir
local size=1024
local art=Sprite(size,size,ColorMode.RGB)
local atlas=Image(art.spec)
local img,ox,oy,w,h
local first=true
local function begin(name,x,y,width,height)
  ox,oy,w,h=x,y,width,height
  local l
  if first then first=false;l=art.layers[1] else l=art:newLayer() end
  l.name=name;l.isEditable=true
  img=Image(width,height,ColorMode.RGB)
  if #l.cels==0 then art:newCel(l,1,img,Point(x,y)) end
  l:cel(1).position=Point(x,y)
  return l
end
local tint,F,rnd
local function finish(l)
  if oy<820 and ox~=369 then
    for n=1,F(w*h*.006) do
     local x,y=rnd(0,w-1),rnd(0,h-1)
     local length=rnd(2,9)
     for t=0,length do
      local s=.52+.42*t/length
      tint(x,y+t,s,0)
      if rnd(0,2)>0 then tint(x+1,y+t,s+.06,0) end
     end
    end
    for y=0,h-1 do for x=0,w-1 do
     if img:getPixel(x,y)~=0 then
      local q=math.sin(x*.18+y*.16)+.64*math.sin(x*.54-y*.27)+.77*math.sin(y*.5-x*.07)
      local k=.94-math.max(0,q-.65)*.18-.22*(y/h)^5
      tint(x,y,k,0)
     end
    end end
  end
  l:cel(1).image=img
  atlas:drawImage(img,Point(ox,oy))
end
local function pal(hex)
  local p={}
  for c in hex:gmatch('%x%x%x%x%x%x') do
    p[#p+1]=app.pixelColor.rgba(tonumber(c:sub(1,2),16),tonumber(c:sub(3,4),16),tonumber(c:sub(5,6),16),255)
  end
  return p
end
rnd,F=math.random,math.floor
math.randomseed(43511)
local ink=pal('170f1d')[1]
local stone=pal('291a28 422532 563038 79413b 995849 b87351 d99664 efb579 ffdb92')
local pale=pal('35202a 512d35 703f3a 935548 b16d4f cb865f e4a973 f3c786 ffe1a2')
local oak=pal('160f1d 301623 4a2128 692c2a 934229 ba6132 e69046 ffbd68 ffe09a')
local red=pal('200f23 3a1227 591430 811d34 a62b3a c64140 de6348 f49656 ffca7c')
local blue=pal('121424 192137 1c3343 225160 346d78 539591 8fc2ab c9e5b4 fffee1')
local steel=pal('121222 221f31 333044 444357 586170 7c8690 9cb5b5 c5d6bd fff4c6')
local fire=pal('492027 792627 b64429 dc682d fa9338 ffb444 ffdb64 ffe78c ffface')
local leaf=pal('1c1926 29212a 373427 565134 7f802e a1ad3c c6c94c eddc75 fffcab')
local function P(x,y,c)
  x,y=F(x),F(y)
  if x>=0 and x<w and y>=0 and y<h then img:drawPixel(x,y,c) end
end
local function B(x,y,a,b,c)
  for j=math.max(0,F(y)),math.min(h-1,F(y+b)-1) do
    for i=math.max(0,F(x)),math.min(w-1,F(x+a)-1) do img:drawPixel(i,j,c) end
  end
end
local function L(x,y,X,Y,c,r)
  local n=math.max(1,math.abs(X-x),math.abs(Y-y))
  for i=0,n do B(x+(X-x)*i/n+.5,y+(Y-y)*i/n+.5,r or 1,r or 1,c) end
end
local function path(a,c,r)
  for i=1,#a-2,2 do L(a[i],a[i+1],a[i+2],a[i+3],c,r) end
end
local function disc(x,y,a,b,c)
  for j=-b,b do
    local m=F(.48+a*math.sqrt(1-(j/b)^2));B(x-m,y+j,m*2+1,1,c)
  end
end
local function bolt(x,y,p)
  B(x-1,y-1,3,4,p[1]);B(x-1,y-1,2,2,p[5]);P(x-1,y-1,p[8])
end
local function beam(x,y,X,Y,t,p,k)
  local vert=math.abs(X-x)<math.abs(Y-y)
  for i=t,-1,-1 do
    local u,v=vert and i or 0,vert and 0 or i
    L(x+u,y+v,X+u,Y+v,p[(i==-1 or i==t) and 1 or i==t-1 and 2 or i==0 and k+2 or i==1 and k+1 or k])
  end
  for j=0,math.abs(X-x)+math.abs(Y-y),4 do
    local f=rnd(1,97)*.01;local i=rnd(1,math.max(1,t-2))
    B(x+(X-x)*f+(vert and i or 0),y+(Y-y)*f+(vert and 0 or i),vert and 1 or rnd(1,4),vert and rnd(1,4) or 1,p[k+rnd(-1,1)])
  end
end
local function crack(a)
  local b={};for i,z in ipairs(a) do b[i]=z+(i%2) end;path(b,pale[8]);path(a,stone[2])
end
local pc=app.pixelColor
tint=function(x,y,k,warm)
  if x<0 or y<0 or x>=w or y>=h then return end
  local c=img:getPixel(x,y)
  if pc.rgbaA(c)==0 then return end
  local function clip(q) return math.min(255,math.max(0,F(q+.5))) end
  local cool=math.max(0,1-k)
  P(x,y,pc.rgba(clip(pc.rgbaR(c)*k+warm*1.6),clip(pc.rgbaG(c)*k+warm*.8),clip(pc.rgbaB(c)*k+cool*27+warm*.13),255))
end

-- Ruins are much older than the materials used to make the two shelters.
local rubble=pal('211820 31212a 463035 5e4240 79554a 98705b b58b69 d3aa79 eacf96')
local plaster=pal('261d27 402c2e 573d39 795243 9a6c4e b48761 cfaa74 e3c48e f6d9a0')
local metal=pal('191820 24202b 37313a 4d4647 675e55 857762 a6987b c2b99a f1d7a4')
local teal=pal('141720 1a2027 1b3033 2b4949 416262 5e8780 8ba89a b8c4ab dfd4aa')
local rust=pal('1f1820 34212a 4a2926 6a3729 8e4a30 af653b ce8a4e e3a764 f5d288')
local cloth=pal('221624 3b1f2a 54222a 742c2c 983b2d b3563d d08254 e3ab70 f8d396')
local function polygon(a,c)
  local yy,YY=h,0
  for i=2,#a,2 do yy=math.min(yy,a[i]);YY=math.max(YY,a[i]) end
  for y=yy,YY do
    local cuts={}
    for i=1,#a,2 do
      local j=i+2;if j>#a then j=1 end
      if (a[i+1]<=y and a[j+1]>y) or (a[j+1]<=y and a[i+1]>y) then
        cuts[#cuts+1]=F(a[i]+(a[j]-a[i])*(y-a[i+1])/(a[j+1]-a[i+1])+.5)
      end
    end
    table.sort(cuts)
    for j=1,#cuts-1,2 do B(cuts[j],y,cuts[j+1]-cuts[j]+1,1,c) end
  end
end
local function cord(x,y,X,Y,slack,c,t)
  for i=x,X do
    local u=(i-x)/(X-x)
    B(i,y+(Y-y)*u+slack*4*u*(1-u),1,t or 1,c)
  end
end
local function splinter(x,y,X,Y)
  path({x,y,X,Y,X-1,Y-5,X+3,Y-8},ink,2)
  L(x,y,X,Y,rust[5])
  for i=0,4 do local t=i/6;B(x+t*(X-x)-1,y+t*(Y-y),3,1,rust[3]) end
end
local function stoneBit(x,y,a,b,k)
  local p=rubble
  local t=rnd(1,math.max(1,F(a*.45)))
  local j=rnd(1,math.max(1,F(b*.55)))
  polygon({x,y,x-1,y-b+j,x+t,y-b,x+a-2,y-b+1,x+a,y-1,x+a-2,y+1,x+3,y+2},p[1])
  polygon({x+1,y-1,x,y-b+j,x+t,y-b+1,x+a-2,y-b+2,x+a-1,y-1,x+3,y},p[k])
  L(x,y-b+j,x+t,y-b,p[k+2]);L(x+t,y-b,x+a-3,y-b+1,p[k+1])
  L(x+t,y-b+2,x+1,y-2,p[k+1])
  B(x+a-3,y-b+3,2,b-3,p[k-1])
end
local function rubblePile(x,y,a,n)
  for r=n,1,-1 do
    local i=x+(r-1)*6
    while i<x+a-5*r do
      local u=rnd(6,16)
      stoneBit(i,y-(r-1)*5+rnd(-2,0),u,rnd(5,10),rnd(3,6));i=i+u-rnd(0,3)
    end
  end
end
local function wreck(keys,shop)
  -- A fractured line of stone and remnants of the facing render.
  local p=shop and metal or plaster
  local profile={}
  for i=1,#keys-2,2 do
    for x=keys[i],keys[i+2] do
      local rise=(keys[i+3]-keys[i+1])/(keys[i+2]-keys[i])
      profile[x]=F(keys[i+1]+rise*(x-keys[i])+math.sin(x*.79)*.7+rnd(-1,1)*.4)
    end
  end
  B(0,0,w,h,rubble[2])
  for y=-1,h,8 do
    local x=-rnd(2,10)
    while x<w do
      local a=rnd(9,23)
      local k=rnd(3,5)
      B(x,y,a-1,7,rubble[k]);B(x+1,y,a-4,2,rubble[k+1])
      B(x+2,y,a-6,1,rubble[k+2]);B(x,y+2,1,3,rubble[k+1])
      B(x+a-3,y+5,2,2,rubble[k-1]);B(x+1,y+7,a-5,1,rubble[k-1])
      B(x+1,y+6,rnd(1,a-5),1,rubble[k-1])
      for j=1,3 do B(x+rnd(1,a-5),y+rnd(0,5),rnd(1,4),rnd(1,2),rubble[k+rnd(0,1)]) end
      x=x+a
    end
  end
  for x=0,w-1 do
    local t=profile[x]
    for y=0,h-1 do
      if y<t then P(x,y,0)
      elseif y==t then P(x,y,ink)
      elseif y<t+3 then P(x,y,rubble[rnd(6,8)])
      elseif y<t+6 then P(x,y,rubble[rnd(3,5)])
      else
        local v=math.sin(x*.105-y*.066)+math.cos(y*.142+x*.059)+.54*math.cos(y*.308-x*.39)+.25*math.sin(x*.9-y*.64)+.15*rnd(-1,1)
        if v>-.04 and y>t+9 then
          local k=(shop and 5 or 6)-(y>h-15 and 1 or 0)
          P(x,y,p[v<.14 and k-2 or v<.30 and k+1 or v>1.35 and k-1 or k])
        end
        if y>h-8 then tint(x,y,.67,0) end
      end
    end
  end
  -- brick fragments still attached to the crest
  for i=1,F(w/9) do
    local x=rnd(1,w-6); local y=profile[x]
    if y>6 and math.abs(y-profile[x+4])<4 then stoneBit(x,y+3,rnd(4,9),rnd(4,7),rnd(4,6)) end
  end
end
local function panelTin(x,y,a,b,p)
  B(x-1,y-1,a+1,b+2,ink)
  for i=0,a-1 do
    local k=({3,5,5,4,4,2})[i%6+1]
    B(x+i,y,1,b+rnd(-2,1),p[k])
    if i%6==1 then B(x+i,y+3,1,rnd(3,b-6),p[6]) end
  end
  for i=0,F(a*.9) do
    local u,v=x+rnd(0,a-2),y+rnd(0,b-3)
    B(u,v,2,2,rust[4]);P(u,v,rust[6]);B(u,v+1,1,rnd(1,4),rust[3])
  end
  bolt(x+2,y+3,metal);bolt(x+a-4,y+4,metal)
end
local function lampJar(x,y)
  B(x-4,y-3,9,15,ink);B(x-3,y,7,9,fire[4]);B(x-2,y+2,5,6,fire[7]);B(x-1,y+4,3,4,fire[9])
  B(x-4,y-4,9,2,metal[5]);B(x-3,y+9,7,1,rust[6]);B(x-1,y-6,3,2,ink)
  for i=-14,14 do for j=-13,13 do
    tint(x+i,y+j+4,1,F(math.max(0,20-(i*i+j*j)*.14)/4)*4)
  end end
end
local function wheel(x,y,r)
  disc(x,y,r+1,r+1,ink);disc(x,y,r,r,rust[6]);disc(x,y+1,r-1,r-1,rust[4]);disc(x,y,r-3,r-3,metal[2])
  for i=0,5 do
    local t=i*math.pi/3;local u,v=x+math.cos(t)*(r-2),y+math.sin(t)*(r-2)
    L(x,y,u,v,metal[4],2);L(x,y,u,v,metal[6])
  end
  disc(x,y,4,4,ink);disc(x,y,3,3,rust[5]);bolt(x,y,steel)
end
local function quilt(x,y,a,b,p,k)
  polygon({x-1,y+2,x+a,y-1,x+a+3,y+b,x+1,y+b+2},ink)
  polygon({x,y+3,x+a-1,y,x+a+1,y+b-1,x+2,y+b+1},p[k])
  for i=1,a-1,4 do
    B(x+i,y+1-2*i/a,1,4,plaster[7]);B(x+i+1,y+b-1-2*i/a,1,3,plaster[7])
  end
  for j=5,b-2,4 do
    B(x+j/b*2-1,y+j,4,1,plaster[7]);B(x+a-2+j/b*2,y+j-1,3,1,plaster[7])
  end
end

local indigo=pal('171724 202134 253047 334862 456786 628a9c 8baeb5 bdc9ba eee0b9')
local gold=pal('2b1a25 45232b 664032 945630 bc7434 d79945 edb753 ffda83 fff0bc')
local function skin(x,y,p)
  local pts={-15,-25,-7,-23,-4,-28,4,-28,6,-22,15,-24,18,-20,10,-8,11,6,20,18,16,23,6,17,1,25,-4,20,-13,24,-19,19,-10,8,-10,-3,-19,-18}
  for i=1,#pts,2 do pts[i]=pts[i]+x;pts[i+1]=pts[i+1]+y end
  polygon(pts,p[5]);path(pts,p[2],2)
  for i=0,26 do
    local u,v=x+rnd(-9,8),y+rnd(-19,17)
    L(u,v,u+rnd(-1,1),v+4,p[rnd(3,7)],2)
  end
  L(x,y-25,x+1,y+17,p[3],2)
end
local function boar(x,y)
  polygon({x-12,y-6,x-21,y-20,x-9,y-16,x-4,y-14,x+10,y-16,x+20,y-20,x+13,y-4,x+6,y+14,x-4,y+15},ink)
  for _,k in ipairs({-1,1}) do
    polygon({x+2*k,y-11,x+17*k,y-17,x+9*k,y-3,x+6*k,y+9,x,y+8},rust[4])
    L(x+4*k,y-6,x+10*k,y-9,oak[6],2);B(x+k*7,y-3,4,3,ink);P(x+7*k,y-2,fire[8])
    path({x+6*k,y+9,x+11*k,y+6,x+14*k,y},pale[9],2)
  end
  disc(x,y+6,8,6,rust[2]);disc(x,y+5,7,5,stone[6]);B(x-4,y+4,2,3,ink);B(x+2,y+4,2,3,ink)
end
local function gate(shop)
  -- Only 90 by 120 cm of door survives. A dark setback behind the hanging rug.
  B(92,58,40,50,ink)
  for y=66,107 do
    B(94,y,35,1,y<84 and oak[2] or y<95 and oak[3] or oak[4])
    B(94,y,4,1,ink);B(123,y,6,1,ink)
  end
  for i=0,5 do B(94,95+i*2,34,1,oak[3]) end
  B(98,82,10,7,oak[4]);B(100,85,5,4,fire[6]);B(101,86,3,3,fire[9])
  B(95,89,19,3,ink);B(100,91,2,9,ink);B(107,93,2,6,oak[2])
  if shop then
    B(122,82,7,8,teal[5]);B(124,83,4,2,teal[8]);B(121,90,10,5,ink)
  end
  beam(89,56,87,107,4,oak,3);beam(131,54,134,107,4,oak,3)
  beam(84,55,140,52,6,shop and metal or oak,4)
  for _,x in ipairs({88,90,128,131,136}) do L(x,52,x+1,59,plaster[6]) end
end
local function copy(name,file,x,y,u,v,a,b)
 local l=begin(name,x,y,a,b)
 img:drawImage(file,Point(-u,-v))
 finish(l)
end
local west=Image{fromFile=dir..'/T_RC2_WestRuins.png'}
local life=Image{fromFile=dir..'/T_RC2_CampLife.png'}
copy('Reclaimed masonry, roof, rug and beam cutouts',west,0,0,0,0,512,512)
local families={cloth,teal,gold,indigo}
local names={'Dyeworks','Potters','Trappers','Tinkers'}
local function window(x,y,p,inside)
 B(x-3,y-3,48,38,ink);B(x,y,42,32,oak[2])
 if inside then
  -- Smoke-stained glass. Keep both rows of panes below the glow threshold.
  B(x,y,42,32,blue[1])
  for i=0,2 do
   local a=x+13*i+2
   for _,v in ipairs({2,15}) do
    local h=v==2 and 8 or 15
    B(a,y+v,10,h,blue[2]);B(a+1,y+v+1,8,h-2,blue[3])
    B(a+1,y+v+h-2,8,2,steel[2])
    for k=0,6 do
     local d=(2+i*3+v)%5+6-k
     if d<=8 then B(a+d,y+v+1+k,2,1,steel[4]) end
    end
    if h>8 then B(a+1,y+v+9,2,2,steel[3]) end
   end
  end
 else
  for j=0,30 do
   B(x,y+j,42,1,fire[2+F(j/6)])
   for i=0,41,6 do B(x+i,y+j,2,1,fire[1+F(j/6)]) end
  end
 end
 for i=0,3 do beam(x+i*13,y-3,x+i*13,y+33,2,metal,2) end
 beam(x-4,y+12,x+43,y+12,3,oak,3)
 beam(x-6,y+32,x+47,y+32,5,p,4)
 beam(x-6,y-4,x+46,y-4,3,p,4)
end
local function pots(x,y,p)
 for i=0,3 do
  local u,j=x+i*12,rnd(3,7)
  disc(u,y-5,5,6,ink);disc(u,y-6,4,5,p[4]);B(u-3,y-j-7,7,j,p[5])
  B(u-4,y-j-8,8,2,p[7]);B(u-3,y-7,2,4,p[6]);B(u-2,y-6,2,1,p[8])
 end
end
for i=0,3 do
 local p=families[i+1]
 local f=begin(names[i+1]..' | outer wall',520+250*(i%2),4+126*F(i/2),224,116)
 local k=({{0,39,20,33,33,17,45,18,53,6,67,12,71,33,94,33,110,45,150,42,203,44,223,61},
 {0,51,20,42,69,41,104,40,166,29,174,13,194,10,200,28,217,25,223,33},
 {0,37,37,30,68,39,102,18,113,20,126,5,140,16,150,33,196,40,223,55},
 {0,27,19,13,40,22,58,34,95,46,141,42,156,28,174,27,208,12,223,24}})[i+1]
 wreck(k,i==3)
 gate(i%2==1)
 B(91,62,41,54,ink)
 local x=i%2==0 and 19 or 160
 local u=i%2==0 and 152 or 14
 panelTin(u,47,58,50,p)
 window(x,52,metal)
 if i==1 then pots(u+9,88,rust);beam(u-2,87,u+64,87,5,oak,4)
 elseif i==2 then skin(u+29,73,rust)
 elseif i==3 then wheel(u+27,70,18)
 else quilt(u+7,52,27,30,teal,3);quilt(u+26,66,22,19,cloth,3) end
 beam(x-5,79,x+49,68,6,oak,4);bolt(x,81,metal);bolt(x+41,73,metal)
 for _,xx in ipairs({6,74,143,213}) do beam(xx,45,xx+2,113,5,oak,3);bolt(xx+2,67,steel) end
 beam(5,42,217,43,6,oak,3)
 cord(7,45,216,43,12,ink,1)
 lampJar(83,66)
 rubblePile(14,112,66,21);rubblePile(165,113,44,14)
 finish(f)
 local m=begin(names[i+1]..' | rear living wall',4+i*254,519,244,111)
 wreck({0,13,18,8,48,11,54,5,71,16,112,16,125,22,160,16,207,12,213,6,243,15},false)
 panelTin(9,28,226,76,metal)
 for _,xx in ipairs({3,66,158,233}) do beam(xx,18,xx+2,110,6,oak,3);bolt(xx+3,38,metal) end
 beam(1,22,243,23,7,oak,4)
 local win=i%2==0 and 91 or 110
 window(win,41,p,true)
 for _,xx in ipairs({11,175}) do
  B(xx,36,58,63,ink)
  for j=0,2 do
   if i==3 and j==0 then wheel(xx+33,47,10)
   elseif i==0 then
    for z=1,4 do local c=families[(j+z)%4+1];B(xx+z*12-8,42+j*20,10,13,c[4]);B(xx+z*12-8,42+j*20,3,13,c[6]);B(xx+z*12-8,48+j*20,10,2,gold[6]) end
   else pots(xx+11,54+j*20,(j+i)%2==1 and rust or teal) end
   beam(xx-2,54+j*20,xx+58,54+j*20,4,oak,4)
  end
 end
 if i==2 then skin(37,68,rust);boar(202,49)
 elseif i==1 then cord(75,31,155,33,9,ink,2);quilt(75,36,23,36,cloth,4)
 elseif i==3 then wheel(84,69,13);beam(73,95,148,96,5,oak,3)
 else quilt(143,32,11,42,gold,4) end
 lampJar(73,47);lampJar(162,49)
 for j=0,110 do for x=0,243 do tint(x,j,.78+.23*math.sin(x*.013)-.28*math.max(0,(j-82)/29),0) end end
 finish(m)
 local r=begin(names[i+1]..' | boards and worn runners',4+i*254,639,244,176)
 B(0,0,244,176,ink)
 for y=0,175,11 do
  local x=-rnd(5,67)
  while x<244 do
   local len=rnd(45,94)
   beam(x,y,x+len,y+rnd(0,1),10,rubble,rnd(3,4));P(x+2,y+3,ink);P(x+4,y+6,ink)
   x=x+len+1
  end
 end
 for j=1,155 do local x,y=rnd(0,243),rnd(0,175);B(x,y,rnd(1,9),1,rubble[rnd(2,5)]) end
 -- Remnants of old sacking stitched into an uneven runner.
 local x=i%2==0 and 55 or 92
 local burlap=pal('221823 332329 493030 634136 755341 87674e 9c7a55 b9976e d6b787')
 for u=0,85 do
  local top=F(24+4*math.sin(u*.17)+u*.08)+rnd(0,6);local bot=F(149-2*math.sin(u*.08)+u*.08)-rnd(0,8)
  for j=top,bot do
   local a=x+u+F(j*.036)
   local d=math.min(u,85-u,j-top,bot-j)
   local wear=math.sin(u*.18+j*.13)+math.sin(j*.34-u*.19)+.5*math.cos(j*.92)
   local k=4+(u%2==0 and 1 or 0)+(j%5==1 and 1 or 0)
   if d<3 or wear<-.9 then k=k-1 end
   if wear>1.3 then k=k-1 end
   if j%49<3 and rnd(0,3)>0 then k=3 end
   if wear<1.92 and rnd(0,22)>0 then P(a,j,(j%49<4 and p or burlap)[math.max(k,1)]) end
  end
 end
 quilt(x+13,56,23,28,burlap,3);quilt(x+53,108,22,16,burlap,5)
 if i==2 or i==1 then skin(i==2 and 186 or 49,86,plaster) end
 for j=1,390 do
  local u,y=rnd(0,243),rnd(0,175)
  if j<132 then u,y=rnd(87,157),rnd(96,175) end
  disc(u,y,rnd(1,6),rnd(1,3),rubble[rnd(2,4)])
  if j%3==0 then B(u,y-1,rnd(1,4),1,plaster[5]) end
 end
 for y=0,175 do for x=0,243 do tint(x,y,.49+math.min(.51,math.min(x,244-x,y,176-y)*.016)+rnd(-6,6)*.01,0) end end
 finish(r)
end

copy("Cuttings | iron roof",life,520,266,4,652,208,138)
copy("Cuttings | hearth",life,738,256,526,652,65,64)
do
 local l=begin('Camp cot | salvaged ticking',808,256,72,119)
 img:drawImage(life,Point(-446,-652))
 for t=0,17 do B(0,19+t,72,1,plaster[t%4==0 and 3 or 4]) end
 quilt(4,43,22,32,metal,3)
 for k=1,53 do local y=rnd(2,115);B(rnd(2,67),y,rnd(1,6),rnd(1,3),rubble[rnd(2,4)]) end
 finish(l)
end
copy("Cuttings | ledger",life,888,256,220,652,106,49)
copy("Cuttings | track",life,4,824,392,4,110,142)
copy("Cuttings | timber",life,755,497,98,152,162,12)
copy("Cuttings | hoist",life,761,406,109,29,170,54)
copy("Cuttings | supply table",life,888,307,4,152,88,39)
local g=begin("Cut edge | reclaimed bricks",520,414,182,97)
wreck({0,1,82,1,181,1},false);finish(g)
local k=begin("Outside | sill and edging",130,824,160,95)
B(0,0,160,95,ink)
for y=0,91,10 do beam(0,y,159,y,9,rubble,rnd(3,5)) end
finish(k)
local v=begin("Mine | dark workings",369,823,130,119)
B(0,0,w,h,ink)
for j=0,3 do
 local x=2+j*12;local y=3+j*11
 B(x,y,130-x*2,119-y,metal[2]);B(x+5,y+9,120-x*2,110-y,ink)
 beam(x,y,x,118,6,oak,4);beam(128-x,y,128-x,118,6,oak,4);beam(x,y,128-x,y,9,rust,4)
 for i=0,129 do for t=0,118 do if i>=x and i<=129-x and t>=y then tint(i,t,.79-.115*j,0) end end end
end
lampJar(12,42);lampJar(117,42)
finish(v)
local leaves=pal('151321 232128 29312b 3b4c2a 657234 92943c c0b955 e3d883 ffd998')
local rose=pal('210f1d 430c29 741232 9e1334 c52138 ef3d45 ff6b54 ffa373 ffe18d')
local ivory=pal('362335 693340 934641 c07755 d69a64 e6c889 f2dfad fff4d3 fffff4')
for j=0,3 do
 local r=begin('Roses | stem group '..j,514+245*(j%2),824+92*F(j/2),224,83)
 for x=11,210,9 do
  local y=rnd(16,46);local a=x+rnd(-7,6)
  L(x,82,a,y,leaves[1],3);L(x,82,a,y,leaves[5])
  for t=0,13 do
   local u,b=x+rnd(-10,10),rnd(y+3,80)
   local sign=rnd(0,1)==1 and 1 or -1
   local c=rnd(3,5)
   polygon({u,b,u+sign*2,b-6,u+sign*11,b-9,u+sign*9,b-2,u+sign*4,b+1},leaves[c-2])
   polygon({u,b,u+sign*2,b-5,u+sign*10,b-8,u+sign*7,b-3},leaves[c+1])
   L(u,b,u+sign*7,b-5,leaves[c-1])
  end
 end
 for i=0,19 do
  local u,y=11+(i%10)*22+rnd(-5,5),rnd(14,31)+F(i/10)*29
  local p=rnd(1,5)==1 and ivory or rose
  disc(u,y,9,8,p[1]);disc(u,y-1,8,7,p[3])
  for a=0,5 do local b=a*1.047;local x,t=u+5*math.cos(b),y+4*math.sin(b)
   disc(x,t,4,4,p[3]);disc(x,t-1,4,3,p[t<y and 6 or 5]);B(x-2,t-4,4,1,p[8])
  end
  disc(u,y,5,5,p[3]);disc(u,y-1,4,3,p[6]);L(u-3,y,u-2,y-3,p[8]);B(u,y-2,3,3,p[4]);P(u+1,y-1,p[9])
 end
 finish(r)
end
art:saveAs(dir..'/Town.aseprite')
atlas:saveAs(dir..'/T_RC2_Town.png')
print('Town atlas',#art.layers,'pieces')

