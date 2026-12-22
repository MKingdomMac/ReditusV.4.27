-- Overworld return and approach. The front fork and rear luggage have different silhouettes.
dofile(app.params.root.."/Side.lua")
local function tread(x,y,phase,rear)
 disk(x,51,5,K,9);box(x-5,46,11,10,K)
 disk(x,51,4,M[1],8);box(x-4,48,8,9,M[1])
 v(x-4,46,10,M[3]);v(x-3,47,10,M[2]);v(x+3,46,11,M[2])
 for i=-1,2 do
  local k=46+(phase*(rear and -1 or 1))%4+i*4
  if k>45 and k<58 then
   ln(x-3,k,x,k+2,M[4]);ln(x+1,k+2,x+3,k+1,M[3]);dot(x-2,k,M[5])
  end
 end
 h(x-2,58,4,M[2])
end
local function lamp(x,y,rear)
 if rear then
  box(x-4,y-2,9,6,K);box(x-3,y-1,7,4,B[2]);h(x-3,y-1,7,M[6])
  box(x-2,y,5,2,F[1]);h(x-2,y,4,F[3]);dot(x-1,y,F[6]);dot(x,y,F[5])
  h(x-2,y+3,5,M[2])
 else
  disk(x,y,6,K);disk(x,y,5,B[2]);disk(x,y-1,5,B[4],4);h(x-2,y-5,5,B[6])
  disk(x,y,4,B[1]);disk(x,y,3,B[5]);disk(x,y-1,3,B[6],2);disk(x-1,y-1,2,rgb('fff9c9'))
  h(x-3,y+3,6,B[4]);dot(x-4,y+1,B[5]);dot(x+4,y-2,B[7])
 end
end
local function boot(x,y,d)
 box(x-3,y-5,7,12,K);box(x-2,y-4,5,9,C[3]);box(x-2,y-3,3,6,C[4])
 h(x-2,y-1,5,M[2]);h(x-2,y,3,B[4]);dot(x-1,y,B[6])
 box(x-3,y+2,7,5,K);box(x-2,y+3,5,2,C[3]);h(x-2,y+3,4,C[5])
 h(x-3,y+6,6,M[2]);h(x-2,y+6,3,M[5])
 disk(x,y-6,3,K);disk(x,y-6,2,B[2]);h(x-1,y-7,3,B[5]);h(x-2,y-6,3,B[4]);dot(x+d,y-5,M[4])
end
local function broadcoat(x,y,rear,j)
 local flutter=rnd(si(j*pi/4)*1.8)
 poly(K,shift({-7,-5,-11,0,-10,7,-13,12+flutter,1,10,12,12-flutter,10,4,9,-2,5,-5},x,y))
 poly(R[2],shift({-6,-4,-10,0,-8,7,-11,10+flutter,0,9,10,10-flutter,8,0,4,-4},x,y))
 poly(R[4],shift({-5,-3,-8,1,-7,7,-10,10+flutter,-5,8+flutter,5,6,6,-2},x,y))
 line(R[5],shift({-8,1,-5,-3,1,-2},x,y))
 line(R[3],shift({3,0,1,3,6,6,9,9-flutter},x,y),2)
 line(B[4],shift({-11,10+flutter,-5,8+flutter,1,8,6,8,10,10-flutter},x,y))
 line(R[1],shift({-7,-4,-1,1,6,-4},x,y),3)
 line(B[4],shift({-8,-4,-2,1,6,-4},x,y))
 if rear then
  line(C[1],shift({-7,-2,1,4,7,6},x,y),3);ln(x-7,y-2,x+7,y+6,C[4])
  disk(x,y+3,3,R[1]);disk(x,y+3,2,B[4]);h(x-1,y+2,3,B[6]);dot(x,y+3,G[3])
 else
  v(x,y+2,5,B[3]);h(x-1,y+2,3,B[6]);h(x-1,y+5,3,B[4])
 end
end
function axial(anim,j,duo,rear)
 local parts={}
 for i=1,#names do parts[i]=canvas()end
 local driving=anim=="Drive"
 local p=driving and j or 0
 local bob=driving and ({0,-1,0,0,1,0,-1,0})[j+1] or (j==2 and 1 or 0)
 local lean=driving and ({0,1,1,0,0,-1,-1,0})[j+1] or 0
 local tick=driving and (j==2 and 1 or 0) or ((j==2 or j==3)and -1 or 0)
 local x=32+lean;local y=34+bob
 local dir=rear and 'rear' or 'front'
 layer(parts[1])
 disk(x,42+bob,12,K,12);box(x-11,36+bob,23,12,M[2])
 for _,d in ipairs{-1,1}do
  local u=x+d*9
  pipe(x+d*4,50,u,42+bob,2)
  for k=0,3 do h(u-3,y+5+k*2,7,M[4]);h(u-2,y+5+k*2,3,M[6]);dot(u+2,y+6+k*2,B[2]) end
  line(B[2],{u,y+6,u+d*2,y+13,u,y+16,x+d*4,y+17},3)
  line(B[5],{u-1,y+6,u+d*2-1,y+13,u-1,y+16,x+d*4,y+17})
  boot(x+d*13,y+11,d)
 end
 tread(32,51,p,rear)
 -- Stagger the passenger so both headbands are visible in the narrow silhouette.
 local close=duo and (rear and 8 or 4) or 4
 local far=duo and (rear and 4 or 8) or nil
 if duo then
  local u=rear and x+6 or x-7
  local sy=11+bob+tick
  layer(parts[far])
  broadcoat(u,sy+11,rear,j)
  head(parts[far+1],parts[far+2],u,sy,dir,far==8 and 2 or 1,false)
 end
 local cx=duo and (rear and x-3 or x+3) or x
 local hy=(duo and 23 or 17)+bob+tick
 layer(parts[close]);broadcoat(cx,hy+10,rear,j)
 head(parts[close+1],parts[close+2],cx,hy,dir,close==8 and 2 or 1,false)
 layer(parts[3])
 for _,d in ipairs{-1,1} do
  local fx=x+d*16
  pipe(x+d*3,y+1,x+d*14,y-3,1)
  ln(x+d*12,y-3,x+d*20,y-3,K,3)
  ln(x+d*13,y-3,x+d*20,y-3,M[4])
  dot(fx+d*4,y-4,B[5]);dot(fx+d*4,y-3,B[3])
  local sx=duo and rear and (x+1) or cx
  local sy=duo and rear and (y-12) or hy+9
  sleeve(sx+6*d,sy,x+12*d,y-4,fx,y-4);smallGrip(fx,y-3)
  if duo then
   layer(parts[11])
   if rear then if d==-1 then sleeve(cx+6*d,hy+9,x+10*d,y+3,x+12*d,y+1)end
   else if d==1 then sleeve(x-4+d*5,y-12,x+11*d,y-9,x+8*d,y-6)end end
   layer(parts[3])
  end
 end
 -- Front and rear metalwork sit in front of the legs.
 layer(parts[7])
 if not rear then
  disk(x,y+2,8,K,6);disk(x,y+2,7,T[3],5);h(x-4,y-2,8,T[5])
  for _,d in ipairs{-1,1}do
   local u=x+d*6
   pipe(u,y,32+d*6,51,2)
   ln(u,y,32+d*6,50,B[4]);v(u,y+2,7,B[6])
   h(u-1,y+5,3,K);h(u-1,y+6,3,B[4]);h(u-1,50,3,M[6])
   disk(x+d*9,y+1,2,K);h(x+d*9-1,y,3,B[4]);dot(x+d*9-1,y+1,F[6])
  end
  disk(32,y+11,6,K,4);disk(32,y+11,5,T[3],3)
  h(28,y+10,8,T[4]);h(29,y+9,5,T[5]);h(30,y+9,3,T[6]);h(32,y+12,4,T[2])
  h(28,y+13,9,K);h(29,y+12,3,B[4]);dot(29,y+11,B[6])
  lamp(x,y+2,false)
 else
  for _,d in ipairs{-1,1}do
   local u=x+8*d
   box(u-3,y+4,7,11,K);box(u-2,y+5,5,9,C[3]);h(u-2,y+5,5,C[5])
   box(u-2,y+6,5,3,T[4]);h(u-2,y+6,5,T[6]);v(u,y+6,7,B[2]);dot(u,y+9,B[5])
   h(u-2,y+12,5,M[2]);h(u-2,y+13,5,C[4])
  end
  disk(32,y+11,6,K,5);disk(32,y+11,5,R[3],4)
  h(29,y+8,6,R[5]);h(28,y+9,3,R[4]);h(29,y+14,7,R[2])
  h(30,y+15,5,B[3]);lamp(32,y+10,true)
  disk(x-8,y+14,4,K);disk(x-8,y+14,3,M[4]);disk(x-8,y+14,2,M[1])
  h(x-9,y+11,3,M[6]);h(x-9,y+16,3,M[3])
 end
 local sx=x+(rear and -16 or 16)
 layer(parts[2]);stack(sx,y+10)
 layer(parts[13]);vent(sx,y,j,driving)
 if driving then
  for d=-1,1,2 do local s=5+(j*3+4*d)%8;dot(32+d*s,53+s%7,C[5]);dot(30+d*s,54+(s+2)%5,C[4])end
 end
 -- The bottle stays in the outside hand and clear of both crowns.
 if duo then
  local armLayer=rear and 7 or 11
  local fx=rear and x+19 or x-21
  local fy=rear and y+1 or y-11
  layer(parts[armLayer]);sleeve(rear and cx+7 or x-11,rear and hy+8 or y-12,rear and fx-6 or fx+3,fy+5,fx,fy)
  layer(parts[12]);miniature(fx,fy-1,j)
 end
 -- Swap the sleeve and the coat into the nearer plane for a head-on view.
 parts[3],parts[4]=parts[4],parts[3]
 if rear and duo then
  parts[11],parts[7]=parts[7],parts[11]
  for xx=0,63 do for yy=0,63 do
   if parts[9]:getPixel(xx,yy)~=0 or parts[10]:getPixel(xx,yy)~=0 then
    parts[5]:drawPixel(xx,yy,0)
   end
  end end
 end
 return parts
end
function world(anim,j,duo,dir)
 if dir=='Front' or dir=='Back' then return axial(anim,j,duo,dir=='Back')end
 local parts=side(anim,j,duo)
 if dir=='Left' then
  -- Near arm braces against the driver. Right arm and bottle move to the far side.
  local bob=anim=='Drive' and ({0,-1,0,0,1,0,-1,0})[j+1] or (j==2 and 1 or 0)
  put(parts[3],parts[11]);parts[11]:clear()
  layer(parts[11]);sleeve(13,25+bob,18,30+bob,25,27+bob)
  for _,m in ipairs(parts)do m:flip(FlipType.HORIZONTAL)end
 end
 -- Swap the sleeve and the coat into the nearer plane for a head-on view.
 parts[3],parts[4]=parts[4],parts[3]
 if rear and duo then parts[11],parts[7]=parts[7],parts[11] end
 return parts
end

