-- Motorcycle poses. Wheel, fork, tank, exhaust and chain are separate drawing passes.
dofile(app.params.root.."/Pixel.lua")
pi=math.pi;co=math.cos;si=math.sin
function spoke(x,y,r,a)return x+r*co(a),y+r*si(a)end
function wheel(x,y,phase,rear)
 local a=phase*pi/8
 disk(x,y,9,K)
 disk(x,y,8,M[2])
 disk(x,y,7,M[1])
 disk(x,y,6,rear and B[2] or M[5]);disk(x,y,5,K)
 for i=0,7 do
  local q=a+i*pi/4
  local u,w=spoke(x,y,5,q)
  local A,H=spoke(x,y,7.65,q+.16)
  local X,Y=spoke(x,y,8.1,q+.34)
  ln(x,y,u,w,i%2==0 and M[4] or M[3])
  ln(A,H,X,Y,w<y and M[4] or M[3])
 end
 for j=0,14 do
  local q=-2.94+j*.14
  local u,w=spoke(x,y,6,q);dot(u,w,rear and B[4] or M[6])
 end
 for i=0,1 do
  local u,w=spoke(x,y,6,a+i*pi+.27)
  dot(u,w,B[5])
 end
 disk(x,y,3,K);disk(x,y,2,B[3]);h(x-1,y-1,3,B[5]);box(x-1,y,2,2,M[2])
end
function pipe(x,y,X,Y,w)
 ln(x,y,X,Y,K,w+2);ln(x,y,X,Y,M[3],w)
 ln(x,y-(w-1)//2,X,Y-(w-1)//2,M[5])
end
function crank(x,y,phase)
 disk(x,y,6,K);disk(x,y,5,B[2]);disk(x,y-1,4,B[4])
 h(x-2,y-5,4,B[6]);h(x-4,y-3,2,B[5])
 disk(x,y,3,M[1]);disk(x,y,2,M[3])
 for i=1,6 do
  local u,w=spoke(x,y,3.8,i*pi/3+phase*pi/8)
  dot(u,w,i%2==0 and B[1] or B[7])
 end
 h(x-1,y-1,3,B[5]);box(x-1,y,2,2,B[3]);dot(x-1,y,B[6])
end
function undercarriage(frame,phase)
 wheel(11,51,phase,true);wheel(52,51,phase,false)
 local y=frame
 pipe(11,51,26,47+y,2)
 -- Slack return and upper run of the drive chain.
 ln(11,53,25,51+y,K,2);ln(11,49,23,44+y,B[3])
 for i=1,11,2 do dot(i+11,53-rnd(i/8),B[3]) end
 pipe(16,40+y,24,50+y,3)
 pipe(41,37+y,36,51+y,2);pipe(25,51+y,37,51+y,2)
 poly(M[1],shift({12,37,30,37,44,35,39,45,33,51,24,50},0,y))
 -- Fin stack below the tank.
 poly(K,shift({30,38,42,38,39,50,30,50},0,y))
 for i=0,3 do
  h(31-i,41+y+i*2,9,M[4]);h(33-i,41+y+i*2,4,M[6]);dot(38-i,42+y+i*2,B[2])
 end
 line(B[1],shift({41,42,42,46,40,50,31,51,23,51},0,y),3)
 line(B[4],shift({41,42,42,46,40,50,31,51,23,51},0,y))
 h(35,50+y,5,B[6])
 -- Jagged, repainted front and rear guards.
 poly(K,shift({1,46,4,42,9,40,16,40,22,45,17,44,13,43,7,43},0,y))
 line(R[4],shift({2,45,7,42,11,41,16,42,20,44},0,y))
 h(7,42+y,5,R[6]);h(16,43+y,2,B[6])
 poly(K,shift({41,45,45,41,50,39,55,39,60,42,62,45,56,43,49,43},0,y))
 line(T[4],shift({43,44,48,41,54,40,59,42,60,43},0,y))
 h(49,41+y,6,T[5]);h(52,40+y,3,T[6]);h(55,42+y,4,T[3])
 h(46,42+y,3,B[5]);dot(54,41+y,B[6])
 -- A mismatched fork and brass headstock.
 pipe(43,32+y,52,51,2)
 ln(45,34+y,52,49,B[4]);ln(46,36+y,49,42,B[6])
 h(47,40+y,4,M[2]);h(47,39+y,3,B[5])
 disk(52,51,2,K);h(51,50,3,M[6]);h(51,51,3,M[4]);dot(52,52,M[5])
 -- Leather saddle and tank.
 poly(K,shift({12,34,20,35,31,35,34,39,14,40},0,y))
 h(14,36+y,17,C[3]);h(15,36+y,6,C[5]);h(16,37+y,15,C[2])
 poly(K,shift({29,37,36,33,43,33,45,36,42,41,34,42},0,y))
 poly(T[3],shift({32,37,37,34,42,34,44,36,42,40,34,41},0,y))
 line(T[5],shift({32,37,37,34,41,34,43,35},0,y))
 h(36,35+y,5,T[4]);h(36,34+y,3,T[6]);h(34,39+y,6,T[2])
 -- Strapped copper repair plate.
 box(38,36+y,5,4,B[2]);box(38,36+y,4,3,B[4]);h(38,36+y,4,B[6])
 dot(39,37+y,M[2]);dot(41,38+y,B[1]);dot(35,37+y,M[6]);dot(44,36+y,B[5])
end
function fittings(y,phase,hot)
 -- Cut-down boiler, side box and a gray patch with two screws.
 box(16,39+y,12,8,K);box(17,40+y,10,6,B[3]);h(18,40+y,8,B[5])
 h(17,41+y,9,B[4]);h(18,44+y,8,B[2]);v(19,40+y,6,M[2]);v(24,40+y,5,M[2])
 box(11,38+y,7,5,K);box(12,39+y,5,3,T[4]);h(12,39+y,5,T[6]);dot(12,40+y,M[1]);dot(16,41+y,M[1])
 -- Under-seat steam outlet and trailing muffler.
 pipe(17,48+y,6,44+y,3)
 line(K,shift({3,43,9,44,9,49,3,48},0,y),2)
 line(M[4],shift({3,43,9,44,9,48,3,47},0,y))
 h(4,44+y,4,M[6]);h(5,45+y,4,M[3]);h(5,46+y,3,M[2]);v(4,44+y,3,K)
 v(10,45+y,3,B[5]);v(11,46+y,3,B[3])
 crank(24,47+y,phase)
 pipe(30,51+y,38,51+y,1)
 -- Scavenged headlamp with brass bezel.
 box(45,31+y,8,8,K)
 h(45,32+y,6,B[4]);h(46,33+y,4,B[3]);h(46,34+y,4,M[4])
 h(46,35+y,4,M[3]);h(46,36+y,5,B[3]);h(45,37+y,6,B[2])
 box(50,31+y,4,7,K);box(50,32+y,4,5,B[4])
 box(51,32+y,2,5,hot and B[6] or M[4]);box(52,33+y,2,3,hot and rgb('fff9c9') or M[5])
 h(49,31+y,4,B[6]);dot(49,33+y,M[6]);dot(50,37+y,B[5])
 ln(44,30+y,46,34+y,K,2);ln(45,31+y,46,33+y,M[5])
end
function vent(x,y,p,heat)
 -- White steam breaks into successive small puffs.
 for i=0,2 do
  local q=(p*.125+i/3)%1
  local cx=rnd(x-q*(heat and 3 or 1.6)+si(q*6.28)*.8)
  local cy=rnd(y-q*(heat and 10 or 7))
  local r=1+math.floor(q*1.9)
  if cx>r and cy>r and q<.86 then
   disk(cx,cy,r,rgb('83716d',rnd((1-q)*172)))
   h(cx-1,cy-r,2,rgb('f6dbb0',rnd((1-q)*204)))
   if q<.6 then dot(cx-1,cy,rgb('faebd1',152)) end
  end
 end
end
function stack(x,y)
 box(x-2,y-9,5,12,K);box(x-1,y-8,3,10,M[3]);v(x-1,y-7,7,M[5])
 h(x-2,y-9,5,B[2]);h(x-2,y-8,5,B[4]);h(x-1,y-8,2,B[6])
 h(x-1,y-9,3,K);h(x-2,y-4,5,K);h(x-2,y-3,5,B[4]);h(x-2,y-2,5,B[2])
end

