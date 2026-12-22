-- Crowned Rediits for the overworld and the side-view battle.
dofile(app.params.root.."/Iron.lua")
local facePal={k=K,j=S[1],s=S[2],t=S[3],p=S[4],h=S[5],u=S[6],w=rgb('fff3c9'),e=rgb('f73527'),a=M[1],b=M[2],c=M[3],g=C[4]}
local brassPal={k=K,b=M[2],m=M[3],s=M[4],h=M[6],y=B[3],g=B[5],w=B[7],a=G[1],v=G[3],e=G[5],u=G[6]}
local profile={
 '.....kkkkkkk....',
 '...kkstpphhtk...',
 '..kssptppppttk..',
 '.kstttpsttpppk..',
 '.kstttpppptttk..',
 '.ksssppttttppk..',
 '.ksstppttttttk..',
 '.kjkkstssjjjsjk.',
 '.ksppktpsskewtk.',
 '.kshsttpsttstpk.',
 '..ktsjttttstphk.',
 '...kjsstppstpskk',
 '...kjsttttsskpk.',
 '....kjsstppstsk.',
 '.....kjssjjsjk..',
 '......kkssstk...',
 '........kkkk....'}
local frontal={
 '.....kkkkkk.....',
 '...kksttpptkk...',
 '..kstpthhtttsk..',
 '..ktpptttstttk..',
 '..kstttttpppsk..',
 '..ktttptttpptk..',
 '..kstttttttstk..',
 '.kkjjsssstjjjkk.',
 '.kpsewjsjwejspk.',
 '.ktstttpttttstk.',
 '..kttstphtstsk..',
 '...kttpptptsk...',
 '...kstsjssjsk...',
 '....kstpttsk....',
 '....kjssstjk....',
 '.....kkkkkk.....'}
local rear={
 '.....kkkkkk.....',
 '...kkstppttkk...',
 '..ktttphstttsk..',
 '..kttpppttttsk..',
 '..ksstttttttsk..',
 '..kstspppttssk..',
 '..ksstttsstssk..',
 '.kkjtsttssttjkk.',
 '.kpstttssstjspk.',
 '.ktsssttssttstk.',
 '..kjstjtssjssk..',
 '...kjsssjssjk...',
 '...kjjjssjjjk...',
 '....kjsssjjk....',
 '.....kkkkkk.....'}
local sideband={
 '........ak.......',
 '........vea......',
 '.ak.....aua....ak',
 '.vea.....vkk..aea',
 '..vegkkkkgykk.ava',
 '.kkbybmmkgykkkkgk',
 '.kshhsskgwgymhsk.',
 '.kbbmmmbkgymmbbk.',
 '..kkkkkkkkkkkkk..'}
local frontband={
 '.......aa........',
 '.......aea.......',
 '.ak....aua.....ak',
 '.vea...avk....aea',
 '..vegkkkgykkkava.',
 '.kkbybmkgykmbgyk.',
 '.kshhskgwgykshsk.',
 '.kbmmmbkgykbmmmk.',
 '..kkkkkkkkkkkkk..'}
local backband={
 '........aa.......',
 '.......ava.......',
 '.ak....aua.....ak',
 '.vea...ava....aea',
 '..vegkkkbykkkava.',
 '.kkbybmkkkmmbgyk.',
 '.kshhsygevgyshsk.',
 '.kbmmmbkgymmbbmk.',
 '..kkkkkkkkkkkkk..'}
function head(skin,band,x,y,dir,who,dip)
 layer(skin)
 local face=dir=='front' and frontal or dir=='rear' and rear or profile
 stamp(x-8,y-5,face,facePal)
 if who==2 then
  if dir=='side' then
   ln(x-1,y+4,x+1,y+6,S[1]);h(x,y+9,5,M[2]);dot(x+1,y+10,M[3]);dot(x+5,y+7,M[2])
  elseif dir=='front' then ln(x-5,y+4,x-3,y+6,S[1]);h(x-2,y+9,4,M[2])end
 end
 if dip then h(x+(dir=='side' and 3 or -4),y+3,2,S[1]) end
 layer(band)
 stamp(x-8,y-7,dir=='rear' and backband or dir=='front' and frontband or sideband,brassPal)
end
function fist(x,y)
 box(x-2,y-2,5,5,K);box(x-1,y-2,3,4,S[2]);h(x-1,y-1,4,S[4]);h(x-1,y-2,3,S[5]);dot(x+1,y,S[3]);dot(x,y+1,S[4])
end
function sleeve(x,y,ex,ey,fx,fy,pal)
 local r=pal or R
 line(K,{x,y,ex,ey},7);line(K,{ex,ey,fx,fy},5)
 line(r[2],{x,y,ex,ey},5);line(r[3],{ex,ey,fx,fy},3)
 ln(x-1,y-1,ex-1,ey-1,r[4],3);h(x-2,y-2,4,r[5])
 ln(ex,ey-1,fx,fy-1,r[5]);dot(ex-1,ey,r[4])
 local vx,vy=fx-ex,fy-ey
 local length=math.max(1,math.sqrt(vx^2+vy^2))
 local ax,ay=fx-3*vx/length,fy-3*vy/length
 local u,v=vy/length*2,-vx/length*2
 ln(ax-u,ay-v,ax+u,ay+v,B[2],2)
 ln(ax-u,ay-v,ax+u,ay+v,B[5]);dot(ax+u,ay+v,B[6])
 fist(fx,fy)
end
function cape(x,y,f,passenger)
 -- Long shreds lift behind the rider as the bike gathers speed.
 local rise=rnd(1.5*si(f*pi/4))
 local n=passenger and 8 or 13
 local q=x-n
 poly(K,{x-1,y-4,x+5,y,x+2,y+5,q+2,y+7+rise,q+4,y+4+rise,q,y+4+rise,q+2,y+1+rise})
 poly(R[2],{x-2,y-2,x+3,y+1,x,y+4,q+4,y+5+rise,q+6,y+3+rise,q+2,y+3+rise,q+4,y+1+rise})
 line(R[4],{q+1,y+3+rise,x-5,y+1,x+1,y-1},2)
 line(B[4],{q+4,y+1+rise,x-5,y,x-2,y-2})
 dot(q+2,y+4+rise,R[5])
end
function coat(x,y,cx,cy,passenger)
 poly(K,{x-6,y+2,x-5,y-6,cx-6,cy-3,cx+3,cy-2,cx+5,cy+2,x+4,y+3})
 poly(R[2],{x-5,y+1,x-4,y-5,cx-5,cy-2,cx+2,cy-1,cx+3,cy+2,x+3,y+2})
 line(R[4],{x-5,y,cx-4,cy-2,cx+1,cy-1},3)
 line(R[5],{x-5,y-1,cx-5,cy-2,cx,cy-2})
 ln(x-3,y-1,cx-2,cy+1,R[3],2)
 ln(x-2,y-2,cx-2,cy,R[1])
 line(B[4],{x-5,y+2,x-1,y+1,x+2,y+2})
 -- High collar and battered leather baldric.
 line(K,{cx-5,cy-4,cx+1,cy,cx+4,cy-1},3)
 line(passenger and T[4] or R[4],{cx-5,cy-4,cx+1,cy,cx+4,cy-1})
 ln(cx-4,cy-4,cx+1,cy-1,B[4])
 ln(x-4,y-1,cx+2,cy+1,C[1],2);ln(x-4,y-1,cx+2,cy+1,C[4])
 dot(x-3,y-2,B[5])
end
function leg(x,y,passenger)
 local dx=passenger and 5 or 6
 local ky=passenger and y+4 or y+3
 local by=passenger and 46+y-36 or 50+y-36
 local fx=x+dx-2
 line(K,{x-1,y+1,x+dx,ky},7);ln(x+dx,ky,fx,by-1,K,5)
 ln(x-1,y+1,x+dx,ky,passenger and C[3] or M[3],5)
 ln(x,y,x+dx,ky-1,passenger and C[5] or M[5]);ln(x, y+2,x+dx-3,ky+2,M[2],2)
 ln(x+dx,ky+1,fx,by-2,C[3],3)
 ln(x+dx+1,ky+1,fx+1,by-2,C[5])
 disk(x+dx,ky,2,M[1]);box(x+dx-1,ky-1,3,3,B[3]);h(x+dx-1,ky-1,3,B[5]);dot(x+dx+1,ky,B[4])
 h(fx-1,by-4,4,M[2]);h(fx,by-4,3,C[5])
 -- Wrapped ankles, brass toe cap and footrest.
 box(fx-2,by-2,6,4,K);box(fx+2,by-1,5,3,K);h(fx-1,by-1,4,C[4]);h(fx-1,by,6,C[3])
 h(fx+3,by-1,2,C[5]);dot(fx+5,by,B[4])
 -- Split red habit above the knee.
 poly(R[2],{x-5,y-1,x+3,y,x,y+5,x-6,y+7,x-4,y+3})
 line(R[4],{x-5,y+4,x-3,y+1,x+1,y},2)
 line(B[4],{x-5,y+5,x-2,y+4,x+2,y+1})
end

