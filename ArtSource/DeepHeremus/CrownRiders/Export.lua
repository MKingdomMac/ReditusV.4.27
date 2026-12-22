-- Export the current hand-editable Aseprite documents to Paper2D strips.
-- Preserve the original walker registration and use 50 ms ticks for mounted flipbooks.
dofile(app.params.root.."/Pixel.lua")
local rows={}
for _,key in ipairs{'ScrapCrew','ScrapCrewRearWheel','ScrapCrewWorld','FireFlask','FireFlaskArc'} do
 local a=app.open(root..key..'.aseprite')
 assert(#a.tags>0)
 local nf=0
 for _,t in ipairs(a.tags)do
  -- Keep the pivot and registration of the existing non-throw sprites.
  local w,h=a.width,a.height
  if key=='ScrapCrew' and t.name~='Throw' then w,h=192,160 end
  local st,en=t.fromFrame.frameNumber,t.toFrame.frameNumber
  local n=en-st+1;local cols=key=='ScrapCrewRearWheel' and 8 or key=='FireFlaskArc' and 9 or n
  local sheet=canvas(w*cols,h*math.ceil(n/cols))
  local durs={}
  for k=st,en do
   local d=a.frames[k].duration
   local dt=rnd(20*d)
   assert(dt>0 and math.abs(d-dt/20)<.002,"Use 50 ms increments in "..key.." / "..t.name)
   durs[#durs+1]=dt
   local c=frame(a,k)
   local b=c:shrinkBounds()
   local x,y=(a.width-w)//2,(a.height-h)//2
   assert(b.x>=x and b.y>=y and b.x+b.width<=x+w and b.y+b.height<=y+h,"Drawing exceeds export cell for "..t.name)
   if x~=0 or y~=0 then c=Image(c,Rectangle(x,y,w,h)) end
   assert(b.width>0 and b.height>0,"Empty drawing "..key..k)
   put(sheet,c,((k-st)%cols)*w,((k-st)//cols)*h)
   nf=nf+1
  end
  local group=key=='ScrapCrewRearWheel' and 'ScrapCrew' or key=='FireFlaskArc' and 'FireFlask' or key
  local file='Sheets/'..group..'_'..t.name
  write(sheet,file)
  local test=Image{fromFile=root..file..".png"}
  assert(same(sheet,test),file)
  rows[#rows+1]=group.."|"..t.name.."|"..table.concat(durs,",").."|"..w.."|"..h.."|"..cols
 end
 assert(nf==#a.frames);a:close()
 print("Verified strips",key,nf)
end
local a=app.open(root..'SlaveCrown.aseprite')
assert(#a.frames==12 and a.width==64 and a.height==64)
local legacy,strips=canvas(216,288),canvas(192,256)
local ref=Image{fromFile=root.."Original/SlaveCrown.png"}
local border={18,18,18,20,17,20,20,17,20,18,18,18}
for i=0,11 do
 local fr=frame(a,i+1)
 local x,y=i%3*72,i//3*72
 put(strips,fr,i%3*64,i//3*64);put(legacy,fr,x+4,y+8)
 for u=x,x+71 do for v=y+border[i+1],y+71 do
  local p,q=ref:getPixel(u,v),legacy:getPixel(u,v)
  assert(p==q or (pc.rgbaA(p)==0 and pc.rgbaA(q)==0),"Walker changed outside crown")
 end end
end
a:close()
write(legacy,"Sheets/SlaveCrown")
write(strips,"Sheets/SlaveCrown64")
write(scale(strips,3),"Previews/Walkers")
local out=assert(io.open(root.."Frames.txt","w"))
out:write(table.concat(rows,"\n").."\n");out:close()
print("Verified and exported",#rows,"timelines and original walker layout")
