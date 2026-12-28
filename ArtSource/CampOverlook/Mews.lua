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

-- His Hissness. Authored at one pixel per cm. Append to Paint.lua.
local ink=pal('161321 292034 40334b 544b65 776f85 9e98a6 c6bcc0 e8dacf fff3d6 802535 db4640 ef974b ffe177 bc7265')
local function sprite(x,y,rows)
 for j,row in ipairs(rows) do for i=1,#row do
  local k=tonumber(row:sub(i,i),16);if k then px(x+i-1,y+j-1,ink[k]) end
 end end
end
-- Full cheeks with high tips, a dark M, cream whisker pads and tilted gold eyes.
local face={
 '.11.................11.',
 '.1611.............1161.',
 '.156711..11111..117651.',
 '.15e456116636611654e51.',
 '.14ee6767533357676ee41.',
 '.14e357556343655753e41.',
 '.134653755626557356431.',
 '..1566236554556326651..',
 '.156877445636544778651.',
 '.135521111454111125531.',
 '12563319d11311d91336521',
 '.147661cb16661bc166741.',
 '12558774478e87447785521',
 '..168889891e198988861..',
 '11347789998189998774311',
 '..1156878811188786511..',
 '.11..1467889887641..11.',
 '....1..145686541..1....'}
local profile={
 '...11.......11....',
 '...1611....151....',
 '...15761111651....',
 '...15e65535651....',
 '...14ee46343651...',
 '..14534576535661..',
 '.136625667743561..',
 '..14532677441111..',
 '.1366524466519d11.',
 '..15675355561b1681',
 '1124576556888789e1',
 '..136768899999911.',
 '.11.156888799881..',
 '.....1456777651...'}
local function stroke(path,rad,c)
 for j=1,#path-1 do
  local v,u=path[j],path[j+1];local n=max(1,abs(u[1]-v[1]),abs(u[2]-v[2]))
  for l=0,n do oval(F(v[1]+(u[1]-v[1])*l/n+.5),F(v[2]+(u[2]-v[2])*l/n+.5),rad,rad,ink[c]) end
 end
end
local function brush(path)
 stroke(path,4,1);stroke(path,3,3);stroke(path,2,5)
 for j=2,#path do
  local x,y=table.unpack(path[j])
  oval(x,y,3,3,ink[j%2==0 and 3 or 5])
  line(x-2,y-1,x,y-2,ink[j%2==0 and 4 or 7])
 end
end
local function cat(i)
 if i<12 then
  local t=({0,1,2,3,2,1,0,-1,-2,-2,-1,0})[i+1]
  local b=({0,0,0,-1,-1,-1,-1,0,0,0,0,0})[i+1]
  brush({{30,39},{25,39},{20,37},{16,33},{15,28},{14+t,23},{11+t,20+t}})
  sprite(21,24,{
    '....11443334555544311...',
    '...145722223333232451...',
    '...1456577aaaabbba651...',
    '..14535686568878766541..',
    '..15622467789989763751..',
    '.145635246789998753651..',
    '.156625517789897726341..',
    '14554436158878787156451.',
    '15534456156778765147551.',
    '15322446214656541146441.',
    '14455433215634331155331.',
    '13566534315653321164221.',
    '12555343215653211554321.',
    '12233333115653111553321.',
    '.146776311675411156521..',
    '.178878116887311678851..',
    '.161111178989715989961..',
    '..11111187868717868761..',
    '.......11111111111111...'})
  sprite(24,20+b,{'11356678897777665511','14666889999998876651','14578889999899887641','13556788889888877531','.133455677776554331.','..1a333344444333a1..','..1bbaaaaaaaaaabb1..','...11bbbaaaabbb11...','......111cc111......','........1d9c1.......','........1cbd1.......','.........111........'})
  sprite(22,4+b,face)
  if i==6 then sprite(23,3+b,{'11','1611','156611'}) end
  if i==8 or i==9 then
   for _,x in ipairs({28,35}) do box(x,14+b,4,2,ink[5]);box(x,15+b,4,1,ink[1]);if i==8 then box(x+1,16+b,2,1,ink[12]) end end
  end
 else
  local j=i-11
  local dy=({0,-2,-3,-1,1,2,2,1})[j];local dx=({0,1,2,2,0,-1,-1,-1})[j]
  local y=29+dy
  local function leg(x,z,ex,ey,hx,hy,far)
   local path={{x,z},{ex,ey},{hx,hy}}
   stroke(path,3,1);stroke(path,2,far and 3 or 5)
   oval(hx+1,hy,4,2,ink[1]);oval(hx+1,hy,3,1,ink[far and 5 or 8])
   if not far then line(ex-1,ey-1,hx-1,hy,ink[6]);px(hx+3,hy,ink[9]) end
  end
  local function foot(x,z,q,far)
   local a=math.pi*q/4
   local tx=x+F(math.cos(a)*9)
   local ty=40+min(0,F(7*math.sin(a)))
   leg(x,z,F((x+tx)/2)+(x>32 and -3 or 3),F((z+ty)/2),tx,ty,far)
  end
  foot(24,y+1,j-2,true);foot(42,y+1,j+2,true)
  brush({{21,y},{17,y-3},{14,y-7},{10,18-dy},{6,17-dy*2}})
  oval(32,y,16,8,ink[1]);oval(32,y,15,7,ink[4]);oval(32,y-2,14,5,ink[6])
  for k=0,3 do local x=23+k*5;line(x,y-5,x-2,y+1,ink[3],1);line(x,y-6,x+1,y-6,ink[7]) end
  foot(22,y,j,false);foot(44,y,j+4,false)
  oval(44,y-2,7,8,ink[7]);line(41,y-8,47,y+1,ink[10],1)
  oval(48,y+2,2,2,ink[1]);oval(48,y+2,1,1,ink[13])
  sprite(40+dx,12+dy,profile)
 end
end

-- New small tabby painted on a 96 x 72 cel (3 pixels per 2 cm).
-- Keep the existing poses and timing, then ink the face and fur at the final scale.
local cool=pal('100e20 241c36 3b2d50 524665 71668a 9289a6 b8b0c4 e8dbda fff4dc 7f1935 e03b3e ec873e ffdb55 c06474')
local lit=pal('1b172b 342744 4b3c5e 696081 8e87aa b1adc6 d9d0dc f4e7d8 fffae5 a51f36 fa543c ffac4b fff495 f59593')
local shade=pal('120e20 211930 312341 403554 584969 726788 94859e b6a2ac e3cec5 590f30 b82a35 cc5428 f39c32 9b4963')
local rev={}
for k,c in ipairs(ink) do rev[c]=k end
local function tuft(x,y,h,m,d)
 line(x,y,x+3*d,y+1,m);line(x,y-1,x+d,y-1,h);px(x+2*d,y,h)
end
local function fine(i)
 im=Image(64,48,ColorMode.RGB);cat(i)
 local sketch=im
 im=Image(96,72,ColorMode.RGB)
 local function tone(x,y)
  if x<0 or x>63 or y<0 or y>47 then return 0 end
  return rev[sketch:getPixel(x,y)] or 0
 end
 for y=0,71 do for x=0,95 do
  local u,v=F(x*2/3),F(y*2/3)
  local a=tone(u,v)
  if a>0 then
   local n,w,e,s=tone(u,v-1),tone(u-1,v),tone(u+1,v),tone(u,v+1)
   local c=cool[a]
   if y%3~=1 and n<a and (w==a or e==a) then c=lit[a]
   elseif s<a and y%3~=0 and a>1 then c=shade[a]
   elseif (x%3==2 and w>a and n>=a) or (x%3==0 and e<a and x>53) then c=shade[a]
   elseif a==1 and n==0 then c=lit[2] end
   px(x,y,c)
  end
 end end
 if i<12 then
  local b=(i>=3 and i<=6) and -2 or 0
  local function spot(x,y,c) px(x,y+b,c) end
  local function l(x,y,a,b2,c) line(x,y+b,a,b2+b,c) end
  -- Feathering at the ears, silver mane and the dark bars.
  for _,d in ipairs({-1,1}) do
   local function X(n)return 50+d*n end
   l(X(15),11,X(12),16,shade[14]);l(X(14),12,X(12),14,lit[14])
   l(X(13),16,X(12),14,lit[8]);spot(X(15),10,lit[7])
   l(X(8),15,X(5),17,lit[7]);spot(X(7),15,lit[8])
   l(X(11),22,X(14),20,cool[4]);l(X(13),22,X(15),21,lit[6])
   l(X(10),26,X(14),25,lit[8]);l(X(12),27,X(17),27,shade[7])
   l(X(10),28,X(16),29,lit[8]);spot(X(17),29,cool[4])
   l(X(7),29,X(11),30,lit[9]);l(X(4),31,X(6),30,shade[8])
   l(X(4),32,X(9),31,cool[6]);l(X(6),33,X(10),32,lit[8])
   l(X(10),36,X(13),35,lit[9]);l(X(8),37,X(11),37,cool[6])
   l(X(1),13,X(2),16,cool[3]);l(X(3),12,X(4),14,lit[7])
   local xx=X(6)
   -- Upper lid, amber iris, slit pupil, catchlight. Blink closes inward.
   for a=-3,3 do
    for r=20,24 do spot(xx+d*a,r,cool[5]) end
   end
   l(X(3),21,X(9),19,cool[1]);l(X(4),20,X(10),18,cool[2])
   if i~=8 and i~=9 then
    l(X(4),22,X(8),20,cool[12]);l(X(4),23,X(8),21,cool[13])
    l(X(4),24,X(8),22,lit[13]);l(X(4),25,X(8),23,cool[3])
    l(X(6),21,X(6),23,cool[1]);spot(X(5),21,lit[9]);spot(X(7),23,cool[12])
    spot(X(9),20,cool[1])
   else
    l(X(3),23,X(9),22,cool[1]);l(X(4),24,X(8),23,i==8 and cool[12] or lit[6])
   end
   l(X(1),28,X(3),29,cool[3]);l(X(4),29,X(5),28,cool[3])
   spot(X(6),27,shade[7]);spot(X(8),26,shade[7])
  end
  l(49,24,51,24,cool[14]);spot(50,25,lit[14]);l(50,26,50,28,cool[1])
  -- An enamel collar, ribbed bell and engraved rim.
  l(37,38,44,41,cool[10]);l(38,38,44,40,lit[11]);l(55,41,62,38,cool[10])
  l(56,40,61,38,lit[11])
  oval(50,45+b,4,4,cool[2]);oval(50,45+b,3,3,gold[3]);oval(49,44+b,2,2,gold[5])
  l(48,43,49,43,gold[7]);l(47,46,53,46,gold[2]);l(50,46,50,48,gold[1]);spot(52,47,gold[5])
  tuft(38,47,lit[6],cool[4],-1);tuft(38,53,lit[5],cool[3],-1)
  tuft(44,49,lit[8],cool[7],1);tuft(47,53,lit[7],cool[6],1)
  tuft(59,51,lit[6],cool[4],1)
  for _,x in ipairs({45,56}) do
   line(x-1,58,x,59,lit[9]);line(x,61,x,62,cool[5]);line(x+3,61,x+3,62,cool[6])
  end
  for j=0,2 do tuft(24-j*2,51-j*6,lit[6],cool[4],-1) end
 else
  local j=i-11;local dy=({0,-2,-3,-1,1,2,2,1})[j];local dx=({0,1,2,2,0,-1,-1,-1})[j]
  local x,y=F((40+dx)*1.5+.5),F((12+dy)*1.5+.5)
  line(x+19,y+17,x+27,y+16,lit[7]);line(x+19,y+18,x+26,y+19,lit[8])
  tuft(x+8,y+16,cool[8],lit[6],-1)
  for k=0,3 do tuft(35+k*7,F((23+dy)*1.5),lit[7],cool[6],-1) end
 end
end
cycle('HearthCat',96,72,5,20,12,fine)