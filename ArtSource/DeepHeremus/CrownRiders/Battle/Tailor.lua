dofile(app.params.root.."/Battle/Arms.lua")
local src=app.open(root.."Original/SlaveCultistIdle.aseprite")
local cloth=frame(src,1);src:close()
local function patch(dst,dx,dy,x,y,w,rows,flip)
 for j,b in ipairs(rows)do for i=b[1],b[2]do
  local u=dx+(flip and w-i or i)
  local v=dy+j-1+16
  local c=cloth:getPixel(x+i,y+j-1)
  if pc.rgbaA(c)>0 then dst:drawPixel(u,v,c)end
 end end
end
function tatters(m,x,y,pass,p)
 layer(m)
 -- The same stitched tear and rust-stained cloth swatches as the long robe.
 local flap=rnd(si(p*pi/4)*2)
 local u=x-(pass and 8 or 9)
 poly(K,cut({-4,0,1,-4,12,-4,17,-2,19,6,16,20,12,15,9,22,7,17,3,18,-5,24+flap,-2,14,-10,20+flap,-5,8},u,y))
 poly(R[3],cut({-3,0,2,-3,12,-3,16,-1,18,6,15,17,12,12,9,19,7,14,3,15,-3,21+flap,1,11,-7,17+flap,-3,8},u,y))
 patch(m,u-1,y-1,43,92,17,{{6,12},{5,14},{4,16},{3,17},{2,17},{1,17},{1,17},{0,17},{0,17},{0,17},{0,17},{0,17},{0,17},{0,17},{0,16},{1,16},{1,16},{2,14},{3,6}},false)
 ln(u-1,y+9,u-4,y+15+flap,C[3],2);ln(u-2,y+11,u-5,y+15+flap,C[4])
 line(B[4],{u+15,y+14,u+17,y+6,u+22,y+3});ln(u+17,y+5,u+20,y+3,B[6])
 line(R[5],{u+7,y+1,u+14,y-2,u+23,y-2})
 ln(u+13,y+3,u+20,y+1,R[2]);dot(u+16,y+1,R[6])
 if pass then
  poly(R[3],cut({-3,3,6,3,8,7,4,14,-1,12},u,y))
  line(R[5],cut({-1,6,4,4,6,4},u,y))
  poly(C[2],cut({6,6,11,5,12,11,8,12},u,y))
  ln(u+7,y+7,u+10,y+6,C[4]);ln(u+7,y+8,u+8,y+11,C[3])
  for z=0,2 do dot(u+7+z*2,y+6,B[4]);dot(u+8+z*2,y+11,B[4])end
 end
 local kx=x+(pass and 19 or 24);local ky=y+(pass and 9 or 7)
 h(kx,ky-5,4,M[5]);h(kx-1,ky+2,4,M[2]);dot(kx+3,ky+1,M[4])
 ln(kx+5,ky+1,kx+3,ky+3,M[1]);dot(kx+1,ky-3,M[7])
 -- Stitching and a narrow opening above the ankle.
 local fx=x+(pass and 11 or 16)
 local fy=y+(pass and 37 or 43)
 for i=0,2 do local z=fy-12-i*3;local r=fx+i
  h(r-4,z,3,C[6]);dot(r+5,z+1,M[5]);dot(r-3,z+1,C[3])
 end
 poly(K,cut({-6,-10,4,-9,6,-5,12,0,11,3,-4,3,-5,0},fx,fy))
 poly(S[3],cut({-5,-9,3,-8,5,-4,10,0,8,2,-3,2,-4,0},fx,fy))
 patch(m,fx-4,fy-9,84,116,16,{{6,7},{5,8},{5,9},{2,10},{1,12},{0,13},{0,14},{0,15},{1,16},{1,16},{2,16},{4,14}},false)
 ln(fx-5,fy-8,fx+3,fy-7,M[1]);ln(fx-5,fy-9,fx+3,fy-8,C[5]);stud(fx+1,fy-7,true)
end
function sleeveWork(m,x,y,p,pass)
 layer(m)
 -- Broken shading on the seam, with the fabric's original stepped ink clusters.
 patch(m,x-7,y-6,35,59,13,{{2,6},{1,8},{0,10},{0,10},{0,10},{0,11},{0,11},{0,11},{1,12},{2,12},{3,12},{4,12},{5,12},{6,10}},pass)
 line(K,{x-7,y-4,x-6,y-7,x-2,y-9,x+2,y-9,x+6,y-7},2)
 line(C[4],{x-7,y-5,x-5,y-7,x-2,y-8,x+2,y-8,x+6,y-6})
 h(x-2,y-8,4,C[6]);stud(x-4,y-6,true);stud(x+3,y-6)
 ln(x-6,y+1,x-5,y+4,R[3]);dot(x-5,y+1,R[6])
 if not pass then
  ln(x+5,y+1,x+8,y+6,R[2]);ln(x+6,y+1,x+7,y+3,R[5])
  h(x+7,y+9,4,R[2]);dot(x+4,y+6,R[6])
 end
end
function streamers(m,x,y,phase,long)
 layer(m)
 local j=rnd(si(phase*pi/4)*3);local k=rnd(si((phase+2)*pi/4)*3)
 local dx=long and -32 or -16
 local ps={x,y,x-4,y+7,x-10,y+9+j,x-14,y+17+k,x+dx,y+19-j}
 line(K,ps,4);line(R[3],ps,2);line(R[5],shift(ps,0,-1))
 h(x-7,y+7,3,C[3]);dot(x-8,y+7,B[4]);dot(x+dx,y+20-j,R[2])
end
function panel(m,x,y)
 layer(m)
 -- Recessed bib, red side seams and a cross-body fastening.
 poly(K,cut({-10,-12,3,-15,9,-6,5,12,-2,16,-8,11},x,y))
 poly(R[2],cut({-8,-10,2,-13,7,-6,4,11,-2,14,-7,10},x,y))
 line(R[4],cut({-6,-9,-2,-5,1,6,0,9},x,y),3)
 line(B[4],cut({6,-6,3,3,2,12},x,y));line(B[6],cut({6,-6,4,0},x,y))
 line(K,cut({-10,-5,-2,2,4,5},x,y),5);line(C[3],cut({-10,-5,-2,2,4,5},x,y),3)
 ln(x-9,y-6,x-1,y+1,C[5]);stud(x-6,y-1)
 bolt(x,y+3,true);h(x-1,y+3,2,O[2])
 h(x-6,y+8,4,R[3]);ln(x-5,y+10,x-2,y+9,R[1])
end
function reach(m,x,y)
 layer(m)
 -- Spreading the fingers leaves a negative space where the bottle used to be.
 local p={k=K,d=S[2],s=S[3],t=S[4],b=S[5],l=S[6],h=S[7]}
 stamp(x-5,y-8,{
 '...kk.........kk..',
 '...klk.....kkklk..',
 '...kllk..kklllk...',
 '....klk.klblkk.kkk',
 '....kblklblbkkkllk',
 '...kkblllllbllbkk.',
 '..ktbblblbbttkkkkk',
 '.kttbbblbbttbblllk',
 'ktttbbblbttttdkkk.',
 'ksssttbbtbbbtttbk.',
 'kssssttbbtttkkkdk.',
 '.kksssttttdk...k..',
 '...kkssdddk.......',
 '.....kkkkk........'},p)
end
function brassware(m,b,p)
 layer(m)
 -- Fasteners, pressure lines and an exposed lower cylinder on the far side of the knee.
 local y=b
 line(K,cut({120,106,126,104,131,96,131,87,129,84},0,y),4)
 line(B[3],cut({120,106,126,104,131,96,131,87,129,84},0,y),2)
 line(B[6],cut({122,105,126,103,130,96,130,90},0,y))
 for i=0,3 do ln(115,94+y+i*3,123,91+y+i*3,M[1],3);ln(115,94+y+i*3,123,91+y+i*3,M[6])end
 bolt(120,106+y)
 for i=0,2 do
  h(114,110+y+i*2,5,M[4]);dot(114,110+y+i*2,M[7])
 end
 line(B[3],cut({132,69,137,73,138,77},0,y))
 h(88,119+y,4,M[5]);h(85,121+y,4,M[4])
 h(66,121+y,4,M[5]);dot(74,120+y,B[6])
 for i=0,4 do stud(26+i*4,114+y+i,true)end
 h(17,109+y,2,M[7]);h(34,114+y,3,C[5]);h(43,116+y,5,M[6]);h(38,119+y,3,M[4])
 for i=0,3 do h(141+i*3,79+y-(i//2),2,T[5])end
end

-- The bottle arm has a single silhouette. Keep the elbow free of shoulder trim and straps.
function tossArm(sx,sy,ex,ey,fx,fy,p,held)
 local function stroke(x,y,x1,y1,r,c)
  local d=math.max(math.abs(x1-x),math.abs(y1-y),1)
  for i=0,d do disk(rnd(x+(x1-x)*i/d),rnd(y+(y1-y)*i/d),r,c)end
 end
 local theta=math.atan(fy-ey,fx-ex)
 local u,v=math.cos(theta),math.sin(theta)
 local function pos(dx,dy)return rnd(fx+u*dx-v*dy),rnd(fy+v*dx+u*dy)end
 local function edge(dist,r,c,t)
  local x,y=pos(dist,-r);local X,Y=pos(dist,r)
  ln(x,y,X,Y,c,t or 1)
 end
 local x0,y0=pos(-8,0)
 stroke(sx,sy,ex,ey,7,K);disk(sx,sy,8,K)
 stroke(sx,sy,ex,ey,6,R[2]);disk(sx,sy,7,R[3])
 stroke(sx,sy-2,ex,ey-1,4,R[4])
 stroke(sx,sy-3,ex,ey-3,2,R[5])
 arc(sx,sy,6,3.98,5.3,R[6])
 ln(sx,sy+2,sx+4,sy-1,R[2]);ln(sx-1,sy+4,sx+3,sy+3,R[3])
 stroke(ex,ey,x0,y0,7,K)
 stroke(ex,ey,x0,y0,6,R[2])
 stroke(ex-1,ey-1,x0-1,y0,5,R[4])
 stroke(ex-3,ey-2,x0-3,y0,2,R[5])
 if u<.5 then
  ln(ex+2,ey+3,ex+5,ey-1,R[2]);h(ex-3,ey+5,4,R[3])
  ln(ex-5,ey-2,ex-5,ey+1,R[6])
 end
 stroke(x0,y0,fx,fy,4,S[2]);stroke(x0,y0,fx,fy,3,S[4])
 if not held then grip(fx,fy)end
 local cuff=math.max(-14,-rnd(math.sqrt((ex-fx)^2+(ey-fy)^2)*.57))
 edge(cuff,7,K,3);edge(cuff,6,B[3],2);edge(cuff,5,B[5])
 local ax,ay=pos(cuff,-5);local bx,by=pos(cuff,-1);ln(ax,ay,bx,by,B[7])
end


