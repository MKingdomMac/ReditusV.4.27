-- Aseprite batch script. One source layer per UV island. All coordinates in texels.
local dir=app.params.dir
local size=512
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
local function lamp(x,y)
  B(x-6,y-5,13,22,oak[2]);B(x-5,y-3,11,18,ink)
  B(x-4,y,9,12,fire[5]);B(x-3,y+2,7,9,fire[7]);B(x-2,y+4,4,5,fire[9])
  for _,v in ipairs({y-2,y+12}) do B(x-5,v,11,2,oak[4]);B(x-4,v,6,1,oak[7]) end
  B(x-2,y-7,5,4,oak[1]);P(x,y-6,fire[5]);B(x,y+14,2,4,oak[3])
end
-- Texture-space lighting. Hard pixel bands kept at sprite scale, including
-- the shadows of the chimney feet, overhanging sail and window ledges.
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
local function facade(shop)
  local l=begin(shop and 'Scrapyard | old pump works' or 'Widow | surviving west arch',shop and 244 or 4,4,224,108)
  if not shop then
    wreck({0,67,5,65,9,33,18,32,20,20,33,16,37,10,46,9,51,18,65,21,71,37,91,42,117,43,152,49,164,58,173,59,175,79,195,84,208,93,223,94},false)
    splinter(30,20,28,11);splinter(47,17,48,9);splinter(68,36,76,21)
    -- Window with no sash, windblown fabric and the remains of an iron lattice.
    disc(41,52,23,23,rubble[2]);B(18,52,47,34,rubble[2])
    disc(41,52,20,20,rubble[6]);B(21,52,41,33,rubble[6])
    for i=0,9 do
      local t=i*.35
      L(41+17*math.cos(t),52-17*math.sin(t),41+23*math.cos(t),52-23*math.sin(t),rubble[3])
    end
    disc(41,52,17,17,ink);B(24,52,35,32,ink)
    for x=26,56 do
      local t=52-F(math.sqrt(16^2-(x-41)^2))
      B(x,t,1,81-t,oak[x<46 and 2 or 3])
      B(x,62,1,15,fire[x<37 and 4 or 6])
      if x%6==0 then B(x,63,1,14,fire[3]) end
    end
    for _,x in ipairs({31,40,50}) do beam(x,38,x-1,80,2,metal,2) end
    beam(23,55,59,53,2,metal,2)
    beam(16,59,57,43,6,oak,3);beam(23,42,46,49,4,rubble,4)
    beam(13,74,62,65,5,oak,4);bolt(18,76,metal);bolt(56,69,metal)
    beam(19,82,65,80,4,rubble,4)
    crack({13,42,15,52,10,58,14,67});crack({55,23,52,29,56,32,63,33,66,39})
    -- Ends of surviving rooms now separated by dissimilar scavenged sheets.
    panelTin(64,55,21,49,rust)
    beam(61,55,84,77,4,oak,3)
    B(136,59,32,44,oak[2])
    for i=0,3 do beam(137+7*i,63,140+i*7,104,6,oak,rnd(2,4)) end
    beam(139,85,172,76,5,rubble,4)
    beam(135,65,167,72,4,oak,4)
    cord(72,48,172,63,9,ink,2)
    gate(false)
    lampJar(78,68)
    for _,v in ipairs({{0,106,64,4},{141,107,85,3},{172,96,50,3}}) do rubblePile(table.unpack(v)) end
    for i=0,7 do B(151+i,88-rnd(1,6),2,8,rust[rnd(2,6)]) end
    -- An old pot with the one flowering sprig she has kept alive.
    for i=0,3 do
      local x=143+i*4;L(x,87,149,96,leaf[4]);B(x,87+i%2,3,2,leaf[6])
      if i~=1 then disc(x,86+i%2,2,2,red[5]);P(x-1,85,fire[8]) end
    end
    B(142,94,16,10,oak[2]);beam(141,92,158,92,3,rust,5);B(144,96,8,6,rust[4])
  else
    wreck({0,96,20,85,31,84,34,68,58,55,76,47,98,43,142,42,150,27,159,28,165,8,179,11,182,20,200,21,202,35,209,42,211,77,223,89},true)
    splinter(156,32,151,18);splinter(177,17,174,9);splinter(201,42,213,30)
    crack({188,27,183,31,192,38,191,49,199,57})
    panelTin(42,57,44,41,teal)
    B(48,61,31,22,ink);B(50,63,27,18,teal[3])
    for j=0,2 do for i=0,3 do
      local x,y=51+i*6,64+j*5
      if i+j~=1 then B(x,y,5,4,teal[5+i%2]);B(x,y,2,2,teal[8]) end
    end end
    beam(37,80,81,68,5,oak,3)
    -- Vented pump panel behind the bench. Remnants of a stencilled caution stripe.
    panelTin(142,42,52,54,metal);B(145,48,46,41,ink)
    for j=50,85,4 do beam(147,j,188,j,3,metal,3) end
    wheel(174,65,14)
    for i=0,6 do B(148,54+i*4,7,3,ink);B(149,54+i*4,5,2,i%3==0 and fire[6] or teal[6]) end
    for i=0,46 do for j=0,5 do
      if rnd(1,8)>1 then P(144+i,40+j+F(i*.025),((i+j)%10<5) and rust[7] or metal[2]) end
    end end
    for _,x in ipairs({197,202}) do
      beam(x,34,x-2,92,4,rust,3)
      for j=39,78,19 do beam(x-3,j,x+4,j,3,metal,3) end
    end
    cord(123,45,203,30,12,ink,2);cord(126,48,204,32,13,metal[2],2)
    gate(true);lampJar(85,65)
    rubblePile(0,107,80,3);rubblePile(179,107,48,4)
  end
  for y=0,h-1 do for x=0,w-1 do
    local k=1
    if y<59 and y>38 and x>52 and x<172 then k=.83 end
    if y>57 and y<70 and x>65 and x<161 then k=.79 end
    if y>97 then k=k*.8 end
    tint(x,y,k+.036*F(math.cos(x*.19+y*.065)+math.sin(y*.11)),0)
  end end
  finish(l)
end
facade(false);facade(true)
local function remnant(shop)
  local l=begin(shop and 'Pump works | torn service shaft' or 'Widow | old gable',shop and 244 or 4,116,224,108)
  if shop then
    wreck({0,90,18,52,37,49,56,54,60,65,85,78,99,86,128,70,144,47,152,46,159,31,171,33,180,15,190,15,196,25,200,39,217,41,223,69},true)
    beam(172,40,168,90,8,rust,3);panelTin(176,48,35,45,metal)
    -- Bent flue with a dislocated cap and a broken elbow.
    for i=0,13 do
      L(144+i,60,142+i,17,metal[({2,3,4,6,5,5,4,4,4,3,3,3,2,1})[i+1]])
    end
    for y=17,50,14 do beam(140,y,158,y+1,4,rust,4);bolt(146,y+1,metal) end
    beam(140,15,155,8,7,metal,4);B(149,7,9,2,ink)
    splinter(195,27,192,15);splinter(206,43,213,22)
    cord(80,75,155,37,22,ink,2)
    beam(21,60,42,79,6,oak,2);crack({187,21,182,30,189,32,186,42})
  else
    wreck({0,53,4,49,13,25,24,24,28,10,38,12,44,25,58,24,59,37,71,39,87,62,103,65,133,75,161,87,187,63,196,56,204,57,209,75,223,91},false)
    beam(40,64,88,36,5,oak,3);beam(37,59,66,22,4,oak,3)
    splinter(16,31,22,14);splinter(36,16,40,8)
    B(18,29,15,28,ink);B(21,31,10,25,oak[2])
    for i=0,2 do beam(18,32+6*i,33,36+6*i,2,oak,4) end
    crack({45,28,40,34,44,38,39,49,41,57});crack({191,63,194,70,186,76})
  end
  for y=0,h-1 do for x=0,w-1 do tint(x,y,.86,0) end end
  finish(l)
  l=begin(shop and 'Exposed flank' or 'Fallen flank',shop and 404 or 300,228,100,118)
  if shop then
    wreck({0,59,16,43,19,50,31,53,37,67,59,74,77,52,79,46,97,41,99,47},true)
    panelTin(19,76,59,38,metal)
    beam(18,103,72,69,5,rust,3)
  else
    wreck({0,91,14,77,25,80,39,90,49,97,70,66,77,65,80,55,94,55,99,79},false)
    beam(31,98,84,66,5,oak,3)
  end
  rubblePile(0,116,100,3)
  for y=0,h-1 do for x=0,w-1 do tint(x,y,.76,0) end end
  finish(l)
end
remnant(false);remnant(true)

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
local function roof(shop)
  local l=begin(shop and 'Workshop | patched tin and cable' or 'Widow | old wagon cover',shop and 152 or 4,228,142,118)
  if not shop then
    for y=0,108 do
      local start=4+F(math.sin(.17*y)*2)
      for x=start,129+F(5*math.sin(y*.093)) do
        local u=x+F(math.sin(y*.045+x*.057)*2)
        local p=u<22 and plaster or u>98 and u<120 and rust or cloth
        local v=u%27
        local k=v==0 and 2 or v<4 and 5 or v>22 and 3 or 4
        if y>85 and x<43 or y<35 and x>94 then k=k-1 end
        if u==24 or u==27 or u==92 then k=7 end
        P(x,y,p[k])
        local q=math.cos(u*.34+y*.074)+.35*math.sin(u*.49)+.42*math.cos(x*.86+y*.4)
        tint(x,y,1+.075*F(q*2)+rnd(-1,1)*.031,0)
      end
    end
    for i=1,160 do
      local x,y=rnd(10,123),rnd(1,105);tint(x,y,1.28,0);tint(x+1,y,1.17,0)
    end
    quilt(77,69,24,27,rust,4);quilt(93,83,18,18,plaster,4);quilt(37,20,29,36,cloth,5);quilt(50,22,12,14,cloth,3)
    for _,q in ipairs({{23,52,32},{109,25,22},{68,56,36}}) do
      local x,y,n=table.unpack(q)
      for j=0,n do
        local i=x+F(2*math.sin(j*.22)+j*.17)
        B(i,y+j,2,1,cloth[1]);P(i+2,y+j,cloth[5])
        if j%4==1 then L(i-2,y+j,i+3,y+j-1,plaster[7]) end
      end
    end
    for i=0,137 do
      local b=F(94+9*math.sin(i*.03)+3*math.sin(i*.12))
      if i>111 then b=b-F((i-111)*1.45) end
      for j=b+2,117 do P(i,j,0) end
      if i>3 and i<131 then
        B(i,b-1,1,3,cloth[2]);if i%5<3 then P(i,b-1,plaster[7]) end
        if i%4==0 then B(i,b+1,1,rnd(2,8),cloth[3]) end
      end
    end
    -- Split on the unsupported corner, held down with stones.
    polygon({121,15,123,33,132,52,133,16},0)
    beam(3,108,0,12,4,oak,3);beam(123,63,136,3,4,oak,3)
    L(5,7,31,105,ink,2);L(5,7,31,105,plaster[6])
    L(130,6,105,97,ink,2);L(130,6,105,97,plaster[6])
    stoneBit(9,26,16,9,5);stoneBit(10,36,13,8,4);stoneBit(116,54,11,8,4)
    stoneBit(14,87,13,7,4)
  else
    beam(0,31,136,20,8,oak,3);beam(4,84,139,96,8,oak,4)
    beam(3,89,47,3,7,oak,3)
    for _,q in ipairs({{5,6,29,68,metal,7},{27,13,35,86,rust,1},{55,4,34,95,teal,2},{82,9,31,100,metal,-5},{110,2,29,93,rust,-4}}) do
      local x,y,a,b,p,skew=table.unpack(q)
      for i=0,a-1 do
        local d=F(2*math.sin(i*.165))
        for j=0,b+d do
          local k=({2,3,6,5,4,4,3,3})[i%8+1]
          if i>a-3 then k=2 end
          if j>=b+d-3 then k=(j==b+d) and 1 or 4 end
          local u=x+i+F(skew*j/b)
          P(u,y+j,p[k])
          if j<b*.17 or i<3 then tint(u,y+j,.69,0) end
          if rnd(1,28)==1 then B(u,y+j-2,1,3,rust[rnd(3,6)]) end
        end
      end
      for j=6,b-5,38 do bolt(x+5+F(skew*j/b),y+j,metal);bolt(x+a-6+F(skew*j/b),y+j,metal) end
    end
    for i=0,5 do
      local x=19+i*16
      local y=rnd(9,47)
      B(x,y,2,9,ink);B(x+1,y+5,2,7,ink);P(x+2,y+12,metal[6])
    end
    panelTin(40,62,27,22,metal)
    beam(17,60,45,42,5,oak,3)
    cord(15,9,134,30,43,ink,2);cord(18,10,139,30,48,rust[3],2)
    stoneBit(85,24,16,10,4);stoneBit(102,21,10,8,5)
  end
  finish(l)
end
roof(false);roof(true)
local function drape(shop)
  local l=begin(shop and 'Pump house | salvaged shade cloth' or 'Widow | torn kilim',shop and 51 or 4,350,44,58)
  local p=shop and teal or cloth
  -- Sloping salvaged rail. The bottom edge lifts away from the firelight.
  beam(0,3,43,0,3,oak,3)
  for x=2,41 do
    local i=x-2
    local top=F(5-3*i/40)
    local low=F(50+math.cos(x*.43)*2)-rnd(0,2)
    if not shop and i<9 then low=low-F((9-i)^1.58) end
    if shop and i>29 then low=low-F((i-29)^1.44) end
    for j=0,low do
      local k=F((x+2*math.sin(j*.066+x*.14)))
      local d=k%11
      local b=d<2 and 2 or d<4 and 3 or d<7 and 5 or 4
      local c=p[b]
      if i==1 or i==3 or i==36 or i==38 or j==6 or j==9 or j==42 or j==45 then c=plaster[b+2] end
      if (j<5) then c=p[b-1] end
      if j>9 and j<42 and i>3 and i<36 then
        local v=math.abs(i-20)+F(math.abs(j-25)*.94)
        if not shop then
          if v==14 or v==10 or v<4 then c=plaster[b+2] elseif v<13 then c=cloth[b-1] end
          if i%6<2 and (j==12 or j==39) then c=plaster[b+2] end
        else
          if j>22 and j<29 and (i+j)%10<6 then c=plaster[b+1] end
          if (i+j)%11<2 and j>14 and j<=17 then c=teal[b+2] end
        end
      end
      P(x,top+j,c)
    end
    B(x,top+low,1,2,p[2])
    if i%3==0 and low>40 then B(x,top+low+1,1,rnd(1,4),plaster[6]) end
  end
  for i=3,41,7 do L(i,4-F(i/12),i+1,8-F(i/12),plaster[7]) end
  if shop then quilt(5,32,14,13,rust,4);quilt(25,7,11,11,metal,5)
  else quilt(28,34,10,9,rust,5);quilt(4,12,8,10,cloth,3) end
  finish(l)
end
drape(false);drape(true)

do
  local s=begin('Laundry | ribbons',94,350,92,72)
  beam(3,7,8,71,5,oak,4);beam(84,0,81,71,5,oak,4)
  for x=6,86 do
    local y=F(11+10*math.sin((x-6)*.039)-x*.07)
    B(x,y,1,2,ink)
  end
  for _,a in ipairs({{12,17,24,cloth},{31,20,29,plaster},{53,14,17,teal},{69,12,32,cloth}}) do
    local x,n,t,p=table.unpack(a)
    for i=0,n-1 do
      local d=F(11+10*math.sin((x+i-6)*.039)-(x+i)*.07);local k=p==plaster and 6 or 4
      B(x+i,d,1,t+2,p[2]);B(x+i,d+1,1,t-1,p[k+(i%7==1 and 1 or i%7==0 and -1 or 0)])
      B(x+i,d+t-4,1,2,p[k+2]);B(x+i,d+1,1,3,p[k+1])
    end
    for i=2,n-1,n-5 do B(x+i,17-x*.07-(x==12 and 5 or x==69 and 3 or 0),2,5,oak[6]) end
  end
  finish(s)
  s=begin('Workshop | hoist and chain',400,350,81,128)
  beam(3,2,8,127,9,oak,4);beam(10,39,49,5,6,oak,4);beam(0,5,76,10,9,oak,4)
  for _,y in ipairs({9,30,98,118}) do beam(1,y,14,y,5,steel,4);bolt(6,y+1,steel) end
  disc(64,16,12,12,ink);disc(64,16,10,10,oak[6]);disc(64,16,8,8,steel[3]);disc(64,16,5,5,steel[5]);bolt(64,16,steel)
  for j=0,13 do
    B(63,25+j*4,3,4,steel[1]);B(62+(j%2),25+j*4,3-(j%2),2,steel[5]);P(63,25+j*4,steel[7])
  end
  path({63,81,63,86,59,90,59,94,63,97,68,96,70,91},ink,4)
  path({64,81,64,86,60,90,60,94,64,98,68,97,71,92},steel[6],2)
  finish(s)
end
do
  local s=begin('Workshop | coil bobbins',252,350,60,36)
  for _,x in ipairs({14,45}) do
    disc(x,31,14,4,ink);disc(x,30,13,4,oak[4]);B(x-11,5,23,25,ink)
    for y=5,27,4 do
      beam(x-10,y,x+10,y,3,oak,4);B(x-5,y,5,1,oak[7]);B(x+6,y,4,2,oak[3])
    end
    disc(x,6,14,6,ink);disc(x,5,13,5,steel[5]);disc(x,4,11,4,steel[3]);disc(x,4,4,2,ink)
    bolt(x-7,5,steel);bolt(x+6,2,steel)
  end
  finish(s)
  s=begin('Workshop | workbench',186,350,62,32)
  for _,x in ipairs({3,53}) do beam(x,12,x,31,6,oak,4);bolt(x+1,23,steel) end
  beam(0,14,61,14,7,oak,5);bolt(6,17,steel);bolt(55,17,steel)
  for x=37,57,7 do B(x,5,6,9,ink);B(x+1,7,4,6,steel[5]);B(x+1,8,4,2,oak[7]);B(x+2,3,2,5,steel[3]) end
  finish(s)
  s=begin('Widow | cask',320,350,26,29)
  disc(13,15,12,13,oak[2]);B(3,4,21,22,oak[3])
  for x=4,19,4 do beam(x,4,x,26,4,oak,x==8 and 5 or 4) end
  for y=7,25,14 do beam(1,y,24,y,4,steel,3);bolt(7,y+1,steel) end
  disc(13,4,11,4,oak[2]);disc(13,4,9,3,oak[6]);B(6,4,15,1,oak[4])
  finish(s)
  s=begin('Workshop | bench hardwood',186,386,62,24)
  B(0,0,w,h,oak[2]);for i=0,21,8 do beam(0,i,61,i,7,oak,4) end
  finish(s)
end
do
  local s=begin('Mended clay jar and reeds',354,350,37,36)
  disc(18,26,11,9,rust[2]);disc(18,25,10,9,rust[4]);disc(15,23,5,7,rust[5])
  B(9,19,2,7,rust[7]);beam(9,16,27,16,4,rust,4)
  L(10,24,26,26,plaster[7]);L(11,26,26,24,plaster[6])
  for i=0,7 do
    local x=rnd(3,32);local y=rnd(2,14);L(x,y,18,16,leaf[4],2);B(x-1,y,4,3,leaf[5]);B(x,y,2,1,leaf[7])
    if i<3 then disc(x,y,2,2,red[5]);P(x,y-1,fire[7]) end
  end
  finish(s)
  s=begin('Broken wall spill',4,426,124,35)
  beam(4,31,50,14,5,oak,3);beam(12,30,32,9,4,oak,4)
  rubblePile(8,27,80,3);rubblePile(36,32,88,3)
  for _,t in ipairs({{1,33,7,4,4},{27,31,12,6,4},{88,34,6,5,3}}) do stoneBit(table.unpack(t)) end
  finish(s)
  s=begin('Dismantled parts',134,426,92,43)
  beam(0,37,54,9,5,rust,4);panelTin(36,18,44,22,metal)
  wheel(26,24,16);wheel(62,27,10)
  rubblePile(7,42,82,2)
  finish(s)
  s=begin('Tarp poles',232,426,160,11)
  beam(0,2,159,3,6,oak,3)
  for _,x in ipairs({6,9,13,33,76,78,137,140,154}) do L(x,1,x+2,9,plaster[6],2) end
  finish(s)
  s=begin('Stones and foot-worn yard',232,442,84,61)
  B(0,0,w,h,rubble[3])
  for i=1,170 do B(rnd(0,82),rnd(0,59),rnd(1,4),rnd(1,2),rubble[rnd(2,4)]) end
  for x=0,w-1 do for y=0,h-1 do
    if x<10 or x>w-10 or y<10 or y>h-10 then tint(x,y,.75,0) end
  end end
  finish(s)
  s=begin('Loose doorstones',324,442,50,27)
  for i=0,3 do
    local k=rnd(4,6);B(i*12,1,13,24,rubble[2]);B(i*12+1,2,11,20,rubble[k])
    B(i*12+1,3,1,17,rubble[k+1]);B(i*12+2,21,8,1,rubble[k+1])
    for j=0,8 do B(i*12+rnd(0,9),rnd(3,19),2,1,rubble[k-1]) end
  end
  finish(s)
  for i=0,1 do
    s=begin(i==0 and 'Frayed sail' or 'Gate wire',4,474+i*17,180,15)
    if i==0 then
      for x=0,179 do
        local t=F(6+math.sin(x*.052)*3+math.sin(x*.31))+rnd(0,2)
        local p=x<39 and plaster or x<119 and cloth or rust
        B(x,0,1,t,p[3+F(x%9/6)]);P(x,t-2,p[6]);P(x,t,ink)
        if x%5==1 then B(x,t,1,rnd(2,6),p[3]) end
      end
    else
      cord(0,0,179,3,8,ink,2);cord(0,1,179,0,12,metal[2])
      for x=8,174,28 do local t=x/179;B(x,t*3+8*4*t*(1-t)-1,2,5,rust[6]) end
    end
    finish(s)
  end
end

art:saveAs(dir..'/WestRuins.aseprite')
atlas:saveAs(dir..'/T_RC2_WestRuins.png')
print('West atlas',#art.layers,'islands')
