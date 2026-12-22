dofile(app.params.root.."/Battle/Ink.lua")
dofile(app.params.root.."/Battle/Headlamp.lua")
local function rim(x,y,r,p,rear)
 -- A knobbly, worn tyre built up around a hollow spoked rim.
 local turn=p*pi/16
 for i=0,2 do arc(x,y,r-i*2.5,0,pi*2,({K,M[2],M[1]})[i+1],2) end
 arc(x,y,r-7,0,pi*2,K,1)
 for i=0,31 do
  local a=i*pi/16+turn
  local u,v=circ(x,y,r,a)
  local x0,y0=circ(x,y,r-3,a+.065)
  ln(x0,y0,u,v,si(a)<-.3 and M[3] or M[2],2)
  local q,b=circ(x,y,r-.5,a+.086)
  ln(q,b,u,v,si(a)<-.3 and M[4] or M[3])
  local ix,iy=circ(x,y,r-4,a)
  dot(ix,iy,si(a)<-.5 and M[4] or M[3])
 end
 arc(x,y,r-8,0,pi*2,M[4],1);arc(x,y,r-9,0,2*pi,K)
 arc(x,y,r-8,3.33,5.89,M[7]);arc(x,y,r-8,.1,2.6,M[5])
 for i=0,15 do
  local a=i*pi/8+turn
  local u,v=circ(x,y,r-10,a)
  local x0,y0=circ(x,y,6,a+(i%2==0 and .52 or -.52))
  ln(x0,y0,u,v,K,2);ln(x0,y0,u,v,i%2==0 and M[5] or M[3])
  local A,D=circ(x,y,r-8,a)
  dot(A,D,i%2==0 and B[4] or M[6])
 end
 local g=rear and B or M
 disk(x,y,10,K);disk(x,y,9,g[3]);disk(x,y-1,8,g[5]);disk(x,y,6,M[2]);disk(x,y,4,M[4])
 arc(x,y,9,3.8,5.25,g[7])
 for i=0,7 do local a=i*pi/4+turn
  local u,v=circ(x,y,7,a);dot(u,v,M[1]);dot(u,v-1,g[6])
 end
 bolt(x,y,true)
end
local function shield(x,y,r,lo,hi,p)
 arc(x,y,r,lo,hi,K,4)
 arc(x,y,r,lo,hi,p[2],3)
 arc(x,y,r+1,lo+.02,hi-.05,p[4],2)
 arc(x,y,r+3,lo+.04,hi-.02,p[5])
 arc(x,y,r+3,lo+.48,lo+.97,p[7])
 arc(x,y,r-1,lo+.06,hi-.06,M[1])
 for _,a in ipairs{lo+.09,lo+.36,hi-.45,hi-.13}do
  local u,v=circ(x,y,r,a);stud(u,v)
 end
 for _,a in ipairs{lo+.17,hi-.34}do
  local u,v=circ(x,y,r+3,a);local q,b=circ(x,y,r-2,a)
  ln(u,v,q,b,M[1],2);ln(u,v,q,b,M[5])
 end
end
function rolling(p)
 rim(37,108,28,p,true);rim(155,110,26,p,false)
end
local function teeth(x,y,r,p)
 for i=0,13 do
  local a=i*pi/7+p*pi/7
  local u,v=circ(x,y,r,a)
  disk(u,v,2,K);box(u-1,v-1,3,3,B[3])
 end
 disk(x,y,r-1,K);disk(x,y-1,r-2,B[3]);disk(x,y-1,r-3,B[5])
 arc(x,y,r-2,3.7,5.1,B[7]);arc(x,y,r-4,.14,2.95,B[4])
 disk(x,y,r-6,M[1]);disk(x,y,r-7,M[3])
 for i=0,5 do local a=i*pi/3+p*pi/6
  local u,v=circ(x,y,r-5,a)
  disk(u,v,2,M[1]);dot(u,v+1,B[6])
 end
 disk(x,y,5,K);disk(x,y,4,B[3]);h(x-2,y-3,5,B[5]);bolt(x,y)
end
local function barrel(x,y,d)
 local dx=4*d
 route({x,y,x+dx,y+14},11)
 for i=0,5 do
  local u=x+rnd(dx*i/6);local v=y+i*2
  ln(u-6,v+d*2,u+6,v-d*2,K,2);ln(u-6,v-1+d*2,u+5,v-1-d*2,M[5])
  ln(u-4,v-2+d*2,u+1,v-2,M[7])
 end
end
function engine(b,p)
 local y=b
 shield(37,108+y,31,3.78,5.69,R)
 shield(155,110+y,30,3.59,5.49,T)
 -- Ragged repair panel and two pairs of rivets.
 poly(K,cut({151,76,163,77,162,83,150,82},0,y))
 poly(B[3],cut({152,77,162,78,161,82,151,81},0,y))
 h(154,77+y,5,B[5]);stud(153,80+y);stud(160,81+y)
 route({37,108,68,114+y,105,119+y,118,112+y,132,74+y},5)
 route({37,108,61,85+y,125,79+y},4)
 poly(K,cut({48,85,66,74,122,70,125,89,116,114,104,121,76,120,56,100},0,y))
 poly(M[2],cut({55,85,122,74,119,91,110,114,75,116,60,101},0,y))
 barrel(88,90+y,1);barrel(111,88+y,-1)
 route(cut({114,86,122,87,124,93,121,103,116,112,106,116,88,116},0,y),3,B)
 route(cut({86,88,80,87,76,92,77,100,82,103},0,y),3,B)
 -- Oil reservoir and bolted cover.
 disk(98,109+y,13,K);disk(98,108+y,12,M[3]);disk(98,107+y,10,M[5])
 disk(98,109+y,9,M[2]);bolt(98,108+y,true)
 for i=0,6 do h(92,103+y+i*2,12,M[4])end
 for i=0,2 do stud(90+9*i,117+y,true)end
 -- The inner and return chain runs.
 for _,q in ipairs{{37,100,73,96+y},{37,116,74,121+y}}do
  line(K,q,4);line(M[4],q,2)
  for i=0,11 do local u=q[1]+i*3;local v=rnd(q[2]+(q[4]-q[2])*i/12)
   dot(u,v,K);dot(u,v-1,B[4])
  end
 end
 teeth(74,109+y,13,p)
 -- Low exhaust with a strapped-on end section.
 route({90,119+y,85,124+y,66,124+y,44,118+y,19,112+y},5)
 poly(K,cut({16,105,44,112,56,118,54,124,42,123,15,115,12,111},0,y))
 poly(M[3],cut({16,106,44,113,54,118,52,122,43,122,15,114},0,y))
 ln(17,107+y,45,115+y,M[6],2);ln(15,113+y,50,122+y,M[2])
 for _,i in ipairs{6,22,26}do
  ln(16+i,106+y+i*.3,14+i,114+y+i*.3,K,3)
  ln(16+i,106+y+i*.3,14+i,114+y+i*.3,B[4])
  dot(16+i,107+y+i*.3,B[7])
 end
 disk(15,110+y,3,K,5);disk(15,110+y,2,M[5],4);disk(14,111+y,2,M[1],3)
 -- Leather seat.
 poly(K,cut({32,74,44,71,61,76,89,76,94,84,77,88,43,83,32,80},0,y))
 line(C[3],cut({35,77,45,75,58,79,84,79,89,81,77,84,47,80,35,78},0,y),4)
 line(C[5],cut({35,76,44,74,59,78,84,78},0,y))
 for i=0,6 do stud(43+i*6,80+y+rnd(i*.6),true)end
end
function front(b,hot)
 local y=b
 -- Long, mismatched girder fork with a brass rebound spring and brake cable.
 line(K,{130,62+y,145,68+y,156,82+y,161,99,156,109},2)
 line(M[5],{131,62+y,146,68+y,156,82+y,161,99})
 route({136,67+y,157,106},3)
 route({127,62+y,155,110},6)
 ln(131,67+y,146,95,B[3],4);ln(131,67+y,146,95,B[6],2)
 for i=0,6 do local u=137+i*2;local z=78+y+rnd(i*3.25)
  ln(u-4,z+2,u+4,z-2,K,3);ln(u-4,z+2,u+4,z-2,M[5]);ln(u-2,z,u+2,z-2,M[7])
 end
 disk(155,110,5,K);disk(155,110,4,M[4]);arc(155,110,4,3.4,5.4,M[7]);bolt(155,110,true)
 -- Bent petrol tank. Dull repainted green, bare iron and peeling cream pinstripe.
 poly(K,cut({81,78,99,70,115,66,125,66,132,73,130,82,117,90,95,90,82,85},0,y))
 poly(T[2],cut({84,79,103,70,122,67,130,73,129,81,116,88,96,89,83,84},0,y))
 poly(T[4],cut({85,79,107,69,122,68,129,73,127,79,115,85,96,86},0,y))
 line(T[5],cut({91,78,108,70,122,69,127,73},0,y),2)
 line(T[7],cut({97,76,109,70,120,69},0,y))
 line(O[6],cut({91,81,104,83,115,81,126,75},0,y))
 h(108,82+y,4,O[4]);h(114,84+y,5,T[3]);h(121,80+y,3,T[3])
 line(M[1],cut({105,70,115,84,115,88},0,y),4)
 line(C[4],cut({105,70,115,84,115,88},0,y),2)
 ln(106,72+y,110,77+y,C[6]);stud(112,80+y,true)
 poly(K,cut({114,74,121,71,126,76,118,81},0,y))
 poly(B[3],cut({115,74,121,72,125,76,118,80},0,y))
 ln(115,74+y,121,72+y,B[6]);stud(118,75+y);stud(121,77+y)
 h(116,66+y,7,K);h(117,65+y,5,M[5])
 headlamp(153,57+y,hot)
 -- Brake levers, worn grips and the small pressure gauge.
 route(cut({131,64,130,57,126,52,120,52},0,y),3)
 route(cut({129,65,122,67,109,67},0,y),3)
 for _,q in ipairs{{122,52},{115,67}}do
  ln(q[1]-6,q[2]+y,q[1]+6,q[2]+y,K,5);h(q[1]-5,q[2]-1+y,11,C[4])
 end
 disk(134,51+y,5,K);disk(134,51+y,4,M[5]);disk(134,51+y,3,B[8]);ln(134,52+y,136,49+y,R[3])
end


