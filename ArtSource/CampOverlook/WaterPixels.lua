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
do
  local s=begin('Intake | kitchen and draw point',4,4,210,108)
  wreck({0,80,6,70,9,40,17,37,21,20,35,23,39,28,50,22,61,40,66,50,85,42,119,46,133,42,144,38,166,30,176,24,193,27,201,50,209,61},false)
  splinter(21,33,15,21);splinter(47,28,49,16);splinter(191,34,198,17)
  crack({26,26,31,31,29,37,22,43,23,50})
  -- Old bricked-in intake arch with a cooking recess and patched shutters.
  disc(46,63,23,24,rubble[2]);B(23,63,47,24,rubble[2])
  disc(46,63,21,22,rubble[6]);B(25,63,43,24,rubble[6])
  for i=0,12 do
    local t=math.pi*i/12
    L(46+17*math.cos(t),63-17*math.sin(t),46+23*math.cos(t),63-24*math.sin(t),rubble[3])
  end
  disc(46,63,17,18,ink);B(29,62,35,24,ink)
  for x=31,61 do
    local y=63-F(math.sqrt(16*16-(46-x)^2))
    B(x,y,1,82-y,oak[2]);B(x,60,1,17,fire[x>54 and 4 or x>35 and 6 or 5])
    B(x,65,1,8,fire[7]);B(x,74,1,3,fire[4])
  end
  for i=0,2 do beam(31,50+i*3,61,50+i*3,3,teal,3) end
  for x=34,58,8 do beam(x,58,x,79,2,oak,2) end
  beam(27,65,62,65,2,oak,2);beam(19,82,72,81,6,oak,4)
  panelTin(18,55,10,26,teal);panelTin(64,57,10,25,teal);beam(19,66,27,71,3,oak,4)
  for _,x in ipairs({37,51}) do
    B(x,75,7,7,ink);B(x+1,76,5,5,x==37 and rust[5] or indigo[6])
    B(x+1,76,4,1,plaster[8]);B(x+6,77,3,3,metal[5]);P(x+7,78,ink)
  end
  B(84,54,43,55,ink);B(89,59,32,48,oak[2]);B(90,89,29,16,oak[4])
  B(91,79,9,12,fire[4]);B(92,82,6,6,fire[7]);B(88,91,31,3,oak[1])
  for y=96,107,3 do B(88,y,32,1,oak[3]) end
  beam(84,52,82,107,5,oak,3);beam(122,52,123,107,5,oak,4)
  beam(78,54,132,53,5,oak,4)
  lampJar(77,67)
  -- Reused pump body, oxidised downspout, collection taps and mineral streaks.
  panelTin(132,52,64,48,teal);B(137,61,53,28,metal[2])
  for y=63,85,4 do beam(138,y,188,y,3,metal,3) end
  for j=0,14 do
    local x=rnd(139,190);B(x,77,1,rnd(5,21),teal[rnd(4,6)])
  end
  tube(157,49,203,49,7);tube(157,50,157,66,6);tube(135,67,186,67,6)
  for x=140,184,19 do beam(x,65,x,75,4,metal,3);bolt(x+1,68,metal) end
  for _,x in ipairs({141,161,180}) do tap(x,76) end
  tube(191,42,191,98,7)
  for j=51,98,18 do beam(189,j,201,j,4,metal,3);bolt(195,j+1,metal) end
  beam(134,95,190,94,4,oak,3)
  cord(65,47,193,39,12,ink,2);cord(67,49,194,40,13,rust[3])
  rubblePile(0,106,58,3);rubblePile(43,106,29,2);rubblePile(173,107,38,2)
  for x=0,w-1 do for y=0,h-1 do
    local k=(y>95 and .77 or y>55 and y<68 and x>79 and .76 or y>40 and y<54 and .89 or 1)
    tint(x,y,k+.03*F(math.sin(y*.3-x*.04)+math.sin(x*.16)),0)
  end end
  finish(s)
  s=begin('Seepage | side walls',222,4,130,108)
  wreck({0,43,9,53,23,58,41,64,60,55,72,42,83,30,98,25,109,34,120,52,129,44},true)
  panelTin(22,65,61,35,metal);beam(17,72,96,89,7,oak,3);beam(15,94,56,69,6,oak,4)
  tube(102,31,108,96,8);beam(101,62,114,62,5,metal,3)
  rubblePile(0,107,119,3)
  for x=0,w-1 do for y=0,h-1 do tint(x,y,.77,0) end end
  finish(s)
  s=begin('Old pump station | gable',358,4,150,108)
  wreck({0,52,16,64,33,61,44,45,61,44,70,27,82,18,87,9,105,8,115,19,130,22,133,38,149,44},false)
  splinter(92,17,90,10);splinter(124,26,132,14);crack({107,18,110,28,125,36,126,50})
  panelTin(77,27,51,56,teal);wheel(104,42,14)
  beam(46,67,88,42,5,oak,3)
  tube(59,48,59,86,6)
  for x=0,w-1 do for y=0,h-1 do tint(x,y,.86,0) end end
  finish(s)
end

do
  -- Salvaged sheet tin with a sun-faded golden wagon tarp tied over the gaps
  local s=begin('Catchment | tin and patched sail',4,116,202,132)
  beam(0,34,200,36,8,oak,3);beam(6,101,199,109,9,oak,3)
  for i=0,6 do
    local x=i*28+3
    panelTin(x,4+rnd(0,6),28,107+rnd(-6,6),({rust,metal,teal,metal,teal,rust,metal})[i+1])
  end
  for y=7,127 do
    local a=25+F(5*math.sin(y*.047))+F(y*.05)
    local b=139+F(4*math.sin(y*.093))-F(y*.087)
    for x=a,b do
      local u=x+F(math.sin(y*.064+x*.105)*2)
      local d=u%23
      local k=d==0 and 2 or d<4 and 5 or d>17 and 3 or 4
      local p=u<52 and plaster or u>112 and teal or gold
      if x>84 and y<26 or x<67 and y>96 then k=k-1 end
      if u==54 or u==59 or u==108 then k=7 end
      if x==a or x==b then k=1 end
      if y<116+F(5*math.sin(x*.097)) then
        P(x,y,p[k])
        local q=math.cos(u*.34+y*.074)+.43*math.sin(u*.44)+.4*math.cos(x*.89+y*.4)
        tint(x,y,1+.068*F(q*2)+rnd(-1,1)*.032,0)
      end
    end
  end
  quilt(48,26,25,29,cloth,4);quilt(86,70,24,34,plaster,5);quilt(103,86,13,18,teal,4)
  for i=1,16 do L(70+i,69+2*i,74+i,66+2*i,i%2==1 and plaster[7] or gold[3]) end
  for _,x in ipairs({24,136}) do
    L(x,3,x+(x==24 and 15 or -14),119,ink,2)
    L(x,3,x+(x==24 and 15 or -14),119,plaster[6])
  end
  for j=0,7 do
    local y=13+j*13
    L(159,y,181,y+3,metal[2],4);L(159,y,181,y+3,rust[6])
  end
  stoneBit(24,26,13,8,4);stoneBit(31,33,11,8,5);stoneBit(128,21,17,9,5)
  beam(4,118,194,120,6,teal,4)
  finish(s)
  s=begin('Bucket shade | canvas',212,116,112,64)
  for x=0,111 do
    local k=x%19;local p=x>82 and plaster or teal
    for y=0,54+F(3*math.sin(x*.19)) do
      local n=k<2 and 2 or k<6 and 5 or k<15 and 4 or 3
      P(x,y,p[(y==47 or y==43) and 7 or n]);tint(x,y,1+.05*math.sin(y*.39+x*.9)+rnd(-1,1)*.032,0)
    end
  end
  quilt(66,18,18,24,metal,4);quilt(7,13,20,16,teal,3)
  finish(s)
  s=begin('Door | salvaged indigo rug',332,116,44,60)
  beam(0,3,43,1,3,oak,4)
  for x=1,41 do
    local t=F(6-x*.07);local b=F(55+math.sin(x*.34)*2)-rnd(1,3)-F(math.max(0,10-x)^1.34)
    for y=t,b do
      local i=x+F(1.3*math.sin(y*.12+x*.3));local v=i%11
      local k=v<2 and 2 or v<4 and 3 or v<7 and 5 or 4
      local c=indigo[k]
      if x==3 or x==5 or x==36 or x==39 or y==11 or y==44 then c=plaster[k+2] end
      if x>6 and x<36 then
        local r=math.abs(x-21)+math.abs(y-28)
        if r<11 then c=teal[k] end
        if r==6 or r==12 or (y+F(math.abs((x-1)%10-5)*.85))%26==15 then c=gold[k+2] end
        if r<3 then c=plaster[k+2] end
      end
      P(x,y,c)
    end
    P(x,b,ink);if x%3==1 then B(x,b+1,1,rnd(1,4),plaster[6]) end
  end
  quilt(28,36,10,12,teal,4)
  for j=3,41,6 do B(j,2,1,6,plaster[7]) end
  finish(s)
  s=begin('Flaked water emblem',384,116,38,42);enamel(19,20,16);finish(s)
  s=begin('Air vent | bent outlet',432,116,66,66)
  tube(27,24,30,66,12);tube(24,18,47,11,13)
  beam(46,10,49,26,6,metal,3);beam(24,34,45,33,5,metal,4)
  for i=0,4 do bolt(29+i*3,35,metal) end
  finish(s)
  s=begin('Rope edge and tied patches',212,188,224,28)
  for x=0,223 do
    local y=F(5*math.sin(x*.065)+2*math.sin(x*.21)+13)+rnd(-1,1)
    local p=x>144 and plaster or teal;local k=x%23<5 and 5 or x%23<17 and 4 or 3
    B(x,0,1,y+2,ink);B(x,0,1,y,p[k]);B(x,y-5,1,2,plaster[7])
    if x%4==1 then B(x,y,1,rnd(1,6),p[6]) end
  end
  finish(s)
  s=begin('Support | ties',212,222,184,12)
  beam(0,1,183,2,9,oak,3)
  for _,x in ipairs({7,10,13,21,52,53,147,149,171,174,177}) do L(x,1,x-2,11,plaster[6],2) end
  finish(s)
  s=begin('Steps',4,254,50,24)
  for i=0,4 do
    local k=rnd(4,6)
    B(i*10,1,10,23,rubble[2]);B(i*10+1,2,9,19,rubble[k]);B(i*10+1,3,1,17,rubble[k+1])
    for j=0,10 do B(i*10+rnd(0,8),rnd(3,19),2,1,rubble[k-1]) end
  end
  finish(s)
  s=begin('Rubble | old lintel',60,254,106,40)
  beam(6,33,56,11,5,oak,3)
  rubblePile(5,37,91,4);stoneBit(1,39,10,6,4);stoneBit(86,39,13,5,5)
  finish(s)
  s=begin('Water line | mottled copper',176,254,128,24)
  for j=0,23 do
    local k=({6,6,6,5,5,5,4,4,3,3,3,3,3,3,3,3,4,4,5,5,5,6,6,6})[j+1]
    B(0,j,128,1,rust[k])
  end
  for i=1,77 do B(rnd(1,127),rnd(1,22),rnd(1,7),1,rust[rnd(3,5)]) end
  for x=0,127,59 do
    B(x,0,9,24,ink);B(x+1,1,6,22,metal[4]);B(x+1,5,6,6,metal[6]);B(x+1,7,5,2,metal[7]);bolt(x+4,15,metal)
  end
  finish(s)
end

-- Twelve planks painted on the three walkable faces of the pipe crossing.
do
  local s=begin('Reclaimed boards | valve crossing',318,254,64,96)
  B(0,0,64,96,ink)
  for y=0,95,8 do
    local p=(y==32 or y==64) and rubble or oak
    local k=rnd(3,4)
    B(0,y,64,7,p[k]);B(1,y,62,1,p[k+2]);B(4,y+6,52,1,p[k-1])
    for j=0,14 do B(rnd(1,59),rnd(y+1,y+5),rnd(2,7),1,p[k+rnd(-1,1)]) end
    for _,x in ipairs({5,57}) do bolt(x,y+3,metal) end
    if rnd(1,3)==1 then L(0,y+2,rnd(6,18),y+4,oak[2]) end
  end
  for _,x in ipairs({0,61}) do
    B(x,0,3,96,metal[2]);B(x,0,1,96,metal[5])
    for j=4,94,15 do P(x+1,j,metal[7]) end
  end
  finish(s)
end
art:saveAs(dir..'/WaterHouse.aseprite')
atlas:saveAs(dir..'/T_RC2_WaterHouse.png')
print('Water atlas',#art.layers,'islands')
