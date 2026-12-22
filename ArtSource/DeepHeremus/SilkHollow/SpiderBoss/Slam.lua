-- Spider Boss jump, hang and landing. Run aseprite -b --script Slam.lua next to the master.
local path=(app.params.root or ".").."/"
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

-- Jump and slam. Source is the layered SpiderBoss.aseprite, cel 1.
-- All frames have the same centre as the 256px keys. Extra space above the spider carries the arc.
local W,H=384,576
local function blank() return Image(W,H,ColorMode.RGB) end
local original=app.open(path.."SpiderBoss.aseprite")
local base=Image(256,256)
base:drawSprite(original,1)
original:close()
local function line(im,x,y,X,Y,w,v,dark)
 local dx,dy=X-x,Y-y
 local len=math.sqrt(dx*dx+dy*dy)
 for yy=floor(min(y,Y)-w-4),math.ceil(max(y,Y)+w+4) do
  for xx=floor(min(x,X)-w-4),math.ceil(max(x,X)+w+4) do
   local t=min(1,max(0,((xx-x)*dx+(yy-y)*dy)/(len*len)))
   local u,z=xx-x-dx*t,yy-y-dy*t
   local radius=w*(1-t)+v*t
   local r=math.sqrt(u*u+z*z)
   if r<=radius+2.3 then
    local side=(u+z*.55)/max(1,radius)
    local tone=1
    if r<=radius then
     tone=side<-.89 and 8 or side<-.6 and 10 or side<-.41 and 8 or side<-.23 and 7 or side<.03 and 6 or side<.44 and 5 or side<.72 and 4 or 3
     if t<.07 or t>.84 then tone=tone-1 end
     if t>.70 and t<.76 then tone=tone-2 end
     if t>.76 and t<.8 and side<.05 then tone=tone+1 end
     if dark then tone=math.floor(tone*.54) end
     tone=min(11,max(2,tone))
    end
    im:drawPixel(xx,yy,chitin[tone])
   end
  end
 end
end
-- Wingless jump. Offset X, altitude, knee fold, lift of chest relative to feet, foreleg extension.
local key={
 {0,0,0,0,0},{0,0,.1,-11,0},{0,0,.23,-28,0},{0,0,.26,-36,0},
 {3,0,.02,8,0},{8,44,0,13,0},{13,87,.17,7,0},{17,119,.5,1,0},
 {20,138,.87,0,0},{23,145,1,0,0},{24,146,1,0,0},{25,146,1,0,0},
 {26,145,1,0,0},{27,144,1,0,0},{28,143,1,0,0},{29,143,1,0,0},
 {30,145,.97,0,.1},{32,140,.75,1,.56},{35,116,.28,3,.9},{38,71,0,5,1},
 {40,0,.18,-32,.86},{39,0,.24,-43,.75},{36,0,.22,-36,.55},{30,0,.16,-21,.3},
 {22,0,.06,-6,.13},{12,0,.03,4,0},{5,0,0,2,0},{0,0,0,0,0}
}
-- Upper-leg attachment, knee and claw at rest, knee and claw in the air.
local legs={
 {38,139,45,205,54,237,23,176,65,183},
 {89,135,94,206,104,241,81,181,110,201},
 {159,139,170,199,180,234,188,178,149,195},
 {205,136,228,190,231,231,247,166,227,199},
 {20,135,24,195,36,242,4,172,35,187},
 {67,136,69,196,82,243,47,188,83,210},
 {130,135,154,204,169,246,157,174,125,209},
 {181,141,207,200,218,245,225,180,194,209}
}
local function pose(i)
 local off,alt,f,raise,punch=table.unpack(key[i])
 local back,body,front=blank(),blank(),blank()
 local x0,y0=64+off,160-alt-raise
 local frames={back,body,front}
 if i==1 or i==28 then body:drawImage(base,Point(64,160));return frames end
 -- Keep the etched shell, mandibles, two eyes and stinger. Redraw the eight legs below the joints.
 for p in base:pixels() do
  local x,y=p.x,p.y
  if pc.rgbaA(p())>0 and (y<136 or (x>=152 and y<144 and x<=198)) then
    body:drawPixel(x0+x,y0+y,p())
  end
 end
 for j,l in ipairs(legs)do
  local rear=j<5
  local im=rear and back or front
  local x,y,a,b,c,d,e,g,h,k=table.unpack(l)
  local sign=x<120 and -1 or 1
  local lift=alt>0 and f or 0
  local brace=alt==0 and max(-raise/36,0) or 0
  local thrust=x>=120 and punch or 0
  local kneeX=x0+round(a+(e-a)*f+sign*brace*7+thrust*11)
  local kneeY=y0+round(b+(g-b)*f+raise*.52-thrust*6)
  local toeX=x0+round(c+(h-c)*lift+sign*brace*12+thrust*22)
  local toeY=y0+round(d+(k-d)*lift+raise)
  local width=j==6 and 6 or j==8 and 5 or 4
  line(im,x0+x,y0+y-2,kneeX,kneeY,width,width-1,rear)
  line(im,kneeX,kneeY,toeX,toeY,width-1,.1,rear)
  if j==5 or j==7 then
   local ax=x0+x+(kneeX-x0-x)*.42
   local ay=y0+y+(kneeY-y0-y)*.42
   line(im,round(ax),round(ay),round(ax+sign*8),round(ay-6),1,0,true)
  end
 end
 local tail=alt>0 and f or 0
 line(back,x0+45,y0+130,x0+68,y0+157,10,9,false)
 line(back,x0+68,y0+157,x0+91,y0+round(171-tail*12),8,6,false)
 line(back,x0+91,y0+round(171-tail*12),x0+round(127+tail*4),y0+round(195-tail*38),6,0,false)
 return frames
end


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

local b=Sprite(W,H,ColorMode.RGB)
makePalette(b)
for j,n in ipairs{'Far legs and stinger','Chitin and mandibles','Near legs'} do
 local l=j==1 and b.layers[1] or b:newLayer();l.name=n
end
for i=1,#key do
 local ims=pose(i)
 if i>1 then b:newEmptyFrame() end
 for j,im in ipairs(ims)do
  local r=im:shrinkBounds()
  if r.width>0 then
   assert(r.x>1 and r.y>1 and r.x+r.width<W-1 and r.y+r.height<H-1,"clipped frame "..i.." "..tostring(r))
   if b.layers[j]:cel(i) then b.layers[j]:cel(i).image=im else b:newCel(b.layers[j],i,im)end
  end
 end
 b.frames[i].duration=.05
end
b:newTag(1,#key).name='Slam'
b:saveAs(path.."SpiderBossSlam.aseprite")
print("Slam master",#b.frames,#b.layers)
b:close()

