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
local ce,th,au,ma,dr=from('left1'),from('Theresa'),from('T_Augustus_left_1'),from('AugustusWife'),from('Drone')
local reactions=from('Augustus')
-- A single plane for the two profiles keeps hands/flower registration exact.
local function arm(x,y,X,Y,suit)
 local middle=F((x+X)/2)-2
 local elbow=F((y+Y)/2)+5
 for i,r in ipairs({5,3,2}) do
  line(x,y,middle,elbow,suit[i],r)
  line(middle,elbow,X,Y,suit[i],r)
 end
 line(middle-1,elbow-3,X,Y-3,suit[4],1)
 oval(X,Y,5,5,skin[1]);oval(X,Y,3,3,skin[3]);box(X-2,Y-3,5,4,skin[5])
end
local cs={wood[1],wool[3],wool[5],wool[6]}
local ts={wood[1],leaf[4],iron[8],color('caffbc')}
local function flower(x,y,tilt)
 local X,Y=x+tilt,y-22
 line(x-1,y+7,X,Y,leaf[1],1);line(x,y+6,X,Y,leaf[3])
 poly({x,y-5,x-8,y-12,x-6,y-5,x,y-2},leaf[2]);line(x-5,y-9,x,y-5,leaf[4])
 poly({x,y-8,x+7,y-15,x+7,y-10,x+2,y-7},leaf[3])
 for i=0,7 do
  local a=i*.7854; local dx,dy=F(math.sin(a)*5),F(math.cos(a)*5)
  oval(X+dx,Y+dy,4,4,gold[2])
 end
 for i=0,7 do
  local a=i*.7854; local dx,dy=F(math.sin(a)*5),F(math.cos(a)*5)
  oval(X+dx,Y+dy,3,3,gold[5]);box(X+dx-1,Y+dy-2,3,2,gold[7])
 end
 oval(X,Y,5,4,gold[3]);oval(X,Y-1,4,3,gold[4]);box(X-2,Y-3,4,2,gold[6])
end
-- Draw on the same 24 by 24 pixel grid as the original profiles. A row can
-- contain holes (.) or leave part of the original cel untouched (space).
local function stamp(x,y,palette,rows)
 for j,row in ipairs(rows) do
  for k=1,#row do
   local token=row:sub(k,k)
   if token~=' ' then
    box(x+3*(k-1),y+3*(j-1),3,3,token=='.' and 0 or assert(palette[token]))
   end
  end
 end
end
local ink={
 ['0']=color('181818'),b=color('4f3121'),s=color('c86838'),
 p=color('f8c088'),w=color('f8f8d8'),m=color('400e11'),
 t=color('e87878'),g=color('61988c'),r=color('981218'),
 l=color('e8131e'),a=color('e3b3b3'),e=color('f2d5a6'),
 n=color('e57c3b'),h=color('eefff8'),v=color('c4fab4'),
 k=color('127e8e'),u=color('d82f36'),j=color('a8e57d')
}
local function profileGrid(x)
 for v=8,79,3 do for u=x,x+71,3 do
  box(u,v,3,3,im:getPixel(u+1,v+1))
 end end
end
local function protestPose()
 -- Chin forward, lowered brow, one clenched hand raised to the chin.
 tile(th,4,44,0,36,72,36)
 tile(th,7,8,0,0,72,36)
 stamp(7+13*3,8+4*3,ink,{
  'pebb0',
  '0ee0b',
  '0wkep0',
  '0wkep0',
  'neee0',
  'newm0',
  'eetm0',
  'he00'
 })
 stamp(4+8*3,8+10*3,ink,{
  '          00',
  '         0ee0',
  '   000   0ep0',
  '  0hhv0 0h00',
  ' 0uhhv00hhj0',
  ' 0uvvhhhvv0',
  '  0jvvvvj0',
  '   000000'
 })
end
local function caesarLaugh(high)
 -- Feet stay on their marks. Head rolls back by one cell at the crest,
 -- lifting the pauldron, his near hand across his chest.
 tile(ce,88,8+3*17,0,3*17,72,21)
 local y=high and 5 or 8
 tile(ce,88,y+3*10,0,30,72,24)
 if high then tile(ce,88,8+3*16,0,48,72,3) end
 local x=high and 91 or 88
 tile(ce,x,y,0,0,72,30)
 stamp(x+5*3,y+4*3,ink, high and {
  '.0pbbpppp',
  '.0bppbppp',
  '0wwwpppps',
  '0mmmbpps0',
  '.0ttpps0',
  '..0pps0',
  '..0000'
 } or {
  '.0pppppp',
  '.0pbbppp',
  '.0bppbpp',
  '0wwwppps',
  '.0mtpps0',
  '..0pps0',
  '..0000'
 })
 stamp(88+6*3,y+11*3,ink,{
  '   00    ',
  '  0pp0 00',
  '  0ps0ma0',
  '   0mrl0 ',
  '    0rr0 ',
  '     00  '
 })
end
local function caesarFront()
 tile(reactions,88,8,144,72,72,72)
 -- Two cells per brow, stepping inward above the pupils with clear temples.
 stamp(88+7*3,8+4*3,ink,{
  '0spppppps0',
  '0ppsssspp0',
  '0p0pppp0p0',
  '0pp0pp0pp0',
  '0pw0pp0wp0',
  '0sppsspps0',
  ' 0spbbps0 ',
  '  000000  '
 })
end
local function pair(i)
 local take=i>=4 and i<=15 and i-4 or nil
 local j=(take or 11)+1
 local step=({0,5,14,21,23,23,23,23,19,12,4,0})[j]
 local lean=({0,0,1,4,8,10,11,11,9,5,1,0})[j]
 if i==1 then protestPose();profileGrid(4) else tile(th,4+lean,8,0,0,72,72) end
 if i==2 or i==19 then caesarLaugh(i==2)
 elseif i==20 then caesarFront()
 else
  tile(ce,88-step,8,0,0,72,72)
  if i==3 then
   -- Short intake of breath before Caesar turns to deliver his own reply.
   stamp(88+7*3,8+4*3,ink,{
    'ppp00',
    'p00pp',
    'pgwpp',
    'pgwpp',
    'pppp',
    'mbp'
   })
  end
 end
 if i==2 or i==3 or i==19 or i==20 then profileGrid(88) end
 if take or i==16 or i==17 then
  local cx=({110,104,94,86,82,79,79,79,88,98,109,115})[j]
  local cy=({56,53,50,48,47,46,46,46,49,53,56,56})[j]
  local tx=({38,38,39,48,58,65,70,72,70,65,59,56})[j]
  local ty=({56,56,56,55,54,51,49,47,46,46,46,47})[j]
  if j<12 then arm(119-step,49,cx,cy,cs) end
  if j>=4 then arm(41+lean,49,tx,ty,ts) end
  local x=({110,104,94,86,82,79,77,75,70,65,59,56})[j]
  local y=({56,53,50,48,47,46,46,46,46,46,46,47})[j]
  flower(x,y,j<6 and -4 or j<9 and 0 or 5)
  box(x-2,y-1,5,4,skin[4]);box(x-2,y-1,5,2,skin[5])
  if j>=10 and i~=17 then
   box(42+lean,25,8,10,skin[6]);line(43+lean,31,46+lean,28,wood[1],1);line(46+lean,28,49+lean,30,wood[1],1)
   box(40+lean,34,5,3,color('fa9b78'));box(49+lean,36,4,2,wool[5])
  end
 end
end
cycle('Dandelion',160,84,4,21,9,pair)
local function counsel(i)
 tile(au,0,0,0,0,72,72)
 if i==0 then return end
 -- Use the original 24 x 24 grid and palette. Each cell is three texels.
 -- The head, expression, mantle and feet all stay on the original cel.
 local colors=pal('181818 545067 A29BC8 8680A5 706B8A CDB795 A8A1CF 6B2B20 B26E39 F8C088 4F3121 000000 F8F8D8 C86838 2A2A2A B9131A E87878 981218 625E79 E3B3B3 E7D1D1 400E11 907850 A88478 791217 E8131E E2C09E BA6D46')
 local c={}
 for j=1,#colors do c[('0123456789ABCDEFGHIJKLMNOPQR'):sub(j,j)]=colors[j] end
 -- Only the upper body turns. The far hand tucks behind the closer elbow.
 local folds={
  {
   '.......0IMMNL00CC0F0....',
   '......00L0N00CCPPLF0....',
   '......0HL0OL0CPPPHG0....',
   '.....0PH0OL00PPPHH00....',
   '.....0H0QQ00CCPPHL0.....',
   '......00QR0990CHPL0.....',
   '.......00009D00PH00.....',
   '.......0H0H00L0PLP0.....'
  },{
   '......00IMMNL00CC0F0....',
   '.....0CHL0N00CCPPLF0....',
   '.....0PH0OL00CPPPHG0....',
   '.....0H00009900PPH00....',
   '.....0099D0DDCCPPH0.....',
   '......0DR0H00HCHHL0.....',
   '.......00HOL0000H00.....',
   '.......0H0HLLL0PLP0.....'
  },{
   '......00IMMNL00CC0F0....',
   '.....0CHL0N00CCPPLF0....',
   '.....0PH0099D0PPPHG0....',
   '.....0099C0000PPPH00....',
   '.....0HDDJCPPPPPHH0.....',
   '.....0HH00JHHHHHHL0.....',
   '......0000L00000H00.....',
   '.......0H0HLLL0PLP0.....'
  }
 }
 for y,row in ipairs(folds[i]) do
  assert(#row==24)
  for x=1,24 do box((x-1)*3,(10+y)*3,3,3,c[row:sub(x,x)] or 0) end
 end
end
cycle('AugustusCounsel',72,72,4,4,1,counsel)
local function bowl(x,y,r)
 oval(x,y+3,r+2,6,wood[1]);oval(x,y+2,r,6,iron[3])
 box(x-6,y+6,12,2,iron[4]);box(x+3,y+3,4,3,iron[6])
 oval(x,y-1,r+1,5,iron[7]);oval(x,y-1,r,4,wood[2]);oval(x,y,r-1,3,wood[5])
 box(x-6,y-1,5,2,wood[7]);box(x+2,y+1,4,1,wood[8]);box(x+1,y-1,2,2,wood[3])
end
local function seat(x)
 box(x-22,67,46,9,wood[1]);box(x-21,68,44,5,wood[5]);box(x-20,68,42,2,wood[7])
 for j=-19,19,34 do box(x+j,75,6,18,wood[1]);box(x+j+1,75,3,14,wood[4]) end
end
local function supper(i)
 -- Back to front. Chair, occupants, table, food, then the hands in front.
 math.randomseed(670)
 local dining=i>0
 seat(34);seat(194)
 if dining then
  tile(ma,78,2,72,0,72,72)
  tile(ce,0,16,0,0,72,72,true)
  if i~=16 then tile(au,156,16,0,0,72,72) end
 end
 for _,x in ipairs({61,153}) do
  box(x,67,12,36,wood[1]);box(x+2,68,8,32,wood[4]);box(x+2,81,3,15,wood[6]);box(x+3,81,2,5,wood[7])
 end
 box(55,43,117,40,wood[1]);box(57,74,113,7,wood[3]);box(57,74,113,2,wood[6])
 for y=45,70,7 do
  box(56,y,115,6,wood[5]);box(56,y,115,1,wood[7])
  for j=1,18 do box(R(57,161),R(y+1,y+5),R(2,9),1,wood[R(4,6)]) end
 end
 box(94,45,32,36,wool[2]);box(96,45,28,28,wool[4]);box(100,45,1,31,wood[8]);box(119,45,1,31,wood[7])
 for x=94,124,4 do box(x,81,2,R(2,5),wood[7]) end
 for _,x in ipairs({60,164}) do box(x-3,74,6,8,iron[2]);box(x-1,77,3,2,iron[6]) end
 bowl(111,47,10);bowl(68,60,10);bowl(159,60,10)
 oval(114,65,14,7,wood[1]);oval(114,63,13,6,iron[4]);oval(114,61,12,5,iron[6])
 for j=1,3 do local x=101+j*6;oval(x,60,5,4,wood[4]);oval(x,59,5,3,wood[7]);box(x-2,57,3,2,wood[8]) end
 if dining then
  -- Bend from an elbow tucked against the tunic. The spoon reaches into
  -- the near side of the bowl while the hand stays in front of the chest.
  local poses={{15,58,26,60},{15,56,26,56},{14,54,25,52},{12,51,23,47},
               {9,48,19,44},{9,48,19,44},{12,51,22,48},{14,55,25,54}}
  local function eat(x,dir,phase)
   local p=poses[phase+1]
   local hx,hy=x+dir*p[1],p[2]
   local ex,ey=x+dir*p[3],p[4]
   local elbow=x+dir*3
   local ey0=hy<52 and 59 or 62
   for j,r in ipairs({5,3,2}) do
    line(x,54,elbow,ey0,cs[j],r)
    line(elbow,ey0,hx,hy,cs[j],r)
   end
   line(elbow,ey0-3,hx-dir*3,hy-3,cs[4],1)
   line(hx,hy,ex,ey,iron[1],1);line(hx,hy-1,ex,ey-1,iron[7])
   oval(ex,ey,4,2,iron[6]);box(ex-3,ey-2,6,2,phase<=4 and wood[7] or iron[7])
   oval(hx,hy,4,4,skin[1]);oval(hx,hy,3,3,skin[3]);box(hx-2,hy-3,5,4,skin[5])
  end
  if i~=16 then eat(192,-1,(i-1)%8) end
  eat(35,1,(i+3)%8)
  local up=i>=8 and i<=13
  arm(97,37,104,up and 33 or 43,{wood[1],wool[2],wool[4],wood[7]})
  line(106,up and 32 or 43,112,up and 31 or 47,iron[7],1)
 end
end
cycle('Porridge',228,110,4,17,8,supper)
-- Character cels and the separate battle idle share the camp palette.
if not app.params.only or app.params.only=='HearthCat' then dofile(art..'/Mews.lua') end
if not app.params.only or app.params.only=='HisHissness' or app.params.only=='HissBreath' or app.params.only=='OldSentinel' then dofile(art..'/Cel.lua') end
-- Three offset crescents cross each target in the same swipe.
local function rake(i)
 for n=0,2 do
  local function path(t)
   return 137+n*25-t*132-28*math.sin(t*3.14),5+n*6+t*152
  end
  local head=min(1,(i+1)*.31-n*.07)
  for k=0,48 do
   local t=k/48
   local age=head-t-max(0,i-2)*.015
   if age>=0 and t>max(0,(i-1)*.27-n*.08) then
    local x,y=path(t)
    local thick=max(1,F(1+(1-abs(.45-age))*5*math.sin(3.14*t)))
    oval(F(x),F(y),thick,2,wool[4])
    oval(F(x+1),F(y),max(1,thick-1),1,i<4 and gold[4] or wool[6])
    if i<4 then box(F(x),F(y),max(1,thick-1),3,iron[8]) end
   end
  end
 end
end
cycle('HissRake',192,176,3,6,20,rake)

-- Seated chess players. Opposing turns are timed on one 72-tick clock.
-- Plant the feet and lower body, then reach, lift and set down a piece.
if not app.params.only or app.params.only=='Chess' then
 local kids=from('Girl')
 local purple=pal('211427 432046 4e426e 635ea0 9794d4 e1dede')
 local boy=pal('15131e 242333 363254 4f4677 b7af79 fdeca6')
 local function player(index)
  local left=index<8
  local n=index%8+1
  local dir=left and 1 or -1
  local sx,sy=left and 504 or 72,left and 432 or 360
  local sleeve=left and purple or boy
  local reach=({0,1,4,7,9,9,6,0})[n]
  for y=0,71 do
   local dy=y<40 and F(reach*.36) or 0
   local dx=dir*F(reach*min(1,max(0,(57-y)/18)))
   tile(kids,20+dx,y+dy,sx,sy+y,72,1)
  end
  if n==1 then return end
  local x=56+dir*(reach-6)
  local y=42
  local t=56+dir*({0,10,17,23,26,30,19,5})[n]
  local ty=({0,36,35,36,31,36,33,35})[n]
  local ex,ey=F((x+t)/2),({0,45,43,41,39,40,42,44})[n]
  for k,r in ipairs({4,3,2}) do
   line(x,y,ex,ey,sleeve[k],r)
   line(ex,ey,t,ty,sleeve[k],r)
  end
  line(ex,ey-2,t-dir*3,ty-2,sleeve[5],1)
  if n>=4 and n<=6 then
   box(t-2,ty+1,5,8,wood[1]);box(t-4,ty+8,9,3,wood[1])
   box(t-1,ty+1,3,7,left and iron[7] or wood[3])
   line(t-3,ty+8,t+3,ty+8,left and gold[6] or wood[5])
  end
  oval(t,ty,4,4,wood[1]);oval(t,ty-1,3,2,skin[4])
  box(t-2,ty-3,4,2,skin[6])
 end
 cycle('Chess',112,72,4,16,12,player)
end
