-- Perspective headlight. The lens sits inside a rolled brass lip, bolted to two fork tabs.
function headlamp(x,y,hot)
 local function L(p,c,w)line(c,cut(p,x,y),w)end
 local function P(p,c)poly(c,cut(p,x,y))end
 L({-23,7,-16,14,-7,15,-5,9},K,5)
 L({-23,7,-16,14,-7,15,-5,9},M[4],3)
 L({-22,6,-16,13,-7,14,-5,8},M[6])
 L({-24,4,-17,8,-10,7},K,4)
 L({-24,4,-17,8,-10,7},M[5],2)
 L({-19,6,-22,12,-19,17,-15,18,-13,16,-10,11},K,2)
 L({-20,7,-22,12,-19,17,-15,18},B[3])
 P({-20,4,-19,-5,-12,-11,-2,-13,4,-12,6,-6,6,8,0,13,-12,11},K)
 P({-18,4,-17,-4,-12,-9,-4,-11,1,-10,-2,9,-12,9},M[2])
 P({-17,2,-16,-5,-11,-9,-4,-10,-3,1,-7,5},M[4])
 L({-16,-4,-11,-8,-4,-9},M[6])
 L({-14,-5,-9,-7,-5,-7},M[5]);h(x-11,y-7,5,M[7])
 L({-14,-3,-8,-5},M[2]);L({-15,0,-7,-2},M[2])
 L({-13,2,-7,1},M[3]);L({-14,6,-8,8,-4,8},M[4])
 bolt(x-14,y+6,true);bolt(x-18,y+11)
 disk(x,y,10,K,13);disk(x,y,9,B[2],12)
 disk(x,y-1,9,B[4],10);disk(x+1,y,8,B[5],11)
 L({-8,-4,-5,-9,0,-11,3,-11,6,-8},B[7])
 L({-6,6,-3,10,2,11,6,8},B[3])
 disk(x+2,y,8,K,11);disk(x+3,y,7,M[3],10)
 disk(x+3,y,6,hot and B[4] or M[4],9)
 disk(x+4,y-1,6,hot and F[5] or M[5],8)
 disk(x+4,y,5,hot and F[6] or M[6],7)
 disk(x+5,y,4,hot and F[7] or M[7],5)
 L({-1,2,0,5,2,6,6,6,8,4},hot and B[7] or M[5])
 L({0,-4,2,-6,5,-6},rgb('ffffef'))
 h(x+1,y-4,2,rgb('fffff6'));dot(x,y-3,M[8])
 if hot then
  h(x+2,y+7,4,F[5]);dot(x+9,y,F[6])
  dot(x+11,y-1,rgb('ffe29d',118))
  for i=1,6 do v(x+10+i,y-i//2,2+i//2,rgb('ffdd77',math.max(5,65-i*9)))end
 end
 stud(x-7,y+1,true);stud(x-4,y+8);stud(x+4,y-10)
 -- Short projecting peak, with an irregular highlight along its edge.
 L({-14,-8,-8,-12,-2,-13,5,-12,9,-9},K,3)
 L({-13,-8,-8,-11,-2,-12,5,-11,8,-9},T[4])
 L({-10,-10,-4,-12,0,-12},T[7]);h(x-6,y-11,4,T[5])
end
