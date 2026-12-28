-- Run with Aseprite -b --script-param art=... --script-param dir=...
local dir,art=assert(app.params.dir),assert(app.params.art)
local pc=app.pixelColor
local F,R,min,max,abs,sqrt=math.floor,math.random,math.min,math.max,math.abs,math.sqrt
local function color(h) return pc.rgba(tonumber(h:sub(1,2),16),tonumber(h:sub(3,4),16),tonumber(h:sub(5,6),16),255) end
local function pal(h) local t={} for c in h:gmatch("%x%x%x%x%x%x") do t[#t+1]=color(c) end return t end
local wood=pal('1c101d 2b1622 44222a 62302a 7d402d 9d5334 bf794c e3aa69 fbe29c')
local wool=pal('281320 461427 631731 871731 ad1c28 e6332f f5633f')
local iron=pal('0e101b 222130 363142 494956 6f6871 959089 c2b6a2 ffefd3')
local gold=pal('411820 883522 bc601f e99929 ffce34 ffef8a fffddf')
local leaf=pal('112123 224135 578630 9ead42 d4de68')
local skin=pal('230e19 763520 bc6539 ffad72 ffd696 ffe5bb')
local im
local function px(x,y,c) if x>=0 and y>=0 and x<im.width and y<im.height then im:drawPixel(F(x),F(y),c) end end
local function box(x,y,w,h,c) for j=y,y+h-1 do for i=x,x+w-1 do px(i,j,c) end end end
local function line(x1,y1,x2,y2,c,r)
 local n=max(1,abs(x2-x1),abs(y2-y1));r=r or 0
 for j=0,n do box(F(x1+(x2-x1)*j/n+.5)-r,F(y1+(y2-y1)*j/n+.5)-r,r*2+1,r*2+1,c) end
end
local function oval(x,y,w,h,c)
 for j=-h,h do local a=F(w*sqrt(max(0,1-j*j/h/h))+.45);box(x-a,y+j,2*a+1,1,c) end
end
local function poly(p,c)
 local first,last=9999,-9999
 for j=2,#p,2 do first=min(first,p[j]);last=max(last,p[j]) end
 for y=first,last do
  local a={};local u,v=p[#p-1],p[#p]
  for j=1,#p,2 do local x,z=p[j],p[j+1]
   if (v>y)~=(z>y) then a[#a+1]=F(u+(y-v)*(x-u)/(z-v)+.5) end
   u,v=x,z
  end
  table.sort(a)
  for j=1,#a-1,2 do box(a[j],y,a[j+1]-a[j]+1,1,c) end
 end
end
local function from(n) return assert(Image{fromFile=dir..'/Base_'..n..'.png'}) end
local function tile(img,x,y,u,v,w,h,flip)
 for j=0,h-1 do for i=0,w-1 do local c=img:getPixel(u+i,v+j)
 if pc.rgbaA(c)>100 then px(x+(flip and w-1-i or i),y+j,c) end end end
end
local function cycle(tag,w,h,cols,n,rate,draw)
 if app.params.only and app.params.only~=tag then return end
 local s=Sprite(w,h,ColorMode.RGB);s.layers[1].name=tag
 local atlas=Image(w*cols,h*math.ceil(n/cols),ColorMode.RGB)
 for i=0,n-1 do
  im=Image(w,h,ColorMode.RGB)
  draw(i)
  if i==0 then s.cels[1].image=im else s:newCel(s.layers[1],s:newEmptyFrame(),im,Point(0,0)) end
  s.frames[i+1].duration=1/rate
  atlas:drawImage(im,Point((i%cols)*w,F(i/cols)*h))
 end
 s:saveAs(art..'/'..tag..'.aseprite')
 atlas:saveAs(art..'/T_RC2_'..tag..'.png')
 s:close()
 print('Made '..tag..' '..n..' frames')
end
-- Pixel displays. Consistent ramps for teal enamel, lamp glass and brass.
local teal=pal('101325 192034 20313b 27464a 2b6867 438b82 74b4a0 c4e1b4')
local red=pal('1d1221 44132a 732331 9d2e30 c64b33 e57945 fdb674 fff1ad')
local bone=pal('221425 462634 724638 a77449 cd9356 e9b970 f9dc9e fff6d2')
local function plate(x,y,w,h,p,v)
 box(x,y,w,h,p[1]);box(x+1,y+1,w-2,h-2,p[v-1]);box(x+1,y+1,w-4,h-4,p[v])
 line(x+2,y+1,x+w-4,y+1,p[v+1]);line(x+1,y+2,x+1,y+h-4,p[v+1])
 for i=1,F(w*h/65) do
  box(x+R(2,max(2,w-5)),y+R(2,max(2,h-4)),R(1,3),1,i%2==0 and wood[4] or p[v-1])
 end
end
local function disc(x,y,r,p)
 for i=0,2 do oval(x,y,r-i,r-i,p[({1,6,4})[i+1]]) end
 oval(x,y,r-4,r-4,p[1]);oval(x,y,r-5,r-5,p[3])
 for i=1,7 do local a=i*.8976;line(x,y,x+F((r-4)*math.cos(a)),y+F((r-4)*math.sin(a)),p[5],1) end
 oval(x,y,4,4,p[1]);oval(x,y,2,2,p[6]);px(x,y-1,p[8])
end
local function tire(x,y)
 oval(x,y,15,7,iron[1]);box(x-15,y-5,31,6,iron[1]);oval(x,y-6,15,6,iron[1])
 oval(x,y-6,14,5,iron[4]);oval(x,y-5,9,3,iron[1]);line(x-6,y-3,x+4,y-3,iron[3])
 for j=-13,13,4 do local v=F(4*(j/15)^2);line(x+j,y-v,x+j+2,y+4-v,iron[3],1);line(x+j,y-v,x+j+1,y+1-v,iron[5]) end
end
local function jug(x,y,p)
 box(x+3,y-4,10,5,p[1]);box(x+5,y-2,6,2,0);box(x+1,y-3,5,3,iron[3])
 plate(x,y,16,22,p,5)
 for i=-1,1,2 do line(x+4,y+10+6*i,x+11,y+10-6*i,p[3]);line(x+5,y+10+6*i,x+12,y+10-6*i,p[6]) end
 box(x+4,y+7,7,6,p[4]);box(x+5,y+8,5,2,bone[6])
end
local function copper(x,y)
 for i=0,8 do
  local a=x+i*2
  oval(a,y,6,9,wood[1]);oval(a,y,5,8,red[4]);oval(a,y,4,7,wood[2]);line(a-3,y-6,a,y-8,bone[6])
 end
 line(x+16,y+6,x+27,y+9,red[5]);line(x+28,y+9,x+32,y+8,bone[5])
end
local function crate(x,y,w,h)
 plate(x,y,w,h,wood,5)
 for i=y+4,y+h-3,4 do line(x+1,i,x+w-2,i,wood[3]);line(x+1,i+1,x+w-4,i+1,wood[6]) end
 for _,xx in ipairs({x+4,x+w-7}) do
  box(xx,y,4,h,iron[1]);box(xx+1,y+1,2,h-2,iron[5]);px(xx+1,y+3,bone[7]);px(xx+1,y+h-4,bone[7])
 end
end
local function market(i)
 math.randomseed(177+i)
 if i==0 then
  crate(7,31,44,31);jug(17,11,teal);jug(31,10,red);tire(47,56);tire(46,46);tire(48,36)
  disc(24,47,14,bone);box(9,54,5,6,iron[3])
 elseif i==1 then
  line(9,35,22,3,iron[1],1);line(9,35,22,3,iron[6]);box(11,16,15,2,iron[4])
  plate(3,28,42,32,teal,5);plate(6,31,36,13,iron,4)
  box(9,34,16,7,bone[6]);for x=11,24,3 do box(x,34,1,3,wood[3]) end
  box(19,34,1,7,red[4]);box(28,33,11,9,iron[1]);box(29,34,8,3,teal[7])
  for x=10,30,4 do box(x,47,2,9,iron[1]) end
  oval(37,50,5,5,iron[1]);oval(36,49,3,3,bone[6])
  plate(40,40,22,23,iron,4);box(44,37,5,4,red[5]);box(54,37,5,4,iron[6]);box(43,45,16,11,bone[6])
  poly({52,45,47,51,51,51,49,56,56,49,52,49},red[4]);copper(29,28)
 elseif i==2 then
  plate(7,19,51,44,iron,4)
  for x=9,52,5 do line(x,20,x,60,iron[2]);line(x+1,20,x+1,60,iron[5]) end
  disc(43,21,15,teal);disc(47,22,8,wood);disc(19,31,13,wood)
  plate(15,40,40,21,red,5);box(25,37,20,4,iron[1]);box(27,38,16,2,bone[5])
  box(17,48,36,2,iron[1]);box(32,47,6,6,iron[6]);jug(2,40,bone)
 elseif i==3 then
  crate(6,44,52,18)
  for j,x in ipairs({9,24,39,51}) do
   local p=({teal,red,teal,bone})[j]
   local y=14+(j%2)*6
   box(x+3,y-3,7,7,iron[1]);box(x+4,y-2,5,5,bone[5]);plate(x,y+3,12,40-y,p,5)
   box(x+1,y+10,9,10,bone[7]);box(x+5,y+11,2,8,red[4]);box(x+2,y+14,8,2,red[4])
  end
  copper(10,51);plate(40,41,23,22,teal,4);box(49,45,4,14,bone[7]);box(44,50,14,4,bone[7])
 elseif i==4 then
  crate(1,40,62,23);plate(1,30,62,13,teal,4);box(3,32,57,6,bone[6])
  for x=8,53,14 do oval(x,31,8,5,red[1]);oval(x,31,7,4,red[6]);oval(x,30,6,3,red[4]);line(x-4,30,x,31,red[7]);box(x+2,29,2,2,bone[7]) end
  box(45,7,4,22,iron[2]);box(36,10,22,2,iron[4]);oval(47,21,8,8,iron[2]);oval(47,21,6,6,bone[7]);line(47,21,50,17,red[3])
  box(6,35,48,3,red[2]);box(6,36,13,3,red[4])
 else
  crate(2,40,60,20);box(6,38,52,8,wood[2]);box(8,39,48,4,teal[6])
  for x=11,45,8 do box(x,40,5,1,teal[8]) end
  for x=4,54,50 do box(x,57,6,7,wood[2]);box(x,58,3,5,bone[4]) end
 end
end
cycle('Bazaar',64,64,3,6,1,market)
local alphabet={K={'10001','10010','10100','11000','10100','10010','10001'},W={'10001','10001','10001','10101','10101','11011','10001'},E={'11111','10000','10000','11110','10000','10000','11111'},H={'10001','10001','10001','11111','10001','10001','10001'},M={'10001','11011','10101','10101','10001','10001','10001'},A={'01110','10001','10001','11111','10001','10001','10001'},T={'11111','00100','00100','00100','00100','00100','00100'}}
local function neon(i)
 math.randomseed(18)
 for x=12,100,88 do
  plate(x,0,6,102,wood,5)
  for _,y in ipairs({34,59,88}) do
   plate(x-1,y,8,5,iron,4);px(x+1,y+2,bone[7]);px(x+4,y+2,bone[5])
  end
  plate(x-2,94,10,8,teal,4)
  local d=x>60 and -1 or 1
  line(x+3,47,x+3+17*d,30,iron[1],1);line(x+3,47,x+3+17*d,30,wood[6])
 end
 line(108,31,112,46,iron[1]);line(112,46,107,54,iron[1])
 line(110,31,113,41,red[5]);line(113,41,107,49,red[4])
 plate(1,1,116,30,teal,5);box(4,4,110,24,red[1]);box(5,5,108,22,red[2]);box(7,7,104,18,iron[2])
 for x=6,112,7 do box(x,4,2,2,i==1 and bone[4] or gold[6]);box(x,26,2,2,i==1 and bone[4] or gold[5]) end
 for j=1,9 do local g=alphabet[('KWEH MEAT'):sub(j,j)]
  if g then for l,row in ipairs(g) do for p=1,5 do if row:sub(p,p)=='1' then
   local x=9+(j-1)*12+(p-1)*2-(j>4 and 5 or 0)
   box(x,10+(l-1)*2,2,3,i==1 and red[2] or red[4])
   box(x,9+(l-1)*2,2,2,i==1 and red[5] or (j<5 and bone[8] or gold[5]))
  end end end end
 end
 for x=2,114,112 do box(x,9,2,13,wood[6]);px(x,10,bone[7]) end
end
cycle('KwehMeat',118,102,2,2,6,neon)
local function pot(i)
 for _,s in ipairs({-1,1}) do
  for r,c in ipairs({iron[1],iron[6]}) do
   local w=2-r
   line(32,4,32+s*13,9,c,w);line(32+s*13,9,32+s*21,23,c,w)
  end
  oval(32+s*22,26,5,5,iron[1]);oval(32+s*22,26,3,2,0)
 end
 oval(32,33,22,17,iron[1]);oval(32,32,20,16,iron[3])
 oval(30,32,17,14,iron[4]);oval(32,33,14,14,iron[2])
 for y=31,46 do local u=F(math.sqrt(1-((y-31)/16)^2)*20);box(32-u,y,3,1,bone[y<42 and 4 or 6]);box(32+u-2,y,2,1,red[4]) end
 for x=18,44,7 do box(x,37,2,2,bone[6]) end
 oval(32,25,23,10,iron[1]);oval(32,25,22,8,bone[6]);oval(32,24,21,8,iron[2]);oval(32,25,19,6,red[4]);oval(32,26,18,5,red[5])
 for j=0,6 do local x=18+4*j;local y=24+(j%3)*2;box(x,y,4,2,j%2==0 and gold[4] or red[3]);px(x,y-1,bone[7]) end
 for j=0,2 do local x,y=22+9*j,26-(i+2*j)%4;oval(x,y,2,1,gold[4]);box(x-1,y-1,2,1,gold[6]) end
 box(29,1,6,6,iron[1]);box(30,2,3,4,iron[5])
end
cycle('Braise',64,56,4,4,5,pot)
local function light()
 math.randomseed(571)
 plate(16,6,16,19,iron,4)
 for y=10,21,4 do box(12,y,24,3,iron[1]);box(14,y,20,1,iron[6]) end
 poly({14,21,34,21,45,35,3,35},iron[1]);poly({15,22,33,22,42,33,6,33},teal[5]);line(16,22,9,32,teal[7],1)
 oval(24,34,21,7,iron[1]);oval(24,34,18,5,bone[5]);oval(24,35,16,4,gold[5]);oval(24,35,12,4,gold[7]);box(21,0,6,9,iron[2]);box(23,0,2,9,iron[5])
end
cycle('Spot',48,48,1,1,1,light)
