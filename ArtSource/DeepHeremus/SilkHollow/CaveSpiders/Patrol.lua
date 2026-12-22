-- Reuse the cave's original movement cadence, with distinct markings on both species.
local root=app.params.root or "."
local function path(file)return root.."/"..file end
local inks={
[[X 050713 D 171225 V 30253f p 51425b b 685369 c 94677b
r bc8490 h e8b8ad s 6be4d3 g ff7593 a da245b w fff4d6 t 6ac2b4 i dbf8ef o 14505a v 359b96]],
[[X 060612 D 291325 V 40202b p 73312d b 9d4228 c c96739
r fa8745 h ffbb62 s ffeb94 g 65ffed a 1b999f w fff7df t c75f44 i e4d5c1 o 5a2027 v e73620]]
}
for variant,name in ipairs({"Silkweaver","EmberSkitter"})do
local pal={}
for key,value in inks[variant]:gmatch('(%w) (%x%x%x%x%x%x)') do
  local v=tonumber(value,16)
  pal[key]=app.pixelColor.rgba(v>>16,(v>>8)&255,v&255,255)
end
local function p(img,x,y,c)
  if x>=0 and y>=0 and x<40 and y<40 and pal[c] then img:drawPixel(x,y,pal[c]) end
end
local function outline(img)
  local o=Image(40,40,ColorMode.RGB)
  for y=1,38 do for x=1,38 do if img:getPixel(x,y)~=0 then
    p(o,x-1,y,'X');p(o,x+1,y,'X');p(o,x,y-1,'X');p(o,x,y+1,'X')
  end end end
  o:drawImage(img)
  return o
end
local function stamp(im,x,y,rows,twin)
  for j,row in ipairs(rows) do for k=1,#row do
    local u=x+k-1
    local c=row:sub(k,k)
    p(im,u,y+j-1,c)
    if twin then p(im,39-u,y+j-1,c) end
  end end
end
-- Broad copper carapace and split chevron, lit along the upper rim.
local back={
'     rr ', '   crhhr','  brhhrr','  crrssc',' brcswhs','cbrshbch',
' prbcccb','bpcbrccb',' pbbbcbc',' Vpbbpbc','  Vppbpb','   VDppp','     VDV'}
local rump={
'     rr ', '   crhhr','  brhrcr',' crcssrc',' brswhsc','brshcbhs',
' pccrccb','bpbrcrbc',' pbccrcc','cpcbcbbc',' pbbbbpc',' Vbpbbpb',
' Vppbpbp','  Vppppb','   DpVpp','     VDV'}
local face={
'     c', '   crr','  bchc',' bcbcb','pXXbpp','pXwXXV','VXgaXV',
' VXXDp','  pbbV','  Xwi ','   i  '}
local profile={
'      crr  c   ','    bcrhhrrr   ','  brhrrhhscrb  ',' brhrcsshhrrcb ',
' crrchhcswhrrb ','brcccrrshcrrccb',' pbrcshcccrbccb','bpbbccrccbcbbpb',
' pcbbcrbbrcbpp ',' VppbbpbbpbpV  ','  VpVbpppVpD   ','   VDVppVD     ','      DV       '}
local snout={
'    c  ','  bcrr ',' crhhrc','pbccbbb','pbbXXXp','VppXwgX',' VVXaaX','  VpXXbp','   Vppb','    wi i','    i  '}
if variant==1 then
 back={'    bcrr','  bcrhhh',' brhhshv',' brhsoov','brcoovvc','crhvoocr','bridcrrc','bpbscvob',' pbbvovb',' Vpbbpbc','  Vppbpb','   VDppp','     VDV'}
 rump={'    bcrr','  bcrhhh',' brhhshv',' brhsoov','brcoovvc','crhvoocr','brivcrrc','bpbscvob',' pbvvovb','Vbbcoobr',' Vppbbbh',' Vbvcvbb','  Vbpbbp','  Vppppb','   DpVpp','     VDV'}
 profile={'     rrhhrv    ','   brhcshhhr   ',' bchhvvvbbcch  ','crrvoovccovvcb ',' crvoovchvovcb ','brchhvcbbrccbhb',' pbrvcoobrbbccb','bpbbcvvccbcbbrb',' pcbbcrbbrcbpp ',' VpsvbbpbpbpV  ','  VvsbbppVpD   ','   VDVppVD     ','      DV       '}
else
 back={'     vb ','    vhhb','   vsvro','  vhbbhr',' cbbvhcs','bbpvhocb',' prhvvbb','bppobbrb',' pvbbbpc',' Vpbbpbc','  Vppbpb','   VDppp','     VDV'}
 rump={'     vh ','    vhhr','   bsrrb','  vsvhrb',' crrbchb','brcvvhvs',' prhoorb','bpbrcrbc',' pbvhosc','cpcvbbrc',' pbbbvob',' Vbppbbb','  Vppbpp','  Vppppb','   DpVpp','     VDV'}
 profile={'    rh  c      ','   brhh rh     ','  vhbchvchrrh  ',' vorrhbbhhhrcb ',' orrvcvovvrrrb ','brbbbrrovcrbccb',' pbhhrccbchcccb','bpbbccrrcbccppb',' pcbbbpbobbbpp ',' Vppbpbbpbpp   ','   VpbppVpD    ','    VDDD       ','               '}
end
local function drawline(img,x,y,xx,yy,w,c,accent)
  local n=math.max(math.abs(xx-x),math.abs(yy-y),1)
  for j=0,n do
    local u=x+math.floor(.5+(xx-x)*j/n)
    local v=y+math.floor(.5+(yy-y)*j/n)
    local tone=j<n*.6 and c or accent
    p(img,u,v,tone)
    if w then
      if math.abs(xx-x)>math.abs(yy-y) then p(img,u,v+1,'p') else p(img,u+1,v,'p') end
    end
  end
end
-- Opposing groups of four feet carry the body in turn.
local function cadence(index,leg,side)
  local q=(index+3*((leg+side)%2))%6+1
  local lift=({0,2,2,0,0,0})[q]
  local shift=({-2,0,2,2,0,-2})[q]
  return lift,shift
end
local function leg(img,x,y,kx,ky,fx,fy,shade)
  local a=Image(40,40)
  drawline(a,x,y,kx,ky,true,shade and 'D' or 'V',shade and 'p' or 'b')
  drawline(a,kx,ky,fx,fy-1,true,shade and 'p' or 'c',shade and 'V' or 'b')
  p(a,kx,ky,shade and 'b' or 'h');p(a,kx+1,ky,shade and 'p' or 'r')
  p(a,fx,fy,'V');p(a,fx+1,fy,'D')
  img:drawImage(outline(a))
end
local function pose(dir,n)
  local images={Image(40,40),Image(40,40),Image(40,40),Image(40,40)}
  local far,body,near,head=table.unpack(images)
  local idle=n>=6
  local beat=n%6
  local bob=idle and (n==7 and -1 or 0) or ((beat==1 or beat==4) and -1 or 0)
  if dir=='South' or dir=='North' then
    local south=dir=='South'
    for side=0,1 do
      local function mirror(v) return side==0 and v or 38-v end
      for t,part in ipairs({{15,18,10,15,7,20},{14,19,8,18,4,24},{14,21,9,21,6,28},{15,23,12,23,11,30}}) do
        local l,d=cadence(beat,t,side)
        if idle then l,d=0,0 end
        local x,y,kx,ky,fx,fy=table.unpack(part)
        local z=math.floor(d*.5)*(south and 1 or -1)
        leg(far,mirror(x),y+bob,mirror(kx-(l>0 and 1 or 0)),ky+bob-math.floor(l/2),mirror(fx+z),fy+z-l,t<=1)
      end
    end
    if south then
      stamp(body,12,9+bob,back,true)
      stamp(head,14,17+bob,face,true)
    else
      stamp(body,12,10+bob,rump,true)
      stamp(head,16,26+bob,{' DpD','  VD'},true)
    end
  else
    local stride={{15,21,10,20,6},{18,22,16,21,14},{21,22,23,20,23},{24,22,29,22,32}}
    for layer=0,1 do
      for k,v in ipairs(stride) do
        local l,d=cadence(beat,k,layer)
        if idle then l,d=0,0 end
        local x,y,kx,ky,fx=table.unpack(v)
        local offset=layer==0 and 2 or 0
        leg(layer==0 and far or near,x,y+bob-offset,kx+math.floor(d*.5)+offset,ky+bob-math.floor(l/2)-offset,fx+d+offset,30-l-2*offset,layer==0)
      end
    end
    stamp(body,7,10+bob,profile)
    stamp(head,21,15+bob,snout)
  end
  images[2]=outline(body);images[4]=outline(head)
  if dir=='West' then for _,im in ipairs(images) do im:flip(FlipType.HORIZONTAL) end end
  return images
end

for row,dir in ipairs({'South','East','North','West'}) do
 local a=Sprite(64,64,ColorMode.RGB)
 local layers={a.layers[1],a:newLayer(),a:newLayer(),a:newLayer()}
 for j,title in ipairs({'Far legs','Abdomen','Near legs','Face'}) do layers[j].name=title end
 for n=0,7 do
  if n>0 then a:newEmptyFrame() end
  a.frames[n+1].duration=n<6 and .125 or .5
  for i,im in ipairs(pose(dir,n))do
   if n==0 and i==1 then layers[i]:cel(1).image=im;layers[i]:cel(1).position=Point(12,12)
   else a:newCel(layers[i],n+1,im,Point(12,12)) end
  end
 end
 a:newTag(1,6).name='Walk';a:newTag(7,8).name='Idle'
 a:saveAs(path(name..dir..'.aseprite'));a:close()
end
end
