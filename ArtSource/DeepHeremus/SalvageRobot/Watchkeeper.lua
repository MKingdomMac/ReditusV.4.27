-- Copper and sea-glass survey automaton. Run from Aseprite in batch mode.
local base=app.params["out"] or ".".."/"
local spr=Sprite(64,64,ColorMode.RGB)
local layer=spr.layers[1]
layer.name="Watchkeeper"
local pal={k="181321",j="302537",d="473746",h="775054",t="173942",u="24616a",v="37918a",w="68c4ac",x="aae2bf",b="935133",c="c77b3e",g="e7ab55",l="ffe598",m="987260",p="d3a573",e="fbe0aa",a="fff2cb",r="762539",s="bb3542",o="f65b4a",i="65ffea",f="d2ffef"}
for k,v in pairs(pal) do pal[k]=app.pixelColor.rgba(tonumber(v:sub(1,2),16),tonumber(v:sub(3,4),16),tonumber(v:sub(5),16),255) end
local im
local function box(x,y,X,Y,c)
  for row=y,Y do for col=x,X do im:drawPixel(col,row,pal[c]) end end
end
local function oval(x,y,r,s,c)
  for i=-s,s do local h=math.floor(r*math.sqrt(1-i*i/((s+.45)^2))+.25) box(x-h,y+i,x+h,y+i,c) end
end
local function bits(x,y,lines)
  for n,l in ipairs(lines) do for k=1,#l do local ch=l:sub(k,k) if pal[ch] then box(x+k-1,y+n-1,x+k-1,y+n-1,ch) end end end
end
local function draw(frame)
 im=Image(64,64,ColorMode.RGB)
 oval(31,60,23,2,"k")
 for side=0,1 do
  local x=20+side*21
  box(x-4,45,x+5,57,"k") box(x-2,48,x+3,54,"h") box(x-2,51,x+3,52,"j")
  oval(x,56,8,5,"k") box(x-7,56,x+7,59,"k")
  oval(x,55,6,3,"t") box(x-5,55,x+3,57,"u") box(x-4,54,x+1,55,"v") box(x-4,55,x-2,55,"w")
  box(x-5,59,x+5,59,"d") box(x+3,55,x+4,57,"c")
 end
 oval(31,41,14,11,"k")
 oval(31,41,12,9,"b") oval(31,40,11,8,"g")
 box(22,40,40,48,"p") box(23,40,38,45,"e")
 box(22,47,40,49,"j") box(23,47,39,47,"h")
 box(28,47,34,50,"b") box(29,47,33,49,"g") box(30,48,32,49,"j")
 bits(27,38,{"..kkkk...","kkkookkk.","ksoorssok","kosrrsrrk","krrsosork",".ksrsrrk.","..krrkk..","..uwkuv.."})
 local y=frame==2 and 1 or 0
 for side=0,1 do
  local x=13+side*36
  oval(x,42,6,10,"k") box(x-3,40,x+3,46,"d")
  box(x-3,43,x+3,44,"j") box(x-2,43,x-2,44,"h")
  oval(x,49,6,5,"k") oval(x,49,4,3,"d")
  box(x-3,48,x,49,"h") box(x,50,x+1,52,"j")
  box(x-5,45,x+5,47,"k") box(x-4,45,x+4,46,"c") box(x-3,45,x,46,"g")
  oval(x,37+y,7,6,"k") oval(x,37+y,5,4,"u") oval(x-1,36+y,4,3,"v")
  box(x-3,34+y,x,35+y,"w") box(x-4,39+y,x+4,40+y,"t")
  box(x-4,40+y,x+3,40+y,"g") box(x-3,41+y,x+4,41+y,"b")
 end
 bits(1,28+y,{"...kkkkkk.....kk","....kossskkkkksk",".....ksoosssosrk","......kssssssrrk","...kkksrrssrrkk.","..kssrrrkkkkk...","..kkkkkk........"})
 oval(31,33+y,16,5,"k") oval(31,33+y,14,3,"r")
 box(21,33+y,39,34+y,"s") box(25,35+y,33,35+y,"o")
 box(17,32+y,22,35+y,"o") box(18,35+y,23,36+y,"s")
 box(40,6+y,42,12+y,"k") box(41,6+y,41,11+y,"c")
 oval(41,4+y,4,4,"k") oval(41,4+y,2,2,"s") box(40,3+y,41,4+y,frame==3 and "o" or "l")
 oval(31,20+y,19,14,"k") oval(31,19+y,17,12,"b")
 oval(31,18+y,16,10,"u") oval(30,17+y,15,9,"v")
 box(23,10+y,37,11+y,"w") box(21,12+y,26,13+y,"w") box(22,12+y,23,13+y,"x")
 box(30,8+y,33,15+y,"b") box(30,8+y,32,15+y,"g") box(30,9+y,31,12+y,"l")
 for side=0,1 do
  local x=13+side*36
  oval(x,23+y,5,7,"k") oval(x,23+y,3,5,"b") oval(x,22+y,2,4,"g")
  box(x-1,20+y,x,22+y,"l") box(x-1,24+y,x+1,25+y,"b")
 end
 oval(31,23+y,15,9,"h") oval(31,22+y,15,8,"p") oval(31,22+y,14,8,"e")
 box(18,16+y,43,23+y,"e") box(19,16+y,30,17+y,"a")
 box(19,19+y,43,26+y,"k") box(21,18+y,41,27+y,"k") box(24,27+y,38,28+y,"k")
 box(21,20+y,41,24+y,"t") box(23,19+y,38,20+y,"u")
 box(22,23+y,40,26+y,"k")
 for n=0,1 do
  local x=25+11*n
  if frame==3 then box(x-1,23+y,x+2,23+y,"i") else
   box(x-1,21+y,x+2,25+y,"t") box(x,21+y,x+2,25+y,"i") box(x,21+y,x+1,23+y,"f")
  end
 end
 box(28,30+y,34,30+y,"b") box(30,30+y,32,30+y,"l")
 return im
end
local sheet=Image(192,64,ColorMode.RGB)
for n=1,3 do
 local img=draw(n)
 local fr=n==1 and spr.frames[1] or spr:newEmptyFrame()
 fr.duration=({0.8,0.6,0.1})[n]
 if n==1 then spr.cels[1].image=img else spr:newCel(layer,fr,img,Point(0,0)) end
 sheet:drawImage(img,Point(64*(n-1),0))
end
spr:saveAs(base.."Watchkeeper.aseprite")
sheet:saveAs(base.."T_DH_Watchkeeper.png")

