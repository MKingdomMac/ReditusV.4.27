-- Review the crowns together at one-to-one pixel scale.
local dir=app.params.dir
local demo=Sprite(768,192,ColorMode.RGB)
local sources={}
for j,key in ipairs({'GardenPear','BluffOak','SilverBirch','SaltPine'}) do
 sources[j]=app.open(dir..'/'..key..'.aseprite')
 assert(#sources[j].frames==16 and #sources[j].layers==2)
end
app.activeSprite=demo
for f=1,16 do
 local row=Image(768,192,ColorMode.RGB)
 for j,src in ipairs(sources) do
  local patch=Image(192,192,ColorMode.RGB)
  patch:drawSprite(src,f)
  row:drawImage(patch,Point((j-1)*192,0))
 end
 if f==1 then demo.cels[1].image=row else demo:newEmptyFrame();demo:newCel(demo.layers[1],f,row) end
 demo.frames[f].duration=(f%2==0) and .12 or .13
end
demo:saveAs(dir..'/Wind.gif')
