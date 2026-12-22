-- Aseprite preview. This reel is not imported. Unreal emits the trail in flight.
local path=(app.params.root or ".").."/"
local pc=app.pixelColor
local function round(x) return math.floor(x+.5) end
local function noise(x,y) return ((x*11+y*23+x*y*5)%61)/61 end
local min=math.min
local frames={}
for _,name in ipairs({"Idle","Cast"}) do
 local s=app.open(path..(name=="Idle" and "SpiderBoss.aseprite" or "SpiderBossCast.aseprite"))
 local tag=nil
 for _,t in ipairs(s.tags)do if t.name==(name=="Cast" and "PoisonBall" or "Idle") then tag=t end end
 assert(tag)
 frames[name]={}
 for i=tag.fromFrame.frameNumber,tag.toFrame.frameNumber do
  local a=Image(256,256)
  a:drawSprite(s,i)
  table.insert(frames[name],a)
 end
 s:close()
end
local b=app.open(path.."PoisonBall.aseprite")
local orb=Image(32,32)
orb:drawSprite(b,1)
b:close()
local W,H=550,440
local floor=Image(W,H,ColorMode.RGB)
local function bg(x,y,r,g,b) floor:drawPixel(x,y,pc.rgba(r,g,b,255)) end
for y=0,H-1 do for x=0,W-1 do
 local v=math.floor(9*(1-min(1,((x-246)/260)^2+((y-264)/227)^2))+.22*noise(x,y))
 if y>=341 then
  local n=noise(x//12,y//3)
  v=v+2-round((y-340)/18)+(n>.83 and 1 or 0)
 end
 bg(x,y,41+6*v,32+5*v,47+5*v)
end end
local preview=Sprite(W*2,608,ColorMode.RGB)
local stage=preview.layers[1]
local N=0
local function show(s,i,X,seconds)
 local im=floor:clone()
 for y=-25,25 do for x=-111,111 do
  if (x/110)^2+(y/11)^2<1 then
   local at=x+X+122
   if at>=0 and at<W then
    local t=im:getPixel(at,404+y)
    local f=((x/110)^2+(y/11)^2<.64) and .42 or .65
    im:drawPixel(at,404+y,pc.rgba(round(pc.rgbaR(t)*f),round(pc.rgbaG(t)*f),round(pc.rgbaB(t)*f),255))
   end
  end
 end end
 im:drawImage(frames[s][i],s=='Slam' and Point(X-64,0) or Point(X,160))
 if s=="Cast" and i>=14 then
  local cx=X+251+(i-14)*45
  local cy=290
  for k=1,math.min((i-14)*2,8) do
   local r=math.max(4,10-k)
   local drop=orb:clone()
   drop:resize{width=r,height=r}
   im:drawImage(drop,Point(cx-k*21,cy+((3*k+i)%9)-6))
  end
  im:drawImage(orb,Point(cx-16,cy-16))
 end
 im=Image(im,Rectangle(0,136,W,304))
 im:resize{width=W*2,height=608}
 N=N+1
 if N==1 then stage:cel(1).image=im
 else preview:newEmptyFrame();preview:newCel(stage,N,im) end
 preview.frames[N].duration=seconds
end
for i=1,8 do show("Idle",i,34,.125) end
for i=1,20 do show("Cast",i,34,.05) end
for i=1,8 do show("Idle",i,34,.125) end
preview:saveAs(path.."PoisonBall.gif")
preview:close()

