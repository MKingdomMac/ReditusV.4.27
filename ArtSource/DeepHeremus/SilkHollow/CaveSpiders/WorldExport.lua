local path=(app.params.root or ".").."/"
local line=Image(64*4,128)
for row,name in ipairs({"Silkweaver","EmberSkitter"})do
 for j,dir in ipairs({"South","East","North","West"})do
  local a=app.open(path..name..dir..".aseprite")
  for _,t in ipairs(a.tags)do
   local start=t.fromFrame.frameNumber
   local strip=Image(64*(t.toFrame.frameNumber+1-start),64)
   for i=start,t.toFrame.frameNumber do strip:drawSprite(a,i,Point((i-start)*64,0)) end
   strip:saveAs(path..name..t.name..dir..".png")
  end
  line:drawSprite(a,1,Point((j-1)*64,(row-1)*64))
  a:close()
 end
end
line:resize{width=1024,height=512}
line:saveAs(path.."Patrol.png")
