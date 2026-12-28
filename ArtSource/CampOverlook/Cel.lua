-- Run with Aseprite -b --script-param art=... --script-param dir=...
local dir,art=assert(app.params.dir),assert(app.params.art)
local pc=app.pixelColor
local F,R,min,max,abs,sqrt=math.floor,math.random,math.min,math.max,math.abs,math.sqrt
local function color(h) return pc.rgba(tonumber(h:sub(1,2),16),tonumber(h:sub(3,4),16),tonumber(h:sub(5,6),16),255) end
local function pal(h) local t={} for c in h:gmatch("%x%x%x%x%x%x") do t[#t+1]=color(c) end return t end
local wood=pal('1c101d 2b1622 44222a 62302a 7d402d 9d5334 bf794c e3aa69 fbe29c')
local wool=pal('281320 461427 631731 871731 ad1c28 e6332f f5633f')
local iron=pal('0e101b 222130 363142 494956 6f6871 959089 c2b6a2 ffefd3')
local gold=pal('411820 883522 bc601f e99929 ffce34 ffef8a fffddf')
local leaf=pal('112123 224135 578630 9ead42 d4de68')
local skin=pal('230e19 763520 bc6539 ffad72 ffd696 ffe5bb')
local im
local function px(x,y,c) if x>=0 and y>=0 and x<im.width and y<im.height then im:drawPixel(F(x),F(y),c) end end
local function box(x,y,w,h,c) for j=y,y+h-1 do for i=x,x+w-1 do px(i,j,c) end end end
local function line(x1,y1,x2,y2,c,r)
 local n=max(1,abs(x2-x1),abs(y2-y1));r=r or 0
 for j=0,n do box(F(x1+(x2-x1)*j/n+.5)-r,F(y1+(y2-y1)*j/n+.5)-r,r*2+1,r*2+1,c) end
end
local function oval(x,y,w,h,c)
 for j=-h,h do local a=F(w*sqrt(max(0,1-j*j/h/h))+.45);box(x-a,y+j,2*a+1,1,c) end
end
local function poly(p,c)
 local first,last=9999,-9999
 for j=2,#p,2 do first=min(first,p[j]);last=max(last,p[j]) end
 for y=first,last do
  local a={};local u,v=p[#p-1],p[#p]
  for j=1,#p,2 do local x,z=p[j],p[j+1]
   if (v>y)~=(z>y) then a[#a+1]=F(u+(y-v)*(x-u)/(z-v)+.5) end
   u,v=x,z
  end
  table.sort(a)
  for j=1,#a-1,2 do box(a[j],y,a[j+1]-a[j]+1,1,c) end
 end
end
local function from(n) return assert(Image{fromFile=dir..'/Base_'..n..'.png'}) end
local function tile(img,x,y,u,v,w,h,flip)
 for j=0,h-1 do for i=0,w-1 do local c=img:getPixel(u+i,v+j)
 if pc.rgbaA(c)>100 then px(x+(flip and w-1-i or i),y+j,c) end end end
end
local function cycle(tag,w,h,cols,n,rate,draw)
 if app.params.only and app.params.only~=tag then return end
 local s=Sprite(w,h,ColorMode.RGB);s.layers[1].name=tag
 local atlas=Image(w*cols,h*math.ceil(n/cols),ColorMode.RGB)
 for i=0,n-1 do
  im=Image(w,h,ColorMode.RGB)
  draw(i)
  if i==0 then s.cels[1].image=im else s:newCel(s.layers[1],s:newEmptyFrame(),im,Point(0,0)) end
  s.frames[i+1].duration=1/rate
  atlas:drawImage(im,Point((i%cols)*w,F(i/cols)*h))
 end
 s:saveAs(art..'/'..tag..'.aseprite')
 atlas:saveAs(art..'/T_RC2_'..tag..'.png')
 s:close()
 print('Made '..tag..' '..n..' frames')
end

-- Stable battle idle. Keep the original key art and the contact line at y=134.
local src=Image{fromFile=art..'/OriginalCat.png'}
local dark=color('211928')
local function sat(x)return max(0,min(1,x))end
local function round(x)return F(.5+x)end
-- Remove the pale matte inside each silhouette. Keep warm toes and whiskers.
local fog,ash=color('bdb4b1'),color('9791a0')
local ink1,ink2,ink3,ink4=color('352532'),color('3c303e'),color('4e3d4b'),color('625060')
local function clean(frame)
 local raw=Image(im)
 if frame==10 then
  -- Define the jaw above the forward leg and separate the toes from the air.
  for y=46,52 do
   local r=({145,144,143,142,141,141,142})[y-45]
   for x=r,149 do raw:drawPixel(x,y,0) end
  end
 end
 local function solid(x,y)
  if x<0 or y<0 or x>=192 or y>=144 then return false end
  return pc.rgbaA(raw:getPixel(x,y))>=192
 end
 local distance={}
 for y=0,143 do for x=0,191 do
  local n=192*y+x
  distance[n]=solid(x,y) and 9 or 0
  if distance[n]>0 then
   distance[n]=min(9,1+min(distance[n-1] or 0,distance[n-191] or 0,distance[n-192] or 0,distance[n-193] or 0))
  end
 end end
 for y=143,0,-1 do for x=191,0,-1 do
  local n=192*y+x
  local d=min(distance[n],1+min(distance[n+1] or 0,distance[n+191] or 0,distance[n+192] or 0,distance[n+193] or 0))
  distance[n]=d
  if d==0 then px(x,y,0)
  elseif d==1 then
   if solid(x+1,y) or solid(x-1,y) or solid(x,y+1) or solid(x,y-1) then px(x,y,dark) else px(x,y,0) end
  elseif d<=7 then
   local c=raw:getPixel(x,y)
   local joint=(frame==10 and ((x>124 and x<149 and y>=45 and y<=53) or (x>=78 and x<92 and y>=109))) or
               (frame==11 and x>=102 and x<136 and y>=108 and y<125)
   if c==fog or c==ash or pc.rgbaR(c)>=173 and (d==2 or joint) and pc.rgbaB(c)>135 then
    if d<=3 or joint then
     px(x,y,d==2 and ink1 or d==3 and ink2 or ink3)
    else
     local bright=0
     for yy=y-2,y+2 do for xx=x-2,x+2 do
      local p=raw:getPixel(xx,yy)
      if pc.rgbaR(p)>148 and p~=fog and p~=ash then bright=bright+1 end
     end end
     if bright<4 then px(x,y,d<6 and ink3 or ink4) end
    end
   end
  end
 end end
end

local function pose(i)
 local raise=({0,0,1,1,2,2,2,1,1,0,0,0,0,1,2,2,2,1,1,0})[i+1]
 local wag=({0,1,2,3,3,2,0,-2,-4,-5,-5,-4,-3,-3,-2,-1,1,2,2,1})[i+1]
 local tip=({0,0,1,2,2,1,0,-1,-3,-4,-5,-4,-3,-1,1,2,3,2,1,0})[i+1]
 local ear=({[5]=-1,[6]=-3,[7]=-1,[15]=-1})[i] or 0
 for y=0,143 do for x=0,191 do
  local tx,ty=x,y
  if x<70 and y<83 then
   local weight=sat((79-y)/43)*sat((70-x)/8)
   tx=x-round(wag*weight);ty=y-round(tip*weight*sat((x-28)/25))
  elseif x>70 and y<111 then
   local w=sat((110-y)/44)*sat((x-70)/39)
   ty=y+round(w*raise)
   if tx>135 and tx<156 and ty<35 then tx=x-round(ear*sat((35-ty)/14)) end
   if tx>145 and tx<159 and ty>77 and ty<95 then tx=x-round(.5*wag*sat((ty-77)/7)*.45) end
  end
  if tx>=0 and ty>=0 and tx<192 and ty<144 then px(x,y,src:getPixel(tx,ty)) end
 end end
 if i==10 or i==11 then
  local k=pal('251a2a 443447 655060 917683 be9e9c')
  line(158,42,164,44,k[3],1);line(159,43,164,45,k[2]);line(158,42,163,43,k[1])
  if i==11 then line(160,43,162,44,gold[4]) end
 end
 clean(0)
end
cycle('HissBreath',192,144,4,20,10,pose)
cycle('HisHissness',192,144,4,22,10,function(i)
 tile(src,0,0,(i%4)*192,F(i/4)*144,192,144);clean(i)
end)
-- Repaint this one-off salvage object in the local iron, copper and verdigris ramps.
local rust=pal('130f1d 211827 34212a 442633 573039 754043 935039 b95c36 d98241 efab58 5d4142 815744 a37455 c29670 e6b779 f5d094 ffe3ad fff0ca 192233 263745 304b56 326468 448181 69a098 93b7a5 c6d2b1 373143 574353 735665 997974 ab9481 ffc842 ffe765')
local wreck=assert(Image{fromFile=art..'/WreckConcept.png'})
local function mech()
 local w,h=wreck.width,wreck.height
 for y=0,215 do for x=0,191 do
  local sx,sy=F((x+1)*w/194),F((y+1)*h/218)
  local rr,gg,bb,n=0,0,0,0
  for j=-2,2 do for z=-2,2 do
   local c=wreck:getPixel(sx+j,sy+z)
   if pc.rgbaA(c)>=140 then n=n+1;rr=rr+pc.rgbaR(c);gg=gg+pc.rgbaG(c);bb=bb+pc.rgbaB(c) end
  end end
  if n>10 then
   local best,err=1,1e9
   for i,v in ipairs(rust) do
    local q=(rr/n-pc.rgbaR(v))^2+1.3*(gg/n-pc.rgbaG(v))^2+(bb/n-pc.rgbaB(v))^2
    if q<err then best=i;err=q end
   end
   px(x,y,rust[best])
  end
 end end
 local raw=Image(im)
 for y=1,214 do for x=1,190 do
  if pc.rgbaA(raw:getPixel(x,y))>0 and (raw:getPixel(x+1,y)==0 or raw:getPixel(x-1,y)==0 or raw:getPixel(x,y+1)==0 or raw:getPixel(x,y-1)==0) then px(x,y,rust[1]) end
 end end
end
cycle('OldSentinel',192,216,1,1,1,mech)
