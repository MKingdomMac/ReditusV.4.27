-- Terrain artwork for the editable 100 cm tile grid. The material controls the scale of each layer independently.
-- R stores chipped pavers, G stores sand and shale, B stores drift coverage.
local dir=app.params.dir
local pc=app.pixelColor
local S=512
local floor,abs,cos,sin,sqrt,max,min=math.floor,math.abs,math.cos,math.sin,math.sqrt,math.max,math.min
local r=math.random
math.randomseed(73842)
local function cap(v) return max(0,min(255,floor(v+.5))) end
local function makeNoise(n)
 local g={}
 for i=0,n*n-1 do g[i]=r()-.5 end
 local function at(x,y) return g[(y%n)*n+(x%n)] end
 return function(u,v)
  local x,y=u*n/S,v*n/S
  local i,j=floor(x),floor(y)
  local a,b=x-i,y-j
  a=a*a*(3-2*a);b=b*b*(3-2*b)
  return (1-b)*((1-a)*at(i,j)+a*at(i+1,j))+b*((1-a)*at(i,j+1)+a*at(i+1,j+1))
 end
end
local f,g,h,k,q,z=makeNoise(4),makeNoise(8),makeNoise(18),makeNoise(36),makeNoise(73),makeNoise(157)
local function blend(u,v)
 return .44*f(u,v)+.26*g(u,v)+.17*h(u,v)+.11*k(u,v)+.08*q(u,v)+.044*z(u,v)
end
-- The broken courses fit around each other. Slightly different widths in every row.
local nx,ny=45,57
local X=S/nx
local Y=S/ny
local rows,blocks={},{}
for j=0,ny-1 do
 rows[j]={}
 for i=0,nx-1 do
  rows[j][i]=i*X+((j%2==1) and 4.5 or 0)+r(-2,2)
  blocks[j*nx+i]={lift=r(-21,21),cut=r(1,3),split=r(1,9),low=r(1,7),corner=r(1,4),slope=r(-3,3)*.054}
 end
end
local function edge(i,j) return rows[j%ny][i%nx]+floor(i/nx)*S end
local sand,relief,scatter,field={},{},{},{}
for y=0,S-1 do
 for x=0,S-1 do
  local p=y*S+x
  local speck=r(-9,9)
  field[p]=cap(125+295*blend(x,y))
  sand[p]=cap(132+speck+q(x,y)*18+z(x,y)*25+blend(x*2,y*2)*47)
  local u=x+1.4*h(x,y)+1.37*k(x,y)+1.1*q(x,y)
  local v=y+1.68*h(y,x)+1.41*k(y,x)+1.05*q(y,x)+.52*z(x,y)
  local j=floor(v/Y)
  local i=floor(u/X)
  while edge(i,j)>u do i=i-1 end
  while edge(i+1,j)<=u do i=i+1 end
  local b=blocks[(j%ny)*nx+(i%nx)]
  local left,right,top,bot=u-edge(i,j),edge(i+1,j)-u,v%Y,Y-v%Y
  local dx,dy=min(left,right),min(top,bot)
  local corner=dx+dy-b.cut*.72
  local side=min(dx,dy,corner)
  local v1=151+b.lift+speck+q(x,y)*24+z(x,y)*16
  if side<.50 then v1=69+r(-17,13) 
  elseif side<1.37 then
   if min(left,top)<min(right,bot) then v1=v1+46 else v1=v1-40 end
  elseif min(top,left)<2.2 and r()<.55 then v1=v1+19 end
  if b.split==1 and abs(left-2.5-.5*top)<.5 and bot>3 then v1=v1-45 end
  if b.low==1 then v1=126+(v1-126)*.46 end
  if b.corner==1 and left+bot<3.8 then v1=94+speck end
  if r()<.031 then v1=v1-r(12,44) end
  relief[p]=cap(v1)
 end
end
-- Small angular shale chips in loose groups. The shadows stay on the lower right.
local function dot(x,y,n)
 local index=(floor(y)%S)*S+floor(x)%S
 scatter[index]=n
end
local patterns={
 {'13','01'},
 {'231','110'},
 {'2341','1320',' 00 '},
 {' 332 ','34421','12200','  00 '},
 {'  342 ',' 34421','232211','11100 ',' 00   '},
 {'   433 ',' 344332','2423321','1322110',' 11000 '}}
local tint={56,87,134,176,212}
for j=1,320 do
 local x,y=r(1,S),r(1,S)
 for i=1,r(2,12) do
  local a=r()*6.283
  local u=x+cos(a)*r(0,17)
  local v=y+sin(a)*r(0,10)
  local pattern=patterns[1+floor(5.96*r()^3)]
  for t,line in ipairs(pattern) do
   for c=1,#line do
    local m=tonumber(line:sub(c,c))
    if m then dot(u+c,v+t,tint[m+1]+r(-5,5)) end
   end
  end
 end
end
-- Editable art and a packed, lossless texture used by the in-game material.
local art=Sprite(S,S,ColorMode.RGB)
local sandLayer=art.layers[1];sandLayer.name='Windblown dust'
local paveLayer=art:newLayer();paveLayer.name='Broken courses'
local chipLayer=art:newLayer();chipLayer.name='Chips'
local pave=Image(S,S);local base=Image(S,S);local chips=Image(S,S)
local atlas=Image(S,S)
local function ochre(v)
 return pc.rgba(cap(49+v*.97),cap(28+v*.835),cap(14+v*.59),255)
end
for y=0,S-1 do
 for x=0,S-1 do
  local p=y*S+x
  local mask=field[p]
  local sc=scatter[p]
  local value=sc and cap(.23*sand[p]+.77*sc) or sand[p]
  atlas:drawPixel(x,y,pc.rgba(relief[p],value,mask,255))
  base:drawPixel(x,y,ochre(sand[p]))
  pave:drawPixel(x,y,ochre(relief[p]))
  if sc then chips:drawPixel(x,y,ochre(sc)) end
 end
end
art.cels[1].image=base
art:newCel(paveLayer,1,pave)
art:newCel(chipLayer,1,chips)
art:saveAs(dir..'/CampPaving.aseprite')
atlas:saveAs(dir..'/T_RC2_CampPaving.png')
