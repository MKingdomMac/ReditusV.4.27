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
local function finish(l)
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
local rnd,F=math.random,math.floor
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
local function tint(x,y,k,warm)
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
local function tube(x,y,X,Y,r)
  L(x+1,y+2,X+1,Y+2,ink,r+2)
  L(x,y,X,Y,rust[2],r+2);L(x+1,y+1,X+1,Y+1,rust[4],r)
  L(x+1,y+1,X+1,Y+1,rust[6],2);L(x+2,y+1,X+2,Y+1,plaster[8])
end
local function enamel(x,y,r)
  disc(x,y+2,r+2,r+2,ink)
  disc(x,y,r+1,r+1,rust[4]);disc(x,y,r,r,gold[7]);disc(x,y,r-2,r-2,indigo[2])
  disc(x,y,r-3,r-3,indigo[4]);disc(x-1,y-1,r-5,r-5,indigo[3])
  for j=0,8 do B(x-F(j*.65),y-10+j,1+2*F(j*.65),1,plaster[9]) end
  disc(x,y+1,6,6,plaster[9]);disc(x+1,y+1,4,4,teal[6]);B(x-3,y-2,2,5,indigo[9])
  L(x-6,y+9,x+5,y+9,indigo[7])
  bolt(x-r+2,y,metal);bolt(x+r-2,y,metal)
  for _,d in ipairs({{7,-11},{8,-10},{-8,5},{-9,6},{6,11}}) do B(x+d[1],y+d[2],2,1,rust[5]) end
end
local function tap(x,y)
  disc(x,y,5,5,ink);disc(x,y,4,4,metal[5]);disc(x,y,2,2,metal[2])
  B(x-2,y-1,11,5,ink);B(x,y,9,2,gold[6]);B(x+5,y+1,5,5,ink);B(x+6,y+1,3,4,rust[6])
  B(x+1,y-8,4,8,ink);B(x+2,y-7,2,7,metal[6]);B(x-2,y-8,10,3,cloth[3]);B(x-1,y-8,8,1,cloth[6])
  B(x+6,y+7,2,2,teal[8]);P(x+6,y+10,indigo[7])
end

-- Industrial outer paths, salvaged scrap and vestiges of the quarry.
do
  local s=begin('Quarry | broken escarpment',4,4,382,142)
  wreck({0,128,30,102,38,76,62,74,75,50,92,41,103,52,132,31,164,22,185,24,207,12,233,7,244,23,265,20,287,47,307,51,324,65,335,88,360,95,381,137},true)
  for _,x in ipairs({25,56,88,123,153,239,265,287,299,326}) do
    local y=F(25+math.abs(x-200)*.39)+rnd(-7,7)
    polygon({x,y+6,x+13,y,x+31,y+18,x+24,101,x,128,x-6,94},rubble[3])
    polygon({x,y+6,x+13,y,x+29,y+16,x+19,y+15,x+8,y+32,x-6,94},rubble[5])
    path({x-4,70+y*.1,x+2,y+20,x+13,y,x+26,y+17},rubble[7],2)
    for i=1,16 do
      local j=rnd(2,19);local v=rnd(y+13,130)
      L(x+j,v,x+j-2,v+5,rubble[rnd(3,5)],2)
    end
    crack({x+4,y+15,x+9,y+19,x+7,y+27,x+4,y+28})
  end
  for _,x in ipairs({0,48,265,301}) do rubblePile(x,141,89,5) end
  polygon({135,142,133,84,148,56,185,46,208,44,240,60,252,95,249,142},ink)
  for j=1,3 do
    local x=128+13*j;local y=53+13*j
    beam(x,y,x+3,141,8,oak,4-j)
    beam(375-x,y,375-x,141,8,oak,4-j)
    beam(x,y,380-x,y,7,oak,4-j)
  end
  for _,x in ipairs({131,238}) do
    beam(x,43,x,141,13,oak,3)
    for y=56,141,26 do beam(x-2,y,x+15,y,5,metal,3);bolt(x+3,y+1,metal) end
  end
  beam(110,47,274,44,14,oak,4)
  beam(140,85,167,59,6,oak,4);beam(216,58,241,85,6,oak,4)
  for x=128,247,8 do
    for i=0,3 do B(x+i,54-i,4,1,gold[6]) end
  end
  cord(75,35,212,31,36,ink,2);cord(191,39,302,35,36,ink,2)
  lampJar(148,87);lampJar(232,87)
  wheel(192,44,17)
  for x=154,225,13 do beam(x,117,x,141,4,oak,3) end
  beam(150,124,233,113,6,oak,4)
  finish(s)
  s=begin('Mine | rails in sand',392,4,110,142)
  for j=2,139,13 do beam(10,j,98,j+rnd(-2,2),8,oak,3) end
  for _,x in ipairs({22,80}) do
    beam(x,0,x,141,7,metal,4)
    for y=6,138,13 do bolt(x+2,y,rust) end
  end
  finish(s)
  s=begin('Herdsman | smithy',508,4,214,112)
  wreck({0,97,9,79,17,80,29,51,43,48,47,29,67,21,81,40,95,30,107,16,126,14,145,40,156,53,190,64,206,87,213,103},false)
  panelTin(28,57,61,45,rust);panelTin(127,57,48,43,teal)
  for x=50,146,49 do beam(x,24,x,111,11,oak,3) end
  beam(32,47,183,41,9,oak,4)
  for x=40,180,20 do bolt(x,48,metal) end
  for x=36,181,66 do
    cord(x,52,x+40,54,11,ink,2)
    for j=x+8,x+30,12 do
      B(j,63,2,13,metal[3]);B(j-3,76,8,5,metal[2]);B(j-2,76,6,2,metal[6])
    end
  end
  wheel(68,75,15);wheel(147,64,11);lampJar(41,68)
  rubblePile(0,110,64,3);rubblePile(147,110,66,3)
  finish(s)
  s=begin('Flue | banded copper',728,4,51,137)
  for i=0,29 do
    local p=F(6-math.abs(i-10)*.24)
    B(10+i,17,1,116,rust[p])
    for j=0,5 do B(10+i,rnd(19,128),1,4,rust[math.max(1,p-1)]) end
  end
  for j=14,134,30 do beam(6,j,43,j,8,metal,3);bolt(14,j+3,metal);bolt(33,j+3,metal) end
  beam(2,5,47,5,9,rust,4)
  finish(s)
  s=begin('Privy | patched door',785,4,74,105)
  for i=0,7 do beam(6+i*8,22,6+i*8,104,7,oak,rnd(3,4)) end
  beam(9,92,59,54,5,oak,4);beam(1,25,37,4,7,oak,4);beam(36,4,72,25,7,oak,4)
  polygon({10,31,36,11,64,31},oak[3])
  beam(7,28,67,28,5,metal,3)
  disc(38,46,10,10,ink);disc(44,42,8,8,oak[4]);bolt(55,68,metal);B(53,69,3,9,metal[5])
  beam(6,97,69,97,5,metal,3)
  finish(s)
  s=begin('Privy | timber siding',866,4,71,85)
  for j=0,6 do beam(j*10,0,j*10,84,9,oak,3) end
  beam(1,36,69,36,5,oak,4);beam(0,38,67,78,5,oak,4)
  finish(s)
  s=begin('Chess | picnic tabletop',4,152,88,49)
  for j=0,3 do beam(0,12*j,87,12*j,11,oak,4) end
  B(21,1,46,46,ink);B(22,2,44,44,plaster[6])
  for i=0,7 do for j=0,7 do B(24+i*5,4+5*j,5,5,(i+j)%2==0 and plaster[8] or rubble[3]) end end
  for _,v in ipairs({{1,1},{4,3},{5,0},{7,2},{2,5},{0,6},{4,7},{6,6}}) do
    local x=25+v[1]*5;local y=4+v[2]*5;B(x,y+1,4,4,ink);B(x,y,3,3,v[2]>4 and pale[9] or indigo[4])
  end
  finish(s)
  s=begin('Old rails and nailheads',98,152,162,12)
  beam(0,0,161,0,11,oak,3)
  for x=5,162,31 do bolt(x,5,metal) end
  finish(s)
  s=begin('Animal pen',98,170,154,45)
  for _,x in ipairs({2,74,146}) do beam(x,0,x,44,6,oak,4) end
  for _,y in ipairs({5,26}) do
    beam(0,y,153,y+2,6,oak,4)
    for _,x in ipairs({5,77,149}) do bolt(x,y+2,metal) end
  end
  finish(s)
end

-- Canvas panels. The floor, props and fire sit on separate planes in Unreal.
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
for i=0,3 do
  local p=({cloth,teal,gold,indigo})[i+1]
  local s=begin(({'Saffron','Pine','Ochre','Indigo'})[i+1]..' | hide and canvas',4+250*i,238,244,90)
  for x=0,243 do
    local top=F(11+7*math.sin(.043*x)+2*math.cos(.25*x))
    for y=top,89 do
      local t=(x+F(1.4*math.sin(.079*y+x*.29)))%23
      local k=t<2 and 2 or t<7 and 4 or t<11 and 5 or 3
      local c=(x<46 or x>178) and p or plaster
      P(x,y,c[y<top+10 and k-1 or k])
      tint(x,y,.87+.053*math.sin(y*.45+x)+.055*rnd(-1,1),0)
      if y>77 then tint(x,y,.67,0) end
    end
  end
  for _,x in ipairs({6,122,235}) do beam(x,1,x,89,7,oak,3) end
  quilt(24,33,35,21,p,4);quilt(161,57,19,26,metal,4)
  cord(6,10,124,6,16,ink,2);cord(124,7,240,7,19,ink,2)
  for j=0,2 do
    local x=31+i*4+j*65
    for t=0,23 do
      local u=F(x+t*.27+2*math.sin(t*.31));local v=F(51+j*2+t)
      B(u,v,2,1,ink);if t%4==1 then L(u-1,v,u+3,v-1,pale[7]) end
    end
  end
  skin(i%2==0 and 77 or 173,47,i%2==0 and rust or plaster)
  if i~=1 then boar(i%2==0 and 174 or 73,38) end
  lampJar(109,36);lampJar(219,31)
  finish(s)
  s=begin('Sewn rug '..i,4+250*i,334,240,190)
  B(0,0,w,h,rubble[3])
  for k=0,1500 do
    local x,y=rnd(0,239),rnd(0,189)
    B(x,y,rnd(1,5),1,rubble[rnd(2,5)])
  end
  for x=0,239 do for y=0,189 do
    local a,b=math.abs(x-120),math.abs(y-95)
    local u=math.max(a-12,b+1)
    if u<83 then
      local k=(u>80 or u==75 or u==68 or u==66) and 7 or u>=64 and 3 or 4
      if u>68 and (x+y)%10<2 then k=6 end
      if u<65 and (math.abs(a-34)+b)%33<3 then k=6 end
      if u<58 and (a+math.abs(b-21))%39<2 then k=3 end
      P(x,y,k>5 and plaster[k] or p[k]);tint(x,y,.89+rnd(-1,1)*.046,0)
    end
  end end
  for x=25,216,4 do B(x,8,rnd(1,3),7,p[6]);B(x,178,1,7,p[6]) end
  skin(i%2==0 and 51 or 182,113,plaster)
  finish(s)
end
for i=0,2 do
  local s=begin('Interior | stone and salvage '..i,4+245*i,536,236,106)
  wreck({0,30,13,14,33,16,37,9,59,13,82,16,88,27,106,37,120,22,135,20,149,12,165,17,186,28,214,25,225,34,235,38},i==1)
  for _,x in ipairs({14,111,211}) do beam(x,19,x,105,7,oak,3) end
  beam(8,37,225,34,7,oak,4)
  for _,x in ipairs({34,145}) do
    B(x,48,48,46,ink);B(x+3,51,42,39,rust[3])
    for j=1,3 do
      for k=0,4 do
        local X=x+4+8*k;local Y=44+j*13
        local p=i==2 and teal or i==1 and metal or gold
        B(X,Y,6,rnd(4,7),p[rnd(3,5)]);B(X+1,Y-2,3,3,p[5]);B(X+1,Y,1,3,p[7])
      end
      beam(x-3,51+j*13,x+51,51+j*13,4,oak,4)
    end
  end
  if i==1 then wheel(94,54,17);wheel(129,84,12);panelTin(185,53,22,44,teal)
  elseif i==2 then tube(71,52,153,52,8);tap(83,62);tap(124,63)
  else skin(97,75,plaster);quilt(146,53,14,19,cloth,4) end
  lampJar(24,54);lampJar(204,52)
  finish(s)
end
do
  local s=begin('Holding yard | worn straw',746,536,240,208)
  B(0,0,w,h,rubble[4])
  for i=0,3700 do
    local x,y=rnd(w),rnd(h)
    L(x,y,x+rnd(-4,4),y+rnd(-3,3),plaster[rnd(3,6)])
  end
  for y=0,207 do for x=0,239 do
    if math.min(y,x,239-x,207-y)<rnd(1,9) then P(x,y,0) end
  end end
  finish(s)
  s=begin('Shelter | roof seam',4,652,208,138)
  for i=0,7 do panelTin(2+25*i,rnd(1,7),26,rnd(115,130),({rust,teal,metal})[i%3+1]) end
  quilt(52,67,54,33,cloth,4);quilt(84,91,22,14,rust,4);beam(1,8,206,5,6,oak,4)
  stoneBit(19,32,18,9,5);stoneBit(167,102,14,11,4)
  finish(s)
  s=begin('Walnut desk | ledger and quill',220,652,106,49)
  B(0,0,w,h,ink)
  for i=0,3 do beam(0,12*i,106,12*i,11,oak,3) end
  B(30,8,40,30,oak[1]); B(33,9,35,27,plaster[9]);B(50,9,2,27,plaster[6])
  for y=14,35,4 do B(35,y,12,1,oak[5]);B(54,y,10,1,oak[4]) end
  disc(81,19,5,5,ink);L(81,19,92,4,pale[8],2)
  finish(s)
  s=begin('Curtain | torn indigo',336,652,99,63)
  for x=3,95 do
    local k=x%11<3 and 4 or x%11<6 and 5 or 3
    B(x,0,1,50+rnd(1,7),indigo[k]);B(x,45,1,3,plaster[6]);B(x,49,1,1,gold[6])
  end
  quilt(15,16,17,19,teal,4);quilt(69,30,14,18,plaster,4)
  finish(s)
  s=begin('Worn bedding',446,652,72,119)
  B(0,0,w,h,ink);B(2,2,68,115,plaster[5]);B(6,5,60,25,plaster[7]);B(5,33,62,80,cloth[3])
  for x=8,63,9 do B(x,34,2,77,cloth[4]) end
  for y=40,48,4 do B(5,y,63,2,gold[7]) end
  quilt(28,68,19,21,cloth,5);finish(s)
  s=begin('Iron rim and embers',526,652,65,64)
  disc(32,32,27,27,ink)
  for j=0,10 do local t=math.pi*2*j/11;stoneBit(26+24*math.cos(t),35+24*math.sin(t),12,7,4) end
  for j=0,20 do B(rnd(19,42),rnd(22,43),4,2,fire[rnd(2,5)]) end
  finish(s)
end

art:saveAs(dir..'/CampLife.aseprite')
atlas:saveAs(dir..'/T_RC2_CampLife.png')
print('Camp atlas',#art.layers,'islands')
