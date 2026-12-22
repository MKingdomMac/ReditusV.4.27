local path=(app.params.root or ".").."/"
local board=Image(128*5,128*3)
local reel=Sprite(256*2,162*2)
local rl=reel.layers[1]
local cache={}
local function render(a,n)
 local im=Image(128,128)
 im:drawSprite(a,n)
 return im
end
for k,n in ipairs({"Silkweaver","EmberSkitter","Webbing"}) do
 local a=app.open(path..n..".aseprite")
 cache[k]={}
 for _,t in ipairs(a.tags) do
  local start=t.fromFrame.frameNumber
  local length=t.toFrame.frameNumber-start+1
  local sheet=Image(length*128,128)
  cache[k][t.name]={}
  for i=1,length do
   local fr=render(a,start+i-1)
   local r=fr:shrinkBounds()
   if r.x<=0 or r.y<=0 or r.x+r.width>=128 or r.y+r.height>=128 then error(n..t.name.." clipping "..i) end
   sheet:drawImage(fr,Point((i-1)*128,0))
   table.insert(cache[k][t.name],fr)
  end
  sheet:saveAs(path..(k==3 and n or n..t.name)..".png")
 end
 a:close()
 local keys=k==3 and {{"Webbing",2},{"Webbing",8},{"Webbing",12},{"Webbing",14},{"Webbing",19}} or {{"Idle",1},{"Walk",2},{"Attack",7},{"Attack",8},k==1 and {"Cast",9} or {"Dies",9}}
 for i,key in ipairs(keys) do board:drawImage(cache[k][key[1]][key[2]],Point((i-1)*128,(k-1)*128))end
end
board:resize{width=1280,height=768}
board:saveAs(path.."Lineup.png")
for n=1,64 do
 local im=Image(256,162)
 for y=0,161 do
  local v=math.floor(math.min(96,y)/12)
  if y>140 then v=9-math.floor((y-140)/5) end
  for x=0,255 do im:drawPixel(x,y,app.pixelColor.rgba(48+v*6,39+v*5,46+v*4,255)) end
 end
 for k=1,2 do
  local group=cache[k]
  local key=n<=16 and "Idle" or n<=32 and "Walk" or n<=48 and (k==1 and "Cast" or "Attack") or "Idle"
  local idx=1+((n-1)%16)%#group[key]
  if key=="Attack" then
   idx=({1,4,7,9,11,12,14})[n-32] or 0
   if idx==0 then key="Idle";idx=1+math.floor((n-40)/2) end
  end
  local frame=group[key][idx]
  im:drawImage(frame,Point((k-1)*128,24))
 end
 if n>=41 and n<=61 then
  local f=math.min(1,(n-41)/12)
  im:drawImage(cache[3].Webbing[n-40],Point(math.floor(-32+160*f),math.floor(-23+47*f-69*f*(1-f))))
 end
 im:resize{width=512,height=324}
 if n==1 then rl:cel(1).image=im else reel:newEmptyFrame();reel:newCel(rl,n,im)end
 reel.frames[n].duration=n<=16 and .10 or .06
end
reel:saveAs(path.."Spiders.gif")
reel:close()
-- Review a full-speed attack, recoil, frozen first idle frame and recovery.
local preview=Sprite(384,384)
local step=0
local function add(tag,i,duration)
 local im=Image(128,128)
 for y=0,127 do
  local l=math.floor(math.min(114,y)/9)
  if y>=112 then l=8-math.floor((y-112)/6) end
  for x=0,127 do im:drawPixel(x,y,app.pixelColor.rgba(36+l*5,34+l*4,45+l*3,255)) end
 end
 im:drawImage(cache[2][tag][i])
 im:resize{width=384,height=384}
 step=step+1
 if step==1 then preview.layers[1]:cel(1).image=im else preview:newEmptyFrame();preview:newCel(preview.layers[1],step,im)end
 preview.frames[step].duration=duration
end
for i=1,8 do add("Idle",i,.125) end
for i=1,14 do add("Attack",i,(i<8 or i==9) and .020 or .040) end
for i=1,5 do add("Idle",i,.125) end
for i=1,5 do add("Hit",i,.083) end
add("Idle",1,1.2)
for i=2,8 do add("Idle",i,.125) end
preview:saveAs(path.."EmberSkitter.gif")
preview:close()
