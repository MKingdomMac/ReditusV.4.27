dofile(app.params.root.."/Battle/Arms.lua")
local a,l=start({'Smoke and ember trail','Bottle and flash','Flame tongues','Sparks'},128,128)
local function burst(j)
 local parts={plane(),plane(),plane(),plane()}
 local r=({8,23,34,41,44,39,29,20,14,8,3,0})[j+1]
 local x=96
 layer(parts[1])
 if j>1 then
  for i=1,11 do
   local u=rnd(x+si(i*3.95)*math.min(46,j*5))
   local v=rnd(103-j*(4+i%3*1.5)-i%5)
   local sh=rnd(math.max(2,16-1.2*math.abs(6-j)-i%4))
   local alpha=math.min(255,30*(12-j))
   disk(u,v,sh+2,rgb('372432',alpha));disk(u,v-1,sh,rgb('5c3c48',alpha))
   disk(u-2,v-3,sh-3,rgb('995548',alpha));arc(u,v,sh,3.85,5.22,rgb('cc774c',alpha))
  end
 end
 if r>0 then
  disk(x,106,rnd(1.2*r),F[2],6);disk(x,105,r,F[4],4)
  layer(parts[2]);disk(x,96,r,F[1],rnd(.65*r));disk(x,95,r-1,F[3],rnd(.58*r))
  layer(parts[3])
  for i=0,10 do
   local q=-2.95+i*.277
   local u=rnd(x+r*.8*co(q));local v=rnd(100+r*.79*si(q))
   local ux=rnd(x+r*1.22*co(q));local vy=rnd(99+r*(1.31+i%4*.22)*si(q))
   local d=rnd(r*.17)
   poly(F[2],{x,104,u-d,v+3,ux-4,vy+9,ux,vy,u+d,v+2})
   poly(F[4],{x,103,u-d+1,v+4,ux,vy+4,u+d,v+4})
   poly(F[5],{x,101,u,v+4,ux,vy+13,u+3,v+5})
  end
  disk(x,96,rnd(.68*r),F[5],rnd(.49*r));disk(x,96,rnd(.48*r),F[6],rnd(.41*r))
  if j<5 then disk(x,96,rnd(r*.39),F[7],rnd(.3*r))end
  if j==1 or j==2 then poly(F[7],{88,97,98,27,102,91,144,95,106,99,94,106,51,96})end
 end
 layer(parts[4])
 for i=0,30 do
  local q=-3+i*.096
  local rr=math.min(57,7+j*(5+i%6))
  local u=x+rr*co(q);local v=103+rr*si(q)-j*2.6
  if j<9-i%3 then ln(u,v,u+5*co(q),v+6*si(q),j<4 and F[6] or F[4])
  elseif j<12-i%3 then dot(u,v,F[3]);dot(u,v-1,F[5])end
 end
 return parts
end
for i=0,19 do
 local ps
 if i<8 then
  ps={plane(),plane(),plane(),plane()}
  layer(ps[1])
  for j=1,17 do local q=(i*5+j*7)%38
   local u=93-q;local v=57-q*.38+rnd(si(q*j)*4);h(u,v,j%4+1,j%2==0 and F[4] or F[2])
  end
  layer(ps[2]);bottle(96,64,i,i*pi/4+.21,true)
 else ps=burst(i-8)end
 local cropped={}
 for j,m in ipairs(ps)do cropped[j]=Image(m,Rectangle(32,16,128,128))end
 append(a,l,cropped,i<12 and .05 or .1)
end
tag(a,'Fly',1,8);tag(a,'Burst',9,20);save(a,'FireFlask')

-- A separate trajectory clip. Its first bottle centre is (52,88) on a 352 by 240 canvas.
local s=app.open(root.."FireFlask.aseprite")
local arcDoc,layers=start({'Travel | sparks and glass'},352,240)
for i=0,17 do
 local t=i/17
 local x=52+rnd(258*t)
 local y=88+rnd(124*t-364*t*(1-t))
 local body=canvas(352,240)
 put(body,frame(s,i%8+1),x-64,y-64)
 local b=body:shrinkBounds()
 assert(b.x>0 and b.y>0 and b.x+b.width<352 and b.y+b.height<240)
 append(arcDoc,layers,{body},.05)
end
s:close()
tag(arcDoc,"Arc",1,18);save(arcDoc,"FireFlaskArc")
