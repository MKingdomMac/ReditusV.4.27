local root=(app.params.root or ".").."/"
local targets={"T_Twisted_Eagle_Idle","T_Twisted_Eagle_Walk_Forward","T_Twisted_Eagle_Attack","T_Twisted_Eagle_Hit","T_Twisted_Eagle_Dead","T_Eagleflappingwings"}
local labels={"Idle","Walk","Attack","Hit","Dead","Wings"}
local fps={10,10,10,15,7,8}

local board=Image(3*170,2*170)
board:clear(app.pixelColor.rgba(107,101,89,255))
local reel=Sprite(170*2,170*2)
local a=0
for _,n in ipairs{"Perch","PerchWings"} do
 local s=app.open(root..n..".aseprite")
 for _,tag in ipairs(s.tags)do
  local j=1
  while j<=#labels and labels[j]~=tag.name do j=j+1 end
  local w=s.width
  local len=tag.toFrame.frameNumber-tag.fromFrame.frameNumber+1
  local sheet=Image(2*len*w,2*w)
  for i=1,len do
   local m=tag.fromFrame.frameNumber+i-1
   local f=Image(w,w);f:drawSprite(s,m)
   local bounds=f:shrinkBounds()
   if bounds.x==0 or bounds.x+bounds.width==w then print("check edge",n,tag.name,i,bounds) end
   if i==({2,6,5,5,7,11})[j] then board:drawImage(f,Point((j-1)%3*170,(j-1)//3*170+170-w)) end
   f:resize{width=w*2,height=w*2}
   sheet:drawImage(f,Point((i-1)*w*2,0))
   if not (j==1 and i>8) then
    local preview=Image(340,340)
    preview:clear(app.pixelColor.rgba(109,99,90,255))
    preview:drawImage(f,Point(w==128 and 44 or 0,340-w*2))
    a=a+1
    if a>1 then reel:newEmptyFrame();reel:newCel(reel.layers[1],a,preview)else reel.layers[1]:cel(1).image=preview end
    reel.frames[a].duration=s.frames[m].duration
   end
  end
  sheet:saveAs(root..targets[j]..".png")
 end
 s:close()
end
board:resize{width=1530,height=1020};board:saveAs(root.."Plates.png")
reel:saveAs(root.."Perch.gif");reel:close()
