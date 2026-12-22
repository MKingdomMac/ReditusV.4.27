-- Run from Aseprite in batch mode with --script-param out=... --script ColdHearth.lua
local out=app.params["out"] or app.fs.filePath(app.scriptPath)
local sprite=Sprite(64,64,ColorMode.RGB)
local name="T_DH_ShelterAsh"
local function newLayer(label,initial)
  local layer=initial and sprite.layers[1] or sprite:newLayer()
  layer.name=label
  return (initial and layer:cel(1) or sprite:newCel(layer,1)).image
end
local h={}
local function rgb(c)
  return app.pixelColor.rgba((c>>16)&255,(c>>8)&255,c&255,255)
end
local img=newLayer('Scorched soil',true)
local function dot(x,y,col,up)
  if x<0 or y<0 or x>=64 or y>=64 then return end
  img:drawPixel(x,y,rgb(col))
  h[y*64+x]=up
end
local rnd=1844
local function pick(n)
  rnd=(rnd*16807)%2147483647
  return 1+(rnd%n)
end
-- Coal, umber and warm dirt at the transition to the cave floor.
local char={0x17161b,0x252025,0x342928,0x44312d,0x563f35,0x6b4a37}
for y=0,63 do
 for x=0,63 do
  local u,v=x-31.5,y-31.5
  local a=math.atan(v,u)
  local d=math.sqrt(u*u+v*v)+.82*math.sin(a*7)+1.0*math.sin(a*3)+.58*math.cos(a*13)+(pick(7)-4)*.23
  if d<21.6 or (d<24 and pick(3)==1) then
    local tone=math.min(6,math.max(1,math.floor((d-15)*.53)+2+(pick(4)==1 and 1 or 0)))
    dot(x,y,char[tone],0)
  end
 end
end
img=newLayer('Cold ash')
-- Uneven, overlapping shelves of ash with a dark rim.
local function patch(cx,cy,w,b,c,z)
 for y=-b,b do
  for x=-w,w do
   if x*x/(w*w)+y*y/(b*b)<(1.00+(pick(5)-3)*.08) then dot(cx+x,cy+y,c,z) end
  end
 end
end
local ash={0x393337,0x524b50,0x746d70,0x979392,0xbab4aa,0xded6c5}
patch(32,32,14,14,ash[1],-.15)
patch(32,31,12,12,ash[2],-.2)
patch(32,31,11,10,ash[3],-.25)
for _,p in ipairs({{26,27,4,2},{30,24,5,2},{34,34,5,4},{38,29,3,4},{28,37,4,3},{39,35,2,2},{25,32,2,1}}) do
 patch(p[1],p[2],p[3],p[4],ash[4],.1)
end
for i=1,69 do
 local x,y=pick(22)+20,pick(22)+20
 if (x-32)^2+(y-32)^2<119 then
  local t=pick(5)
  dot(x,y,ash[t],t*.07)
  if pick(3)==2 then dot(x+1,y,ash[t],t*.07) end
 end
end
img=newLayer('Charcoal and cinders')
-- Split, carbonised sticks have dark cores and brittle silver edges.
local chips={
 ['X']=0x100f16,['b']=0x241f27,['m']=0x403944,['v']=0x69616a,['a']=0xbfb8ad,['w']=0xeee1c9
}
local heights={X=.09,b=.24,m=.65,v=.76,a=.62,w=.78}
local function draw(x,y,rows)
 for j,line in ipairs(rows) do
  for i=1,#line do
   local p=line:sub(i,i)
   if chips[p] then dot(x+i-1,y+j-1,chips[p],heights[p]) end
  end
 end
end
draw(22,26,{' vaa','mXmmva',' bXXbmv','  XbXXmva','    bXXbma','      bXbbm','       XXbma','        XXbmma','          bXXmva','            XbXXm','             bbX'})
draw(23,25,{'               wm','              mvaX','            vamXmb','           vmXXbX','           bXXmX','         vmbmXb','        awXXXb','      ammXbvX','     vmXbbXX','     XbXvX','   avbbXX','  mvXbXX','  bbXXm',' aXmvb',' bvX','  X'})
draw(34,21,{' mw','vmb',' aX',' vm','  bX','  am','   X'})
draw(21,33,{' bXvm',' mbXX','  vXb','  a'})
draw(35,37,{'   wa','  mv',' abX',' bX'})
draw(29,39,{'abmmv',' bXXm','   b'})
draw(29,23,{'va',' bX'})
for _,p in ipairs({{27,33},{33,27},{30,37},{39,36},{41,30},{34,40},{23,31},{28,25},{28,35},{25,38},{38,24}}) do
 dot(p[1],p[2],0xe0d9c8,.15)
end
-- Sparsely broken islands of soot outside the edging stones.
for _,p in ipairs({{11,19},{7,26},{6,34},{12,43},{18,50},{22,53},{36,55},{48,48},{55,40},{56,29},{53,19},{45,12},{31,9},{23,9},{16,14}}) do
 local x,y=p[1],p[2]
 patch(x,y,2+pick(2),1+pick(2),char[4],0)
 for i=1,6 do
  local px,py=x+pick(8)-4,y+pick(7)-4
  dot(px,py,char[pick(5)],.07)
 end
 if pick(3)>1 then draw(x-1,y-1,{' vm','bXb'}) else draw(x-1,y-1,{'v','Xb'}) end
end
draw(45,52,{'    v','  amb',' vXX',' b'})
draw(11,46,{'vmb',' XX'})
draw(26,57,{'a','bX'})
draw(51,13,{'mX'})
sprite:saveAs(app.fs.joinPath(out,name..'.aseprite'))
sprite:saveCopyAs(app.fs.joinPath(out,name..'.png'))
local nrm=Image(64,64,ColorMode.RGB)
local function ht(x,y) return h[y*64+x] or 0 end
for y=0,63 do
 for x=0,63 do
  local dx=(ht(x-1,y)-ht(x+1,y))*.52
  local dy=(ht(x,y-1)-ht(x,y+1))*.52
  local size=127/math.sqrt(1+dx*dx+dy*dy)
  nrm:drawPixel(x,y,app.pixelColor.rgba(math.floor(128+dx*size),math.floor(128+dy*size),math.floor(128+size),255))
 end
end
nrm:saveAs(app.fs.joinPath(out,name..'_N.png'))

