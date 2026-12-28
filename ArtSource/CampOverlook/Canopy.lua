-- Aseprite batch script for the four looping Paper2D crowns.
-- The garden pear uses the green pear silhouette from the camp. Branches and
-- leaf clusters on every tree have their own pivots, weight and response.
local dir=app.params.dir
local pc=app.pixelColor
local sin,cos,pi,abs=math.sin,math.cos,math.pi,math.abs
local min,max,floor=math.min,math.max,math.floor
local function round(x) return floor(x+.5) end
local r=math.random
local function palette(str)
 local p={}
 for c in str:gmatch('%x%x%x%x%x%x') do
  p[#p+1]=pc.rgba(tonumber(c:sub(1,2),16),tonumber(c:sub(3,4),16),tonumber(c:sub(5,6),16),255)
 end
 return p
end
local bark=palette('221728 35212a 503032 713b2b 904b2d b06d3e e39851 f2c578')
local white=palette('24202a 392e36 67453d 986949 b98768 deac77 f0cc8a fce6ae')
local colors={
 palette('11282a 1c3a30 294d2d 426131 517737 78913c 9bac48 b6c55a d7d667 f7dc8a'),
 palette('14262b 19372d 26492d 38552e 526a2f 6d8533 95a441 b6b84c d1cd62 f8db80'),
 palette('1c383d 234b40 326144 467445 698d40 86a245 a4b34b bed262 d9d976 f8e9a5'),
 palette('102731 173533 1f4736 2e563c 39683c 537e3c 739546 98aa58 b6c86e d4d984')}
local names={'GardenPear','BluffOak','SilverBirch','SaltPine'}
local W,H=192,192
local proof=Image(W*4,H,ColorMode.RGB)
local function ellipse(im,x,y,wx,wy,c)
 x=round(x);y=round(y);wx=round(wx);wy=round(wy)
 for j=-wy,wy do
  local e=round(wx*math.sqrt(1-j*j/max(1,wy*wy)))
  for i=max(0,x-e),min(W-1,x+e) do if j+y>=0 and j+y<H then im:drawPixel(i,j+y,c) end end
 end
end
local function grain(im,x,y,a,b,col)
 for j=0,b-1 do
  local k=round(x)+j%2
  local yy=round(y)+j
  if yy>=0 and yy<H then
   for i=max(k,0),min(k+a-1,W-1) do im:drawPixel(i,yy,col) end
  end
 end
end
local bmp,leaf,phase,kind,P
local function wind(x,y)
 local height=max(0,(181-y)/168)
 local bend=(sin(phase+.013*y)*4.2+sin(phase*2+.015*x)*1.3+1.1)*height^1.3
 return x+bend,y+.43*sin(phase+.045*x)*height
end
local function twig(a,b,c,p)
 local x,y=wind(a[1],a[2])
 local u,v=wind(b[1],b[2])
 local steps=max(1,math.ceil(math.sqrt((u-x)^2+(v-y)^2)))
 for pass=0,3 do
 for j=0,steps do
  local t=j/steps
  local w=a[3]+t*(b[3]-a[3])
  local px,py=x+t*(u-x),y+t*(v-y)
  if pass==0 then ellipse(bmp,px,py,w+.8,w+.8,p[1]) end
  if pass==1 and w>=1 then ellipse(bmp,px,py,w,w,p[c]) end
  if pass==2 and w>=1.6 then ellipse(bmp,px-w*.39,py,w*.55,w*.54,p[c+1]) end
  if pass==3 and w>=3 then ellipse(bmp,px-w*.62,py,w*.2,w*.38,p[c+2]) end
 end
 end
end
local function branch(p,c,...)
 local a={...}
 for j=2,#a do twig(a[j-1],a[j],c,p) end
end
local function trunk()
 local p=kind==3 and white or bark
 local girth=({9,12,6,7})[kind]
 local lean=({4,-7,2,1})[kind]
 branch(p,kind==3 and 5 or 3,{96,185,girth+2},{96,162,girth},{96+lean,130,girth*.84},{94,86,girth*.61},{102,45,2},{99,kind==2 and 36 or 18,1})
 for s=-1,1,2 do
  branch(p,3,{95,165,girth*.72},{96+s*girth,180,6},{96+s*(girth+10),186,2},{96+s*(girth+13),187,0})
  branch(p,4,{94+s*4,172,4},{97+s*6,184,3},{97+s*10,190,0})
 end
 for j=1,59 do
  local y=r(112,180)
  local h=(y-84)/96
  local x=96+lean*max(0,1-abs(y-130)/32)+r(-7,7)*h
  x,y=wind(x,y)
  grain(bmp,x,y,kind==3 and r(1,5) or r(1,2),kind==3 and r(1,2) or r(2,6),p[r(2,6)])
 end
 if kind==3 then
  branch(p,4,{95,185,3},{104,158,3},{111,104,2},{133,55,1})
  branch(p,3,{99,177,3},{84,134,3},{78,93,1},{62,60,1})
 end
end
-- One irregular crown made of individually lit fans of leaves.
local function crown(cx,cy,wx,wy,tone,density)
 local px,py=wind(cx,cy)
 local angle=phase*2+cx*.058+cy*.021
 local scale=math.min(1,wx/14)
 px=px+sin(angle)*1.35*scale
 py=py+cos(phase+cx*.066)*1.55*scale
 local function shade(q)return P[math.min(10,math.max(1,round(q)))] end
 ellipse(leaf,px,py+wy*.12,wx*.83,wy*.78,shade(tone-2))
 local bits={}
 for j=1,density do
  local a=r()*pi*2
  local rad=r()^.51
  local dx=rad*cos(a);local dy=rad*sin(a)
  local u=px+wx*dx
  local v=py+wy*dy+sin(phase+dx*2+cy)*rad*1.03
  local light=tone-dy*2.6-dx*1.1+r()*.9-.32
  local d=(r()*.58+.60)*(1-.26*rad)*max(2.45,scale*5.4)
  bits[#bits+1]={u,v,d,light,dx,dy}
 end
 table.sort(bits,function(a,b)return a[4]<b[4]end)
 for _,q in ipairs(bits) do
  local u,v,d,g=q[1],q[2],q[3],q[4]
  local h=max(1.5,d*(kind==4 and .49 or .64))
  ellipse(leaf,u,v+1,d+1,h+1,shade(g-1.8))
  ellipse(leaf,u,v,d,h,shade(g))
  for j=1,8 do
   local x,y=r(-5,5)/5,r(-4,4)/4
   local wobble=sin(phase*3+q[5]*1.4+j)*.85
   grain(leaf,u+d*x+wobble,v+h*y,r(1,3),r(1,2),shade(g-y*1.68+x*.3+r()-.4))
  end
  if g>5 and r(1,3)==1 then grain(leaf,u-d*.5,v-h-1,3,2,shade(g+2.1)) end
 end
end
local sets={
 {{97,34,18,22},{78,57,21,20},{116,61,25,21},{68,83,27,23},{129,84,23,18},{92,96,32,25},{99,63,25,19},{114,110,22,15},{62,110,17,16},{143,107,15,11}},
 {{89,55,36,23},{52,72,31,24},{134,68,33,21},{34,98,22,15},{72,102,33,19},{122,100,26,18},{153,93,22,18},{96,80,25,18},{56,117,16,10},{137,117,23,12}},
 {{98,34,14,22},{87,56,17,18},{119,65,15,22},{68,70,14,16},{85,86,21,20},{118,94,24,16},{74,111,14,22},{134,115,16,14},{106,50,17,15},{97,94,15,13}}
}

for id,name in ipairs(names) do
 kind=id;P=colors[id]
 local s=Sprite(W,H,ColorMode.RGB)
 s.filename=dir..'/'..name..'.aseprite'
 s.layers[1].name="Trunk and roots"
 local upper=s:newLayer()
 upper.name="Branches in wind"
 local sheet=Image(W*4,H*4,ColorMode.RGB)
 for frame=1,16 do
  math.randomseed(230+id)
  phase=(frame-1)*pi/8
  bmp=Image(W,H,ColorMode.RGB);leaf=Image(W,H,ColorMode.RGB)
  trunk()
  if kind==4 then
   for tier=0,8 do
    local w=12+5*tier
    local y=24+tier*13
    for sign=-1,1,2 do
     branch(bark,3,{96,y,4},{96+sign*w*.55,y+9,3},{96+sign*w,y+15,1})
    end
   end
   for tier=8,0,-1 do
    local w=12+tier*5
    local y=24+tier*13
    for k=-3,3 do
     crown(96+k*w*.31,y+abs(k)*5+r(-4,4),w*.28+3,8+tier*.5,5.8-tier*.22-k*.30,19)
    end
   end
   crown(98,22,8,16,6.2,41)
  else
   local p=kind==3 and white or bark
   for j,q in ipairs(sets[id]) do
    local x,y=q[1],q[2]
    local elbow=math.min(y+45,133)
    branch(p,kind==3 and 4 or 3,{96,math.min(elbow+20,149),3},{96+(x-96)*.49,elbow,4},{x,elbow-15,2},{x,y,1})
    branch(p,3,{x,elbow-15,2},{x+14,y+4,1},{x+16,y,0})
   end
   for j,q in ipairs(sets[id]) do
    local x,y,w,h=table.unpack(q)
    crown(x,y,w,h,3.65+1.6*(110-y)/90-.009*(x-90),math.ceil(w*h*.123)+26)
    for i=1,6 do
     local a=i*1.04+.8
     crown(x+cos(a)*w*.67,y+sin(a)*h*.8,w*r(30,56)/100,h*r(34,58)/100,4.1+1.8*(110-y)/90-.009*(x-90)-1.18*sin(a),18)
    end
   end
  end
  if frame==1 then s.cels[1].image=bmp else s:newEmptyFrame();s:newCel(s.layers[1],frame,bmp) end
  s:newCel(upper,frame,leaf)
  s.frames[frame].duration=.125
  local origin=Point(((frame-1)%4)*W,floor((frame-1)/4)*H)
  sheet:drawImage(bmp,origin);sheet:drawImage(leaf,origin)
  if frame==1 then proof:drawImage(bmp,Point((id-1)*W,0));proof:drawImage(leaf,Point((id-1)*W,0)) end
 end
 sheet:saveAs(dir..'/T_RC2_'..name..'.png')
 s:saveAs(s.filename)
end
proof:resize(1536,384)
proof:saveAs(dir..'/WindStudy.png')

