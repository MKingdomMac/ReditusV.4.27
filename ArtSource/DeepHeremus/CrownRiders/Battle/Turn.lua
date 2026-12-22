dofile(app.params.root.."/Battle/Poses.lua")
local turnLabels={'Fork and far tyre','Driver | leaning coat','Driver | head','Driver | crown','Passenger | cloak','Passenger | head','Passenger | crown','Rear tyre and fender','Luggage and muffler','Throwing arm and glass','Skid and impact'}
for _,s in ipairs(turnLabels)do castLayers[#castLayers+1]='Turn | '..s end
local function backHead(s,c,x,y,dir)
 layer(s)
 local function L(col,l,w)line(col,cut(l,x,y),w)end
 local function P(col,l)poly(col,cut(l,x,y))end
 P(K,{-12,28,-12,15,-8,10,-2,8,4,8,11,13,12,19,11,28,8,32,7,38,-7,38,-9,33})
 P(S[3],{-11,27,-11,15,-6,10,2,9,8,12,11,17,10,27,7,32,6,36,-6,36,-7,30})
 P(S[5],{-10,24,-10,14,-5,11,3,10,9,14,9,23,5,28,-3,28})
 P(S[6],{-8,22,-9,14,-5,11,2,10,6,13,7,22,3,26,-5,25})
 L(S[4],{-8,24,-5,28,1,29,5,27});L(S[2],{-7,30,0,32,7,30})
 L(S[2],{-4,33,2,34,6,33});L(S[4],{-4,12,0,11,3,13,4,15})
 h(x-5,y+12,4,S[7]);h(x+5,y+23,2,S[5])
 for d=-1,1,2 do
  disk(x+11*d,y+26,2,K,4);disk(x+11*d,y+26,1,S[4],3);v(x+11*d,y+25,3,S[3])
 end
 -- The rear clasp, top hoop and verdigris prongs.
 layer(c)
 L(K,{-11,17,-8,11,-3,8,3,8,8,12,11,17},3)
 L(M[3],{-11,17,-8,12,-3,8,3,8,8,12,11,17})
 box(x-13,y+15,27,6,K);box(x-12,y+16,25,4,M[3]);h(x-10,y+16,21,M[5])
 h(x-9,y+17,5,M[6]);h(x+4,y+17,6,M[4]);h(x-1,y+19,7,M[2])
 for i=-1,1 do
  local u=x+i*10;local z=y+(i==0 and 1 or 8)
  ln(u,y+16,u+i*2,z,K,4);ln(u,y+16,u+i*2,z,G[1],3)
  ln(u,y+14,u+i*2,z+1,G[3],2)
  ln(u,y+13,u+i*2,z+2,i==0 and B[6] or G[5])
  stud(u,y+18,true)
 end
 box(x-4+dir,y+14,9,8,K);box(x-3+dir,y+15,7,6,M[3])
 h(x-2+dir,y+15,5,B[4]);box(x-1+dir,y+16,3,4,B[5]);v(x+dir,y+16,3,G[3]);dot(x+dir,y+17,G[5])
end
local function coatBack(x,y,w,p,d)
 local bend=rnd(si(p*pi/4)*3)
 local function L(col,l,t)line(col,cut(l,x,y),t)end
 local function P(col,l)poly(col,cut(l,x,y))end
 P(K,{-24,8,-22,-4,-13,-11,4,-13,17,-9,24,1,w+11,19,w+14,32,w+18,41,w+12,37,w+10,44,w-3,39,w-20,42+bend,w-16,32,w-24,36+bend,w-17,24})
 P(R[2],{-22,8,-20,-3,-13,-9,4,-11,16,-7,22,1,w+10,19,w+13,31,w+16,38,w+12,34,w+9,42,w-3,37,w-18,40+bend,w-13,28,w-21,34+bend,w-15,24})
 P(R[4],{-21,7,-18,-4,-9,-9,4,-10,15,-6,16,4,w+7,20,w+11,34,w-5,28,w-16,35+bend,w-11,20})
 L(R[5],{-20,5,-19,-2,-14,-6,-2,-8,11,-7},2)
 L(R[3],{-13,5,w-7,16,w-10,25},3);L(R[6],{-10,4,w-8,12,w-5,16})
 L(R[2],{13,2,w+4,12,w+2,20},2)
 L(K,{w-15,18,w-1,21,w+11,18},6)
 L(C[3],{w-14,18,w-1,21,w+10,18},4);L(C[5],{w-14,17,w-1,20,w+10,17})
 L(K,{-15,-7,w+7,18},6);L(C[4],{-15,-7,w+7,18},4);L(C[5],{-15,-8,w+7,17})
 L(K,{-15,-10,-9,-1,0,3,13,-3,15,-10},6)
 L(R[3],{-15,-10,-9,-1,0,3,13,-3,15,-10},4)
 L(B[5],{-16,-9,-10,0,0,5,13,-1,16,-9})
 L(B[3],{w-15,36+bend,w-5,32,w+9,36,w+12,33})
 bolt(x+w//2,y+9,true);stud(x+w//2+5,y+13)
 L(R[1],{-13,3,-9,6,w-9,11,w-10,16});L(R[5],{-12,6,w-9,12})
 L(R[1],{9,4,6,10,w+5,16});L(R[6],{7,4,3,10})
 L(R[3],{w+4,24,w-1,28,w-3,35},3)
 L(C[3],{w-11,23,w-5,25,w-9,31},2)
 for i=0,2 do stud(x-11+i*3,y-5+i*3,true)end
end
local function tyre(x,y,r,c,s,phase,rear)
 -- The contact patches stay round in elevation. Axle and tread are projected separately.
 local half=rnd((rear and 11 or 8)*s)
 local w=math.max(2,rnd(r*math.abs(c)))
 local side=c>=0 and 1 or -1
 local cap=x+half*side
 local z=phase*pi/8
 for _,d in ipairs{-1,1}do disk(x+d*half,y,w,K,r)end
 box(x-half,y-r,half*2+1,2*r+1,K)
 if half>1 then
  box(x-half+1,y-r+1,half*2-1,r*2-1,M[1])
  for n=0,27 do
   local a=z+n*pi/14
   if si(a)>0 then
    local tx=x-side*rnd(w*si(a))
    local k=y+rnd((r-2)*co(a))
    ln(tx-half+1,k-1,tx,k+1,M[3],2);ln(tx,k+1,tx+half-1,k-1,M[2],2)
    ln(tx-half+2,k-2,tx-1,k,M[4]);dot(tx+1,k,M[4]);dot(tx+half-1,k-2,M[3])
   end
  end
 end
 if w>3 then
  disk(cap,y,w,K,r);disk(cap,y,w-1,M[2],r-2);disk(cap,y,w-2,M[1],r-4)
  local function pos(ang,rad)return cap+rnd(rad*math.abs(c)*co(ang)),y+rnd(rad*si(ang))end
  for i=0,25 do local a=z+pi*i/13
   local X,Y=pos(a,r-1);local U,V=pos(a+.09,r-3)
   ln(X,Y,U,V,M[3])
  end
  disk(cap,y,math.max(1,rnd((r-8)*math.abs(c))),M[5],r-8)
  disk(cap,y,math.max(1,rnd((r-10)*math.abs(c))),K,r-10)
  for i=0,13 do local u,v=pos(z+i*pi/7,r-10)
   ln(cap,y,u,v,i%2==0 and M[4] or M[3])
  end
  disk(cap,y,math.max(1,rnd(10*math.abs(c))),M[1],10)
  disk(cap,y,math.max(1,rnd(8*math.abs(c))),rear and B[4] or M[5],8)
  disk(cap,y,math.max(1,rnd(6*math.abs(c))),M[2],6);bolt(cap,y)
 end
 local tone=rear and R or T
 local mid=x-rnd(3*c)
 local ww=math.max(11,w-4)
 for i=-2,2 do
  local arr={mid-ww,y-r+9+i,mid-ww*.55,y-r-1+i,mid-3,y-r-4+i,mid+ww*.43,y-r-3+i,mid+ww,y-r+5+i}
  line(i==-2 and K or i==2 and K or i==0 and tone[5] or tone[3],arr,3)
 end
 h(mid-5,y-r-5,9,tone[6]);stud(mid-ww//2,y-r+1,true);stud(mid+ww//2,y-r,true)
 if rear then
  local l=mid-rnd(c*ww*.5);local h0=y-r
  box(l-6,h0-6,13,9,K);box(l-5,h0-5,11,7,M[4]);box(l-4,h0-4,9,5,R[3])
  h(l-4,h0-4,7,F[3]);h(l-3,h0-3,5,F[5]);h(l-4,h0,8,R[2]);dot(l-3,h0-3,F[7])
 end
end
local function turningHead(s,b,x,y,dir,k,who)
 if k<30 or k>=148 then
  face(s,b,x,y,who,"strain")
  if dir<0 then
   local function reverse(m)
    local original=m:clone();original:flip(FlipType.HORIZONTAL)
    m:clear();put(m,original,x*2-BW,0)
   end
   reverse(s);reverse(b)
  end
 else
  backHead(s,b,x,y,dir)
  if k<70 or k>118 then
   -- Profile revealed at the trailing edge of either three-quarter view.
   layer(s)
   local function point(u,v,c)dot(x+u*dir,y+v,c)end
   for q=22,32 do
    for i=3,11 do point(i,q,S[i>8 and 5 or 4])end
   end
   for i=4,10 do point(i,23,S[2]);point(i,24,S[3]);point(i,26,S[3])end
   for i=6,9 do point(i,25,S[7]);point(i,26,S[7])end
   for i=1,3 do point(10+i,26+i,S[5]);point(11+i,26+i,K);point(10+i,30,S[2])end
   for i=7,11 do point(i,34,K);point(i,35,S[4])end
   for i=0,4 do point(12-i,33+i,K);point(4+i,37,K)end
   disk(x-dir,y+26,3,S[2],4);disk(x-dir,y+26,2,S[5],3)
   v(x-dir,y+26,2,S[3]);layer(b)
   box(x+dir*9-3,y+15,6,6,K);bolt(x+dir*9,y+17,true)
  end
 end
end
local sweepAngles={0,0,0,0,0,0,18,38,61,84,106,129,149,158,160,160}
function sweep(j)
 local k=sweepAngles[j+1]
 if k==0 then return battlePose('Sweep',j,{brace=({0,1,2,4,5,4})[j+1] or math.max(0,25-j)})end
 local a=blankParts()
 local angle=k*pi/180
 local c,s=co(angle),si(angle)
 local d=c>=0 and 1 or -1
 local p=j%8
 local thrust=(k>125 and rnd((k-125)/6) or 0)
 local x=96+thrust
 local fx=x+rnd(56*c)
 local fy=110-rnd(14*s)
 local rx=x-rnd(56*c)
 local ry=107-rnd(thrust*2.3)
 local dx=x+rnd(9*c+12*s)-(k>=118 and k<148 and 6 or 0)
 local dy=rnd(15-17*s)+math.floor(thrust/2)
 local tx=x-rnd(39*c+8*s)
 local ty=rnd(6+18*s)-thrust
 local barx=x+rnd(31*c)
 local bary=57-rnd(8*s)
 layer(a[19])
 tyre(fx,fy,24,c,s,p,false)
 local u=barx+8*d
 poly(K,{u-18,bary+9,u+16,bary+11,u+12,bary+25,u-16,bary+27})
 disk(u,bary+16,15,T[3],9);disk(u,bary+14,13,T[4],6)
 h(u-6,bary+9,12,T[6]);bolt(u+5*d,bary+13,true)
 route({u,bary+19,x,94},5,B)
 if math.abs(c)>.5 then
  local U=fx+10*d;local V=fy-43
  route({U,V+1,U-8*d,V+4,barx,bary+11},4);route({U,V+4,fx,fy-11},3)
  disk(U,V,9,K);disk(U,V,8,M[4]);disk(U+3*d,V,6,B[4],8);disk(U+5*d,V-1,4,F[6],6)
  h(U-4,V,12,M[3]);v(U+6*d,V-7,13,M[4])
 end
 route({barx,bary,fx,fy},6)
 line(B[5],{barx,bary+3,fx-2,fy-3},2)
 for i=0,5 do local u=barx+rnd((fx-barx)*(.38+i*.076));local v=bary+rnd((fy-bary)*(.38+i*.076))
  ln(u-5,v+1,u+5,v-1,K,3);ln(u-4,v,u+4,v-2,M[6])
 end
 route({rx,ry,x,112,fx,fy},6)
 disk(x,92,20,K,25);disk(x,92,18,M[3],23)
 for i=0,8 do h(x-15,89+i*3,28,M[5]);h(x-10,89+i*3,7,M[7])end
 disk(x,108,11,K);disk(x,108,9,B[3]);disk(x,108,7,M[2]);bolt(x,108)
 local w=rnd(6+18*s)
 route({barx-w,bary,barx+w,bary},3)
 disk(barx+8*d,bary+2,10,K);disk(barx+8*d,bary+2,8,M[3]);h(barx+6*d-4,bary-5,9,M[6])
 layer(a[20])
 for _,dir in ipairs{-1,1}do
  local u=barx+dir*w
  local elbow=dx+dir*18
  local wrist=u-dir*5
  line(K,{dx+dir*10,dy+43,elbow,bary-1,wrist,bary-5},12)
  line(R[2],{dx+dir*10,dy+43,elbow,bary-1,wrist,bary-5},10)
  line(R[4],{dx+dir*10,dy+41,elbow,bary-3,wrist,bary-7},5)
  ln(wrist-dir*4,bary-9,wrist-dir*2,bary+1,K,3)
  ln(wrist-dir*4,bary-9,wrist-dir*2,bary+1,B[5])
  barHand(u,bary,dir,false)
 end
 coatBack(dx,dy+42,x-dx,p,d)
 if c>0 then knee(x-2,79,false,p);tatters(a[20],x-2,79,false,p) else
  local leg=plane();layer(leg);knee(94,79,false,p);tatters(leg,94,79,false,p);leg:flip(FlipType.HORIZONTAL)
  put(a[20],leg,x-98,0)
 end
 turningHead(a[21],a[22],dx,dy,d,k,1)
 layer(a[23])
 coatBack(tx,ty+41,rnd(-7*s),p+3,d)
 local left=tx+rnd(10*c-13*s)
 local hx,hy=dx+rnd(8*c-12*s),dy+55
 steadyArm(left,ty+43,rnd((left+dx)/2-6*s),ty+54,hx,hy)
 if math.abs(c)>.64 then grip(hx,hy)end
 turningHead(a[24],a[25],tx,ty,d,k,2)
 layer(a[26])
 tyre(rx,ry,30,c,s,p,true)
 layer(a[27])
 local z=rx+10*d
 route({z,ry-7,rx+23*d,ry+1,x,107},4)
 for i=0,3 do stud(z+d*i*3,ry-7+i*2,true)end
 local strap=ry-24
 for i=0,3 do h(rx-7*d,strap+i*3,6,M[4])end
 disk(z,ry-6,8,K);disk(z,ry-6,6,M[4]);disk(z,ry-6,4,M[1]);arc(z,ry-6,6,3.65,5.44,M[7])
 local bx=rx+15*d
 local by=ry-39
 box(bx-12,by-7,25,17,K);box(bx-11,by-6,23,15,C[3]);box(bx-11,by-5,23,6,C[4])
 h(bx-11,by-6,21,C[6]);h(bx-11,by+1,22,C[1])
 for _,i in ipairs{-6,7}do
  box(bx+i-1,by-6,3,15,C[1]);v(bx+i,by-6,14,C[5]);bolt(bx+i,by+2,true)
 end
 layer(a[28])
 -- Project the passenger's right shoulder and wrist as the bike changes heading.
 local ax=tx+rnd(-12*c+14*s)
 local ex=tx+rnd(-23*c+23*s)
 local off=({-22,-10,9,26,32,38,39,38,37,37})[j-5]
 local u=tx+off
 local v=ty+({42,64,68,60,51,38,34,31,31,31})[j-5]
 local ey=ty+51+rnd(7*math.max(0,1-(off/24)^2))
 tossArm(ax,ty+44,ex,ey,u,v,p,true)
 carry(u,v,p,-2,ex,ey)
 
 -- Keep the two crown planes clear as the bike turns away.
 layer(a[29])
 for i=0,18 do
  local xx=rx-8-(i*7+j*3)%37
  local yy=135-rnd(((i*9+j*3)%22)*(i%3+1)*.38)
  if xx>4 then h(xx,yy,3+i%3,C[6]);dot(xx,yy-1,B[6])end
 end
 if j>=9 and j<17 then
  local yy=ry+16
  for i=0,2 do
   local col=({B[5],M[8],C[6]})[i+1]
   local r=rx-18-i*11
   line(col,{r-29,yy+6+i*4,r+3,yy+10+i*4,rx+13,yy+7+i*3,rx+26,yy+2+i*2,rx+29,yy-i*3})
  end
 end
 if j>=12 and j<=15 then
  for i=0,9 do
   local q=-2.4+i*.34
   local len=(j==13 and 24 or 16)-i%4
   local u=math.min(189,177+rnd(len*co(q)))
   local v=ry-2+rnd(len*si(q))
   ln(176,ry-2,u,v,j==13 and F[6] or F[4],j==13 and 2 or 1)
  end
  if j==13 then disk(177,ry-2,8,F[5]);disk(177,ry-2,5,F[7])end
 end
 return a
end





