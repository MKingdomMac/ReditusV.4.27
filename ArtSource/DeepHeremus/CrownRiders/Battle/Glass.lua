-- A hand-painted silhouette, rotating in the independent projectile document.
function bottle(x,y,p,angle,lit)
 local cs,sn=co(angle),si(angle)
 local function transform(u,v)return rnd(x+cs*u-sn*v),rnd(y+sn*u+cs*v)end
 local function draw(c,ps,w)
  local t={}
  for i=1,#ps,2 do t[i],t[i+1]=transform(ps[i],ps[i+1])end
  if w then line(c,t,w)else poly(c,t)end
 end
 -- The glass is ten pixels across in the hand. The neck stays long enough to read at native size.
 draw(K,{-2,-11,2,-11,2,-5,5,-2,5,8,3,10,-4,10,-5,8,-5,-2,-2,-5})
 draw(rgb('123429'),{-1,-10,1,-10,1,-4,4,-1,4,8,3,9,-3,9,-4,7,-4,-2,-1,-5})
 draw(rgb('296b4e'),{-1,-9,0,-9,0,-4,3,-1,3,7,1,8,-3,7,-3,-2,-1,-4})
 draw(rgb('4d9561'),{-1,-7,-1,-4,1,-1,0,7,-3,7,-3,-1})
 draw(rgb('c0da78'),{-1,-9,-1,-4,-3,-1,-3,3},1)
 draw(G[4],{-3,7,-1,8,1,8},1)
 draw(C[2],{-4,0,4,0,4,6,-4,6})
 draw(B[6],{-4,1,3,1,3,5,-4,5})
 draw(R[4],{-4,2,3,2,3,4,-4,4})
 draw(B[7],{-1,3,0,2,1,3,0,4})
 draw(rgb('fffbbf'),{-3,-1,-3,1},1)
 draw(K,{-2,-11,2,-11},3);draw(O[6],{-2,-11,2,-11},1)
 draw(B[7],{-2,-11,-1,-11},1)
 draw(K,{0,-12,-1,-14,0,-15},3);draw(B[7],{0,-12,-1,-14,0,-15},1)
 if lit then
  local u,v=transform(0,-15)
  if u<20 and v>=4 then
   local d=p%3-1
   local f=math.max(2,u-6+d)
   poly(F[1],{u-3,v+1,u-6,v-5,f,v-10,u-3,v-8,u-3+d,v-16,u+1,v-12,u+2,v-6,u+4,v-9,u+4,v-3,u+2,v+1})
   poly(F[3],{u-2,v+1,u-5,v-4,f+1,v-8,u-2,v-6,u-2+d,v-14,u,v-11,u+2,v-4,u+3,v-6,u+2,v})
   poly(F[5],{u-2,v,u-3,v-5,u-1,v-4,u-1+d,v-10,u+2,v-3,u+1,v})
   poly(F[7],{u-1,v,u-2,v-4,u,v-3,u,v-6,u+1,v-1})
   dot(f,v-14,F[4]);dot(u+3,v-13+d,F[5])
  elseif v<6 then
   local xx=math.max(2,u-16-p%2)
   local yy=math.max(-14,v-4)
   poly(F[2],{u+1,v,u-2,v+1,u-8,yy+3,xx,yy,u-9,yy+1,u-8,yy,u-2,yy+1})
   ln(u,v,u-8,yy+1,F[4],2);ln(u,v,u-4,yy+2,F[6])
   dot(u-4,yy,F[5]);dot(xx+1,v+2,F[4])
  else fire(u,v,p,12)end
 end
end
function glass(x,y,p,tilt)bottle(x,y,p,(tilt or 0)*.075,true)end
local skin={k=K,d=S[2],s=S[3],t=S[4],b=S[5],l=S[6],h=S[7]}
function carry(fx,fy,p,tilt,ex,ey)
 local a=math.atan(ey-fy,ex-fx)
 local u,v=co(a),si(a)
 local bx,by=fx-2,fy-2
 local xx,yy=rnd(fx+u*10),rnd(fy+v*10)
 -- Wrist, then glass, then the visible digits. The right hand is 13 px across.
 ln(xx,yy,fx+1,fy+3,K,8)
 ln(xx,yy,fx+1,fy+3,S[3],6)
 ln(xx-1,yy-1,fx,fy+4,S[5],3)
 ln(xx-2,yy-1,fx,fy+4,S[6])
 glass(bx,by,p,tilt)
 stamp(bx-6,by-2,{
 '.kkk.',
 'kllbk',
 'ksdsk',
 'klbbk',
 'ksdsk',
 'kbbtk',
 'kddsk',
 '.kbbk',
 '.ksdk',
 '..kk.'},skin)
 stamp(bx+2,by-3,{
 '.kk..',
 'klhk.',
 '.klbk',
 '.ktbk',
 '.kblk',
 '.kblk',
 '.kbtk',
 '.kttk',
 '.kbsk',
 '.ktsk',
 '.kss.'},skin)
 if v>.73 then
  ln(fx-1,fy+5,fx+2,fy+5,S[3],2)
  h(fx,fy+6,3,S[5]);h(fx,fy+7,3,S[4])
 end
end

