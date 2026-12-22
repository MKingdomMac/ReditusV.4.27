-- Use Aseprite -b --script Earth.lua. Noise is periodic, with a shared edge field.
local dir=app.params.root or app.fs.filePath(debug.getinfo(1,'S').source:sub(2))
local min,max,floor=math.min,math.max,math.floor
local function byte(n) return min(255,max(0,floor(n+.5))) end
local function rgb(a,b,c) return app.pixelColor.rgba(byte(a),byte(b),byte(c),255) end
local function at(x,y) return 1+x%64+(y%64)*64 end
local function palette(s)
  local lut={}
  for k in s:gmatch('%x%x%x%x%x%x') do
    local v=tonumber(k,16)
    table.insert(lut,rgb((v>>16)&255,(v>>8)&255,v&255))
  end
  return function(q) return lut[max(1,min(#lut,floor(q)))] end
end
local earth=palette('422d31 553736 65453d 704e41 795645 875f4c 926c54 9e775f ab8564 bd936f cca579')
local chip=palette('39292c 4a3735 5e4941 725c4e 836d5c 9d886f b9a380 d6c298')
local function noise(x,y,s,seed)
  local function sample(i,j)
    local k=i%(64//s)+127*(j%(64//s))+947*seed
    for n=1,2 do k=((k ~ (k>>16))*0x45d9f3b)&0xffffffff end
    return ((k ~ (k>>16))&0xffff)/32768-1
  end
  local function smooth(t) return t*t*(3-2*t) end
  local i,j=x//s,y//s
  local u,v=smooth(x%s/s),smooth(y%s/s)
  local function row(r) return sample(i,r)*(1-u)+sample(i+1,r)*u end
  return (1-v)*row(j)+v*row(j+1)
end
local function tile(id,name)
  local S=Sprite(64,64,ColorMode.RGB)
  S.layers[1].name='Packed clay'
  local soil=S.layers[1]:cel(1).image
  local function layer(title)
    local l=S:newLayer()
    l.name=title
    return S:newCel(l,1,Image(64,64),Point(0,0)).image
  end
  local grit,stones=layer('Grit and scuffs'),layer('Shale chips')
  local h,gravel={},{}
  local seed=id*911+28
  local function rand(n)
    seed=seed*16807%2147483647
    return seed%n
  end
  for y=0,63 do for x=0,63 do
    local f=min(1,max(0,(min(x,y,63-x,63-y)-1)/9))
    local function field(s)
      return noise(x,y,s,s+13)*(1-f)+noise(x,y,s,s+id*57)*f
    end
    local g=field(1)
    local q=field(16)*.54+field(8)*.39+field(4)*.28+field(2)*.23+g*.12
    local val=5.8+3.1*q+({0,.45,-.51,-.32})[id]*f
    soil:drawPixel(x,y,earth(val))
    if g<-.88 or g>.91 then grit:drawPixel(x,y,earth(val+g*1.7)) end
    h[at(x,y)]=q
    gravel[at(x,y)]=0
  end end
  local motifs={{'65','32'},{'74','421'},{'675','542','21 '},{' 76 ','6542','3421',' 11 '},{' 776 ','65543',' 3211'}}
  for n=1,({10,5,24,16})[id] do
    local x0,y0=8+rand(47),8+rand(47)
    for k=1,2+rand(4) do
      local x,y=x0+rand(9)-4,y0+rand(9)-4
      local pat=motifs[k==1 and 3+rand(3) or 1+rand(3)]
      for j,row in ipairs(pat) do for i=1,#row do
        local c=tonumber(row:sub(i,i))
        if c then
          local a,b=x+i-2,y+j-2
          stones:drawPixel(a,b,chip(c))
          -- A chip has a broad top, a bevel and a shallow contact groove.
          -- Overpainting a chip must not accumulate extra height.
          gravel[at(a,b)]=({-.18,-.08,.24,.48,.67,.74,.76})[c]
        end
      end end
    end
  end
  local function path(s) return app.fs.joinPath(dir,'T_DH_Silk'..name..s) end
  S:saveAs(path('.aseprite'))
  S:saveCopyAs(path('.png'))
  local N,O=Image(64,64),Image(64,64)
  for y=0,63 do for x=0,63 do
    -- Periodic Sobel normals, with broad soil relief and smaller, sharper stone bevels.
    local function height(i,j)
      local k=at(i,j)
      return .41*h[k]+.54*gravel[k]
    end
    local function slope(u,v)
      local function row(a,b)
        return height(a-v,b+u)+2*height(a,b)+height(a+v,b-u)
      end
      return (row(x-u,y-v)-row(x+u,y+v))*.25
    end
    local dx,dy=slope(1,0),slope(0,1)
    local f=127.5/math.sqrt(dx*dx+dy*dy+1)
    N:drawPixel(x,y,rgb(127.5+dx*f,127.5+dy*f,127.5+f))
    local k=at(x,y)
    local dry=max(239,min(255,251-4*h[k]-9*gravel[k]))
    O:drawPixel(x,y,rgb(231+26*h[k]+24*min(0,gravel[k]),dry,0))
  end end
  N:saveAs(path('_N.png'))
  O:saveAs(path('_ORM.png'))
  S:close()
end
for i,n in ipairs({'Earth','Silt','Scree','Loam'}) do tile(i,n) end
