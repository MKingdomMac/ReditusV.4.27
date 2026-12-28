-- Aseprite sources for four collectable root silhouettes. One pose per frame.
local target=app.params.dir
local s=Sprite(64,40,ColorMode.RGB)
s.filename=target.."/WastelandRoots.aseprite"
s.layers[1].name="Bark, splits and exposed grain"
local palette={'251a22','3b2426','58312a','774234','94583d','b4774d','db9b5c','f4c578','442630','6c3e30','bc7749'}
local colors={}
for i,k in ipairs(palette) do
 colors[i]=app.pixelColor.rgba(tonumber(k:sub(1,2),16),tonumber(k:sub(3,4),16),tonumber(k:sub(5,6),16),255)
end
-- Each knot carries its own thickness. The feet dip into the dirt and the main root arches out again.
local shapes={
 {{{3,33,1},{10,29,2},{17,30,3},{24,21,4},{32,18,5},{39,23,4},{46,28,3},{52,29,2},{59,34,1}},
  {{22,23,3},{18,16,2},{18,10,1.4},{15,6,.4}},{{18,15,1},{12,14,1},{8,10,.4}},
  {{34,19,3},{41,14,2},{43,9,1},{51,5,.45}},{{42,12,1},{51,12,1},{55,9,.35}},
  {{46,27,2},{49,21,1.5},{56,19,.35}},{{21,25,2},{26,31,1},{32,34,.45}}},
 {{{5,34,1},{11,28,2},{22,25,4},{32,22,5},{42,22,3},{48,27,2},{57,31,1}},
  {{23,24,3},{27,16,3},{25,8,2},{27,4,.5}},{{26,15,2},{20,11,1},{13,11,.3}},
  {{40,24,2},{47,18,2},{50,10,.5}},{{45,20,1},{55,22,1},{60,19,.3}},
  {{31,23,3},{36,28,2},{34,32,.6}},{{14,28,2},{8,23,.6}}},
 {{{2,30,.4},{9,27,1.6},{18,27,2.8},{29,30,3},{40,24,4},{49,24,2.5},{58,31,.6}},
  {{40,22,3},{39,16,2.5},{33,11,2},{32,4,.6}},{{36,14,2},{44,9,1.4},{48,9,.5}},
  {{18,27,2.4},{14,20,2},{7,17,.35}},{{15,20,1},{19,17,.55}},{{45,24,2},{51,17,1},{57,18,.3}},
  {{31,28,2},{27,22,2},{30,18,.5}}},
 {{{5,34,.6},{16,29,2},{23,22,3.5},{32,21,5},{40,26,3.5},{49,27,2},{57,33,.5}},
  {{27,22,3},{23,16,2},{12,13,1.4},{7,8,.5}},{{17,14,1.2},{16,9,.4}},
  {{32,21,3.5},{36,13,2.5},{33,6,1.4},{34,3,.5}},{{36,15,2},{45,12,1.4},{52,5,.6}},
  {{19,27,2},{14,24,1},{7,25,.3}},{{41,26,2},{45,21,1.6},{51,20,.4}},{{33,22,3},{28,30,1.3},{26,33,.55}}}}
local out=io.open(target.."/RootPixels.json","w")
out:write('{"colors":["'..table.concat(palette,'","')..'"],"frames":[')
local sheet=Image(128,80,ColorMode.RGB)
for id,paths in ipairs(shapes) do
 if id>1 then s:newEmptyFrame();out:write(',') end
 local img=Image(s.spec)
 local pixels={}
 local function dab(x,y,r,edge)
  local a=math.ceil(r+1)
  for j=-a,a do for i=-a,a do
   local d=i*i+j*j
   if d<=(r+(edge and 1.08 or .08))^2 and x+i>0 and x+i<63 and y+j>0 and y+j<39 then
    local n=(x+i)*41+(y+j)*89+(x+i)*(y+j)*7+id*11
    local v=math.max(2,math.min(8,math.floor(4.1+(i*.48-j*.9)/r*2.96+(n%5)*.18)))
    if n%13==0 and v>4 then v=v-2 end
    if (y+j)>29 then v=math.max(2,v-1) end
    local index=(y+j)*64+x+i
    if edge then pixels[index]=1 else pixels[index]=math.max(v,pixels[index] or 1) end
   end
  end end
 end
 for _,edge in ipairs({true,false}) do
  for _,pts in ipairs(paths) do for j=2,#pts do
   local p,q=pts[j-1],pts[j]
   local steps=math.max(math.abs(q[1]-p[1]),math.abs(q[2]-p[2]))
   for a=0,steps do
    local t=a/steps
    dab(math.floor(p[1]*(1-t)+q[1]*t+.5),math.floor(p[2]*(1-t)+q[2]*t+.5),p[3]*(1-t)+q[3]*t,edge)
   end
  end end
 end
 -- Break up the bright spine with bark checks and knotted occlusion.
 for i=1,85 do
  local n=(i*293+id*7)%2560
  if pixels[n] and pixels[n]>3 then
   pixels[n]=2
   if pixels[n+65] and pixels[n+65]>3 then pixels[n+65]=3 end
  end
 end
 local rows={}
 for y=0,39 do
  local str=''
  for x=0,63 do
   local v=pixels[y*64+x] or 0
   str=str..string.format('%x',v)
   if v>0 then img:drawPixel(x,y,colors[v]) end
  end
  table.insert(rows,'"'..str..'"')
 end
 out:write('['..table.concat(rows,',')..']')
 sheet:drawImage(img,Point(((id-1)%2)*64,math.floor((id-1)/2)*40))
 if id==1 then s.cels[1].image=img else s:newCel(s.layers[1],id,img) end
end
out:write(']}');out:close()
s:saveAs(target.."/WastelandRoots.aseprite")
sheet:saveAs(target.."/WastelandRoots.png")
sheet:resize(768,480)
sheet:saveAs(target.."/RootStudy.png")

