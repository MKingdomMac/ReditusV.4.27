-- Run after CampPaving.lua. The red and green channels use different world UVs.
local dir=assert(app.params.dir)
local pc=app.pixelColor
local src=assert(Image{fromFile=dir..'/T_RC2_CampPaving.png'})
local w,h=src.width,src.height
assert(src.colorMode==ColorMode.RGB and w==512 and h==512)
local floor,sqrt=math.floor,math.sqrt
local function paver(c)
 -- A lower shoulder for cracks keeps painted highlights from becoming raised seams.
 local v=pc.rgbaR(c)/255
 local s=math.max(0,math.min(1,(v-.31)/.246))
 return s*s*(3-2*s)*.68+v*.32
end
local function sand(c) return pc.rgbaG(c)/255 end
local function bake(name,read,strength)
 local height={}
 for y=0,h-1 do
  for x=0,w-1 do height[y*w+x]=read(src:getPixel(x,y)) end
 end
 local function H(x,y) return height[(y%h)*w+(x%w)] end
 local normal=Image(w,h)
 local function channel(t) return floor(128+127*t+.5) end
 local accum,peak=0,0
 for y=0,h-1 do
  for x=0,w-1 do
   -- Wrapped Sobel derivatives. The material rotates +U and +V into world XY.
   local tl,tr,bl,br=H(x-1,y-1),H(x+1,y-1),H(x-1,y+1),H(x+1,y+1)
   local nx=(tl+bl-tr-br+2*(H(x-1,y)-H(x+1,y)))*strength/8
   local ny=(tl+tr-bl-br+2*(H(x,y-1)-H(x,y+1)))*strength/8
   local nz=1/sqrt(1+nx*nx+ny*ny)
   normal:drawPixel(x,y,pc.rgba(channel(nx*nz),channel(ny*nz),channel(nz),255))
   accum=accum+1-nz*nz
   peak=math.max(peak,1-nz*nz)
  end
 end
 normal:saveAs(dir..'/T_RC2_Camp'..name..'_N.png')
 print(name,'RMS tilt',sqrt(accum/(w*h)),'peak',sqrt(peak))
end
bake('Paving',paver,1.48)
bake('Sand',sand,1.65)
