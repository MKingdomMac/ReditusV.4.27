-- Run with Aseprite -b --script-param dir=<CampOverlook> --script Trades.lua
-- Author exterior sheets separately so the original indoor and landscape UVs stay intact.
local dir=assert(app.params.dir)..'/'
local pc=app.pixelColor
local rgba,F,R,abs,min,max,sin,cos,sqrt=pc.rgba,math.floor,math.random,math.abs,math.min,math.max,math.sin,math.cos,math.sqrt
math.randomseed(50773)
local size=2048
local function read(name) return Image{fromFile=dir..'T_RC2_'..name..'.png'} end
local court,town=read('Court'),read('Town')
local art=Sprite(size,size,ColorMode.RGB)
local atlas,N,E=Image(art.spec),Image(art.spec),Image(art.spec)
N:clear(rgba(128,128,255,255)); E:clear(rgba(0,0,0,255))
local rects={}
local function commit(name,img,x,y)
 local l=art.layers[1]
 if #l.cels>0 then l=art:newLayer() end
 l.name=name
 art:newCel(l,1,img,Point(x,y))
 atlas:drawImage(img,Point(x,y))
end
commit('Trades | original trim and cutouts',town,0,0)
commit('Stone | original chapel and window surrounds',court,0,1024)
N:drawImage(read('Court_N'),Point(0,1024));E:drawImage(read('Court_E'),Point(0,1024))
local mix=read('DwellingRelief')
for y=0,1023 do for x=0,1023 do
 local v=mix:getPixel(x,y)
 if pc.rgbaA(town:getPixel(x,y))>0 then
  local r,g,k=pc.rgbaR(v),pc.rgbaG(v),pc.rgbaB(v)
  local len=sqrt(max(0,127*127-(r-128)^2-(g-128)^2))
  N:drawPixel(x,y,rgba(r,g,F(128+len),255))
  if k>0 then E:drawPixel(x,y,rgba(k,k,k,255)) end
 end
end end
local function ramp(s)
 local a={}
 for c in s:gmatch('%x%x%x%x%x%x') do a[#a+1]=rgba(tonumber(c:sub(1,2),16),tonumber(c:sub(3,4),16),tonumber(c:sub(5,6),16),255) end
 return a
end
local sand=ramp('291c27 48303a 65423f 81564b 946651 ab785b bf8f67 d6a878 e6ba88 f1d19c fce3b6')
local stone=ramp('271d29 402936 55363b 674443 78504a 8d6356 a47b64 b98e70 cda47f e4bc92 f4d4a1')
local plum=ramp('181223 281c2a 392635 51333e 6b4545 865549 a46a52 bd8762 e6af75 f7cf92')
local teal=ramp('161220 201c2c 242638 263645 294952 30606a 448183 68a49b 97c1a4 d9dcaf')
local blue=ramp('16111e 1c1927 272133 2e2c40 3f4152 535667 746d71 988483 b9a18b e2c2a4')
local iron=ramp('160f1e 241a2a 302232 403040 563f43 785649 946955 b58760 e3b074 ffd898')
local rust=ramp('150f1b 291623 411d26 602829 833529 9b422b bf5d31 d78148 ed9b58 ffd18c')
local grain=ramp('160f1b 2e1823 43202a 582b2b 72382b 8e492e a8592e c27b40 e19d54 f3c577')
local cloth=ramp('140e1a 2b1321 431525 631d2d 822331 9e3134 bd453b d15d43 e79355 f4c989')
local red=ramp('220f22 480e26 6b0e2a 95102c b61a31 db2733 f34a3e ff7851 ffb560 ffd580')
local brass=ramp('271521 451f26 65342b 90502f b57539 df983e f5b44e ffd774 ffe699 fff7ca')
local ink=blue[1]
local function tone(a,n) return a[min(#a,max(1,F(n)))] end
local function shade(c,v)
 return rgba(min(255,F(pc.rgbaR(c)*v)),min(255,F(pc.rgbaG(c)*v)),min(255,F(pc.rgbaB(c)*v)),pc.rgbaA(c))
end
local name,ox,oy,w,h,im,H,M
local function start(n,x,y,W,A)
 assert(x+W<=size and y+A<=size,n)
 for key,r in pairs(rects) do assert(x>=r[1]+r[3] or x+W<=r[1] or y>=r[2]+r[4] or y+A<=r[2],key..' overlaps '..n) end
 name,ox,oy,w,h=n,x,y,W,A
 rects[n]={x,y,W,A}
 im=Image(w,h,ColorMode.RGB);H={};M={}
end
local function P(x,y,c,z,e)
 x=F(x+.5);y=F(y+.5)
 if x<0 or x>=w or y<0 or y>=h then return end
 im:drawPixel(x,y,c)
 local k=y*w+x
 H[k]=z or .7;M[k]=e or 0
end
local function B(x,y,a,b,c,z,e)
 for j=0,b-1 do for i=0,a-1 do P(x+i,y+j,c,z,e) end end
end
local function L(x,y,a,b,c,z,e)
 local len=max(1,math.ceil(max(abs(a-x),abs(b-y))))
 for k=0,len do P(x+(a-x)*k/len,y+(b-y)*k/len,c,z,e) end
end
local function finish()
 commit(name,im,ox,oy)
 for y=0,h-1 do for x=0,w-1 do
  local k=y*w+x;local t=H[k]
  if t then
   local dx=((x>0 and H[k-1] or t)-(x<w-1 and H[k+1] or t))*.44
   local dy=((y>0 and H[k-w] or t)-(y<h-1 and H[k+w] or t))*.44
   local q=127/sqrt(1+dx*dx+dy*dy)
   N:drawPixel(x+ox,y+oy,rgba(F(128+dx*q),F(128+dy*q),F(128+q),255))
   local v=M[k] or 0
   E:drawPixel(x+ox,y+oy,rgba(v,v,v,255))
  end
 end end
end
local function rivet(x,y,a)
 B(x-1,y-1,4,4,ink,1.5);B(x,y,2,2,a[6],1.9);P(x,y,a[9],2.1)
end
local function joint(x,y,d)
 local path={{0,0},{3,2},{1,5},{5,8},{4,10},{7,12}}
 for k=1,#path-1 do
  local u,v=path[k],path[k+1]
  L(x+u[1]*d+1,y+u[2],x+v[1]*d+1,y+v[2],stone[7],.79)
  L(x+u[1]*d,y+u[2],x+v[1]*d,y+v[2],stone[2],.34)
 end
end
-- Individual dressed stones. Courses stay 16 px tall. The unequal ends hide beneath the cornices.
local function wall(storey,corner)
 local a=corner and sand or stone
 B(0,0,w,h,a[2],.23)
 for y=h-16, -15,-16 do
  local x=corner and 0 or -R(6,29)
  while x<w do
   local b=corner and w or R(26,47)
   local v=R(5,7)+(corner and 1 or 0)
   if not corner and R(1,9)==1 then v=4 end
   local z=.81+R(0,10)*.026
   B(x+1,y+1,b-2,14,a[v],z)
   B(x+2,y+1,b-4,1,a[v+2],z-.14)
   B(x+1,y+3,1,9,a[v+1],z-.13)
   B(x+2,y+13,b-3,2,a[v-1],z-.12)
   B(x+b-2,y+2,1,11,a[v-2],z-.24)
   B(x+3,y+2,R(7,b-9),1,a[v+1],z+.06)
   for j=1,4 do
    local xx,yy=x+R(3,b-10),y+R(4,11)
    local k=R(2,6);local c=tone(a,v+(j%2==0 and -1 or 1))
    B(xx,yy,k,1,c,z-.04);B(xx+1,yy-1,F(k/2),1,c,z-.04)
   end
   if R(1,3)==1 then
    local n=x+R(4,b-8)
    B(n,y+1,4,1,a[3],.25);B(n+1,y+2,2,1,a[4],.51);B(n+1,y+3,3,1,tone(a,v+2),.85)
   end
   if R(1,15)==1 then joint(x+R(11,b-9),y+1,R(0,1)*2-1) end
   if corner then
    B(3,y+2,2,11,a[v-1],.83);B(w-6,y+2,2,11,a[v-2],.72)
    B(6,y+2,1,11,tone(a,v+2),1.05)
   end
   x=x+b
  end
 end
 for y=0,h-1 do for x=0,w-1 do
  local top=(y<6 and .66 or y<14 and .83 or y<21 and .93 or 1)
  local edge=min(x,w-1-x)
  local side=corner and (edge<3 and .66 or 1) or (edge<22 and .65 or edge<30 and .78 or edge<39 and .90 or 1)
  local base=(storey==1 and h-y<16+5*sin(x*.062) and .68 or h-y<6 and .85 or 1)
  if top*base*side<1 then im:drawPixel(x,y,shade(im:getPixel(x,y),top*base*side)) end
 end end
 if not corner then
  for j=1,11 do
   local x=R(0,w-16)
   for k=0,R(3,10) do
    local len=R(13,35)+F(6*sin(k*.7))
    for v=2,len do im:drawPixel(x+k,v,shade(im:getPixel(x+k,v),.72+.25*v/len)) end
   end
  end
 end
end
local py=4
for i,v in ipairs({194,203,259,142}) do
 for _,r in ipairs({{'Face',1028,397},{'Flank',1430,387},{'Quoin',1824,42},{'Return',1872,38}}) do
  start(r[1]..i,r[2],py,r[3],v);wall(i,r[2]>1818);finish()
 end
 py=py+v+6
end
-- A 59-pixel leaded rose. The small pennants still use RoseSun's 15-pixel stamp.
local function polygon(points,c,z,e)
 for y=0,h-1 do
  local xs={}
  for i=1,#points,2 do
   local j=i+2;if j>#points then j=1 end
   local a,b=points[i+1],points[j+1]
   if (a<=y and b>y) or (b<=y and a>y) then
    xs[#xs+1]=points[i]+(points[j]-points[i])*(y-a)/(b-a)
   end
  end
  table.sort(xs)
  for j=1,#xs,2 do for x=math.ceil(xs[j]),F(xs[j+1]) do P(x,y,c,z,e) end end
 end
end
start('Vesper rose',830,1605,59,59)
for y=0,58 do for x=0,58 do
 if (x-29)^2+(y-29)^2<=29^2 then P(x,y,red[1],.97) end
end end
local function petal(shape,lite,light)
 polygon(shape,red[light],.46,91)
 polygon(lite,red[light+2],.61,125)
end
petal({10,13,17,5,24,1,35,1,43,6,49,14,36,11,29,10,21,11,15,15},
      {13,11,19,5,28,2,34,3,39,6,30,5,22,7},5)
petal({9,15,20,19,27,28,23,38,22,47,10,41,3,33,1,24,4,17},
      {3,23,6,17,11,17,17,21,12,20,8,22,7,28,9,35,5,31},4)
petal({36,13,48,16,53,17,57,23,56,33,51,41,42,47,46,33,44,24},
      {43,16,51,18,55,23,55,29,52,34,51,24,49,21},5)
petal({8,42,19,47,30,46,43,40,39,51,33,57,25,57,17,53},
      {14,47,23,50,34,46,40,43,35,49,27,52,21,52},4)
petal({15,16,23,12,31,12,37,16,42,23,42,32,38,35,35,24,26,19,21,20},
      {18,16,24,13,30,13,34,16,27,15,22,18},6)
petal({11,23,17,24,23,28,28,33,38,37,35,41,27,44,20,42,14,36},
      {12,25,18,26,26,34,35,37,32,39,24,37,18,32},5)
petal({22,23,27,21,33,23,36,30,33,34,28,33,23,27,28,26,31,29,31,25},
      {24,23,29,22,34,25,33,29,30,25},6)
for _,v in ipairs({{19,6},{24,14},{6,20},{18,28},{49,19},{26,50},{29,23}}) do
 L(v[1],v[2],v[1]+2,v[2]-1,red[9],.8,141)
end
finish()
-- Local hinge straps and a rebated shadow around the chapel entrance.
start('Chapel hardware',413,1541,160,217)
for _,s in ipairs({-1,1}) do
 local x=80+34*s
 for _,y in ipairs({155,186}) do
  B(x-(s>0 and 16 or 0),y,17,3,iron[2],1.3)
  L(x,y,x-14*s,y,iron[6],1.4)
  P(x-16*s,y+1,brass[7],1.8)
  P(x-3*s,y+1,brass[6],1.8)
 end
 for y=165,195 do P(x+s,y,grain[2],.58) end
end
for i=0,3 do L(36+i*23,204,45+i*23,204,sand[9],1.28) end
finish()
-- Folded metal panels, overlapping courses and thread-by-thread leather repairs.
local function rod(x,y,xx,yy,d,a,v)
 local vertical=abs(yy-y)>abs(xx-x)
 for j=0,d-1 do
  local dx,dy=vertical and j or 0,vertical and 0 or j
  L(x+dx,y+dy,xx+dx,yy+dy,(j==0 or j==d-1) and ink or tone(a,v+(j==1 and 2 or j==d-2 and -1 or 0)),j==0 and 1.02 or 1.29)
 end
 for j=1,F((abs(xx-x)+abs(yy-y))*.28) do
  local t,i=R(1,98)*.01,R(1,d-2)
  B(x+t*(xx-x)+(vertical and i or 0),y+t*(yy-y)+(vertical and 0 or i),vertical and 1 or R(1,5),vertical and R(1,5) or 1,tone(a,v+R(-1,1)),1.28)
 end
end
local function patch(x,y,b,d,k)
 local a=k%2==0 and cloth or grain
 B(x-1,y+2,b+4,d+2,ink,.65)
 for u=0,b-1 do for v=0,d-1 do
  local q=5+(u<3 and 1 or u>b-5 and -1 or 0)+F(.74*sin(u*.3)+.49*sin((v-u)*.16)+.8)
  P(x+u,y+v,tone(a,q),1.49)
 end end
 for i=2,b-2,5 do
  for _,v in ipairs({y,y+d}) do L(x+i,v-2,x+i+1,v+1,brass[7],1.78);P(x+i,v,brass[9],1.81) end
 end
 for i=3,d-3,5 do
  for _,v in ipairs({x,x+b}) do L(v-1,y+i,v+2,y+i-1,brass[7],1.78) end
 end
 for k1=1,5 do
  local u,v=x+R(4,b-11),y+R(3,d-7)
  L(u,v,u+5,v+1,a[3],1.23);L(u,v+1,u+3,v+2,a[7],1.45)
 end
end
local function sheet(id,awning)
 local groups={{teal,blue,rust,teal},{rust,iron,blue,teal},{blue,teal,iron,blue},{iron,rust,teal,rust}}
 local y=0
 while y<h do
  local hh=awning and h or min(h-y,R(81,125))
  local x=0
  while x<w do
   local ww=min(w-x,R(4,7)*9);if w-x-ww<20 then ww=w-x end
   local pal=groups[1+id%4][R(1,4)]
   local shift=R(-1,0)
   for i=0,ww-1 do
    local step=i%9
    local q=({2,3,5,6,6,5,4,4,3})[step+1]+shift
    local z=({.42,.46,.69,1,1.08,1,.72,.55,.44})[step+1]
    local streak=R(0,9)
    for j=0,hh-1 do
     local v=(j<=1 and 1 or j>hh-6 and -1 or 0)+(j<streak+1 and step==3 and 1 or 0)
     P(x+i,y+j,tone(pal,q+v),z)
    end
   end
   for i=1,F(ww*hh/149) do
    local u,v=x+R(0,ww-2),y+R(0,max(0,hh-1))
    local c=(i%3==0) and rust or pal
    local k=R(3,6)
    L(u,v,u,min(y+hh-1,v+R(1,8)),c[k],.6)
    if i%2==0 then B(u+1,v,2,2,c[k+1],.58) end
   end
   B(x,y,1,hh,ink,.43);B(x+1,y,1,hh,pal[6],1.06)
   if hh>=10 then
    for u=x+4,x+ww-3,27 do rivet(u,y+hh-6,iron) end
   end
   x=x+ww
  end
  B(0,y,w,2,ink,.34);B(0,y+2,w,1,iron[6],1.22)
  y=y+hh
 end
 B(0,h-3,w,1,iron[6],1.13);B(0,h-2,w,2,ink,.31)
 if not awning then
  local px=({.42,.11,.56,.20})[id+1]
  local py=({.31,.63,.48,.14})[id+1]
  if id~=2 then patch(F(w*px),F(h*py),R(30,41),R(30,45),id) end
  local x=F(w*(id==1 and .71 or .27))
  local v=F(h*(id==3 and .72 or .23))
  rod(x,v,x+17,v+3,9,iron,5);rivet(x+2,v+4,brass);rivet(x+15,v+7,iron)
  if id==2 or id==3 then
   local bx,by=F(.49*w),F(.49*h)
   polygon({bx-12,by,bx-6,by-6,bx-3,by-23,bx+2,by-16,bx+9,by-18,bx+12,by+16,bx+2,by+10,bx-5,by+16},ink,.04)
   L(bx+9,by-18,bx+12,by+16,rust[7],1.2)
   rod(bx-23,by+6,bx+20,by-9,7,grain,4)
   rivet(bx-20,by+8,iron);rivet(bx+17,by-5,iron)
  end
 end
end
for i=0,3 do
 start('Long sheet '..i,1028+171*i,1434,165,311);sheet(i,false);finish()
 start('Short sheet '..i,1028+137*i,1752,132,235);sheet(i,false);finish()
 start('Shade '..i,1714+F(i/2)*127,1434+(i%2)*69,120,57);sheet(i,true);finish()
end
-- The ragged edge and the painted trade signs come from Town.aseprite.
-- Wall courses, lintels, frames and fixtures share a 64 px/m grid on both lengths.
local function elevation(i,big)
 local a=({teal,rust,blue,teal})[i+1]
 local cx=F(w*.5)
 local x0,y0=520+(i%2)*250,4+F(i/2)*126
 local flip=i%2==1
 local wy=h-107
 local win=flip and w-48 or 48
 local trade=flip and 49 or w-49
 local lintel=h-119
 -- Preserve each trade's broken skyline.
 local bound={}
 for x=0,w-1 do
  local u=F(224*x/w);local y=0
  while y<115 and pc.rgbaA(town:getPixel(x0+u,y0+y))<50 do y=y+1 end
  bound[x]=F(y*h/116)
 end
 for y=h-12,-12,-12 do
  local x=-R(0,19)
  while x<w do
   local b=R(15,30);local q=R(3,5)
   B(x,y,b,12,plum[1],.23);B(x+1,y+1,b-1,10,plum[q],.78)
   B(x+2,y+1,b-4,1,plum[q+2],.6);B(x+2,y+2,R(5,b-6),1,plum[q+1],.8)
   B(x+1,y+9,b-2,2,plum[q-1],.58)
   for j=1,4 do B(x+R(2,b-6),y+R(3,8),R(2,5),1,plum[q+R(-1,1)],.71) end
   if R(1,7)==1 then joint(x+8,y,1) end
   x=x+b
  end
 end
 for x=0,w-1 do
  local u=F(224*x/w)
  local top=bound[x]
  for y=0,h-1 do
   local k=y*w+x
   if y<top then im:drawPixel(x,y,0);H[k]=nil
   elseif y<top+4 then
    P(x,y,y==top and ink or y==top+1 and sand[8] or plum[6],.89)
   elseif y<lintel+2 and y<top+10+F(7*sin(x*.11))+R(0,4) then
    local c=town:getPixel(x0+u,y0+F(y*116/h))
    if pc.rgbaA(c)>0 then P(x,y,c,.96) end
   elseif y>=lintel and y<lintel+16 then im:drawPixel(x,y,shade(im:getPixel(x,y),.52)) end
  end
 end
 local function timber(x,y,r,b)
  rod(x,y,x+r,y,b,grain,4)
  rivet(x+4,y+3,iron);rivet(x+r-5,y+3,iron)
 end
 -- Rough tin siding. Uprights fall on the outside of the lintel and window bays.
 for _,s in ipairs({-1,1}) do
  local x=s<0 and 17 or cx+37
  local right=s<0 and cx-36 or w-17
  for u=x,right-6,7 do
   for k=0,6 do
    local v=({2,4,6,5,4,3,3})[k+1];local b=h-lintel-20
    B(u+k,lintel+9,1,b,a[v],.68+v*.043)
    B(u+k,lintel+9,1,R(5,13),a[max(1,v-2)],.65)
    for j=1,3 do B(u+k,lintel+R(21,84),1,R(1,6),tone(a,v+R(-2,1)),.79) end
   end
  end
 end
 for _,x in ipairs({10,cx-39,cx+33,w-17}) do
  rod(x,lintel+2,x,h-3,7,grain,4);rivet(x+3,lintel+13,iron);rivet(x+3,h-18,iron)
 end
 timber(6,lintel,w-12,8)
 for j=1,3 do L(10,lintel+7+j,w-9,lintel+7+j,grain[2],.82) end
 -- Boards and warm window. The sill casts a painted two-pixel occlusion band.
 local x=win-27
 B(x-2,wy+5,60,57,ink,.3)
 B(x+1,wy+8,54,48,grain[3],.55)
 for k=0,3 do
  for row=0,1 do
   local X,Y=x+4+k*12,wy+11+row*20
   B(X,Y,10,17,brass[4],.38)
   local light=R(4,6)
   if (i+k*2+row)%7==0 then
    B(X,Y,10,17,blue[2],.35)
    for j=0,7 do B(X,Y+j,j,1,brass[5],.51,48) end
   else
    for j=0,16 do
     local c=tone(brass,light+F(j*.15))
     B(X+1,Y+j,8,1,c,.43,48+(light-4)*26+j*4)
    end
    L(X+1,Y+6,X+5,Y+2,brass[9],.5,132)
   end
  end
 end
 timber(x-3,wy+3,60,6);timber(x-5,wy+53,65,6)
 rod(x-5,wy+41,x+54,wy+24,7,grain,4)
 rivet(x+1,wy+43,iron);rivet(x+48,wy+29,iron)
 -- Reuse only the trade piece, at one painted pixel per pixel.
 for v=0,49 do for u=0,57 do
  local c=town:getPixel(x0+(flip and 14 or 152)+u,y0+47+v)
  if pc.rgbaA(c)>0 then P(trade+u-29,wy+v+9,c,.76+(pc.rgbaR(c)+pc.rgbaG(c))/790) end
 end end
 timber(trade-34,wy+5,68,6);timber(trade-34,wy+59,68,6)
 B(cx-32,h-91,64,90,ink,.2)
 for _,x1 in ipairs({cx-35,cx+29}) do
  rod(x1,h-93,x1,h-1,7,grain,5)
  rivet(x1+3,h-81,brass);rivet(x1+3,h-16,iron)
 end
 timber(cx-42,h-99,84,9)
 for n=0,3 do B(cx-30,h-7+n*2,60,1,grain[4-n%2],.93) end
 -- Eaves chain and pendant jar on the protected side of the doorway.
 local lamp=flip and cx+45 or cx-45
 for offset=0,1 do
  for u=0,94 do
   local X=cx-47+u
   local Y=lintel+8+F(8*sin(math.pi*u/94))
   P(X,Y+offset,offset==0 and ink or iron[5],1.22)
  end
 end
 B(lamp-1,lintel+8,2,25,iron[3],1.3)
 B(lamp-7,lintel+30,15,21,ink,1.25)
 B(lamp-5,lintel+33,11,14,brass[6],1.11,83)
 B(lamp-3,lintel+34,7,11,brass[9],1.12,195)
 B(lamp,lintel+33,1,14,grain[4],1.34)
 for j=0,4 do B(lamp-j-3,lintel+27+j,7+j*2,1,iron[8-j],1.4) end
 for _,s in ipairs({-1,1}) do
  local from=s==-1 and 3 or w-59
  for k=0,16 do
   local u=from+R(0,49);local v=h-R(5,12)-F(11*(s<0 and (w-u)/w or u/w))
   local r=R(5,12);local q=R(3,5)
   B(u,v,r,8,ink,.52);B(u+1,v+1,r-2,5,plum[q],.92)
   B(u+1,v+1,r-3,1,plum[q+2],1.08)
  end
 end
end
for i=0,3 do
 start('Row front '..i,1028+247*i,832,238,185);elevation(i,false);finish()
 start('Long front '..i,1028+(i%3)*316,1024+F(i/3)*202,305,196);elevation(i,true);finish()
end
art:saveAs(dir..'Trades.aseprite')
atlas:saveAs(dir..'T_RC2_Trades.png')
N:saveAs(dir..'T_RC2_Trades_N.png')
E:saveAs(dir..'T_RC2_Trades_E.png')
local file=assert(io.open(dir..'TradesUV.json','w'))
local keys={}
for k,r in pairs(rects) do keys[#keys+1]=k end
table.sort(keys)
file:write('{\n')
for i,k in ipairs(keys) do file:write('  "'..k..'": ['..table.concat(rects[k],', ')..']'..(i<#keys and ',' or '')..'\n') end
file:write('}\n');file:close()
print('Trades atlas complete',#keys)
