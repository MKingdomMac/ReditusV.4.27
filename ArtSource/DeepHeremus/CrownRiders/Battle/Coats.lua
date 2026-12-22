dofile(app.params.root.."/Battle/Machine.lua")
function pannier(y,duo)
 local x=duo and 21 or 30
 -- Keep all luggage below the elbow and leave a gap to the rider.
 route(cut({x+9,81,x+9,74,x+6,71,x-1,71},0,y),4)
 box(x-8,y+69,9,17,K);box(x-7,y+70,7,12,M[3])
 h(x-7,y+70,7,M[5]);h(x-7,y+71,7,M[1]);h(x-6,y+73,5,B[4])
 v(x-6,74+y,4,M[6]);h(x-6,y+77,6,M[2])
 -- A box stitched up with a leather closure.
 poly(K,cut({-7,78,14,80,16,94,11,99,-8,97,-10,84},x,y))
 poly(C[3],cut({-6,80,13,81,14,94,11,98,-7,95,-8,85},x,y))
 poly(C[4],cut({-6,80,13,81,12,87,9,89,-7,87},x,y))
 line(C[5],cut({-6,80,11,81,12,83},x,y))
 ln(x-7,87+y,x+11,89+y,C[1]);h(x-6,95+y,6,C[2])
 for _,k in ipairs{-3,7}do v(x+k-1,81+y,14,C[1]);v(x+k,81+y,15,C[5]);v(x+k+1,81+y,15,C[2])
  box(x+k-2,y+87,5,5,K);box(x+k-1,y+88,3,3,B[4]);h(x+k-1,y+88,3,B[6]);dot(x+k,89+y,C[1])
 end
end
function banner(x,y,p,span,low)
 -- Tattered hems on a staggered flutter cycle. Alternate folds trail the shoulder.
 local j=rnd(si(p*pi/4)*3)
 local k=rnd(si((p+2)*pi/4)*3)
 local a=x-span
 poly(K,{x,y-8,x+11,y+2,x+4,y+21,a+9,y+22+k,a+15,y+14+k,a+6,y+18-k,a+9,y+13-j,a,y+15-j,a+6,y+4-j,x-8,y-2})
 poly(R[2],{x,y-6,x+8,y+1,x+4,y+19,a+12,y+20+k,a+19,y+11+k,a+9,y+16-k,a+12,y+11-j,a+3,y+13-j,a+8,y+5-j,x-8,y})
 poly(R[4],{x,y-5,x+1,y+3,a+12,y+8-j,a+4,y+12-j,a+8,y+6-j,x-7,y})
 line(R[6],{x-1,y-4,x-6,y,a+9,y+6-j,a+6,y+10-j})
 line(B[4],{x,y-6,x-7,y-1,a+7,y+5-j,a+3,y+12-j})
 line(C[3],{x,y+8,a+15,y+11+k,a+12,y+18+k})
 line(R[3],{x,y+3,a+16,y+7+k,a+11,y+12+k},2)
 line(C[5],{x+4,y+16,a+17,y+16+k,a+14,y+20+k})
 for i=0,4 do local u=a+10+3*i;dot(u,y+10+(i%3),R[1]);dot(u+1,y+14,C[2])end
end
function habit(x,y,sx,sy,p,pass)
 banner(x-5,y-10,p,pass and 22 or 26)
 -- Draped torso, shadowed stomach and separate rolled cowl.
 poly(K,{x-16,y+3,x-16,y-13,sx-15,sy+3,sx-13,sy-6,sx+1,sy-12,sx+19,sy-4,sx+19,sy+6,x+11,y+6})
 poly(R[2],{x-14,y+1,x-14,y-13,sx-14,sy+4,sx-11,sy-5,sx,sy-10,sx+17,sy-4,sx+17,sy+6,x+9,y+3})
 poly(R[4],{x-13,y-1,sx-12,sy,sx-3,sy-7,sx+5,sy+2,x-4,y-7})
 line(R[5],{x-13,y-7,sx-11,sy+1,sx-4,sy-6},2)
 line(R[3],{sx-10,sy+7,sx-12,sy+13,x-9,y-7},2)
 ln(sx-8,sy+10,x-6,y-6,R[1]);ln(sx+12,sy+4,x+5,y-4,R[1],3)
 ln(sx+11,sy+2,x+5,y-3,B[4]);ln(sx+12,sy+2,x+6,y-2,B[3])
 -- Straps cross behind a small riveted brass ring.
 line(K,{sx-11,sy-1,x-3,y-9,x+8,y-7},6)
 line(C[3],{sx-11,sy-1,x-3,y-9,x+8,y-7},4)
 line(C[5],{sx-10,sy-2,x-2,y-10,x+8,y-8})
 for k=1,3 do stud(sx-10+k,sy-1+k*3,true)end
 line(K,{x-15,y-6,x-3,y-7,x+10,y-4},6)
 line(C[3],{x-14,y-6,x-3,y-7,x+10,y-4},4)
 ln(x-14,y-7,x-4,y-8,C[5]);bolt(x-6,y-6,true)
 local u,v=sx+4,sy-5
 poly(K,cut({-17,-4,-11,-9,4,-12,17,-7,19,0,12,12,2,10,-9,3},u,v))
 poly(R[3],cut({-15,-4,-11,-7,3,-10,16,-6,17,0,12,10,3,8,-9,1},u,v))
 poly(R[5],cut({-14,-4,-10,-7,4,-9,11,-1,8,6,0,4},u,v))
 line(B[4],cut({-15,-4,-9,1,3,8,11,10,17,1},u,v),2)
 line(B[6],cut({-14,-4,-9,0,4,7,10,9},u,v))
 line(K,cut({-10,-6,-3,0,10,6,16,-2},u,v),3)
 line(O[3],cut({-10,-5,-3,0,10,6,16,-2},u,v))
end
function knee(x,y,pass,p)
 local u=x+(pass and 19 or 24)
 local v=y+(pass and 9 or 7)
 local fx=x+(pass and 11 or 16)
 local fy=y+(pass and 37 or 43)
 -- Narrow, exposed foot on the peg, with the same toes as the source.
 route({fx-5,fy+4,fx+10,fy+4},3)
 foot(fx,fy)
 line(K,{x+2,y+4,u,v,fx,fy-9},17)
 line(M[2],{x+1,y+4,u,v,fx,fy-10},14)
 ln(u-2,v,fx-2,fy-10,M[3],7)
 ln(u-3,v+1,fx-3,fy-10,M[4])
 for i=0,2 do
  local z=fy-11-i*3;local r=fx+rnd(i*1.3)
  ln(r-6,z,r+6,z+2,K,3);ln(r-6,z-1,r+6,z+1,C[4]);h(r-4,z,5,C[5])
 end
 -- Split hem, old patches and a gold edging worn through at the knee.
 local k=rnd(si(p*pi/4)*2)
 poly(K,cut({-11,-7,5,-5,u-x+4,v-y-9,u-x+10,v-y-4,u-x+9,v-y+5,u-x+2,v-y+11,12,14,8,23,5,17,2,24,-3,16,-12,21+k,-9,14,-20,17+k,-12,6,-14,2},x,y))
 poly(R[2],cut({-10,-6,5,-3,u-x+4,v-y-7,u-x+8,v-y-4,u-x+7,v-y+4,u-x+2,v-y+9,11,12,8,19,5,13,2,20,-3,14,-10,19+k,-7,12,-17,15+k,-10,5},x,y))
 poly(R[4],cut({-10,6,-4,-4,11,-3,u-x+3,v-y-7,u-x+7,v-y-4,u-x+4,v-y,7,4,-3,11,-13,14+k},x,y))
 line(R[6],{x-8,y+5,x-2,y-2,x+13,y-2,u+3,v-6,u+5,v-4})
 line(R[3],{x-5,y+9,x+6,y+4,u,v+1},2)
 line(B[4],{x+7,y+18,x+10,y+9,u+2,v+7,u+7,v+2},2)
 line(B[6],{x+10,y+9,u+2,v+6,u+6,v+2})
 poly(C[2],{x-10,y+10,x-3,y+7,x-5,y+14,x-9,y+17+k})
 ln(x-6,y+9,x-8,y+14,C[4]);ln(x+3,y+9,x+2,y+15,R[1])
 h(x+7,y,6,R[3]);h(x+3,y+1,6,R[2])
 disk(u+2,v,5,K,6);disk(u+2,v-1,4,M[3],5)
 arc(u+2,v-1,4,3.35,5.8,M[6]);stud(u,v-2,true);stud(u+4,v+1,true)
end


