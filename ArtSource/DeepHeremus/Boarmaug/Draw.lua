-- Boarmaug, guardian of the north bank. Aseprite 1.3.
-- Draw with root set to this folder, then run Export.lua with the same root.
dofile(app.params.root.."/../CrownRiders/Pixel.lua")
local W,H=384,app.params.slam and 288 or 192
-- Ash, umber and a cold trace of blue in the depths. Restrict colour to metal and the eye.
local P=ramp('17121b 241c24 31252c 413137 523e40 634e4e 745e59 876f65 9c8274 b59b85 cbb59a')
local A=ramp('141019 201b24 2e2730 3f353c 51454a 69575a 806e6d 9c8982 b79f90 d8bea1')
local J=ramp('312029 553329 815036 a47746 d0a362 f4d793')
local Q=ramp('372931 644a45 906e56 b59671 dbbf90 f2dfb7 fff3d0')
local U=ramp('152229 283639 395856 5e8073 8faa8a bdcda0')
local D=ramp('180f19 401c25 6b3032 964036 c5633c ffaa47 ffe38b')
local N=P[1]
local OX,OY,XX,YY,cs,sn
local function bone(ox,oy,x,y,ang)
 OX,OY,XX,YY=ox,oy,x,y
 cs,sn=math.cos(math.rad(ang)),math.sin(math.rad(ang))
end
local function pt(x,y)
 return rnd(XX+(x-OX)*cs-(y-OY)*sn),rnd(YY+(x-OX)*sn+(y-OY)*cs)
end
local function coord(ps)
 local t={}
 for i=1,#ps,2 do t[i],t[i+1]=pt(ps[i],ps[i+1])end
 return t
end
local function f(c,...)poly(c,coord({...}))end
local function l(c,...)line(c,coord({...}))end
local function o(c,x,y,rx,ry)local a,b=pt(x,y);disk(a,b,rx,c,ry)end
local function d(c,x,y)local a,b=pt(x,y);dot(a,b,c)end

-- Curved masses of coarse guard hairs, drawn in the coordinate system of the moving part.
local function stroke(col,x,y,bx,by,ex,ey,w)
 local t1,t2=x,y
 local w0=w
 local n=math.max(3,math.ceil((math.abs(x-ex)+math.abs(y-ey))/4))
 local l1,l2,r1,r2
 for i=0,n do
  local t=i/n;local s=1-t
  local X,Y=s*s*x+2*s*t*bx+t*t*ex,s*s*y+2*s*t*by+t*t*ey
  local dx,dy=s*(bx-x)+t*(ex-bx),s*(by-y)+t*(ey-by)
  local len=math.max(.1,math.sqrt(dx*dx+dy*dy))
  local h=w0*s*(1+.58*t)/len
  local a1,a2,b1,b2=X-dy*h,Y+dx*h,X+dy*h,Y-dx*h
  if i>0 then f(col,l1,l2,a1,a2,b1,b2,r1,r2) end
  l1,l2,r1,r2=a1,a2,b1,b2
 end
end
local function bristle(p,shade,x,y,bx,by,ex,ey,w)
 stroke(p[shade-1],x+1,y+1,bx+1,by+1,ex,ey,w+1)
 stroke(p[shade],x,y,bx,by,ex,ey,w)
 stroke(p[shade+1],x-w*.24,y-w*.46,bx,by-1,ex,ey,w*.48)
 stroke(p[shade-1],x-w*.3,y+1,bx,by+1,ex+(bx-ex)*.4,ey+(by-ey)*.4,w*.17)
end
local function hairs(p,k,x,y,w,h,dx,dy,count)
 for i=1,count do
  local u=x+((i*43+i*i*17+19)%113)*w/113
  local v=y+((i*61+i*i*31+9)%127)*h/127
  local s=.55+((i*13)%17)/23
  local c=p[k+(i%4==2 and -1 or (i%3==0 and 1 or 0))]
  local mx=u+dx*s*.65
  local my=v+dy*s*.42
  l(c,u,v,mx,my,u+dx*s,v+dy*s)
  if i%2==0 then l(c,u+1,v,mx+1,my) end
 end
end
local function stud(x,y,r)
 o(N,x+1,y+1,r+1,r+1);o(J[2],x,y,r,r);o(J[4],x,y-1,r-1,r-1)
 l(J[6],x-r+1,y,x-1,y-r+1,x+1,y-r+1)
 d(J[3],x+1,y)
end
local function ring(x,y,r)
 o(N,x,y,r+1,r+2);o(J[3],x,y,r,r+1);o(J[4],x,y-1,r,r)
 o(J[1],x,y,r-1,r);o(P[2],x,y,r-2,r-1)
 l(J[6],x-r,y-1,x-r+2,y-3,x-r+3,y-4)
 l(J[5],x,y+r+1,x+2,y+r)
end
-- Taper the dark edge into the local shade on the illuminated contour.
local function outline(src)
 local edge=canvas(W,H)
 for q in src:pixels() do
  if q()~=0 then
   local x,y=q.x,q.y
   local function paint(i,j,top)
    if i>=0 and i<W and j>=0 and j<H and src:getPixel(i,j)==0 then
     local c=N
     if top then c=pc.rgbaR(q())>95 and P[4] or P[2] end
     edge:drawPixel(i,j,c)
    end
   end
   paint(x,y-1,true);paint(x,y+1);paint(x-1,y,true);paint(x+1,y)
  end
 end
 return edge
end
-- Two scales of broken clusters. Sample them in bone space to keep the strokes on
-- the same patches of hide for every pose. Teeth, eye and fittings stay crisp.
local tones={}
for _,p in ipairs{P,A} do
 for k=2,#p-1 do tones[p[k]]={p[k-1],p[k],p[k+1]} end
end
local function grain(x,y)return ((x*47+y*29+x*y*19+x*x*21+y*y*11)%191)%29 end
local function nap(img,ang)
 local b=img:shrinkBounds()
 for q in img:pixels(b) do
  local pp=tones[q()]
  if pp then
   local X,Y=q.x-XX,q.y-YY
   local u,v=rnd(OX+cs*X+sn*Y),rnd(OY-sn*X+cs*Y)
   local j=grain((u+math.floor(v*ang))//2,v//3)
   local k=grain((u+v//3)//5,(v-u//3)//4)
   if j<4 and k<17 then q(pp[1]) elseif j>22 and k>12 then q(pp[3]) end
  end
 end
end

-- Pasterns, hocks, split hooves. Keep the weight under the shoulder.
local function leg(x,y,hind,far,step,lift)
 local p=far and {A[1],A[2],A[3],A[4],A[5],A[6],A[7]} or P
 local fx=x+(hind and (far and -13 or -8) or (far and 11 or -3))+step
 local fy=(far and 157 or 164)-lift
 local k=x+(hind and -14 or (far and 3 or -8))+step*.69
 local h=fy-17
 local ax=x+(hind and 5 or -7)+step*.23;local ay=y+15-lift*.35
 f(p[2],x-17,y-9,x+16,y-7,x+14,y+9,ax+10,ay+1,k+6,h,k+3,h+4,fx+3,fy-7,fx+8,fy-2,fx-5,fy-2,fx-6,fy-7,k-5,h+1,k-8,h-4,k-7,h-9,ax-11,ay-2,ax-14,ay+2,x-14,y+7,x-19,y+3)
 f(p[4],x-8,y-6,x+12,y-2,x+9,y+9,ax+7,ay,k+4,h-4,k+1,h+1,fx+2,fy-7,fx-3,fy-7,k-4,h-3,ax-4,ay+2)
 f(p[5],x+1,y,x+11,y+3,ax+6,ay+1,k+3,h-3,k-2,h-5,ax+1,ay+2,ax-3,ay-1)
 stroke(p[6],x+9,y+4,ax+6,ay+1,k,h-6,1.8)
 stroke(p[3],ax-6,ay-6,ax-7,ay+3,k-5,h-3,4)
 f(p[3],k-6,h-8,k-3,h-5,k+4,h-5,k+1,h,k+4,h+2,k-3,h+1,k-7,h-3)
 l(p[5],k-5,h-6,k+1,h-4,k+4,h-6)
 l(p[5],k-1,h+3,fx+1,fy-9,fx+2,fy-7)
 l(p[2],k-5,h+2,k-8,h+6,k-3,h+4)
 hairs(p,4,ax-9,ay-4,13,7,-3,5,8)
 f(p[1],fx-5,fy-8,fx+3,fy-8,fx+10,fy-4,fx+11,fy,fx-5,fy,fx-6,fy-3)
 f(p[3],fx-4,fy-7,fx+1,fy-7,fx+6,fy-2,fx-4,fy-2)
 l(p[4],fx+4,fy-6,fx+8,fy-3);l(p[6],fx-3,fy-6,fx,fy-6,fx+2,fy-4)
 if not far then
  stroke(P[4],x-14,y-4,x-12,y+8,ax-7,ay+9,4)
  stroke(P[5],x-9,y+2,x-8,y+7,ax,ay+1,4)
  l(P[7],k-1,h-8,k+3,h-10);l(A[7],fx-3,fy-6,fx-1,fy-6)
 end
end
local function flank(breathe,tail)
 -- Sinewy, hanging tail with a wiry, forked end.
 stroke(P[3],47,59,18,49,9,104+tail,6)
 stroke(P[6],45,55,18,52,10,92+tail,2)
 stroke(P[4],15,84+tail,10,103+tail,4,118+tail,4)
 stroke(A[2],14,89+tail,15,104+tail,9,124+tail,4)
 l(P[6],15,88+tail,13,98+tail,8,111+tail)
 -- Volume of the back, then the underbelly and flank.
 f(P[3],21,80,26,65,39,52,59,44,80,39,117,33,155,44,164,89,138,115,115,114,89,123,93,118,78,125,80,120,63,126,56,121,43,121,32,107,23,100)
 f(P[5],25,84,30,65,47,50,80,42,110,41,132,65,125,92,103,96,87,106,67,103,46,114,29,99)
 f(P[2],64,107,91,99,113,95,143,89,126,108,101,109,87,117,91,112,72,120,69,114,64,115)
 f(P[4],61,62,75,56,87,61,118,72,106,90,82,99,69,90)
 for i=0,3 do
  local x=68+i*9
  stroke(P[3],x,57-i*2,x-4,81,x+14,99-i,3)
  stroke(P[6],x+1,56-i*2,x,75,x+11,90-i*2,3)
 end
 hairs(P,5,80,85,24,11,6,9,20)
 for i=0,9 do
  local x=78+4*i
  stroke(P[3+i%2],x,105-i%3,x-4,114-i*.9,x-9,121-i*.78-i%4,1+i%3)
 end
 -- Crest of the hip, flank muscle, ridges of fur following the stifle.
 f(P[4],23,85,29,65,41,55,57,49,71,52,75,63,78,85,70,101,62,113,61,121,49,127,43,118,39,122,36,114,27,110,28,102,22,98)
 f(P[6],29,76,38,60,51,53,62,52,71,60,72,74,76,81,68,95,65,109,59,116,47,112,36,103,32,93,25,90)
 f(P[7],31,73,39,60,59,54,68,60,71,72,67,77,73,80,69,92,63,102,60,99,49,107,45,96,32,89)
 f(P[8],37,76,46,63,54,60,66,65,63,73,66,80,55,79,46,92,36,88)
 stroke(P[9],54,66,46,69,38,87,3)
 stroke(P[8],65,88,56,84,48,96,4)
 stroke(P[7],58,84,46,77,39,90,3)
 stroke(P[5],54,55,33,63,28,98,3)
 stroke(P[6],65,67,55,56,42,72,2)
 stroke(P[6],60,72,43,75,43,86,2)
 stroke(P[5],36,87,32,93,41,103,3)
 stroke(P[5],49,96,53,104,68,94,3)
 stroke(P[5],43,103,53,113,67,105,4)
 stroke(P[6],53,104,64,105,67,98,2)
 hairs(P,7,45,60,22,20,-7,6,21)
 hairs(P,6,41,81,22,16,-7,8,17)
 hairs(P,5,37,98,23,16,-3,10,24)
 hairs(P,4,31,105,20,7,1,10,14)
 stroke(P[5],49,105,52,114,47,125,4)
 stroke(P[5],64,99,58,116,54,119,3)
 stroke(P[6],44,106,50,111,47,117,3)
 hairs(P,5,41,104,20,8,-3,11,19)
 l(P[9],37,69,43,63,51,61)
end

local function mane(rise)
 rise=math.min(rise,YY-90+2)
 -- High sloping withers, whorls over the ribs, dark saddle under the broken harness.
 f(A[2],36,56,60,40,75,38,92,28,110,22,143,19,166,36,176,69,168,113,162,126,153,119,152,128,141,127,128,113,112,120,116,110,109,116,109,97,91,96,83,89,86,91,70,65,63,56)
 f(P[5],36,55,55,43,83,37,106,25,137,24,157,37,158,85,129,108,103,90,84,82,78,62,59,51)
 f(A[4],40,55,63,48,76,42,91,44,97,36,114,30,139,34,131,51,109,62,109,78,89,64,72,55)
 f(P[6],67,47,91,34,112,33,113,48,102,56,104,75,112,87,99,87,90,75,84,56)
 stroke(P[4],68,47,93,43,90,67,4)
 stroke(P[7],98,47,89,68,104,83,4)
 hairs(P,6,88,46,12,22,2,11,18)
 -- No regular repeating sawtooth. The wind catches a few long, pale ends.
 local function crest(k,x,y,cx,cy,ex,ey,w)
  local v=math.max(9,ey-rise)
  bristle(A,k,x,y,cx,cy-rise*.5,ex,v,w)
  stroke(A[k+1],x-3,y-2,cx-5,cy-rise*.6,ex-7,v+2,1.6)
  stroke(A[k-1],x-5,y+3,cx-4,cy+4,ex-6,v+6,1.5)
 end
 crest(5,63,49,53,45,35,54,4)
 crest(6,77,52,59,39,54,31,5)
 crest(5,92,45,72,43,67,30,6)
 crest(6,108,46,96,30,72,36,6)
 crest(6,127,41,109,27,87,29,6)
 crest(5,136,43,116,19,81,20,6)
 crest(6,143,41,131,10,104,13,7)
 crest(5,151,43,138,30,131,11,6)
 crest(6,152,47,143,31,147,12,6)
 crest(5,154,45,160,31,164,11,5)
 crest(4,158,43,171,32,171,22,4)
 stroke(A[8],124,19,115,13,103,11-rise*.6,1.4)
 stroke(A[7],132,18,130,9,116,12-rise*.8,1.8)
 stroke(P[4],162,46,166,31,176,29,3)
 stroke(A[3],141,34,153,28,152,12-rise*.7,2)
 stroke(A[7],146,27,146,17,149,10-rise*.6,1)
 stroke(P[3],147,36,151,24,156,21,2)
 stroke(A[3],144,42,121,23,101,27,2.5)
 stroke(A[4],110,40,75,44,60,31,2.5)
 bristle(A,5,106,38,96,32,78,38,3)
 bristle(P,6,124,43,102,40,85,47,5)
 bristle(P,5,95,52,76,47,68,36,4)
 bristle(A,5,133,53,111,39,99,43,4)
 hairs(A,6,79,33,44,10,-14,-4,25)
 hairs(A,5,104,23,36,12,-11,-7,22)
 -- Scapula and the thick foreleg.
 f(P[3],110,47,127,44,149,54,151,80,155,103,147,113,130,117,117,128,116,118,110,122,113,106,102,93,99,71)
 f(P[6],103,63,111,52,125,50,140,65,143,88,132,107,118,109,111,98,116,97,104,85)
 f(P[7],109,62,119,54,129,57,136,68,136,83,130,93,124,98,115,87,108,78)
 stroke(P[8],128,65,120,54,106,69,4)
 stroke(P[5],106,68,113,66,126,73,3)
 stroke(P[4],112,72,116,85,131,86,4)
 stroke(P[6],117,75,123,80,133,79,3)
 stroke(P[5],135,88,133,103,116,120,5)
 stroke(P[4],122,99,120,113,104,126,5)
 stroke(P[6],113,89,129,99,115,108,4)
 bristle(P,5,141,77,149,94,137,107,5)
 bristle(P,5,138,94,150,108,142,119,5)
 bristle(P,4,148,93,156,110,150,127,4)
 hairs(P,6,110,60,19,16,5,7,21)
 hairs(P,5,115,94,17,12,-3,12,24)
 -- Leather, bronze scales, verdigris caught in the seams.
 f(A[1],135,36,149,46,148,68,156,96,168,113,160,126,145,115,129,90,122,71,124,51)
 f(J[2],136,39,146,46,143,68,149,94,160,116,151,114,134,91,125,68,127,52)
 l(J[4],136,40,130,50,128,63,130,71,142,99,151,112)
 l(J[3],138,44,133,51,130,66,134,78)
 for _,plate in ipairs{{133,46,-3},{128,56,-1},{128,66,2},{137,93,4},{143,103,5}} do
  local x,y,lean=table.unpack(plate)
  f(J[1],x-3,y,x+8,y-2,x+10+lean,y+6,x+lean-2,y+10)
  f(J[3],x-2,y,x+8,y-1,x+8+lean,y+4,x+lean,y+8)
  l(J[5],x-2,y+1,x+5,y-1,x+7,y-1);l(J[4],x+lean,y+6,x+lean+4,y+5)
  stud(x+3+lean*.4,y+3,2);d(U[3],x+lean,y+7)
 end
 -- A thick but battered circular bronze clasp.
 o(N,131,84,14,15);o(J[2],130,83,13,14);o(J[4],130,82,13,13)
 o(J[3],131,83,12,12);o(J[1],132,83,10,11)
 o(U[2],132,83,9,9);o(U[3],131,81,8,7)
 l(J[6],117,82,119,76,124,72,130,70,133,70)
 l(J[5],120,87,122,91,126,94);l(J[4],132,95,138,92,141,88)
 l(J[2],118,84,121,85,122,87);l(J[1],134,72,132,73,130,73)
 for i=0,7 do
  local a=i*math.pi*.25
  local x,y=131+math.cos(a)*10,83+math.sin(a)*10
  d(J[4],x,y);d(J[5],x,y-1)
 end
 f(J[1],124,82,130,74,138,82,132,91)
 f(J[4],125,82,130,75,137,82,132,89)
 l(J[6],125,82,130,75,132,78)
 o(J[1],131,82,4,4);o(U[4],131,82,3,3);l(U[5],129,82,131,80,132,80);d(Q[6],130,81)
 ring(154,116,5);ring(159,124,4);ring(158,131,3)
end

local function head(open,glare,ear,sick,breath)
 local a,b,c,z,ax,ay=OX,OY,XX,YY,cs,sn
 local function restore()OX,OY,XX,YY,cs,sn=a,b,c,z,ax,ay end
 local function joint(x,y,r)
  local X,Y=pt(x,y)
  bone(x,y,X,Y,math.deg(math.atan(ay,ax))+r)
 end
 -- Behind the face, one nicked ear and the far tusk.
 f(P[3],167,48,182,36,199,36,192,42,183,54,184,66)
 f(P[6],171,46,183,39,195,37,187,42,183,50)
 f(Q[2],216,100,234,95,241,87,244,75,247,84,244,98,237,108,224,115)
 f(Q[4],220,105,237,95,243,84,245,82,244,92,240,100,231,108)
 l(Q[6],228,108,238,99,243,90)
 -- The jaw hinges from the cheek rather than the tusk tip.
 f(A[1],166,89,199,91,225,106,214,113+open,197,122,176,114)
 f(D[2],180,99,220,105,215,109+open,198,116+open*.5,183,112)
 if open>4 then
  f(D[3],191,104,205,106,217,107+open*.67,205,112+open*.6,192,111)
  l(D[5],199,110,205,110,212,109+open*.68)
 end
 joint(173,102,open*1.04)
 f(P[2],160,95,182,105,212,108,226,108,228,114,220,120,198,121,186,115,180,119,166,112)
 f(P[4],178,109,197,111,217,112,223,110,223,115,216,117,200,118,193,115,182,115)
 l(P[6],204,116,217,114,222,112)
 for i=0,3 do
  local x=200+i*6
  f(Q[4],x,112,x+2,108-i%2*2,x+4,112)
 end
 f(Q[5],218,112,223,104,224,111,221,114)
 restore()
 -- Long, low forehead descending into a creased and slightly hooked muzzle.
 f(A[2],139,60,151,44,171,39,186,46,193,55,204,73,219,84,238,91,243,98,240,106,234,110,222,109,197,101,186,106,181,116,175,114,174,125,168,120,163,128,153,115,144,97,139,78)
 f(P[4],142,57,154,47,173,42,187,50,196,65,206,78,221,86,235,92,240,103,233,108,213,104,195,97,177,108,168,114,151,99,144,78)
 f(P[6],152,52,173,44,187,52,195,70,207,81,223,89,235,94,227,100,212,99,197,92,180,92,169,95,156,81)
 stroke(P[7],173,49,188,50,202,77,5)
 stroke(P[8],175,48,189,53,194,61,2)
 stroke(P[4],166,52,181,49,190,62,3)
 stroke(P[5],162,60,175,54,189,65,3)
 l(P[8],186,56,193,63,196,71,206,80)
 hairs(P,6,171,48,13,12,7,6,12)
 -- Fur around the jaw hangs in clumps.
 bristle(A,4,152,64,136,80,147,101,8)
 bristle(A,5,159,63,147,87,161,111,8)
 bristle(P,5,165,74,152,95,162,123,7)
 bristle(P,5,168,85,167,99,175,116,6)
 bristle(P,4,174,92,177,101,184,108,4)
 stroke(A[3],149,87,151,104,165,115,3)
 stroke(P[7],161,88,159,99,165,108,1.7)
 hairs(P,5,150,71,18,16,-3,11,17)
 hairs(P,5,151,90,18,12,6,10,15)
 -- Cheekbone, deep folds, scar. Small deep-set amber eye.
 stroke(P[7],169,81,176,70,193,79,6)
 stroke(P[4],169,86,176,77,190,83,4)
 stroke(P[6],175,89,183,83,195,92,3)
 stroke(P[3],177,94,182,91,198,91,3)
 f(P[4],182,52,186,57,184,67,181,76,177,84,174,87,178,77,179,65)
 l(D[3],183,53,184,59,180,75,175,84);l(P[8],185,54,185,60,181,76,177,84)
 l(P[5],178,57,185,60,188,60);l(P[8],175,78,181,81)
 f(P[3],172,65,180,62,191,66,198,74,188,75,181,77,174,74,170,78)
 f(A[1],175,68,183,65,191,68,194,72,188,74,181,73,177,71,172,72)
 l(P[7],178,74,183,76,192,74)
 l(P[5],187,77,193,76,197,79)
 if not sick then
  f(D[4],181,68,184,67,190,70,188,72,183,72)
  f(D[6],183,68,188,70,187,72,185,71)
  l(D[7],184,69,187,70);l(N,186,69,186,72);d(Q[7],184,69)
  if glare>0 then
   l(D[6],177,68,192,70,197+glare*2,70);l(Q[7],181,69,188,70,185,71)
   d(D[7],198+glare*2,70)
  end
 end
 stroke(P[5],166,64,175,55,195,70,4)
 stroke(P[7],168,62,181,58,192,68,2)
 l(P[8],173,61,179,61,184,63)
 -- Bristled bridge, the soft nasal pad and two irregular nostrils.
 stroke(P[5],197,79,204,82,209,92,3)
 stroke(P[7],203,81,212,88,231,93,3)
 l(P[8],204,80,217,87,227,89,232,92)
 l(P[4],204,84,207,89,211,90);l(P[4],211,86,212,89,215,91)
 f(P[4],215,94,227,94,233,104,222,103,211,100)
 f(P[2],227,94,231,91,238,91,244,96,245,103,241,107,236,108,228,104)
 f(P[6],228,95,232,92,238,92,244,97,243,102,240,105,231,103)
 f(P[7],229,96,234,93,239,94,242,97,238,97,233,98)
 l(P[9],230,95,235,93,239,94)
 f(P[2],231,99,234,97,236,99,235,102,231,101)
 l(P[2],241,98,242,99,241,102)
 l(P[8],231,101,234,103,236,102)
 for i=0,4 do d(P[3],211+i*3,95+i%3*2);d(P[6],211+i*3,96+i%3*2)end
 f(Q[5],207,102,212,103,210,109);f(Q[4],216,105,220,106,219,110)
 if breath>0 then
  l(U[4],207,106,219,108);l(U[6],215,107,222,108)
  o(U[4],219,110,2);d(U[6],219,109)
 end
 -- Folded and torn near ear. One old ear ring.
 joint(156,62,ear)
 f(A[1],151,69,142,58,139,50,132,45,135,43,129,38,145,40,159,47,168,58,163,66)
 f(P[6],151,65,144,54,139,48,141,46,133,40,144,42,158,48,166,58,162,63)
 f(P[3],150,60,145,50,140,45,154,49,162,57)
 f(D[2],149,55,144,47,153,50,159,56)
 l(P[8],133,40,145,42,157,48,161,53)
 stroke(P[5],163,55,151,60,149,74,4)
 stroke(P[7],159,57,153,58,152,65,2)
 l(A[3],141,51,143,58,150,64,146,63)
 ring(146,61,3)
 restore()
 -- thick near tusk, chipped tip and brass ferrule
 joint(175,101,open*.64)
 f(N,171,96,177,96,185,106,196,109,203,106,208,101,211,91,211,84,209,76,215,80,218,88,221,96,218,107,212,115,203,121,191,122,182,118,175,109)
 f(Q[3],173,97,182,106,191,110,200,110,209,104,213,93,211,79,216,86,219,96,216,106,211,113,201,119,190,120,180,114)
 f(Q[5],177,104,189,112,200,112,209,107,215,96,213,83,217,90,217,99,212,111,205,116,194,118,186,116)
 f(Q[6],184,111,193,114,204,112,210,108,215,100,211,110,204,114,193,116)
 l(Q[7],191,115,200,114,206,112,212,107)
 l(Q[6],214,85,216,93,215,100)
 l(Q[2],216,103,213,102,215,100,212,98)
 f(J[1],175,99,183,105,189,108,183,118,177,114,173,107)
 f(J[4],175,101,186,108,181,115,175,110)
 l(J[6],175,102,184,107);l(J[2],182,106,178,112)
 o(U[1],180,109,2);d(U[5],180,108)
 l(Q[3],201,119,203,115,202,113);l(Q[6],198,118,200,116)
 l(Q[4],190,113,189,117,187,118);l(Q[4],216,91,214,93)
 d(Q[3],193,118);d(Q[4],197,114)
 restore()
end

-- x travel, compression, head pitch, mouth, foreleg reach/lift,
-- rear stride, bristle lift, ear flick, eye flare, breath, down
function draw(t)
 local x,y,r,j,reach,lift,back,hack,ear,glare,gas,down=table.unpack(t)
 x=x+12
 local dead=down>0
 local layers={}
 local function nextLayer()
  local a=canvas(W,H)
  layers[#layers+1]=a;layer(a)
 end
 local function reset()bone(0,0,x,0,0)end
 nextLayer()
 disk(x+99+math.floor(reach/4),161,83+math.min(14,math.max(reach,0)),rgb('170f18',104),6)
 disk(x+104,161,69,rgb('140e16',192),4)
 nextLayer();reset()
 leg(74,105+y,true,true,-back,math.max(0,math.floor(back/2)))
 leg(157,101+y,false,true,-reach*.48,math.max(0,-reach*.28))
 nextLayer();reset()
 leg(46,103+y*.52,true,false,back,math.max(0,math.floor(-back/3)));nap(layers[#layers],.2)
 nextLayer();bone(74,97,74+x,97+y*.58,y*.22)
 flank(y,ear);nap(layers[#layers],.45)
 nextLayer();reset()
 leg(128,106+y,false,false,reach,lift);nap(layers[#layers],.2)
 nextLayer();bone(124,90,124+x,90+y,y*.28)
 mane(hack);nap(layers[#layers],-.45)
 nextLayer();bone(155,80,155+x,80+y+down,r)
 head(j,glare,ear,dead,gas);nap(layers[#layers],-.7)
 local mx,my=pt(232,107+j*.35)

 local status={x+116,math.max(3,12+y-hack),mx,my}
 if gas>0 then
   nextLayer();bone(0,0,mx-13,my,0)
   local green=ramp('11232b 144339 217048 43a14b 8fc955 caee82 f8ffb9')
   local i=t[13] or 0
   local reach=({6,11,20,29,56,78,96,113,39,18,6})[i+1] or 10
   local k=reach
   local sway=i%2*3
   if i>=3 and i<=7 then
    f(green[2],-4,-2,8,-5,k*.4,-5-sway,k*.7,-1,k*.79,-7,k+1,-6,k,6,k*.8,9,k*.57,3,12,3,6,6,0,4)
    f(green[4],-3,-2,10,-4,k*.4,-3-sway,k*.7,0,k*.85,-3,k,0,k,5,k*.52,1,10,2,4,3)
    l(green[6],-2,0,8,0,k*.4,-2-sway,k*.71,1,k-2,1)
    for n=0,5 do
      local u=k*((n*11+i*13)%57)/58
      local v=(n%2==0 and -1 or 1)*(6+(n*7+i*13)%8)
      l(green[4],u,v,u+4,v-1)
      o(green[5],u+5,v-1,1)
    end
    o(green[2],k,1,10,9)
    o(green[3],k+1,0,9,8)
    o(green[4],k+2,-1,7,6)
    l(green[6],k-5,-4,k,-7,k+5,-6,k+7,-4)
    l(green[5],k-8,-2,k-4,3,k+2,4,k+5,1)
    o(green[7],k+3,-4,1)
   else
    o(green[3],3,1,5,3);o(green[5],4,0,4,1)
    if i>0 then
      o(green[4],k-2,sway+1,2);d(green[6],k-1,sway)
      l(green[3],0,2,2,7);d(green[5],2,8)
    end
   end
 end
 local all=canvas(W,H)
 for i=2,#layers do put(all,layers[i])end
 local outlined=outline(all)
 -- individual cels stay editable, silhouette ink is underneath
 local ink=canvas(W,H)
 for q in outlined:pixels() do if q()~=0 and all:getPixel(q.x,q.y)==0 then ink:drawPixel(q.x,q.y,q())end end
 table.insert(layers,2,ink)
 local composite=canvas(W,H)
 for _,a in ipairs(layers)do put(composite,a)end
 return layers,composite,status
end
local idle={0,0,0,0,0,0,0,0,0,0,0,0}

-- Give the rearing pose extra headroom without changing any existing atlas or pivot.
if app.params.slam then
 dofile(root..'BellySlam.lua')(bone,pt,leg,flank,mane,head,nap,outline)
 return
end

local clips={
 -- A cell lasts n ticks at 20fps. Travel is in the art, feet on the same baseline.
 {'Idle',{{4,idle},{3,{0,-1,-1,0,0,0,0,0,-3,0,0,0}},{3,{0,-2,-2,0,0,0,0,1,-6,0,0,0}},{4,{0,-2,-2,0,0,0,0,1,2,0,0,0}},{3,{0,-1,-1,0,0,0,0,0,0,0,0,0}},{3,idle},{3,{0,1,1,0,0,0,0,-1,1,0,0,0}},{3,{0,1,1,0,0,0,0,-1,2,0,0,0}}}},
 {'Bite',{
 {2,idle},{2,{-3,3,4,1,-3,1,3,1,3,0,0,0}},
 {2,{-7,6,8,3,-8,4,7,4,7,0,0,0}},
 {3,{-9,7,11,5,-12,10,9,6,10,2,0,0}},
 {1,{-8,7,10,6,-12,10,8,6,9,1,0,0}},
 {1,{3,3,4,9,5,13,-6,3,-1,1,0,0}},
 {1,{38,-3,-7,16,19,14,-17,0,-9,1,0,0}},
 {1,{84,-4,-12,18,24,8,-18,-2,-14,0,0,0}},
 {2,{111,1,-2,5,13,0,-19,-2,-11,0,0,0}},
 {1,{111,2,0,0,13,0,-17,0,-7,0,0,0}},
 {1,{103,3,0,0,14,1,-9,1,-5,0,0,0}},
 {1,{90,1,-6,2,16,4,-6,2,0,0,0,0}},
 {1,{70,-4,-8,3,10,8,9,0,5,0,0,0}},
 {1,{44,-7,-6,1,-6,10,11,-1,8,0,0,0}},
 {1,{20,-3,-4,0,-14,5,7,1,5,0,0,0}},
 {1,{4,3,2,0,-4,1,3,2,1,0,0,0}},
 {1,{0,2,1,0,0,0,0,0,0,0,0,0}},{3,idle}}},
 {'BoarBomb',{
 {3,idle},{3,{-2,-3,-5,3,0,0,2,0,-3,0,0,0}},
 {4,{-4,-5,-11,7,-4,3,4,0,-8,0,0,0}},
 {8,{-6,-6,-17,11,-7,9,6,0,-10,1,1,0}},
 {2,{-3,-4,-13,14,-3,5,3,2,-6,1,2,0}},
 {2,{3,1,-6,17,3,1,-3,2,0,1,2,0}},
 {3,{8,3,-1,19,6,0,-8,1,5,1,4,0}},
 {2,{8,4,-2,20,6,0,-8,2,5,1,5,0}},
 {2,{8,3,-1,19,6,0,-8,2,4,1,5,0}},
 {3,{8,4,-2,18,6,0,-8,2,5,1,5,0}},
 {2,{6,2,-2,16,5,1,-6,1,4,0,3,0}},
 {2,{3,0,-4,11,3,2,-3,0,2,0,2,0}},
 {2,{0,-1,-2,5,0,1,0,0,0,0,0,0}},{6,idle}}},
 {'Hit',{{1,{0,-1,-4,3,0,0,0,0,1,0,0,1}},{2,{-12,-4,-12,10,10,7,8,0,-9,0,0,1}},
 {2,{-10,-3,-9,6,8,3,8,1,-5,0,0,1}},{2,{-5,3,3,1,4,1,4,3,5,0,0,1}},{1,{-2,2,1,0,1,1,1,0,0,0,0,0}},{2,idle}}},
 {'Stagger',{{12,{0,3,7,2,0,0,0,-1,-4,0,0,1}}}},
 {'Move',{{2,{0,1,-2,0,16,3,-9,0,3,0,0,0}},{2,{0,0,-3,0,7,0,-3,1,0,0,0,0}},
 {2,{0,-3,-2,0,-4,0,9,0,-5,0,0,0}},{2,{0,0,-1,0,-15,5,13,0,-4,0,0,0}},
 {2,{0,2,1,1,-7,10,1,1,1,0,0,0}},{2,{0,0,0,0,8,9,-12,1,3,0,0,0}}}},
 {'Death',{{2,{-4,-2,-7,6,5,3,4,0,-2,0,0,1}},{2,{-6,-3,-9,11,9,6,5,0,-8,0,0,1}},
 {2,{-4,0,-3,8,6,3,4,2,-6,0,0,1}},{2,{-1,6,5,5,5,0,2,3,0,0,0,1}},
 {2,{1,12,7,4,11,0,-5,1,4,0,0,3}},{2,{3,18,8,3,17,0,-10,-1,7,0,0,5}},
 {2,{3,23,9,1,24,0,-14,-1,9,0,0,7}},{2,{3,24,8,1,24,0,-14,-3,9,0,0,6}},
 {14,{3,23,8,1,24,0,-14,-4,9,0,0,7}}}}
}
local spr,layers=start({'Ground shadow','Ink edges','Far legs','Hind leg','Hide and tail','Foreleg','Mane and bronze','Head and ivory','Boar Bomb'},W,H)
local idx,meta=0,{}
for _,entry in ipairs(clips) do
 local key,cells=entry[1],entry[2]
 local first=idx+1
 local rows={}
 local ticks=0
 for num,cell in ipairs(cells) do
  if key=='BoarBomb' then cell[2][13]=num-4 end
  local parts,img,sock=draw(cell[2])
  local b=img:shrinkBounds()
  if b.x<=0 or b.y<=0 or b.x+b.width>=W or b.y+b.height>=H then print("CLIP",key,idx+1,b.x,b.y,b.width,b.height) end
  idx=append(spr,layers,parts,cell[1]/20)
  rows[#rows+1]=table.concat({cell[1],table.unpack(sock)},",")
  ticks=ticks+cell[1]
 end
 print(key,#cells,ticks)
 tag(spr,key,first,idx)
 meta[#meta+1]=key.."|"..table.concat(rows,";")
end
save(spr,'Boarmaug')
local out=io.open(root..'Frames.txt','w')
out:write(table.concat(meta,"\n"));out:close()

