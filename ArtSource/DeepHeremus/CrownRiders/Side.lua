-- 64 px overworld views only. Battle has its own native drawings in Battle/.
dofile(app.params.root.."/Riders.lua")
names={'Tyres and frame','Boiler and drive','Driver | coat and far arm','Driver | body and hands','Driver | face','Driver | crown','Driver | near sleeve and fittings','Pillion | red coat','Pillion | face','Pillion | crown','Pillion | sleeve and luggage','Bottle and flame','Steam and road dust'}
order={1,2,3,4,7,8,11,12,9,10,5,6,13}
function miniature(x,y,j)
 disk(x,y,3,K);disk(x,y,2,G[2]);h(x-1,y+1,3,R[5]);h(x-1,y,3,S[4]);dot(x-1,y-1,G[5])
 box(x-1,y-5,3,4,K);v(x,y-4,3,G[3]);h(x-1,y-5,3,B[5])
 local a=j%3-1
 poly(F[2],{x-1,y-6,x-2,y-8,x-2+a,y-10,x,y-8,x+1,y-9,x+1,y-6})
 h(x-1,y-7,2,F[4]);h(x-1,y-6,2,F[5]);dot(x,y-6,F[6])
end
function smallGrip(x,y)
 h(x-3,y,7,K);h(x-2,y-2,5,K);h(x-2,y-1,5,S[3])
 h(x-1,y-2,3,S[5]);dot(x,y-1,S[4]);dot(x-1,y,S[3]);dot(x+1,y,S[3])
 h(x-2,y+1,5,K);dot(x-3,y,M[5])
end
function side(anim,j,duo)
 local parts={}
 for i=1,#names do parts[i]=canvas()end
 local riding=anim=='Drive'
 local p=j%8
 local bob=riding and ({0,-1,0,0,1,0,-1,0})[p+1] or (j%6==2 and 1 or 0)
 local hz=riding and ({0,0,-1,0,0,1,0,-1})[p+1] or ({0,0,-1,-1,0,0})[j%6+1]
 local x=31;local cx=x+2;local cy=28+bob+hz;local py=36+bob
 layer(parts[1]);undercarriage(bob,riding and p or 0)
 layer(parts[2]);fittings(bob,riding and p or j%2,true);stack(6,39+bob)
 layer(parts[3]);sleeve(cx+2,cy+1,40,29+bob,44,29+bob)
 ln(40,30+bob,45,30+bob,K,3);smallGrip(45,30+bob)
 layer(parts[4]);cape(x-1,py-5,j,false);coat(x,py,cx,cy,false);leg(x,py,false)
 head(parts[5],parts[6],cx+4,19+bob+hz,'side',1,false)
 layer(parts[7]);sleeve(cx-2,cy,36,32+bob,42,32+bob);smallGrip(42,33+bob)
 local tx,tc,top=15,14,25+bob
 local ty=top-10+(riding and (p==1 and -1 or 0) or hz)
 layer(parts[8]);cape(tx-1,py-6,j+3,true);coat(tx,py-1,tc,top,true);leg(tx,py,true)
 head(parts[9],parts[10],tc+1,ty,'side',2,false)
 layer(parts[11]);sleeve(tc-1,top,10,30+bob,5,25+bob)
 layer(parts[12]);miniature(5,24+bob,j)
 layer(parts[13]);vent(6,29+bob,p,riding)
 if riding then
  for k=1,3 do local u=(j*2+3*k)%9;dot(10-u,58+((k+p)%4),k==2 and C[5] or C[4])end
 end
 return parts
end
function merge(t)
 local m=canvas();for _,i in ipairs(order) do put(m,t[i])end
 return m
end

