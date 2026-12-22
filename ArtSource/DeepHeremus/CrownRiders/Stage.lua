-- Small scrolling sunset set for the cast previews. All scene art stays out of the game strips.
dofile(app.params.root.."/Pixel.lua")
local si,co,pi=math.sin,math.cos,math.pi
local W,H=208,100
local sky=ramp('463755 593e61 744965 945267 b85f63 da7061 ea825d f5995f ffaf67 ffcc78 ffdd94 fff6b3')
local terrain=ramp('271f33 40304a 59384c 71404b 8f4b4f a7564a c26850 d68155 ee9a60 fbb567 ffce75')
local function cloud(x,y,w,c)
 h(x,y,w,c);h(x+w//4,y-1,w//3,c);h(x+w//3,y-2,w//7,c)
 h(x+w//2,y+2,w//4,c);h(x-5,y,3,c)
end
local function scroll(t,w,cb)
 local f=rnd(w*t/64)%w
 for i=-1,1+W//w do cb(i*w-f)end
end
local function tower(x,y,c)
 v(x+3,y,26,c);v(x+10,y,26,c)
 line(c,{x+3,y+13,x+10,y+20,x+3,y+20,x+10,y+13})
 box(x+1,y+4,12,8,c)
 poly(c,{x,y+4,x+7,y,x+14,y+4})
 h(x,y+11,14,c);v(x+7,y-2,3,c)
 h(x+2,y+5,10,terrain[6]);v(x+11,y+5,5,terrain[7])
end
local function spire(x,y,height,col)
 box(x-2,y-height,5,height,col);h(x-3,y-height,7,col)
 h(x-3,y-height+4,7,col);v(x+2,y-height+5,height-5,terrain[6])
 h(x-1,y-height+1,4,terrain[6]);dot(x+2,y-height-2,F[5])
end
function waste(t,width)
 local W=width or W
 local c=canvas(W,H)
 layer(c)
 for y=0,60 do h(0,y,W,sky[1+math.min(10,math.floor(y/5.5))])end
 for i=1,20 do local x=3+(39*i)%W;local y=2+i*7%21
  dot(x,y,sky[i%5+5]);if i%8==2 then h(x-1,y,3,sky[7]);dot(x,y-1,sky[8]);dot(x,y+1,sky[8])end
 end
 for i=1,3 do disk(151,32,26-i*3,sky[7+i])end
 disk(151,32,15,sky[11]);disk(151,32,13,sky[12])
 cloud(18,16,31,sky[5]);cloud(85,23,44,sky[7]);cloud(125,31,24,sky[9])
 cloud(174,20,35,sky[6]);cloud(6,27,50,sky[7]);h(146,39,30,sky[10]);h(122,41,50,sky[10])
 -- Far canyon in the orange haze.
 for i=-1,2 do
  local u=i*107
  poly(sky[7],shift({0,60,0,44,8,41,11,37,18,36,19,31,35,31,36,33,39,33,40,40,46,42,51,44,59,44,61,41,69,40,71,33,76,33,77,39,91,43,107,44,107,60},u,0))
  v(u+35,34,6,sky[8]);h(u+24,31,11,sky[8]);v(u+74,34,6,sky[8])
 end
 scroll(t,114,function(u)
  poly(terrain[6],shift({0,60,0,49,8,46,13,44,15,39,28,39,31,45,38,48,52,51,77,41,80,36,87,35,89,29,95,29,97,37,101,38,103,45,114,49,114,60},u,1))
  box(u+91,31,4,13,terrain[5]);v(u+97,39,6,terrain[7]);h(u+16,40,12,terrain[7])
 end)
 scroll(t,203,function(u)
  local d=terrain[3]
  for k=0,65 do
   local x=u+10+k;local y=34+rnd(8*si(pi*k/65))
   dot(x,y,terrain[4]);dot(x,y+2,terrain[4])
  end
  for _,x in ipairs{u+10,u+75} do v(x,31,29,d);h(x-3,34,7,d);h(x-2,32,5,d)end
  poly(terrain[4],shift({0,61,0,56,36,53,49,47,64,45,81,49,99,52,128,54,133,52,169,48,182,46,203,56,203,61},u,0))
  tower(u+45,29,d);spire(u+65,47,21,d)
  spire(u+170,51,24,d);spire(u+179,50,15,d)
  box(u+159,43,23,11,d);box(u+164,40,6,5,d)
  for k=0,4 do h(u+161+k*4,45,2,terrain[8])end
  line(d,{u+155,51,u+155,39,u+166,39,u+166,44},2)
 end)
 box(0,55,W,8,terrain[7]);h(0,56,W,terrain[9]);h(0,58,W,terrain[8])
 scroll(t,288,function(u)
  for i=0,25 do
   local x=u+i*13%288
   h(x,59+i%3,i%5+1,terrain[4+i%3])
   if i%5==0 then poly(terrain[4],{x-5,60,x-2,56,x+2,55,x+5,60})end
  end
 end)
 box(0,62,W,38,terrain[5]);box(0,64,W,28,terrain[6]);box(0,66,W,23,terrain[7])
 h(0,65,W,terrain[9]);h(0,72,W,terrain[8]);h(0,86,W,terrain[6]);h(0,87,W,terrain[8]);h(0,92,W,terrain[4])
 scroll(t,448,function(u)
  for k=0,106 do
   local x=u+(79*k)%448
   local y=62+k*17%30
   h(x,y,3+k%11,terrain[k%3+5]);h(x+6,y-1,2+k%5,terrain[8])
   if k%5==1 then h(x+12,y-1,k%8+1,terrain[9])end
  end
 end)
 box(0,93,W,7,terrain[2])
 scroll(t,576,function(u)
  for i=0,26 do
   local x=u+i*73%576
   local rise=3+(i*13)%7
   poly(terrain[2],{x-10,98,x-4,97-rise,x+1,96-rise,x+6,98})
   h(x-4,97-rise,5,terrain[4]);h(x,96-rise,3,terrain[5])
  end
 end)
 return c
end
function trail(x,y,t)
 local t0=t%16
 disk(x+32,y+60,32,terrain[4],3)
 disk(x+12,y+60,10,terrain[2],1);disk(x+52,y+60,10,terrain[2],1)
 for i=0,13 do
  local d=(i*5+3*t0)%32
  local u=x+7-d
  local a=y+60-rnd((.02+i%3*.012)*d*d*.4)
  if i%2==0 then
   disk(u,a,1+d//7,terrain[8-d//17],1+d//11)
   h(u-d//12,a-1-d//11,2+d//8,terrain[d>17 and 8 or 10])
  else h(u,a-4-i%5,1+i%3,terrain[9])end
 end
end
function gravel(w,hgt)
 local c=canvas(w,hgt)
 layer(c);box(0,0,w,hgt,terrain[4])
 for y=6,hgt-1,76 do
  box(0,y,w,71,terrain[6]);box(0,y+4,w,63,terrain[7]);box(0,y+7,w,56,terrain[8])
  h(0,y+2,w,terrain[8]);h(0,y+65,w,terrain[9])
  for i=1,w*2 do
   local x=(i*53)%w
   local v=(i*73+i*i*7)%68
   h(x,y+v,i%5+1,terrain[6+i%4]);dot(x-1,y+v+1,terrain[7])
   if i%11==0 then h(x+2,y+v,i%6+2,terrain[9])end
  end
 end
 return c
end
function shadow(x,y,r)
 disk(x,y,r,terrain[5],3);disk(x,y,r-5,terrain[4],2)
end
