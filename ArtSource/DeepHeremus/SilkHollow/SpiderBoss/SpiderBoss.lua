-- Spider Boss, a 256px pixel pass on the original Spider side-view battle frames.
-- aseprite -b --script-param source=Original --script-param root=output --script SpiderBoss.lua
local path=(app.params.root or "output").."/"
local input=(app.params.source or "Original").."/"
local pc=app.pixelColor
local min,max,abs,floor=math.min,math.max,math.abs,math.floor
local function round(x) return floor(x+.5) end
local function col(s)
 local t={}
 for a in s:gmatch('%x%x%x%x%x%x') do
  local k=tonumber(a,16); t[#t+1]=pc.rgba(k>>16,(k>>8)&255,k&255,255)
 end
 return t
end
local chitin=col('0d0b13 1e1520 30202a 452d30 5b3b35 77503e 90634a a57654 c79569 e2b980 f8d9a0 fff3c7')
local horn=col('0d0b13 211926 3a3040 5b4850 825f56 aa8163 cfa47d e7c899 ffe3b7 fff3dc')
local eye=col('0d0b13 351422 611828 9f2026 cf3023 f55329 ff9c4e ffeed0 fffff4')
local ink=chitin[1]
local src={}
for _,state in ipairs{"Idle","Walk","Hit","Attack","Dies","StingerStrike"} do
 local source=app.open(input..(state=="StingerStrike" and "" or "Spider")..state..".aseprite")
 assert(source and source.width==128 and source.height==128,state)
 local t=Image(128*#source.frames,128,ColorMode.RGB)
 for k=1,#source.frames do t:drawSprite(source,k,Point((k-1)*128,0)) end
 print("Aseprite source",state,#source.frames,#source.layers)
 source:close()
 src[state]=t
end
local function tile(s,n)
 return Image(src[s],Rectangle(128*(n-1),0,128,128))
end
-- Basic bite. Load up using the raised head poses then pitch into the contact key at 350 ms.
-- Per pose: sheet, frame, shoulder lead, lift, jaw opening.
local bite={
 {"Attack",1,0,0,0},{"Hit",2,-3,-1,0},{"Hit",3,-7,-3,0},
 {"Hit",4,-10,-5,0},{"Hit",4,-12,-6,1},{"Hit",3,-7,-1,1},
 {"Attack",1,4,3,1},{"Attack",2,16,7,0},{"Attack",2,14,8,0},
 {"Attack",2,8,6,0},{"Attack",3,3,2,0},{"Attack",1,0,0,0}
}
-- Let the jaws settle, curl the rear stinger down, suspend, then snap through.
-- Keys 13..32. The coil is held for 7 ticks while the shoulders settle.
for _,p in ipairs{
 {1,0,0},{1,0,0},{2,-1,0},{3,-2,0},{4,-3,0},
 {5,-4,0},{5,-4,-1},{5,-4,-1},{5,-4,-1},{5,-5,-2},
 {5,-5,-2},{5,-5,-2},{6,0,-1},{7,6,1},{7,5,1},
 {8,2,0},{8,0,0},{9,0,0},{9,0,0},{1,0,0}
} do bite[#bite+1]={"StingerStrike",p[1],p[2],p[3],0} end
-- Register the two red eyes in the original 128px keys.
local reg={
 Idle={{79,39},{79,39},{79,38},{79,37},{79,36},{79,37},{79,38},{79,39}},
 Walk={{79,39},{79,38},{79,37},{79,37},{79,37},{79,39},{79,39},{79,40}},
 StingerStrike={{79,39},{79,41},{81,44},{81,45},{81,47},{81,47},{81,47},{81,45},{80,41}},
 Attack={{79,39},{81,43},{79,39}},
 Hit={{79,39},{79,38},{79,35},{79,34},{79,34},{79,34},{79,35},{79,37},{79,38},{79,39}},
 Dies={{79,39},{80,41},{80,44},{81,49},{82,55},{84,65},{84,72},{86,91},{87,96}}
}
local function blank() return Image(256,256,ColorMode.RGB) end
local function stamp(im,x,y,r,c,ry)
 r=r or 0;ry=ry or r
 for v=-ry,ry do for u=-r,r do
  if u*u/(r+.28)^2+v*v/(ry+.28)^2<=1 then
   local X,Y=round(x)+u,round(y)+v
   assert(X>=0 and X<256 and Y>=0 and Y<256,"art overflow")
   im:drawPixel(X,Y,c)
  end
 end end
end
local function stroke(im,p,r,c)
 for i=3,#p,2 do
  local x,y=p[i-2],p[i-1];local dx,dy=p[i]-x,p[i+1]-y
  local N=max(1,abs(dx),abs(dy))
  for t=0,N do stamp(im,x+t*dx/N,y+t*dy/N,r,c) end
 end
end
local function paint(state,i)
 local s,n,dx,dy,jaw=state,i,0,0,0
 if state=='Attack' then s,n,dx,dy,jaw=table.unpack(bite[i]) end
 local b=tile(s,n)
 local base,etched,details,mask=blank(),blank(),blank(),blank()
 local ex,ey=table.unpack(reg[s][n])
 local cast=state=='Dies' and n>=5
 local inv={}
 local jawCut={}
 if jaw>0 then
  for x=89,119 do
   local seen=false
   for y=26,65 do
    if pc.rgbaA(b:getPixel(x,y))>0 then seen=true
    elseif seen then jawCut[x]=y*2;break end
   end
  end
 end
 local function pos(x,y)
  local a=max(0,min(1,(224-y)/104))
  local v=max(0,min(1,(x-189)/39))
  local j=(y<(jawCut[x//2] or -1)) and (-jaw*v*13) or 0
  return round(x+dx*a),round(y-8+dy*a+j)
 end
 local function id(x,y) return y*260+x end
 -- Keep the source silhouette and all eight leg contacts. Remove only the flat baked shadow.
 for p in b:pixels() do
  local x,y,c=p.x,p.y,p()
  if pc.rgbaA(c)>0 and not (y>=114 and c==0xff090502) then
   for u=0,1 do for v=0,1 do
    local X,Y=pos(2*x+u,2*y+v)
    local c1=pc.rgbaR(c)
    if c1>65 and c1>pc.rgbaG(c)*1.65 then c1=84 end
    local key=id(X,Y)
    inv[key]=c1
   end end
  end
 end
 -- Cull only tiny isolated fragments left by the shadow mask.
 local marked={}
 for k,_ in pairs(inv) do if not marked[k] then
  local group={k};marked[k]=true;local j=1
  while j<=#group do
   local z=group[j]
   for _,step in ipairs({-1,1,-260,260,-259,259,-261,261}) do
    local q=z+step
    if inv[q] and not marked[q] then marked[q]=true;group[#group+1]=q end
   end
   j=j+1
  end
  if #group<90 then for _,z in ipairs(group) do inv[z]=nil end end
 end end
 local X,Y=pos(2*ex+1,2*ey+1)
 -- A one-pixel bridge where the wind-up advances the head one pixel between rows.
 for y=3,249 do for x=4,251 do
  local k=id(x,y)
  if not inv[k] and inv[k-260] and inv[k+260] and (inv[k+1] or inv[k-1]) then inv[k]=inv[k-260] end
 end end
 local function v(k) return inv[k] or 0 end
 -- Taper sharp corners at full resolution and keep the exterior ink three pixels thick.
 for y=3,249 do for x=4,251 do
  local k=id(x,y)
  local c=inv[k]
  local l,r,t,d=v(k-1),v(k+1),v(k-260),v(k+260)
  if not c then
   if l+r+t+d>0 then base:drawPixel(x,y,ink) end
  elseif c<23 then
   if min(l,r,t,d)<1 or (l>32 and t>32 and r<23 and d<23) or (r>32 and d>32 and l<23 and t<23) then
    base:drawPixel(x,y,ink)
   else base:drawPixel(x,y,chitin[2]) end
  else
   local j=min(10,max(2,round(c*.056+.85)))
   if t<21 or l<21 then j=j+1 end
   if r<21 or d<21 then j=j-1 end
   local h=j
   local face=x>X-35 and x<X+22 and y>=Y-26 and y<Y+27
   local tip=x>X+26 and y>Y-12 and y<Y+61 and not cast
   local top=v(k-520)<24 or v(k-780)<24
   local edge=v(k-2)<24 or v(k-3)<24
   local shade=v(k+2)<24 or v(k+520)<24
   if top and c>=56 then h=h+1 end
   if edge and c>66 and not shade then h=h+1 end
   if shade and not (edge or top) then h=h-1 end
   if c<55 then h=min(4,h) end
   if c>=80 and (face or y<Y+4) and not cast then
    -- Copper stippling, registered to the head, stays put as it breathes.
    local m=(x-X+2*(y-Y))%17
    if m<=1 and ((x-X)//7+(y-Y)//5)%3==1 then h=h-1 end
   end
   local pal=chitin
   if tip then
    pal=horn
    if c>38 then h=h+1 end
    if top and c>36 then h=h+1 end
   end
   if y>205 then h=h-1 end
   base:drawPixel(x,y,chitin[max(2,min(11,j))])
   if j~=h or pal~=chitin then etched:drawPixel(x,y,pal[max(2,min(#pal,h))]) end
  end
 end end
 -- Inlaid contours follow the ridges and original markings of the three brown plates.
 local shellTop={}
 for x=32,130 do
  for y=4,168 do if v(id(x,y))>31 then shellTop[x]=y;break end end
 end
 local crest=({StingerStrike={0,-1,-5,-7,-9,-9,-8,-5,-2},Idle={0,0,-1,-1,-1,-1,0,0},Walk={0,0,-1,-1,-1,0,0,1},Attack={0,-3,0},
  Hit={0,-1,-3,-3,-3,-3,-2,-1,-1,0},Dies={0,2,4,7,11,17,24,36,42}})[s][n]
 local turn=(s=='StingerStrike' and ({0,.09,.19,.25,.29,.29,.29,.20,.07})[n]) or (s=='Attack' and n==2 and .135) or (s=='Hit' and n>=3 and n<=7 and -.074) or (s=='Dies' and n<=7 and (n-1)*.058) or 0
 local function plateLine(p,col,pen)
  local pts={}
  local xoff=(s=='Dies' and n>3 and (n-3)*3 or 0)+(s=='Attack' and n==2 and 7 or 0)
  for j=1,#p,2 do
   local x,y=p[j],p[j+1]
   pts[j]=round(x+dx+xoff-(y-43)*turn)
   pts[j+1]=round(y-8+dy+crest*2+(x-77)*turn)
  end
  stroke(details,pts,pen or 0,chitin[col])
 end
 if not cast then
  -- Broken ivory edge lights and a few short cup-shaped seams, never a solid stripe.
  for x=max(12,40+dx),min(127,124+dx) do
   local a=shellTop[x]
   if a and a<Y-10 and v(id(x,a+3))>92 then
    local q=(x-dx)%23
    if q<18 then details:drawPixel(x,a+2,chitin[10]) end
    if q<8 then details:drawPixel(x,a+3,chitin[11]) end
   end
  end
  plateLine({48,60,51,54,58,49,64,47,72,47},10)
  plateLine({49,63,53,57,58,54},9)
  plateLine({82,50,85,46,91,46,97,48},10)
  plateLine({83,51,88,49},11)
  plateLine({109,56,111,54,117,57,120,61},10)
  plateLine({54,69,60,70,66,70,72,67},6)
  plateLine({59,72,66,72,71,70},9)
  plateLine({80,69,87,73,95,73,98,71},6)
  plateLine({85,75,94,75,96,74},9)
  -- Four recessed pores adjacent to the natural shell markings.
  for _,pt in ipairs{{52,61},{56,57},{93,65},{110,67}} do
   local a,b=pt[1],pt[2]
   plateLine({a-1,b+2,a+1,b+2},10)
   plateLine({a,b,a+1,b},4,1)
  end
  for p in details:pixels() do if p()~=0 and v(id(p.x,p.y))<52 then p(0) end end
 end
 -- Pick out the narrow sections of the near shins below the knees.
 if not cast then
  for _,y in ipairs{169,201} do
   local x=7
   while x<250 do
    local z=id(x,y)
    if v(z)>=36 and v(z-1)<36 then
     local a=x
     local peak=0
     while v(id(x,y))>=36 and x<251 do peak=max(peak,v(id(x,y)));x=x+1 end
     local b=x-1
     local onFront=(a>=122 and a<=156 or a>=187 and a<=216)
     local onBack=(a<=37 and y==169) or (a>=67 and a<=83 and y==201)
     if b-a>=3 and b-a<=11 and peak>58 and (onFront or onBack) then
      for xx=a,b do
       local m=y+floor((a-xx)/3)
       for j=-2,3 do
        if v(id(xx,m+j))>30 then
         local f=(j==-2 or j==3) and 2 or j==0 and 9 or j==1 and 7 or 5
         details:drawPixel(xx,m+j,chitin[max(2,f-((xx-a)*3//(b-a)))])
        end
       end
      end
      local side=a<113 and -1 or 1
      local start=side<0 and a or b
      if y==169 and (a<38 or (a>=122 and a<158)) then
       stroke(details,{start,y-1,start+side*4,y-3,start+side*7,y-8},1,ink)
       stroke(details,{start,y+2,start+side*4,y-3},1,ink)
       stroke(details,{start,y-1,start+side*3,y-3,start+side*5,y-5},0,chitin[8])
      end
     end
    else x=x+1 end
   end
  end
 end
 -- Short swept cheek ridges terminate below the larger eye.
 if not cast then
  local function dash(x,y,w,j,c)
   local off=round((ex-79)*.65)
   for u=0,w do
    local a,b=X+x+u+off,Y+y+round(j*u/w)
    if v(id(a,b))>58 and v(id(a,b+1))>58 then
     mask:drawPixel(a,b,chitin[c]);mask:drawPixel(a,b+1,chitin[5])
    end
   end
  end
  dash(-25,8,6,4,9);dash(-22,6,6,3,10);dash(-18,4,4,2,10)
  dash(-12,9,5,2,9);dash(-7,11,4,0,9)
  dash(-10,-14,8,3,11);dash(-9,-11,3,1,10)
 end
 -- Dark sockets and two garnet eyes with separate crescent reflections.
 local function lens(x,y,r)
  local function spot(a,b,w,h,N)
   stamp(mask,x+a,y+b,w,eye[N],h)
  end
  spot(0,0,r+2,r+1,1)
  spot(0,0,r,r,2)
  if not cast or n<8 then
   spot(0,0,r-1,r-1,4)
   spot(1,1,r-2,r-2,5)
   spot(1,2,r-3,1,6)
   spot(2,2,1,0,7)
   spot(-1,-2,1,1,8)
   spot(-2,-2,1,0,9)
   spot(1,-1,0,0,7)
  else spot(0,0,r-1,1,3) end
 end
 if not cast or n<8 then
  lens(X+14,Y+1,5)
  lens(X,Y,6)
 elseif n==9 then lens(X,Y,4) end
 -- The original underbody hook folds between the shins. On the strike keys
 -- continue that contour into the near plane so the point reaches the bite line.
 local barb=blank()
 if s=="StingerStrike" then
  if n>=3 and n<=5 then
   local x,y=pos(({[3]=88,[4]=82,[5]=76})[n],158)
   if n==5 then
    stroke(barb,{x-3,y+2,x-2,y+12,x-3,y+24},0,horn[7])
    stroke(barb,{x-1,y+2,x-1,y+10},0,horn[9])
    if i==22 or i==23 then
     stroke(barb,{x-5,y+8,x+3,y+8},0,horn[8])
     stroke(barb,{x-1,y+1,x-1,y+13},0,horn[9])
     stamp(barb,x-1,y+8,1,horn[10])
    end
   end
  elseif n>=6 and n<=8 then
   local x0,y0,x1,y1,x2,y2=table.unpack(({
    [25]={110,141,146,151,186,151},
    [26]={116,146,177,153,251,130},
    [27]={115,146,176,154,248,134},
    [28]={106,155,149,164,207,153},
    [29]={106,155,134,164,167,161}
   })[i])
   local function drawTail(outer)
    for x=x0,x2 do
     local shaft=x<=x1
     local t=(x-x0)/(x1-x0)
     local u=(x-x1)/(x2-x1)
     local y=round(shaft and (y0+(y1-y0)*t+2*math.sin(t*math.pi)) or (y1+(y2-y1)*u*u))
     local band=(t+.05)*3%1
     local h=round(shaft and (9-t*2+math.sin(math.pi*band)*1.5) or (7*(1-u)^.77))
     if outer then
      stamp(barb,x,y,2,ink,h+3)
     else
      local pal=shaft and chitin or horn
      for v=-h,h do
       local a=v/math.max(h,1)
       local k=a<-.88 and 6 or a<-.63 and 9 or a<-.47 and 8 or a<-.28 and 7 or a<.15 and 6 or a<.37 and 5 or a<.82 and 3 or 4
       if shaft then
        if band<.14 then k=2 elseif band<.22 then k=k-2 elseif band>.86 then k=k+1 end
       elseif u<.06 then k=3 elseif u>.72 and a<0 then k=k+1 end
       barb:drawPixel(x,y+v,pal[k])
      end
     end
    end
   end
   drawTail(true);drawTail(false)
   if i==26 then
    stroke(barb,{191,139,213,136,229,131},0,horn[8])
    stroke(barb,{201,163,227,155,238,150},0,horn[6])
    stroke(barb,{227,138,243,131},0,horn[10])
   end
  end
 end
 local frame=blank()
 local layers={base,etched,details,mask,barb}
 for _,im in ipairs(layers) do frame:drawImage(im) end
 return frame,layers
end
local render=paint

local function makePalette(sprite)
 local p=Palette(128)
 local colors={}
 local i=1
 for _,list in ipairs{chitin,horn,eye} do
  for _,pixel in ipairs(list) do if not colors[pixel] then
   p:setColor(i,Color(pc.rgbaR(pixel),pc.rgbaG(pixel),pc.rgbaB(pixel),255))
   colors[pixel]=true;i=i+1
  end end
 end
 p:resize(i)
 p:setColor(0,Color(0,0,0,0))
 sprite:setPalette(p)
end
local actions={{'Idle',8,.125},{'Walk',8,.050},{'Attack',32,.050},{'Hit',10,.077},{'Dies',9,.100}}
local boss=Sprite(256,256,ColorMode.RGB)
makePalette(boss)
local k=0
for j,name in ipairs{'Side view • key poses','Chitin, teeth and reflected light','Shell engravings and leg spurs','Eyes and face','Stinger • wind-up and reach'} do
 local layer=(j==1) and boss.layers[1] or boss:newLayer()
 layer.name=name
end

for _,a in ipairs(actions) do
 local state,count,duration=table.unpack(a)
 
 for n=1,count do
  k=k+1
  local frame,layers=render(state,n,count)
  local bounds=frame:shrinkBounds()
  if bounds.x<2 or bounds.y<2 or bounds.x+bounds.width>254 or bounds.y+bounds.height>254 then error("Clipped "..state.." "..n.." "..tostring(bounds)) end
  if k>1 then boss:newEmptyFrame() end
  for j,im in ipairs(layers) do
   if k==1 and j==1 then boss.layers[j]:cel(1).image=im
   else boss:newCel(boss.layers[j],k,im) end
  end
  boss.frames[k].duration=duration
 end

end
local firstFrame=1
for _,a in ipairs(actions) do
 boss:newTag(firstFrame,firstFrame+a[2]-1).name=a[1]
 firstFrame=firstFrame+a[2]
end
boss:saveAs(path.."SpiderBoss.aseprite")
print("Aseprite master",#boss.frames,#boss.tags,#boss.layers)
boss:close()

