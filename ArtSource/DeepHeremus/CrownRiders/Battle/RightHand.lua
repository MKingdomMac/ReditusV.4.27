-- One foreground right arm through the release. The palm opens without flipping.
local skin={k=K,d=S[2],s=S[3],t=S[4],b=S[5],l=S[6],h=S[7]}
local hands={
 -- The fingers on screen left separate while the thumb remains on the right.
 {-7,-9,{
  '..kk..kk.......',
  '.klklklk.kk....',
  '.klklklkklk....',
  '.kblbblbltk....',
  'kbbbtblbtskkk..',
  'ktblblbbtskhlk.',
  '.ksblbbbtklbk..',
  '..ktbllbblbsk..',
  '..ktbllbbtsk...',
  '...ktbbttsk....',
  '...kstttsk.....',
  '...ktbbtk......',
  '...kttbsk......',
  '...ksssk.......'}},
 {-6,-9,{
  '.....kk...kk....',
  '....klk..klk....',
  '..kkklkkklbk.kk.',
  '..klkbllblbkkhk.',
  '..ktblbbblblbk..',
  '...kblbbtbbtk...',
  '...ktblblbtsk...',
  '..kstblbbttbkkk.',
  '..ktbblblbblhlk.',
  '.ktbbbtbbbtkkk..',
  '.ktbbtttssk.....',
  'kstttsskkk......',
  'ksstskk.........',
  '.kkk............'}},
 {-5,-7,{
  '.........kkkk....',
  '......kkklhhk....',
  '....kkblbbkkkkkk.',
  '...kblbtlblblhlk.',
  '..kblbbblbbkkkk..',
  '..ktblbbtbbblblk.',
  '.kstbbllbbtkkkk..',
  'ktstbblbbttbbbk..',
  'ktbbbtbbttskkk...',
  'ksbbtttttbbsk....',
  'ktttsskksblbk....',
  '.kskk...kksbk....',
  '..k.......kk.....'}},
 {-5,-5,{
  '.......kkkkkkk...',
  '....kkktblllhk...',
  '...kblblbttkkkkk.',
  '..ktbblbbblblhlk.',
  '.ktblbbbtbbkkkk..',
  'kstbblbbttblblkk.',
  'ktbbtbbbbttkkk...',
  'ksbbtttbbssbbbk..',
  'kttsksstbskkkk...',
  '.kkk..kbbsk......',
  '.......ksbk......',
  '........kk.......'}}
}
function openRightHand(x,y,pose)
 local h=hands[math.min(pose,#hands)]
 stamp(x+h[1],y+h[2],h[3],skin)
end
-- The far sleeve ends underneath the hand, which follows the driver's shoulder.
function steadyArm(x,y,elbowX,elbowY,hx,hy)
 local outline={x,y,elbowX,elbowY,hx,hy}
 line(K,outline,12);line(R[2],outline,9)
 line(R[3],shift(outline,0,-2),6)
 ln(elbowX-3,elbowY-1,hx-4,hy-1,R[4],3)
 ln(hx-10,hy,hx-4,hy+7,K,3)
 ln(hx-10,hy,hx-4,hy+7,B[4])
 ln(hx-9,hy+1,hx-7,hy+3,B[6])
 ln(hx-4,hy+2,hx,hy,S[3],4)
end

-- Low bars. The cuffs approach from above the grip and each wrist leads into a row of knuckles.
function ridingSleeve(x,y,ex,ey,gx,gy,near,p)
 local wx,wy=gx-6,gy-5
 local cuffX,cuffY=gx-11,gy-5
 line(K,{x,y,ex,ey},15);disk(x,y,8,K);disk(ex,ey,8,K)
 line(R[2],{x,y,ex,ey},13)
 ln(x-2,y-2,ex-2,ey-2,near and R[4] or R[3],8)
 arc(x,y,7,3.9,5.6,R[5])

 local tip=near and 16+rnd(si(p*pi/4)) or 9
 local function sleeve(c,l)poly(c,cut(l,cuffX,cuffY))end
 sleeve(K,{-14,1,-8,-6,0,-7,4,-4,3,5,0,tip,-3,tip-4,-7,13,-15,9,-17,4})
 sleeve(R[2],{-13,1,-8,-5,0,-6,3,-4,2,5,0,tip-3,-3,tip-6,-7,11,-14,8,-16,4})
 sleeve(near and R[4] or R[3],{-14,2,-8,-5,-1,-6,1,-3,-2,4,-5,3,-9,6,-14,6})
 line(R[5],cut({-14,3,-9,-3,-4,-5,0,-5},cuffX,cuffY))
 line(R[2],cut({-13,6,-8,1,-3,0},cuffX,cuffY))
 line(R[1],cut({-9,9,-4,4,-4,10},cuffX,cuffY))
 ln(cuffX,wy,wx+4,wy,K,9)
 ln(cuffX,wy,wx+4,wy,S[3],7)
 ln(cuffX,wy-1,wx+3,wy-1,S[5],4)
 ln(cuffX+1,wy-3,wx+3,wy-3,S[6])
 line(K,cut({1,-5,-1,-2,-1,4,0,tip-3},cuffX,cuffY),3)
 line(B[4],cut({1,-5,-1,-2,-1,4,0,tip-3},cuffX,cuffY))
 line(B[6],cut({1,-5,-1,-2,-1,2},cuffX,cuffY))
end

local topGrip={
 '....kkkkkkkk....',
 '..kkblhblhblk...',
 '.kblbbblblbblk..',
 'kblblbbbbbblbbk.',
 'klbbbttbttbtbtk.',
 'tbtbdsbttbtbbsk.',
 'sttskbltdbltdbk.',
 'ksdsklbtdbbstsk.',
 '.kkkktbtsbtsdkk.',
 '....kdsskdskk...',
 '.....kkkkkk.....'}
function barHand(x,y,dir,far)
 local d=dir or 1
 local pal={k=K,d=S[2],s=S[3],t=S[4],b=S[5],l=S[6],h=S[7]}
 if far then pal.h=S[6];pal.l=S[5];pal.b=S[4]end
 -- Exposed rubber and a small end cap under the heel of the hand.
 ln(x-8*d,y,x+8*d,y,K,5)
 ln(x-8*d,y,x+8*d,y,M[3],3)
 h(x-8,y-1,17,M[5]);h(x-8,y+1,16,M[2])
 disk(x-7*d,y,3,K);disk(x-7*d,y,2,M[4]);h(x-7*d-1,y-1,3,M[6]);dot(x-7*d,y,M[2])
 for j,line in ipairs(topGrip)do for i=1,#line do
  local color=pal[line:sub(i,i)]
  if color then dot(x+(i-9)*d,y+j-9,color)end
 end end
end

