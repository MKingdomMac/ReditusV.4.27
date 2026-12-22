-- Assemble the indexed drawings and light passes into editable exposed cels
local root = app.params.out
local dir = app.params.cache
local first = 0
local layers = {"Court", "Armour", "Head", "Crystal", "Atmosphere"}
local s = Sprite(480,270,ColorMode.RGB)
local a = s.layers[1]
a.name=layers[1]
for i=2,#layers do
  local b = s:newLayer()
  b.name=layers[i]
end
for frame=0,65 do
  local f = s.frames[1]
  if frame>0 then f=s:newEmptyFrame() end
  f.duration=(math.floor((frame+1)*1000/24+.5)-math.floor(frame*1000/24+.5))/1000
  for k,v in ipairs(layers) do
    local img=Image{fromFile=app.fs.joinPath(dir,v..string.format('%03d.png',frame))}
    if frame==0 and k==1 then s.cels[1].image=img else s:newCel(s.layers[k],f,img,Point(0,0)) end
  end
end
for _,v in ipairs({{1,16,"Brace"},{17,31,"Turn"},{32,43,"Settle"},{44,66,"Breath"}}) do
   local tag=s:newTag(v[1],v[2])
   tag.name=v[3]
end
s:saveAs(app.fs.joinPath(root,"Defiance.aseprite"))
print("Cels",#s.cels,"Frames",#s.frames,"Layers",#s.layers)

