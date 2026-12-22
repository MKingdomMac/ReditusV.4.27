-- Rebuild in Aseprite. Supply source=path/to/SpiderRandomSprites.aseprite to use another copy.
local src=app.open(app.params.source or "D:/GameARt/CharacterAnimations/Spider/SpiderRandomSprites.aseprite")
assert(src.width==128 and src.height==128 and #src.frames>=14)
local samples={}
for _,n in ipairs{6,14} do
 samples[n]=Image(128,128)
 samples[n]:drawSprite(src,n)
end
src:close()
local path=(app.params.root or ".").."/"
local pc=app.pixelColor
local min,max,abs,sin,cos,pi,floor=math.min,math.max,math.abs,math.sin,math.cos,math.pi,math.floor
local function R(n)return floor(n+.5)end
local function palette(hex)
 local t={}
 for c in hex:gmatch("%x%x%x%x%x%x")do
  local n=tonumber(c,16);t[#t+1]=pc.rgba(n>>16,n>>8&255,n&255,255)
 end
 return t
end
-- Dusk and bronze chitin. Darkest tones for the undersides, narrow lit ridges.
local cold=palette("19161c 252129 312831 3d3239 514347 645358 796365 907974 a99183 c8ad91 e6d2ac fdeec9")
local hot=palette("191316 271c1b 392622 4a3023 603b2c 7c4932 975b38 ab7042 c48c55 d6ab70 e7c99d f5ddba")
local glaucous=palette("151a20 243037 304048 435654 56716b 70938a 98b9a4 d1dfbb f6f4d8")
local ember=palette("311719 52211a 6e2a19 94371a b8551f d4782e dfa646 ecc877 f6dc9c")
local ruby=palette("2e141c 561d24 88302c be4c39 f59071 fde6c2")
local jade=palette("112323 123630 1e554d 3f8371 88ccb0 f2f5d9")
local steel=palette("161518 242227 39363a 594f4e 7b6a5e 998b7b c6b9a0 e3d9b8 ffeccd")
local net=palette("303142 585266 777083 958ea1 b5b2ae c5d0cb e5e0c8 f6f1db fffdf2")
local ink=pc.rgba(10,9,12,255)
local sh=pc.rgba(3,3,5,255)
local im,C,D,E,W
local function px(x,y,c)
 x,y=R(x),R(y)
 if x>=0 and x<128 and y>=0 and y<128 then im:drawPixel(x,y,c)end
end
local function stroke(x,y,u,v,c)
 local n=max(1,math.ceil(max(abs(u-x),abs(v-y))))
 for i=0,n do px(x+(u-x)*i/n,y+(v-y)*i/n,c)end
end
local function pathline(x,y,c,a)
 for k=3,#a,2 do stroke(x+a[k-2],y+a[k-1],x+a[k],y+a[k+1],c)end
end
local function fill(x,y,c,a)
 local top,btm=999,-999
 for k=2,#a,2 do top=min(a[k],top);btm=max(a[k],btm) end
 for j=math.ceil(top),floor(btm) do
  local xs={}
  for k=1,#a,2 do
   local i=k==1 and (#a-1) or k-2
   local d,e=a[i+1],a[k+1]
   if (d<=j and e>j) or (e<=j and d>j)then xs[#xs+1]=a[i]+(a[k]-a[i])*(j-d)/(e-d) end
  end
  table.sort(xs)
  for i=1,#xs-1,2 do stroke(x+R(xs[i]),y+j,x+R(xs[i+1]),y+j,c) end
 end
 pathline(x,y,c,a);stroke(x+a[1],y+a[2],x+a[#a-1],y+a[#a],c)
end
local function oval(x,y,w,h,c)
 for j=-h,h do local m=floor((w+.36)*math.sqrt(1-(j/(h+.32))^2));stroke(x-m,y+j,x+m,y+j,c)end
end
local function smooth(x)
 return x*x*(3-2*x)
end
local function noise(a,b)return ((a*237+b*29+37*a*b)%157)/157 end
local function key(t,a,b)
 return t<a and 0 or t>b and 1 or smooth((t-a)/(b-a))
end
-- The engraved and spotted parts of the two unused designs retain their pixel clusters.
local function fragment(n,x,y,rowA,rowB,part)
 local f=samples[n]
 for v=rowA,rowB do
  for u=0,107 do
   local p=f:getPixel(u,v)
   if pc.rgbaA(p)>100 and part(u,v) then
    local r,g,b=pc.rgbaR(p),pc.rgbaG(p),pc.rgbaB(p)
    local tone=math.max(1,math.min(11,R((r*.5+g*.35+b*.15)/15.6)))
    if r<24 then p=C[1]
    elseif n==14 and (g>r*.96 or (r-b>52 and g>b+25)) then p=D[math.min(6,math.max(2,tone-3))]
    elseif r>g*1.6 and b>g*.64 and r>95 then p=E[min(6,max(1,R(r/41)))]
    else p=C[tone] end
    px(x+u,y+v,p)
   end
  end
 end
end
local function shell(x,y,cast,frame)
 -- local center (0,0), silk sac rising from the rear
 if W then
  oval(x,y,30,24,C[1]); oval(x,y-1,29,22,C[3])
  fill(x,y,D[1],{-28,4,-10,6,10,11,18,15,12,22,-5,26,-17,23,-25,17})
  fill(x,y,D[3],{-27,6,-12,10,13,15,11,21,-5,24,-17,21,-24,16})
  fill(x,y,D[5],{-25,9,-18,12,-2,16,6,16,3,21,-6,22,-16,20,-24,15})
  pathline(x,y,D[7],{-23,12,-18,16,-12,18,-5,19})
  pathline(x,y,D[6],{-13,14,-8,16,4,17})
  pathline(x,y,D[2],{-22,6,-20,13,-16,19,-13,22})
  pathline(x,y,D[2],{-13,9,-10,17,-4,23})
  fragment(14,x-37,y-35,8,49,function(a,b)
   if a>65 then return false end
   if b<=38 then return true end
   return (a<16 and b<=44 or a<25 and b<64-a or a>30 and a<45 and b<38+(a-30)*.49)
  end)
  -- dorsal ridgeline and an ivory-edged silk pattern
  pathline(x,y,C[7],{-26,-13,-20,-18,-13,-22,-6,-24,-1,-24})
  pathline(x,y,C[9],{-19,-18,-13,-21,-8,-22})
  pathline(x,y,C[6],{-4,-22,6,-17,11,-12,14,-7})
  pathline(x,y,D[7],{-19,-9,-15,-14,-13,-14,-10,-17,-6,-17})
  pathline(x,y,D[6],{-12,-6,-6,-6,-3,-10,3,-10,8,-6})
  pathline(x,y,D[8],{-17,-11,-13,-14,-11,-14})
  pathline(x,y,D[6],{12,-19,17,-16,19,-13})
  px(x-7,y-17,D[8]);px(x-6,y-16,D[8])
  pathline(x,y,C[2],{-28,1,-25,-3,-19,-6,-13,-6,-5,-4,5,1,9,5})
  pathline(x,y,C[5],{-25,1,-20,-3,-12,-3,-7,-1})
  for i=1,19 do
   local x1=R(-25+noise(32,i)*36);local y1=R(-2+.012*(x1+15)^2+noise(9,i)*5)
   stroke(x+x1,y+y1,x+x1-2,y+y1+1,C[i%3+3])
  end
  if cast>0 then
   local tip=R(4+cast*.32)
   local p=x-10;local q=y-8
   fill(p,q,C[1],{-8,5,-8,-1,-5,-tip,-2,0,3,-tip+1,1,3})
   pathline(p,q,D[4],{-7,2,-5,-tip+2,-4,-1})
   stroke(p-6,q,p-5,q-tip+3,D[6]);stroke(p-2,q,p+2,q-tip+2,C[7])
   if frame<=9 then
    stroke(p-5,q-tip,p-1,q-tip-2,D[7]);stroke(p+1,q-tip,p-1,q-tip-2,D[7])
    oval(p-2,q-tip-2,R(cast*.32),R(cast*.31),D[7]);oval(p-3,q-tip-3,1,1,D[9])
   end
  end
 else
  -- Five broad plates over rust-red membrane
  fill(x,y,C[1],{-28,-7,-25,-15,-16,-19,-3,-21,10,-18,24,-10,27,2,22,15,9,22,-7,21,-22,16,-28,9})
  oval(x-2,y+2,25,17,C[3])
  fragment(6,x-41,y-39,15,43,function(a,b)
    if a<19 or a>=63 or (a>=61 and b>28) then return false end
    return b<37+max(0,a-28)*.23
  end)
  fill(x,y,C[4],{-27,-8,-24,-15,-13,-20,-18,-9,-19,-3,-23,5,-27,2})
  pathline(x,y,C[7],{-26,-8,-23,-14,-15,-18})
  pathline(x,y,C[8],{-18,-12,-13,-16,-4,-18})
  pathline(x,y,C[10],{-12,-16,-7,-18,-5,-18})
  fill(x,y,C[2],{-27,3,-23,-1,-15,0,-8,3,9,6,20,5,22,10,18,14,7,16,-9,13,-22,10})
  fill(x,y,D[4],{-25,4,-21,1,-13,3,-6,6,13,9,6,10,-6,9,-12,6,-19,6})
  pathline(x,y,D[7],{-24,4,-21,2,-15,4,-12,4,-9,6,-6,6,-3,8})
  pathline(x,y,C[5],{-20,10,-16,12,-6,13,1,15,6,14})
  pathline(x,y,C[1],{-6,-17,-8,-6,-10,3,-13,6,-13,12,-8,18})
  pathline(x,y,C[1],{11,-14,9,-5,6,4,4,10,9,18})
  for _,a in ipairs{-15,2,16} do
   pathline(x+a,y,C[3],{-2,-7,-1,-5,1,-4,4,-7})
   pathline(x+a,y,C[8],{-1,-8,1,-6,3,-8})
   px(x+a,y-7,C[10]);px(x+a-2,y-3,C[7])
  end
 end
end
local function eye(x,y,r,blink)
 oval(x,y,r+1,r,C[1])
 pathline(x,y,C[8],{-r,1,-r+2,r,r-1,r})
 if blink then stroke(x-r,y,x+r,y-1,C[4]);return end
 oval(x,y,r,r-1,E[2])
 if r==3 then
  pathline(x,y,E[3],{-2,1,-1,2,1,2,3,0})
  stroke(x-2,y-1,x+1,y-2,E[4])
  stroke(x-1,y-1,x+1,y,E[5]);stroke(x-1,y-1,x,y-1,E[6]); px(x+2,y+1,E[4])
 else
  stroke(x-1,y-1,x+1,y,E[4]);px(x-1,y-1,E[6]);px(x,y,E[5])
 end
end
local function face(x,y,gape,blink)
 local o=R(gape)
 -- Far chelicera and the hooked fang in profile
 local bx=x+12;local by=y+2-R(o*.45)
 fill(bx,by,C[1],{-6,-4,1,-5,7,-2,9,2,7,8,0,9,-5,6})
 fill(bx,by,C[4],{-4,-3,1,-4,6,-1,7,3,5,5,1,6,-4,4})
 pathline(bx,by,C[7],{-3,-3,1,-3,6,-1})
 fill(bx+5,by,C[1],{0,0,6,0,10,2,14,7,14,13,11,9,5,6,0,7})
 pathline(bx+5,by,steel[4],{2,1,6,1,10,3,13,7,13,10})
 pathline(bx+5,by,steel[6],{5,1,9,3,11,5})
 stroke(bx+10,by+1,bx+12,by+2,steel[8])
 -- Temple, cheek, upper jaw. Sample the profile head in the sixth sketch.
 fill(x,y,C[1],{-19,-5,-10,-14,2,-13,13,-4,15,6,10,13,-3,15,-14,12,-20,4})
 fragment(6,x-76,y-42,28,54,function(a,b)
  return a>=62 and a<=90 and (b<48 or a>64) and (b<53 or a<74 or a>80 and a<85)
 end)
 pathline(x,y,C[6],{-16,-7,-11,-12,-7,-13,1,-12,4,-10})
 pathline(x,y,C[9],{-10,-11,-6,-12,-2,-11})
 pathline(x,y,C[5],{-13,-1,-10,3,-5,6,0,7,4,6,11,7})
 pathline(x,y,C[2],{-15,-1,-12,4,-8,7,-3,9,3,9,10,12})
 pathline(x,y,C[7],{-12,2,-10,5,-8,5,-6,7})
 for i=1,5 do
  local u=x-15+i; local v=y+2+i
  stroke(u,v,u-2,v+3,C[3]);px(u-1,v+1,C[6])
 end
 pathline(x,y,C[8],{-9,-4,-6,-6,-4,-6,-1,-4,0,-5})
 eye(x+7,y-7,2,blink);eye(x+11,y-2,2,blink)
 eye(x+3,y-2,3,blink)
 if W then eye(x-4,y-3,2,blink)else pathline(x,y,D[6],{-8,-5,-4,-2,-1,-2})end
 -- hinged lower claw
 local ax=x+8+R(o*.19);local ay=y+7+R(o*.41)
 fill(ax,ay,C[1],{-7,-1,-4,-4,3,-4,7,-1,10,5,8,10,3,12,-3,10,-7,4})
 fill(ax,ay,C[4],{-6,-1,-3,-3,2,-3,6,0,8,5,6,9,3,10,-3,8,-6,4})
 fill(ax,ay,C[6],{-5,0,-2,-3,2,-3,6,1,7,4,4,6,0,3,-4,3})
 pathline(ax,ay,C[8],{-4,0,-2,-2,2,-2,5,0,6,3})
 pathline(ax,ay,C[9],{-2,-2,1,-2,3,0})
 pathline(ax,ay,C[2],{-4,6,1,6,5,4,7,4})
 pathline(ax,ay,C[5],{-1,7,4,6,7,5})
 local fx,fy=ax+5,ay+7
 fill(fx,fy,steel[1],{-2,3,2,-1,4,-1,8,4,11,5,16,3,13,7,9,9,4,8,0,6})
 fill(fx,fy,steel[3],{0,3,3,0,6,4,10,6,14,5,10,7,5,7})
 pathline(fx,fy,steel[6],{2,1,5,4,9,6,12,5})
 pathline(fx,fy,steel[8],{3,2,5,4,7,5})
 -- short pedipalp
 pathline(x,y,C[1],{-6,13,-7,17,-5,21,1,24,4,23})
 fill(x,y,C[2],{-7,12,-4,9,0,10,2,13,-1,17,-3,17,-3,20,4,23,-2,22,-6,18})
 pathline(x,y,C[5],{-5,11,-2,10,1,13,-1,15,-5,15,-4,12})
 pathline(x,y,C[7],{-4,11,-2,11,0,13})
 pathline(x,y,steel[6],{-5,17,-4,19,1,22})
end
-- Each segment has its own light plane. The long shin breaks at the tarsal joint.
local function bone(x,y,u,v,w,h,far,kind)
 local dx,dy=u-x,v-y
 local len=max(1,math.sqrt(dx*dx+dy*dy))
 local a,b=dx/len,dy/len
 local sx,sy=b,-a
 if sx*.6+sy>0 then sx=-sx;sy=-sy end
 local m=max(w,h)+2
 local step=far and 2 or 0
 for j=floor(min(y,v)-m),math.ceil(max(y,v)+m) do
  for i=floor(min(x,u)-m),math.ceil(max(x,u)+m) do
   local s=(i-x)*a+(j-y)*b
   local t=min(1,max(0,s/len))
   local rad=w+(h-w)*t
   if kind==1 then rad=rad*(1-.19*sin(t*pi))end
   if kind==3 then rad=rad*(1-.24*t) end
   local l=(i-x)*sx+(j-y)*sy
   if l*l+(s-t*len)^2<=rad*rad then
    local n=l/max(rad,.1)
    local k=n<-.74 and 1 or n<-.24 and 3 or n<.15 and 5 or n<.65 and 7 or n<.86 and 5 or 3
    if n>.26 and n<.55 and t>.14 and t<.55 then k=k+1 end
    if t<.09 or t>.84 then k=k-1 end
    if kind==3 and t>.48 then k=k-1 end
    if noise(i-x,j-y)<.09 then k=k-1 end
    if kind==2 and t>.22 and t<.32 then k=k-2 end
    if kind==2 and t>.34 and t<.39 then k=k+1 end
    local c=C[max(1,k-step)]
    if kind==2 and t>.26 and t<.34 and n>-.2 and n<.8 then c=D[max(1,5-step)]end
    if kind==3 and t>.74 then c=steel[max(1,k-step-1)] end
    px(i,j,c)
   end
  end
 end
 if far then return end
 if kind==2 then
  for i=1,4 do
   local f=.17*i;local z=i%2==0 and 1 or -1
   local k=x+dx*f+sx*z*(w-1);local l=y+dy*f+sy*z*(w-1)
   stroke(k,l,k+a*3+sx*z*3,l+b*3+sy*z*3,C[2])
   px(k,l,C[5])
  end
 end
end
local function joint(x,y,r,far)
 local s=far and 2 or 0
 oval(x,y,r,r,C[1]);oval(x,y,r-1,r-1,C[4-s])
 pathline(x,y,C[6-s],{1-r,0,3-r,2-r,0,1-r,r-2,-1})
 stroke(x-1,y-r+1,x+1,y-r+2,C[9-s]);px(x-2,y-1,C[7-s])
 pathline(x,y,C[2],{1-r,1,-1,r-2,1,r-2,r-1,0});px(x,y,C[5-s])
end
local function pose(kind,tag,i,N)
 local dt=(i-1)*pi*2/N
 local walk,attack,die=tag=='Walk',tag=='Attack',tag=='Dies'
 local leap=not W and attack
 local lift,cast,fold,forward,dy,gape=0,0,0,0,0,0
 local blink=tag=='Idle' and i==6
 local bob=R((walk and 2 or 1.3)*sin(dt*(walk and 2 or 1)))
 if attack then
  forward=({0,-2,-4,-6,-4,1,6,9,8,6,4,2,1,0})[i]
  dy=({0,0,3,6,4,-3,-7,-1,3,4,2,1,0,0})[i]
  gape=({0,1,3,6,9,12,14,0,0,2,3,2,1,0})[i]
  if leap then lift=({0,3,9,15,18,21,23,23,23,21,16,9,3,0})[i]end
 elseif tag=='Cast' then
  cast=({0,-2,-4,-3,0,4,8,10,11,10,8,7,5,3,1,0})[i]
  dy=R(cast*.39)
 elseif tag=='Hit' then forward=({-4,-7,-6,-3,0})[i];dy=({-6,-9,-4,1,0})[i];gape=5-i;blink=i<3
 elseif die then fold=key(i,1,9);dy=R(fold*(W and 37 or 28));blink=i>2 end
 local x=61+forward
 local y=(W and 58 or 67)+dy+(fold==1 and 0 or bob)-lift
 local sx=x-(W and 19 or 22)-R(forward*.42)
 local sy=y-(W and 11 or 10)-R(1.66*cast)+R(sin(dt+.5)*1.2)+R(8*fold)
 local fx=x+18+R(forward*.23);local fy=y+1+R(-2*fold-gape*.31)
 local function setleg(k,far)
  local phase=dt+((k+(far and 1 or 0))%2)*pi
  local off=walk and R(7*sin(phase)) or 0
  local up=walk and R(max(0,cos(phase))*10) or 0
  local tx=(far and ({21,49,88,115}) or ({11,34,75,104}))[k]+off
  local ty=(far and 112 or 117)-up
  local knx=(W and ({23,38,53,72}) or ({18,34,52,74}))[k]+R(off*.5)+forward
  local kny=y+({-11,7,2,13})[k]-R(up*.74)
  if not W then kny=kny+({0,-8,-4,-7})[k]end
  local ax=x+({-5,-1,4,9})[k]
  local ay=y+({4,10,9,10})[k]
  if far then
   knx=knx+({0,7,12,18})[k];kny=kny+({7,4,5,4})[k]
  end
  if k<=2 then kny=kny-R(cast*.99);ay=ay-R(cast*.78)end
  if lift>0 then
   tx=tx+R((k<3 and -.35 or .47)*lift)
   ty=ty-R(lift*(k<3 and 1.34 or k==4 and 1.36 or 1.2))
   kny=kny-R(((k==4 and .05 or .17)*lift))
   knx=knx+R((k==4 and .05 or .1)*lift)
  end
  if fold>0 then
   tx=R(tx*(1-fold)+(x+({-10,-4,3,14})[k])*fold)
   ty=R(ty*(1-fold)+(86+abs(3-k)*6)*fold)
   kny=R(kny*(1-fold)+(113+3*(k%2))*fold)+R(22*sin(fold*pi))
   kny=min(117,kny)
   knx=R(knx*(1-fold)+(x+({-35,-16,11,29})[k])*fold)+(far and 3 or 0)
  end
  tx=min(120,max(4,tx))
  local mx=R((knx+tx)*.5)+({-6,-7,1,4})[k]
  local my=R(kny*.54+ty*.46)-R(2*fold)
  if far then mx=mx+3 end
  if leap and lift>8 then mx=mx+(k<3 and -4 or 5) end
  if lift>0 and k==4 then kny=kny+R(lift*.23);my=my+R(lift*.45)end
  mx=max(8,min(120,mx))
  local ex=tx+(k<3 and 2 or -2)
  local ey=ty+(fold>.68 and 4 or -4)
  local r=far and 3 or ((W or k==4) and 4 or 5)
  bone(ax,ay,knx,kny,r+1,r,far,1)
  bone(knx,kny,mx,my,r,r-1,far,2)
  bone(mx,my,ex,ey,r-1,1.6,far,3)
  joint(knx,kny,r,far); joint(mx,my,r-1,far)
  bone(ex,ey,tx,ty,1.8,1,far,3)
  if not far then px(tx,ty,C[2]);px(mx-1,my-1,C[8]) end
 end
 -- Contact band remains beneath the character when jumping.
 local width=R((W and 55 or 54)-lift*.36-2*fold)
 local base=R(62+forward*.25)
 oval(base,116,width-4,4,sh);oval(base,115,width,3,sh)
 if walk then oval(62,115,59,2,sh)end
 if fold>0 then oval(62,114,46,3,sh)end
 local function new()im=Image(128,128);return im end
 local layers={im}
 layers[2]=new()
 for k=1,4 do setleg(k,true)end
 layers[3]=new()
 bone(sx+12,sy+7,x,y,10,9,true,1)
 shell(sx,sy,cast,i)
 layers[4]=new()
 oval(x,y+4,17,14,C[1]);oval(x,y+3,16,13,C[3])
 pathline(x,y,C[5],{-15,0,-10,-6,-3,-9,6,-9,11,-6})
 pathline(x,y,C[6],{-14,1,-11,6,0,10,8,9})
 face(fx,fy,gape,blink)
 layers[5]=new()
 for k=4,1,-1 do setleg(k,false) end
 return layers
end
local function build(name,kind)
 local a=Sprite(128,128,ColorMode.RGB)
 W=kind==1;C=W and cold or hot;D=W and glaucous or ember;E=W and ruby or jade
 local layers={a.layers[1]}
 layers[1].name="Contact"
 for _,n in ipairs{"Far legs","Abdomen","Thorax and jaws","Near legs"}do
  local l=a:newLayer();l.name=n;layers[#layers+1]=l
 end
 local tags={{"Idle",8,8},{"Walk",8,14},{"Attack",14,20},{"Hit",5,12},{"Dies",10,10}}
 if W then table.insert(tags,{"Cast",16,16})end
 local n=0
 for _,t in ipairs(tags)do
  local first=n+1
  for i=1,t[2] do
   n=n+1
   if n>1 then a:newEmptyFrame()end
   im=Image(128,128)
   for j,frame in ipairs(pose(kind,t[1],i,t[2])) do
    local layer=layers[j]
    if layer:cel(n)then layer:cel(n).image=frame else a:newCel(layer,n,frame)end
   end
   a.frames[n].duration=1/t[3]
   if not W and t[1]=="Attack" then a.frames[n].duration=(i<8 or i==9) and .020 or .040 end
  end
  t.first=first;t.last=n
 end
 for _,t in ipairs(tags)do a:newTag(t.first,t.last).name=t[1]end
 a:saveAs(path..name..".aseprite");a:close()
end
build("Silkweaver",1)
build("EmberSkitter",2)
-- Silk leaves the raised abdomen and fans into a loose wheel.
local function thread(i)
 local r=({6,8,9,10,12,15,18,25,35,46,54,58,58,57,56,55,54,52,48,46,42})[i]
 local twist=(1-min(i,12)/12)*2.85
 local function knot(n,f)
  local a=n*2*pi/10+twist
  local q=r*f*(1+.05*sin(5*a+n*5))
  return 64+q*cos(a),64+q*sin(a)
 end
 for pass=1,2 do
  local function silkline(a,b,x,y,idx)
   if pass==1 then
    stroke(a+1,b,x+1,y,net[1]);stroke(a-1,b,x-1,y,net[1])
    stroke(a,b-1,x,y-1,net[1]);stroke(a,b+1,x,y+1,net[2])
   else
    stroke(a,b,x,y,net[idx]);px(a,b,net[9])
    if idx==7 then stroke(a+1,b,(a+x)*.5+1,(b+y)*.5,net[5])end
   end
  end
  for n=0,9 do
   if i<17 or (n*7)%5>=i-17 then
    local x,y=knot(n,1);local a,b=knot(n,.04)
    silkline(a,b,x,y,n%2==0 and 7 or 6)
    for l=1,5 do
     if i<16 or (l+n)%6>i-16 then
      local t=l*.183
      local p,q=knot(n,t);local e,f=knot(n+1,t);local g,h=knot(n+.5,t*.83)
      silkline(p,q,g,h,l%2==0 and 5 or 7);silkline(g,h,e,f,l%2==0 and 5 or 6)
      if pass==2 and l>=3 and (n+l)%3==1 then
       stroke(p,q-1,p,q+2,net[6]);px(p-1,q,net[8]);px(p,q,net[9])
      end
     end
    end
   end
  end
 end
 if i<=9 then
  oval(63,63,6,6,net[4]);oval(62,62,4,4,net[6]);oval(61,61,2,2,net[9])
  pathline(63,63,net[8],{-3,4,1,2,4,-1,5,-3})
 end
end
local silk=Sprite(128,128,ColorMode.RGB)
silk.layers[1].name="Silk"
for i=1,21 do
 if i>1 then silk:newEmptyFrame()end
 im=Image(128,128);thread(i)
 if i==1 then silk.layers[1]:cel(1).image=im else silk:newCel(silk.layers[1],i,im)end
 silk.frames[i].duration=1/15
end
silk:newTag(1,21).name="Webbing"
silk:saveAs(path.."Webbing.aseprite");silk:close()
