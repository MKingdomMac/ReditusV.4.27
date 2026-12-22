-- Export an existing layered SpiderBoss.aseprite file. Leaves the master untouched.
local path=(app.params.root or ".").."/"
local pc=app.pixelColor
local function round(x) return math.floor(x+.5) end
local function noise(x,y) return ((x*11+y*23+x*y*5)%61)/61 end
local min=math.min
local b=app.open(path.."SpiderBoss.aseprite")
assert(b and b.width==256 and b.height==256)
local sizes={Idle=8,Walk=8,Attack=32,Hit=10,Dies=9}
local frames={}
assert(#b.tags==5 and #b.frames==67)
for _,tag in ipairs(b.tags) do
 local name=tag.name
 local first,last=tag.fromFrame.frameNumber,tag.toFrame.frameNumber
 assert(last-first+1==sizes[name] and not frames[name],name)
 local sheet=Image(256*sizes[name],256,ColorMode.RGB)
 frames[name]={}
 for i=first,last do
  local f=Image(256,256,ColorMode.RGB)
  f:drawSprite(b,i)
  local r=f:shrinkBounds()
  assert(r.width>0 and r.x>=2 and r.y>=2 and r.x+r.width<=254 and r.y+r.height<=254,name.." frame bounds "..i)
  frames[name][i-first+1]=f
  sheet:drawImage(f,Point((i-first)*256,0))
 end
 sheet:saveAs(path.."SpiderBoss"..name..".png")
 print("Aseprite tag exported",name,first,last)
end
b:close()
-- Keep all the extra vertical space. The slam uses the same centre at one pixel per unit.
local s=app.open(path.."SpiderBossSlam.aseprite")
assert(s and s.width==384 and s.height==576 and #s.frames==28 and s.tags[1].name=='Slam')
frames.Slam={}
local grid=Image(384*14,576*2,ColorMode.RGB)
for i=1,28 do
 local f=Image(384,576,ColorMode.RGB)
 f:drawSprite(s,i)
 local r=f:shrinkBounds()
 assert(r.width>0 and r.x>=2 and r.y>=2 and r.x+r.width<=382 and r.y+r.height<=574,"Slam "..i)
 frames.Slam[i]=f
 grid:drawImage(f,Point(((i-1)%14)*384,((i-1)//14)*576))
end
grid:saveAs(path.."SpiderBossSlam.png")
s:close()
print("Aseprite tag exported","Slam",1,28)
-- Make the demonstration reel at 2x nearest-neighbor. The game sheets stay native.
local W,H=492,440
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
local preview=Sprite(W*2,H*2,ColorMode.RGB)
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
 im:resize{width=W*2,height=H*2}
 N=N+1
 if N==1 then stage:cel(1).image=im; im:saveAs(path.."SpiderBoss.png")
 else preview:newEmptyFrame();preview:newCel(stage,N,im) end
 preview.frames[N].duration=seconds
end
for i=1,8 do show('Idle',i,28,.125) end
for i=1,24 do show('Walk',1+(i-1)%8,28+5*i,.050) end
for i=1,32 do show('Attack',i,148,.05) end
for i=1,28 do show('Slam',i,148,.05) end
for i=1,24 do show('Walk',1+(24-i)%8,148-5*i,.050) end
for i=1,8 do show('Idle',i,28,.125) end
preview:saveAs(path.."SpiderBoss.gif")
preview:close()

