-- Run from the boss source folder. Released on frame 14 by PaperZD.
local path=(app.params.root or ".").."/"
local px=app.pixelColor
local col={}
for a in ("190e27 38214a 273754 105651 1a8852 4cbe49 99e944 d3fb57 f6ffa0 fffff4"):gmatch("%x%x%x%x%x%x")do
 local k=tonumber(a,16)
 col[#col+1]=px.rgba(k>>16,(k>>8)&255,k&255,255)
end
local function dot(im,x,y,r,c)
 for v=-r,r do for u=-r,r do
  if u*u+v*v<=r*r+.22*r and x+u>=0 and x+u<im.width and y+v>=0 and y+v<im.height then im:drawPixel(x+u,y+v,col[c])end
 end end
end
local function ball(im,x,y,r)
 for dy=-r,r do for dx=-r,r do
  local f=(dx/r)^2+(dy/r)^2
  if f<=1.015 then
   local l=((dx+r*.28)/r)^2+((dy+r*.38)/r)^2
   local c=f>.83 and 1 or f>.73 and 3 or f>.63 and 5 or l<.055 and 9 or l<.22 and 8 or l<.42 and 7 or l<.64 and 6 or l<1.05 and 5 or 4
   if f>.49 and f<.74 and dx+dy<0 then c=8 end
   im:drawPixel(x+dx,y+dy,col[c])
  end
 end end
 if r>5 then
  local k=math.floor(r*.36)
  dot(im,x-k,y-k,math.ceil(r*.125),10)
  dot(im,x+k,y+1,math.floor(k*.45),4)
  dot(im,x+k,y,math.floor(k*.36),7)
  dot(im,x+1,y+k,1,9)
  dot(im,x-k-1,y+1,1,6)
 end
end
local orb=Sprite(32,32,ColorMode.RGB)
orb.layers[1].name='Poison Ball'
local im=Image(32,32)
ball(im,16,16,15)
orb.layers[1]:cel(1).image=im
orb:saveAs(path.."PoisonBall.aseprite")
orb:close()
local b=app.open(path.."SpiderBoss.aseprite")
local s=Sprite(256,256,ColorMode.RGB)
s.layers[1].name="Underbody strike"
local l=s:newLayer()
l.name="Venom gathering at the tip"
local pos={{74,183},{73,183},{72,183},{72,183},{71,182},{71,182},{71,182},{185,151}}
for i=1,20 do
 if i>1 then s:newEmptyFrame()end
 local body=Image(256,256)
 body:drawSprite(b,28+i)
 if i==1 then s.layers[1]:cel(i).image=body else s:newCel(s.layers[1],i,body)end
 if i>=6 and i<=13 then
  local fx=Image(256,256)
  local x,y=table.unpack(pos[i-5])
  ball(fx,x,y,i-3)
  s:newCel(l,i,fx)
 end
 s.frames[i].duration=.05
end
s:newTag(1,20).name='PoisonBall'
s:saveAs(path.."SpiderBossCast.aseprite")
s:close();b:close()

