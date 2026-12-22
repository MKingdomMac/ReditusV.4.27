-- Silk Hollow / juvenile Aranea. Native 40x40 animation, exported at integer 3x.
-- aseprite -b --script-param root=".../Spider" --script Aranea.lua
local root=app.params.root
local function path(file) return app.fs.joinPath(root,file) end
local pal={}
for key,value in ([[
X 000000 D 211426 V 3c2036 p 60303d b 874338 c a85b41
r c77950 h e39b5d s f8c678 g ffd447 a f99417 w fff2c5
t b98270 i d2b59e
]]):gmatch('(%w) (%x%x%x%x%x%x)') do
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
local function enlarge(im,factor)
  local scaled=Image(im.width*factor,im.height*factor)
  for q in scaled:pixels() do q(im:getPixel(q.x//factor,q.y//factor)) end
  return scaled
end
local preview=Sprite(4*120,120,ColorMode.RGB)
local contact=Image(720,480)
local bg=app.pixelColor.rgba(118,94,92,255)
contact:clear(bg)
for row,dir in ipairs({'South','East','North','West'}) do
  local sprite=Sprite(40,40,ColorMode.RGB)
  local layers={sprite.layers[1],sprite:newLayer(),sprite:newLayer(),sprite:newLayer()}
  for j,title in ipairs({'Far legs','Abdomen','Near legs','Face'}) do layers[j].name=title end
  local walk,idles=Image(720,120),Image(240,120)
  for n=0,7 do
    if n>0 then sprite:newEmptyFrame() end
    sprite.frames[n+1].duration=n<6 and .125 or .5
    local flat=Image(40,40)
    for i,im in ipairs(pose(dir,n)) do
      if n==0 and i==1 then layers[i]:cel(1).image=im
      else sprite:newCel(layers[i],n+1,im) end
      flat:drawImage(im)
    end
    local export=enlarge(flat,3)
    if n<6 then
      walk:drawImage(export,Point(n*120,0))
      contact:drawImage(export,Point(n*120,(row-1)*120))
      if row==1 then
        if n>0 then preview:newEmptyFrame();preview:newCel(preview.layers[1],n+1,Image(480,120)) end
        preview.frames[n+1].duration=.125
      end
      if row==1 then preview.layers[1]:cel(n+1).image:clear(bg) end
      preview.layers[1]:cel(n+1).image:drawImage(export,Point((row-1)*120,0))
    else idles:drawImage(export,Point((n-6)*120,0)) end
  end
  sprite:newTag(1,6).name='Walk';sprite:newTag(7,8).name='Idle'
  sprite:saveAs(path('Aranea'..dir..'.aseprite'))
  walk:saveAs(path('SpiderWalk'..dir..'.png'))
  idles:saveAs(path('SpiderIdle'..dir..'.png'))
  sprite:close()
end
contact:saveAs(path('Frames.png'))
preview:saveAs(path('Walk.gif'))
preview:close()
