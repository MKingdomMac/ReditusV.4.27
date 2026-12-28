-- Scavenged utility festoons. Two centimetres per pixel.
local dir=app.params['out'] or app.fs.currentPath
local function tint(rgb) return app.pixelColor.rgba((rgb>>16)&255,(rgb>>8)&255,rgb&255,255) end
local p={}
for k,rgb in pairs{d=0x221926,w=0x4a2f2b,r=0x8f4d31,b=0x604337,c=0xb87c43,g=0x28515a,h=0x6b9493,a=0xd87332,o=0xffae44,y=0xffdc72,f=0xfff5ba,i=0xfffff6} do p[k]=tint(rgb) end
for j,v in ipairs{{280,31,2,7},{466,37,-1,11},{208,24,3,5},{562,40,-3,13}} do
 local W,sag,rise,n=table.unpack(v)
 local s=Sprite(W,72,ColorMode.RGB)
 local wire=s.cels[1].image
 s.layers[1].name="Tarred cable and ties"
 local lamps=s:newLayer()
 lamps.name="Brass sockets and amber glass"
 local pane=s:newCel(lamps,1,Image(W,72,ColorMode.RGB),Point(0,0)).image
 local function mark(im,x,y,key)
   if p[key] and x>=0 and x<W and y>=0 and y<72 then im:drawPixel(x,y,p[key]) end
 end
 local function stamp(im,x,y,rows)
  for dy,line in ipairs(rows) do for i=1,#line do mark(im,x+i-1,y+dy-1,line:sub(i,i)) end end
 end
 local function arc(x)
  local t=x/(W-1)
  return math.floor(6+t*rise+4*sag*t*(1-t)+.5)
 end
 for x=0,W-1 do
  local y=arc(x)
  mark(wire,x,y,x%7<3 and "b" or "w")
  mark(wire,x,y+1,"d")
  if x%32==8 or x%32==9 then mark(wire,x,y-1,"r") end
  if x<11 or x>=W-11 then mark(wire,x,y+2,"d");mark(wire,x,y+3,"w") end
 end
 for _,x in ipairs{6,W-10} do stamp(wire,x,arc(x)-2,{"ddd","crd","brd","crd","brd","ddd","..d"}) end
 for k=1,n do
  local x=math.floor((k-.5)*W/n+.5)
  local y=arc(x)
  local cord=({4,8,5,7,3,6})[(k+j)%6+1]
  stamp(wire,x-2,y-1,{"ddddd","wcrwd",".rdd."})
  for t=2,cord do mark(wire,x,y+t,"d");mark(wire,x-1,y+t,t%4==1 and 'r' or 'w') end
  local lamp={"..ddd..",".dghgd.",".dwbwd.","ddcrrdd","dffffyd","ayifiyo","oyffyyo",".oyyyo.","..oao.."}
  if (k+j)%3==0 then lamp={"..ddd..",".ddrdd.",".dcrwd.",".dwrrd.",".affya.","oyifiyo","oyfffyo",".oyyyo.","..oao.."} end
  stamp(pane,x-3,y+cord,lamp)
 end
 s:saveAs(app.fs.joinPath(dir,'LanternWire'..j..'.aseprite'))
 s:flatten()
 s:saveCopyAs(app.fs.joinPath(dir,'T_RC2_LanternWire'..j..'.png'))
 s:close()
end