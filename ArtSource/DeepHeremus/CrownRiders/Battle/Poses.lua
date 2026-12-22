dofile(app.params.root.."/Battle/Tailor.lua")
dofile(app.params.root.."/Battle/RightHand.lua")
castLayers={'Steam and grit','Tyres and spokes','Chassis and drive','Boiler and pack',
'Passenger | coat','Passenger | knee and hem','Passenger | face','Passenger | right arm','Passenger | crown',
'Driver | far arm','Driver | robe','Fuel tank and fork','Driver | knee and hem','Driver | near sleeve',
'Driver | face','Driver | crown','Bottle and fire','Wheel strike'}
function blankParts()
 local t={};for i=1,#castLayers do t[i]=plane()end;return t
end
function flatten(ps)
 local m=canvas(ps[1].width,ps[1].height);for _,s in ipairs(ps)do put(m,s)end;return m
end
dofile(app.params.root.."/Battle/Acting.lua")
dofile(app.params.root.."/Battle/Throw.lua")

function battlePose(anim,j,opts)
 local a=blankParts()
 local hit=anim=="Hit";local down=anim=="Down";local cast=anim=="Throw"
 local moving=anim=="Drive" or cast or anim=="Sweep"
 local still=restPose(anim,j)
 local p=(still and ({0,1,2,4,5,7})[j+1] or j%8)
 if hit and j==5 then p=0 end
 local idle=({0,0,-1,-1,0,1})[j%6+1]
 local b=moving and ({0,-1,0,1,0,-1,-2,0})[p+1] or 0
 if still then b=still[1] end
 local jerk=hit and 82-still[2] or 0
 local fall=down and math.min(5,j) or 0
 local kick=opts and opts.brace or 0

 local pose=cast and throwKeys[j+1]
 local mood=hit and j<4 and "wince" or (down and j>=2 and "down" or (kick>2 or cast and j>=3) and "strain" or "")
 local step=opts and opts.phase or (moving and p or 0)
 layer(a[1]);if anim=="Idle" or hit and j==5 then exhaust(hit and 0 or j,b)end
 if moving then h(5+p,130+p%4,3,C[6]);h(10-p,128,2,C[5])end
 layer(a[2]);rolling(step)
 layer(a[3]);engine(b,step);brassware(a[3],b,p)
 layer(a[4]);pannier(b,true)
 local sx=41-jerk+fall+kick
 local sy=47+b+(moving and (p==1 and -1 or 0) or idle)+fall*2+kick
 local px=sx+9+fall
 local py=sy-41+fall
 if pose then sx,sy,px,py=table.unpack(pose,1,4)end
 if still then sx,sy,px,py=table.unpack(still,5,8)end
 local x=82-jerk+kick+fall*2
 local y=57+b+(moving and ((p==4 or p==5)and 1 or 0) or idle)+fall*2+kick
 if still then x,y=still[2],still[3]end
 local duck=cast and pose[12] or 0
 y=y+duck;x=x+duck
 local braceX,braceY=x-8,y-4
 layer(a[5])
 steadyArm(sx+7,sy+1,62+duck-jerk,61+b+duck+fall,braceX,braceY)
 habit(45,81+b,sx,sy,p+2,true);panel(a[5],sx+4,sy+14)
 if pose and j>=4 then turnedBack(sx,sy,81+b)end
 -- No loose straps cross the bottle arm.
 layer(a[6]);knee(45,81+b,true,p);tatters(a[6],45,81+b,true,p)
 if cast then
  throwFace(a[7],a[9],px,py,j,mood)
 else
  local ex,ey,fx,fy=20+kick,54+b+kick,18+kick,29+b+idle+kick
  if still then ex,ey,fx,fy=table.unpack(still,10,13)end
  if down then fx=fx-fall//2;fy=fy+fall*6;ex=ex-fall;ey=ey+fall*2 end
  fx=math.max(18,fx)
  castHead(a[7],a[9],px,py,still and still[9] or 0,mood)
  layer(a[8]);tossArm(sx-2,sy,ex,ey,fx,fy,p,true)
  layer(a[17]);carry(fx,fy,p,-3,ex,ey)
  for pix in a[7]:pixels(a[7]:shrinkBounds())do
   if pix()~=0 then a[8]:drawPixel(pix.x,pix.y,0)end
  end
 end
 layer(a[10]);ridingSleeve(x+12,y-2,106-jerk//2,51+b,122,52+b,false,p)
 layer(a[11]);habit(79,82+b,x,y,p,false);streamers(a[11],x-7,y+4,p,false)
 layer(a[12]);front(b,fall<3);barHand(122,52+b,1,true)
 layer(a[13]);knee(79,82+b,false,p);tatters(a[13],79,82+b,false,p)
 layer(a[14]);ridingSleeve(x-1,y+1,94-jerk//2+duck//2,66+b+kick//2,115,67+b,true,p+1)
 sleeveWork(a[14],x-1,y+1,p,false)
 streamers(a[14],95,71+b+kick//2,p,true);barHand(115,67+b,1,false)
 layer(anim=='Sweep' and a[14] or a[19]);grip(braceX,braceY)
 h(x-10,y-6,4,S[6]);dot(x-7,y-7,S[7])
 castHead(a[15],a[16],x+13+fall,y-41+fall,still and still[4] or 0,mood,1)
 if cast then throwArm(a,pose,j)end
 if hit then layer(a[18]);hurtFlash(j,b)end
 return a
end
