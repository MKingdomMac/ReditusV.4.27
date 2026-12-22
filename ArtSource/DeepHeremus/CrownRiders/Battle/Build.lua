-- Native side-view cels. The second attack gets 64 pixels of travel to either side of the pivot.
dofile(app.params.root.."/Battle/Turn.lua")
local function rep(n,d)local t={};for i=1,n do t[i]=d end;return t end
local moves={
 {'Idle',rep(6,3)},{'Drive',rep(8,2)},
 {'Throw',{2,2,3,1,2,4}},
 {'Hit',{1,1,2,1,1,2}},{'Down',{2,2,2,3,3,5}}}
local shiftX={0,-1,-3,-4,-3,1,8,16,24,32,41,49,56,60,61,61}
local function run(turn)
 local labels={}
 for i=1,turn and #castLayers or 18 do labels[i]=castLayers[i]end
 if not turn then labels[18]="Impact and motion";labels[19]="Passenger | left hand on shoulder" end
 local wide,tall=turn and 320 or 256,turn and BH or 192
 local a,l=start(labels,wide,tall)
 local n=0
 for _,row in ipairs(turn and {{'RearWheel',{2,2,2,2,1,1,1,1,1,1,1,1,1,3,2,2}}} or moves)do
  local beg=n+1
  for i,ticks in ipairs(row[2])do
   local layers=turn and sweep(i-1) or battlePose(row[1],i-1)
   local composite=flatten(layers)
   local b=composite:shrinkBounds()
   local oc=0;local count=0
   for _,ix in ipairs{9,16,22,25}do
    local cl=layers[ix];local bb=cl:shrinkBounds()
    if bb.width>0 then
     count=count+1
     for pix in cl:pixels(bb)do if pix()~=0 and composite:getPixel(pix.x,pix.y)~=pix()then oc=oc+1 end end
    end
   end
   if count~=2 or oc>0 or b.x<1 or b.y<1 or b.x+b.width>=composite.width or b.y+b.height>=composite.height then
    print('CHECK',row[1],i-1,b.x,b.y,b.x+b.width,b.y+b.height,count,oc)
   end
   local frames={}
   for k=1,#labels do
    frames[k]=canvas(wide,tall)
    put(frames[k],layers[k],turn and 64+shiftX[i] or (wide-composite.width)//2,(tall-composite.height)//2)
   end
   n=append(a,l,frames,ticks/20)
   local actual=frame(a,n)
   if turn then actual=Image(actual,Rectangle(64+shiftX[i],0,BW,BH))
   elseif composite.width~=wide then actual=Image(actual,Rectangle(32,16,BW,BH))end
   assert(same(actual,composite))
  end
  tag(a,row[1],beg,n)
  print(row[1],n-beg+1)
 end
 save(a,turn and 'ScrapCrewRearWheel' or 'ScrapCrew')
end
if app.params.only~='turn' then run(false) end
if app.params.only~='side' then run(true) end
