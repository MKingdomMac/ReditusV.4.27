-- The 10 fps reference goes from low to extended, folds at the elbow,
-- turns through a very short pass, then reaches forward and down.
-- Neck, head, right shoulder, elbow, hand, glass cant, driver crouch.
throwKeys={
 {41,48,50, 7,38,48,21,60,14,40,-3, 0},
 {37,47,46, 6,35,47,14,46,-7,43,-5, 1},
 {36,46,44, 6,34,46,14,46,21,21,-4, 3},
 {42,47,51, 7,39,44,21,20,43,-5, 4, 6},
 {48,46,55, 4,54,52,75,41,85,17, 0,12},
 {49,48,56, 6,48,51,64,54,80,47, 0,12}}
function turnedBack(x,y,hip)
 -- As the shoulder comes round, a side seam replaces the front fastening.
 poly(K,{x-14,y+1,x-9,y-6,x+6,y-2,x+13,y+7,54,hip-6,30,hip-7})
 poly(R[2],{x-13,y+1,x-8,y-5,x+5,y-1,x+11,y+7,53,hip-7,32,hip-8})
 poly(R[4],{x-12,y+1,x-8,y-3,x+2,y+1,x-5,y+14,34,hip-9})
 line(R[5],{x-10,y+2,x-7,y+4,35,hip-10})
 line(R[3],{x+3,y+6,x+4,y+12,43,hip-8},3)
 line(K,{x-13,y+3,x-9,y+11,51,hip-7},5)
 line(C[3],{x-13,y+3,x-9,y+11,51,hip-7},3)
 line(C[5],{x-12,y+3,x-8,y+11,52,hip-7})
 stud(x-10,y+9,true);bolt(48,hip-10,true)
 line(B[4],{x+9,y+5,x+8,y+14,53,hip-7});ln(x+9,y+6,x+8,y+11,B[6])
end
function throwFace(s,c,x,y,j,mood)
 face(s,c,x,y,2,mood)
 if j<4 then return end
 -- A drawn side view. The eye, brow and nose turn as a group under the band.
 for p in s:pixels(s:shrinkBounds())do if p.y>=y+36 then p(0)end end
 layer(s)
 local t={k=K,d=S[2],s=S[3],m=S[4],b=S[5],l=S[6],h=S[7],
  r=rgb('895b43'),a=rgb('9c6e5a'),n=rgb('604f39'),g=rgb('53412c'),o=rgb('351e13')}
 stamp(x-13,y+20,{
  '..kmmmmmmmmmmddsssssnnnnkk....',
  '..kmmmmmmllllrlmmmaaaaaaak....',
  '..kmmmmmllllllrmmmmaaassak....',
  '..ksmmmlrllllllmmmsrsssdkk....',
  '...kmmblsddddrllrddkkkooakk...',
  '...kmmrslhlllsrlooghhhhhggk...',
  '...kmmslsrssblsllsgghhhhak....',
  '...kmmslrmslrlslllaoddddalk...',
  '...ksmrslslsrlslllrssmlaak...',
  '....ksmrsllbrrlllllrmlalaak...',
  '....kssmsrssrrllblllblaallk...',
  '....kkssrbrrrlrllblllasddkk...',
  '.....kssrlrrrlllblllaaarsk....',
  '.....kkssrrrlllrlblaalaark....',
  '......kkssrrlsllbllodddddk....',
  '.......kssrrrsrlblllhhhhsk....',
  '........kssrrrlsllrsaaaak.....',
  '.........ksssrrllsaaraark.....',
  '..........kksssrslrlssssk.....',
  '............kksssssssssk......',
  '..............kkkkkkkkk.......'},t)
 -- Carry the brass centre towards the leading edge of the headpiece.
 layer(c)
 h(x+4,y+17,5,M[3]);h(x+4,y+18,5,M[4]);h(x+4,y+19,5,K)
 disk(x+9,y+17,3,K);disk(x+9,y+17,2,O[4]);h(x+8,y+16,2,B[6]);dot(x+10,y+17,B[4])
end
function throwArm(parts,key,j)
 -- Centre the regular 192 x 160 drawing on the larger throw canvas.
 for n=1,#parts do
  local m=canvas(256,192);put(m,parts[n],32,16);parts[n]=m
 end
 local sx,sy,ex,ey,fx,fy,tilt=table.unpack(key,5,11)
 sx,sy,ex,ey,fx,fy=sx+32,sy+16,ex+32,ey+16,fx+32,fy+16
 layer(parts[8])
 tossArm(sx,sy,ex,ey,fx,fy,j,j<4)
 if j<4 then
  layer(parts[17]);carry(fx,fy,j,tilt,ex,ey)
 else
  openRightHand(fx,fy,j==4 and 2 or 4)
 end
 if j==4 then
  -- A single broken streak on the fast pose, separate from the projectile.
  layer(parts[18])
  line(F[4],{49,26,62,18,75,15,92,15,110,18,118,22})
  line(F[6],{63,18,76,16,91,16,109,19},2)
  line(F[5],{79,17,86,17,102,19})
  h(52,21,4,F[5]);h(59,24,3,F[4]);h(73,12,5,F[4]);dot(46,30,F[6])
 end
end
