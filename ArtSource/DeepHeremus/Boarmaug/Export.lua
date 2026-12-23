dofile(app.params.root.."/../CrownRiders/Pixel.lua")
local src=app.open(root..'Boarmaug.aseprite')
local function exportGif(keys,name)
 local a=Sprite(384,192,ColorMode.RGB)
 local n=0
 for _,k in ipairs(keys)do
  for _,t in ipairs(src.tags)do
   if t.name==k then
    for i=t.fromFrame.frameNumber,t.toFrame.frameNumber do
      local s=frame(src,i);n=n+1
      if n>1 then a:newEmptyFrame() end
      local cel=a:newCel(a.layers[1],n,s)
      a.frames[n].duration=src.frames[i].duration
    end
   end
  end
 end
 a:setPalette(src.palettes[1]);a:resize(768,384);a:saveAs(root..name..'.gif');a:close()
end
local show=canvas(768,192*3)
layer(show);box(0,0,768,576,rgb('beac90'))
local samples={1,12,16,17,34,36}
for j,i in ipairs(samples)do put(show,frame(src,i),(j-1)%2*384,((j-1)//2)*192) end
write(show,'Poses')
for _,t in ipairs(src.tags)do
 local count=t.toFrame.frameNumber-t.fromFrame.frameNumber+1
 local cols=math.min(count,4)
 local sheet=canvas(384*cols,192*((count+cols-1)//cols))
 for i=0,count-1 do put(sheet,frame(src,t.fromFrame.frameNumber+i),i%cols*384,(i//cols)*192)end
 write(sheet,t.name)
end
exportGif({'Idle','Bite','Idle','BoarBomb'},'Boarmaug')

