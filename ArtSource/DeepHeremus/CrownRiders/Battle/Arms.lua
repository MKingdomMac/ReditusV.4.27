dofile(app.params.root.."/Battle/Coats.lua")
function arm(sx,sy,ex,ey,fx,fy,near,p)
 local P={sx,sy,ex,ey}
 local a=math.atan(fy-ey,fx-ex)
 local u,v=co(a),si(a)
 local function pt(dist,width)
  return fx+dist*u-width*v,fy+dist*v+width*u
 end
 local function stroke(col,w,points)
  for k=1,#points-2,2 do
   local x,y=pt(points[k],points[k+1])
   local X,Y=pt(points[k+2],points[k+3])
   ln(x,y,X,Y,col,w)
  end
 end
 local function area(col,points)
  local verts={}
  for k=1,#points,2 do local x,y=pt(points[k],points[k+1]);verts[k]=x;verts[k+1]=y end
  poly(col,verts)
 end
 -- Soft shoulder, heavy folds and a ragged bell cuff.
 ln(sx,sy,ex,ey,K,14);disk(sx,sy,9,K);disk(ex,ey,8,K)
 disk(sx,sy,8,near and R[4] or R[2])
 ln(sx,sy,ex,ey,R[2],12)
 ln(sx-2,sy-2,ex-2,ey-2,near and R[4] or R[3],8)
 arc(sx,sy,7,3.6,5.6,R[5]);arc(sx,sy,7,4,4.9,R[6])
 h(sx-4,sy-2,4,R[5]);dot(sx-2,sy-1,R[3])
 ln(sx-5,sy+3,sx+2,sy+1,R[2]);ln(sx-3,sy+4,sx+1,sy+3,R[5])
 local d=math.sqrt((fx-ex)^2+(fy-ey)^2)
 local tip=rnd(math.sin(p*.8)*2)
 area(K,{-d-6,0,-d-2,-7,-12,-9,-6,-7,-5,0,-8,13,-12,20+tip,-13,11,-d,8,-d-6,5})
 area(R[2],{-d-5,0,-d-2,-5,-10,-7,-7,-5,-7,0,-10,12,-12,16+tip,-13,9,-d,6,-d-5,4})
 area(near and R[5] or R[3],{-d-5,0,-d,-6,-12,-8,-8,-6,-10,0,-14,-2,-d,2,-d-4,4})
 stroke(R[6],1,{-d-3,-3,-d,-6,-13,-7,-10,-5})
 stroke(R[2],2,{-d-3,3,-d+2,-2,-13,-3})
 stroke(C[3],1,{-d+1,6,-14,3,-13,9})
 area(K,{-8,-6,-6,-3,-5,0,-10,11,-10,2})
 stroke(B[4],2,{-10,-7,-11,-3,-11,5,-12,13+tip})
 stroke(B[6],1,{-9,-6,-10,-3,-10,2,-11,7})
 stroke(S[2],7,{-8,0,0,0});stroke(S[3],5,{-8,0,0,0});stroke(S[5],2,{-8,-2,-3,-2})
 grip(fx,fy)
end
function fire(x,y,p,mag)
 if y<6 then
  local j=rnd(2*si(p*2))
  local q=math.max(-13,y-5)
  poly(F[2],{x+1,y,x-4,y+1,x-12,y-2,x-10,q+2,x-18+j,q,x-8,q+1,x-6,q-1,x,q+2})
  poly(F[4],{x,y,x-6,y-1,x-13,q+2,x-7,q+3,x-5,q+1,x-1,q+3})
  ln(x,y,x-6,y-3,F[6]);dot(x-14,y-1,F[5])
  return
 end
 local ht=mag or 14
 local w=rnd(2*si(p*.8))
 local tip=rnd(2*co(p*1.7))
 local u=x-6+w
 local t=y-ht+tip
 poly(F[2],{x-3,y,x-7,y-5,x-10+w,y-10,x-5,y-8,u-3,t-3,u+1,t,x-1,y-7,x+1,y-10,x+3,y-4,x+2,y})
 poly(F[4],{x-2,y,x-5,y-5,x-6+w,y-8,x-3,y-7,u,t+2,x,y-5,x+1,y-7,x+2,y-2})
 poly(F[5],{x-2,y,x-4,y-4,x-2,y-3,x-3,y-8,x+1,y-3,x+1,y})
 h(x-1,y-1,2,F[7]);dot(x-2,y-2,F[6])
 dot(u-1,t-4,F[4]);dot(u+3,t-3,F[5]);dot(x-9,y-5+w,F[4])
end
dofile(app.params.root.."/Battle/Glass.lua")
function fumes(sx,y,p,hot)
 for i=0,4 do
  local e=(p/8+i/5)%1
  local x=rnd(sx-e*(hot and 13 or 7)+si(e*7)*2)
  local t=rnd(y-e*(hot and 22 or 29))
  local r=1+rnd(4*e)
  if x>r+1 and t>r-13 then
   disk(x,t,r,rgb("877563",rnd(175*(1-e))),r+1)
   arc(x,t,r,3.4,5.25,rgb("d8c69b",rnd(164*(1-e))))
   dot(x,t-1,rgb("dfcea4",rnd(193*(1-e))))
  end
 end
end

