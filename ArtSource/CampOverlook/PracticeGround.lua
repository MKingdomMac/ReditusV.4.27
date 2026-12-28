-- Aseprite, 3 cm per texel. The raised chalk, cracked clay and old pavers
-- all share a single plane, registered to the camp battle actor's midpoint.
local root=assert(app.params.art)
local pc=app.pixelColor
local floor,min,max,abs,sin,cos=math.floor,math.min,math.max,math.abs,math.sin,math.cos
local rnd=math.random
math.randomseed(7581)
local w=1024
local s=Sprite(w,w,ColorMode.RGB)
local art=Image(w,w,ColorMode.RGB)
local height={}
local p={}
for c in ('492e32 573633 714438 85533d 986242 ac7249 b88051 c18b59 ca9763 d5a16a deae77 e9bb80 f5d090 fce2ad fff3c4 833e31 a0573c c57649 774036'):gmatch('%x%x%x%x%x%x') do
 p[#p+1]=pc.rgba(tonumber(c:sub(1,2),16),tonumber(c:sub(3,4),16),tonumber(c:sub(5,6),16),255)
end
local function pix(x,y,c,h)
 x,y=floor(x),floor(y)
 if x<0 or y<0 or x>=w or y>=w then return end
 art:drawPixel(x,y,p[c])
 height[y*w+x]=h
end
local noise={}
for i=1,257 do noise[i]=rnd() end
local function n(x,y,f)
 x=x/f;y=y/f
 local i,j=floor(x),floor(y)
 x=x-i;y=y-j
 local k=(i*31+j*71)%257
 return ((1-x)*noise[k+1]+x*noise[(k+31)%257+1])*(1-y)+((1-x)*noise[(k+71)%257+1]+x*noise[(k+102)%257+1])*y
end
-- Softly banded hardpan over the paving. Small, ragged islands of exposed stone.
for j=0,w-1 do for i=0,w-1 do
 local x,y=i-512,j-512
 local r=math.sqrt(x*x+y*y)
 local a=n(i,j,35)
 local b=n(i,j,8)
 local grit=n(i,j,3)
 local c=6.2+3.5*a+b*1.7+grit
 local edge=(r-215)/52+(.5-a)*3+(.5-b)*.8
 local h=(b-.5)*.17
 local u=i+floor((j+3)/9)*10
 local dx,dy=u%21,(j+3)%9
 if edge>.82 and r>176 then
  c=floor(c+noise[(floor(u/21)*23+floor(j/9))%257+1]*3)-2
  if dx==0 or dy==0 or ((dx==1 or dx==20) and (dy==1 or dy==8) and grit<.34) then c=c-2;h=-.8
  elseif dx==1 or dy==1 then c=c+1;h=.45 else h=.6 end
 end
 pix(i,j,min(13,max(3,floor(c+(rnd()-.5)*.78))),h)
end end
local function dash(x,y,len,c,h)
 for i=1,len do pix(x+i,y,c,h) end
end
-- A faded red oxide ring and two scuffed lime lines.
local function mark(r,a,b,width,base,glint)
 for j=floor(a*1200),floor(b*1200) do
  local t=j/1200
  local r0=r+sin(13*t)*.62+cos(8*t)*.9+sin(3*t)*1.7
  local v=n(450+r0*cos(t),430+r0*sin(t),18)
  if v>.17 then
   for d=0,width-1 do
    if rnd()<(v+.38)*(d==0 and .65 or 1) then
     pix(512+(r0+d)*cos(t),512+(r0+d)*sin(t),rnd()<(d==width-1 and .71 or .14) and glint or base,.09)
    end
   end
  end
 end
end
mark(205,0,6.284,6,17,18)
mark(212,0,6.284,2,12,13)
mark(198,0,6.284,3,12,14)
for i=0,7 do
 local t=i*.7854
 mark(192,t-.19,t+.19,2,17,18)
 mark(188,t-.06,t+.06,3,12,13)
end
mark(45,0,6.284,4,18,17)
mark(40,0,6.284,2,13,12)
for i=1,7400 do
 local a,r=rnd()*6.284,rnd()^.62*505
 local x,y=512+r*cos(a),512+r*sin(a)
 local l=rnd(1,5)
 if rnd()<.19 and r>174 then
  dash(x,y,l+2,4,-.15);dash(x+.5,y-1,l,6,.85);dash(x+1,y-2,max(1,l-1),10,.65)
 else
  dash(x,y,l,rnd(6,10),-.1)
  if rnd()<.60 then dash(x+1,y+1,max(1,l-1),rnd(9,11),.1) end
 end
end
for i=1,145 do
 local x,y=rnd(295,730),rnd(295,730)
 for j=1,rnd(4,24) do
  x=x+rnd(1,2);y=y+(i%2==1 and -1 or 1)*rnd(0,1)
  dash(x,y,rnd(1,4),rnd(5,8),-.25)
  if rnd()<.62 then dash(x,y-1,rnd(1,4),rnd(9,11),.12) end
 end
end
-- The battle court bears the same enamel rose and sun as the gate.
local roseSun=dofile(root..'/RoseSun.lua')
roseSun(function(x,y,c,h)
 art:drawPixel(x,y,c)
 height[y*w+x]=h*.37
end,512,512,35,false)
local normal=Image(w,w,ColorMode.RGB)
for j=0,w-1 do for i=0,w-1 do
 local k=j*w+i
 local x=((height[k-1] or 0)-(height[k+1] or 0))*.29
 local y=((height[k-w] or 0)-(height[k+w] or 0))*.29
 local l=127/math.sqrt(1+x*x+y*y)
 normal:drawPixel(i,j,pc.rgba(floor(128+x*l),floor(128+y*l),floor(128+l),255))
end end
s.layers[1].name='Chalk and clay'
s.cels[1].image=art
local l=s:newLayer();l.name='Relief';s:newCel(l,s.frames[1],normal);l.isVisible=false
s:saveAs(root..'/PracticeGround.aseprite')
art:saveAs(root..'/T_RC2_Practice.png')
normal:saveAs(root..'/T_RC2_Practice_N.png')
s:close()
print('Practice yard ready')
