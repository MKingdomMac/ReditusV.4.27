-- Side-view linework at the native scale of the SlaveCultist combat drawings.
dofile(app.params.root.."/Pixel.lua")
pi,co,si=math.pi,math.cos,math.sin
BW,BH=192,160
K=rgb("07070c")
M=ramp("141518 222324 31312c 45433c 59584b 756e64 9c9889 c3b99e")
B=ramp("2c1c14 4c3120 654d26 857130 9f8439 bd9f4c dbbf71 f9e3a2")
R=ramp("260f0e 441711 5d2019 783024 853129 9b4230 b55937")
T=ramp("121e1d 21312e 32423b 43594e 597062 758573 9d9e7c")
S=ramp("30140e 422e1d 6b4638 78563c 906455 a6765e ab9176")
C=ramp("201710 38271a 4b3424 60452e 80583b a2774b c48b50")
G=ramp("1a3d2d 30533f 517257 79934d a9ab48 e6dc70")
O=ramp("221f13 34321c 4e4a2d 655d37 73694a 96855a b19c6d")
F=ramp('7d1e17 b5361d db5021 f88930 ffc957 fff0a0 fffadd')
function plane()return canvas(BW,BH)end
local paint,shape=dot,poly
function dot(x,y,c)paint(x,y+16,c)end
function poly(c,p)
 dot=paint;shape(c,shift(p,0,16));dot=function(x,y,c)paint(x,y+16,c)end
end
function glint(x,y,c)
 h(x-1,y,3,c);dot(x,y-1,c);dot(x,y+1,c)
end
function bolt(x,y,b)
 local p=b and B or M
 disk(x,y,2,K);disk(x,y,1,p[4]);h(x-1,y-1,2,p[7]);dot(x,y,p[5])
end
function route(points,w,p)
 p=p or M
 line(K,points,w+2);line(p[2],points,w)
 line(p[4],shift(points,0,-1),w-2)
 line(p[6],shift(points,0,-(w//2)))
end
function stud(x,y,g)
 dot(x,y,K);dot(x,y-1,g and B[6] or M[7])
end
function circ(x,y,r,a)return rnd(x+r*co(a)),rnd(y+r*si(a))end
function arc(x,y,r,from,to,c,t)
 local q=math.max(1,rnd(math.abs(to-from)*r*1.2))
 for i=0,q do
  local u,v=circ(x,y,r,from+(to-from)*i/q)
  if t then disk(u,v,t,c)else dot(u,v,c)end
 end
end
function cut(p,x,y)
 return shift(p,x or 0,y or 0)
end
-- The original is flattened. Hand masks follow the cheek, ear, crown and individual fingers.
local file=app.open(root.."Original/SlaveCultistIdle.aseprite")
local original=frame(file,1);file:close()
local function crop(src,x,y,rows)
 local m=canvas(128,128)
 for i,row in ipairs(rows)do
  for k=1,#row,2 do for u=row[k],row[k+1]do
   m:drawPixel(u-x,i-1,src:getPixel(u,y+i-1))
  end end
 end
 return m
end
local faceRows={
 {65,66},{65,67},{65,67},{65,68},{65,68},{65,68,75,75},{65,68,75,76},
 {54,54,63,69,75,77},{53,55,62,69,75,77},{53,55,61,73,75,77},{53,56,59,77},
 {53,77},{53,78},{54,78},{55,78},{55,78},{54,78},{54,78},{54,77},{54,77},
 {55,78},{55,78},{55,78},{55,78},{53,78},{53,78},{53,78},{53,78},{54,78},{54,78},{54,78},
 {55,77},{57,77},{58,77},{59,77},{59,77},{60,76},{61,76},{62,75},{63,74},{65,74}}
local headPixels=crop(original,53,13,faceRows)
local crownPixels=crop(original,53,13,{
 {65,66},{65,67},{65,67},{65,68},{65,68},{65,68,75,75},{65,68,75,76},
 {54,54,63,69,75,77},{53,55,62,69,75,77},{53,55,61,73,75,77},{53,56,65,71,74,77},
 {53,58,66,71,74,77},{53,58,67,72,75,78},{54,58,68,72,76,78},{55,58,68,73,76,78},{55,58,67,78},{54,78},{54,78},{54,77},{55,73},{67,72}})
for y=0,20 do for x=0,25 do
 if crownPixels:getPixel(x,y)~=0 then headPixels:drawPixel(x,y,0)end
end end
local toes=crop(original,84,116,{{90,91},{89,92},{89,93},{86,94},{85,96},{84,97},{84,98},{84,99},{85,100},{85,100},{86,100},{88,99}})
local knuckles=crop(original,93,51,{{95,103},{95,103},{94,104},{94,104},{95,104},{95,104},{95,104},{94,103},{93,102},{93,100},{93,99},{93,99}})
function face(faceLayer,crownLayer,x,y,who,mood)
 local u,v=x-13,y+16
 put(faceLayer,headPixels,u,v);put(crownLayer,crownPixels,u,v)
 layer(faceLayer)
 -- A few individual traits distinguish the two wearers of the same machine.
 if who==2 then
  line(S[3],{x-6,y+21,x-5,y+23,x-3,y+27,x-4,y+30})
  dot(x-4,y+25,S[7]);dot(x-4,y+27,S[7]);dot(x-6,y+24,S[2])
  h(x+1,y+35,5,S[4]);h(x+2,y+35,3,S[2])
  for _,q in ipairs{{-4,31},{-3,33},{-1,35},{0,36},{1,38},{3,37},{7,37},{8,36},{6,38}}do dot(x+q[1],y+q[2],S[3])end
 end
 if mood=='wince' or mood=='down' then
  h(x-2,y+25,5,S[3]);h(x-2,y+26,5,S[2]);h(x-2,y+27,5,S[4])
  h(x+8,y+25,3,S[3]);h(x+8,y+26,3,S[2]);h(x+8,y+27,3,S[4])
  h(x+2,y+34,6,K);h(x+1,y+35,7,K);h(x+2,y+35,4,S[7]);h(x+3,y+36,5,S[3])
 elseif mood=='strain' then
  ln(x-3,y+23,x+2,y+25,S[2]);h(x+3,y+34,6,S[2]);h(x+2,y+35,5,M[7]);h(x+2,y+36,6,S[2])
 end
end
function foot(x,y)
 layer(im);box(x-2,y-4,9,6,S[3])
 line(K,{x-4,y-6,x-4,y,x-3,y+3,x+9,y+3,x+12,y+1,x+10,y-1,x+5,y-4,x+4,y-7},2)
 put(im,toes,x-4,y+8)
end
function grip(x,y)
 disk(x,y,6,K,5)
 disk(x,y,5,S[3],4)
 put(im,knuckles,x-6,y+11)
 h(x-4,y-4,3,S[6]);dot(x+2,y-3,S[6])
end
