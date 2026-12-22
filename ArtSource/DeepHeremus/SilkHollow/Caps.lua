-- Aseprite, 64 x 64, RGBA. The last row is the foot of each Paper2D sprite.
-- Each cap has a separate silhouette and underside, with the stem behind.
local pal = {}
for c,hex in ([[
o 241728 k 421f2b v 6c2930 b a83a2d r e75a26 p ff862c
a ffb438 g ffda60 l fff09b w fffad9 h e59650 s ae6151
d 6a4348 f 33414b m 375b5c n 4c7b69 j 87a568 t c8be69
]]):gmatch('(%a) (%x%x%x%x%x%x)') do
  local v=tonumber(hex,16)
  pal[c]=app.pixelColor.rgba(v>>16,(v>>8)&255,v&255,255)
end
local function layer(s,name,first)
  local l=first and s.layers[1] or s:newLayer()
  l.name=name
  return (first and l:cel(1) or s:newCel(l,1)).image
end
-- DirectX tangent normals for the visible layer at each pixel.
-- Paper2D texture V grows downward. The gold painted highlights are not bumps.
local N
local function normal(x,y)
  local k=127.5/math.sqrt(1+x*x+y*y)
  return app.pixelColor.rgba(math.floor(128+x*k),math.floor(128+y*k),math.floor(128+k),255)
end
local neutral=normal(0,0)
local function paint(I,x,y,c,nx,ny)
  if x>=0 and y>=0 and x<64 and y<64 and pal[c] then
    I:drawPixel(x,y,pal[c])
    N:drawPixel(x,y,nx and normal(nx,ny) or neutral)
  end
end
local function line(I,x,y,xx,yy,c)
  local n=math.max(1,math.abs(xx-x),math.abs(yy-y))
  for i=0,n do paint(I,math.floor(x+.5+(xx-x)*i/n),math.floor(y+.5+(yy-y)*i/n),c) end
end
local dome={
'...........kkkkkkk...........',
'........kkkaggllggkkk........',
'......kkpggllwwllggaakk......',
'.....kragllwwlggagaaaprk.....',
'....kpgglaggggagggapprbbk....',
'...kpaggaappppaaallparrbvk...',
'..krpaallaprpppplggpprrbvk...',
'..kppagggprrrrrraprrrbbvvvk..',
'.krrpgppprrrbrrrbbbbbbvrrpvk.',
'.krprrrbrbblgbrbbbbbgapppagk.',
'kvbbrpppbbbabbbrrppaggglllalk',
'krrppagaappppaaaggllwwwllggak',
'kaglllwllgggglllwwwllggahhsvk',
'kllgggllwwwllggahhhhsphsvvvk.',
'.kvvshhhagahhspvsvvvskvvvkk..',
'..kkvvspssvvhhsvvkkkvkkkk....',
'....kkkkkvvvvkkkkkkk.........',
'.........kkkk................'}
local bell={
'........kkkkkkk........',
'......kkggglllakk......',
'.....kaglllwwlgpak.....',
'....kpglwllggggrrbk....',
'...kpggggaaapppprbk....',
'...kagapprpapprrrbvk...',
'..kpappgggprrrbrrbvk...',
'..kpppgllgbrrrbbbrrvk..',
'..kprrggaabrrbblpbbvk..',
'.kbrppaprbbbbvbabvrbvk.',
'.krprrrbbbgabvvbbrprvk.',
'.kbrrbbbbbapbvrrpggaak.',
'kprrppprbbrppaggllwwlgk',
'krppagggaagglwwllggahhk',
'kaggllwwwllllgahshsvvkk',
'kglgaghhggahsvvsvvkkk..',
'.kkvsssvvvspsvkkkk.....',
'...kkkvvvvvkkk.........',
'......kkkkk............'}
local function stamp(I,rows,x,y,scale,rev)
  local w=math.floor(#rows[1]*scale+.5)
  local h=math.floor(#rows*scale+.5)
  for j=1,h do
    local str=rows[math.floor((j-.5)*#rows/h)+1]
    for i=1,w do
      local k=math.floor((i-.5)*#rows[1]/w)+1
      if rev then k=#rows[1]-k+1 end
      local u,v=(i-.5)*2/w-1,(j-.5)/h
      local rim=(rows==bell and .77 or .71)+(rev and .09 or -.09)*u
      local underside=v>rim
      local nx=u*(underside and .48 or 1.04)
      local ny=underside and .8 or (v/rim-1)*1.2
      if math.abs(v-rim)<.05 then ny=.13 end
      paint(I,x+i-1-math.floor(w/2),y+j-h,str:sub(k,k),nx,ny)
    end
  end
end
local function fungus(I,base,foot,dx,height,size,kind,rev)
  local x,y=base+dx,foot-height
  local r=math.max(2,math.floor(3.9*size))
  for j=0,height+2 do
    local t=j/height
    local center=math.floor(base+t*dx+math.sin(t*math.pi)*(rev and 2 or -2)*size+.5)
    local a=r+math.floor(size*((t>.71 and t<.8) and 3 or (t<.22 and 2-8*t or 0)))
    for i=-a,a do
      local shade=math.abs(i)==a and 'o' or t<.13 and 'k' or
        i>=a-1 and 'v' or i>=a-2 and 'd' or i<0 and (t>.36 and 'g' or 'h') or 's'
      if t>.73 and t<.79 and math.abs(i)<a then shade='l' end
      if t>.84 and math.abs(i)<a then shade='g' end
      paint(I,center+i,foot-j,shade,i/a*.82,(t>.73 and t<.79) and -.28 or 0)
    end
  end
  stamp(I,kind,x,y+math.floor(4*size),size,rev)
end
local function fern(I,x,y,s,h)
  for i=0,h do
    local xx=x+s*math.floor((i/h)^1.5*h*.56)
    local yy=y-i
    paint(I,xx,yy,'m')
    paint(I,xx-s,yy,'f')
    if i%4==1 and i<h-1 then
      local r=math.floor(2+(h-i)*.24)
      for _,q in ipairs({-s,s}) do
        line(I,xx,yy,xx+q*r,yy-2,'o')
        line(I,xx,yy-1,xx+q*r,yy-3,'m')
        line(I,xx+q,yy-2,xx+q*r,yy-3,i>h*.48 and 'j' or 'n')
        paint(I,xx+q*r,yy-4,i>h*.56 and 't' or 'j')
      end
    end
  end
end
local designs={
  {'Lantern',{{12,-1,15},{44,1,19},{15,1,16}},
    {{35,60,4,36,1.15,dome},{19,61,-5,19,.78,bell,true},{45,62,5,12,.57,dome,true},{27,62,1,9,.5,dome}}},
  {'Bells',{{21,-1,25},{42,1,15},{50,1,11}},
    {{36,60,5,33,1.08,bell,true},{24,61,-5,21,.94,bell},{44,62,5,14,.65,dome},{14,62,-5,7,.43,bell,true},{31,63,2,11,.5,bell}}},
  {'Honey',{{13,-1,11},{27,-1,24},{44,1,23},{49,-1,14}},
    {{25,61,-5,28,1.19,dome,true},{40,61,4,19,.91,dome},{48,62,5,9,.54,bell,true},{15,62,-5,11,.61,dome},{32,63,1,7,.42,bell}}}
}
for _,d in ipairs(designs) do
  local s=Sprite(64,64,ColorMode.RGB)
  N=Image(64,64,ColorMode.RGB)
  N:clear(neutral)
  local back=layer(s,'Shade ferns',true)
  for _,b in ipairs(d[2]) do fern(back,b[1],62,b[2],b[3]) end
  local crown=layer(s,'Lanterns')
  for _,b in ipairs(d[3]) do fungus(crown,table.unpack(b)) end
  local front=layer(s,'Moss and rootlets')
  for i=4,59 do
    local y=63-((i*7)%13<3 and 1 or 0)
    line(front,i,y,i,63,'o')
    if (i*3)%7<4 then paint(front,i,y-1,'f') end
    if (i*11)%17<6 then
      local lean=i%2==0 and 1 or -1
      line(front,i,62,i+lean*2,y-3,'m')
      line(front,i,62,i+lean*2,y-4,'n')
      paint(front,i+lean*2,y-4,'j')
    end
  end
  fern(front,41,63,-1,8)
  fern(front,10,63,-1,8)
  local path=app.fs.joinPath(app.params.root,'T_DH_Silk'..d[1])
  s:saveAs(path..'.aseprite')
  s:saveCopyAs(path..'.png')
  N:saveAs(path..'_N.png')
  s:close()
end
