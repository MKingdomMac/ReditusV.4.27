-- Regenerate only the overworld crew. Use Battle/Build.lua for the combat art.
dofile(app.params.root.."/Axial.lua")
local labels={}
for _,ix in ipairs(order)do labels[#labels+1]=names[ix]end
local a,l=start(labels)
local n=0
for _,d in ipairs{'Front','Left','Right','Back'}do
 for _,m in ipairs{'Idle','Drive'}do
  local beg=n+1
  for i=0,(m=='Idle' and 5 or 7)do
   local ps=world(m,i,true,d)
   local layers={}
   for _,ix in ipairs(order)do layers[#layers+1]=ps[ix]end
   n=append(a,l,layers,m=='Idle' and .15 or .1)
   local c=frame(a,n);assert(same(c,merge(ps)))
   for _,ix in ipairs{6,10}do
    local crown=ps[ix];local b=crown:shrinkBounds()
    assert(b.width>12 and b.height>=8 and b.y>0)
    for y=b.y,b.y+b.height-1 do for x=b.x,b.x+b.width-1 do
     local q=crown:getPixel(x,y)
     if q~=0 then assert(q==c:getPixel(x,y),d.." crown hidden at "..n)end
    end end
   end
   local b=c:shrinkBounds()
   assert(b.x>=1 and b.y>=1 and b.x+b.width<=63 and b.y+b.height<=63,d.." edge "..n)
  end
  tag(a,d..m,beg,n)
 end
end
print(n,"overworld drawings, all 112 crowns clear")
save(a,'ScrapCrewWorld')
