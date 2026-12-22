-- Different poses for sighting high, straight ahead, chin down and full lean.
-- Keep the prongs, clasp, eyes and jaw registered to the same skull.
function castHead(s,c,x,y,n,mood,who)
 if n==0 then face(s,c,x,y,who or 2,mood);return end
 local f,b=plane(),plane()
 face(f,b,30,0,who or 2,mood)
 local function key(src,dst)
  for pixel in src:pixels(src:shrinkBounds())do
   if pixel()~=0 then
    local u,v=pixel.x-30,pixel.y-16
    local dx=rnd((26-v)*n/14)
    local dy=rnd((u+dx)*n/14)
    dst:drawPixel(x+u+dx,y+v+dy+16,pixel())
   end
  end
 end
 key(f,s);key(b,c)
end
-- Only the frame and fork ride the springs. The tyres stay on the ground.
-- The two riders breathe out of phase. The driver takes the first jolt,
-- the passenger follows, and the final drawing connects to Idle 1.
-- spring, driver X/Y/tilt, rear shoulder X/Y, head X/Y/tilt, elbow X/Y, wrist X/Y
local rest={
 { 0,82,57, 0,41,47,50,6, 0,20,54,18,29},
 { 1,82,57, 0,42,48,51,8, 0,21,55,19,30},
 { 0,81,55, 0,42,47,51,7, 0,21,55,19,31},
 {-1,81,55, 0,41,45,50,5, 0,20,53,19,30},
 { 0,82,57, 0,40,45,49,4, 0,19,52,18,28},
 { 0,83,58, 0,40,46,49,5, 0,19,53,18,28}}
local flinch={
 { 1,79,59, 1,41,48,51,8, 1,20,55,19,30},
 { 3,72,56,-1,37,47,47,7, 0,18,51,21,26},
 { 2,69,53,-2,32,43,40,3,-2,15,46,18,21},
 {-1,75,55,-1,34,43,40,2,-2,16,46,18,22},
 { 0,82,59, 1,39,48,47,6, 0,19,53,18,27},
 rest[1]}
function restPose(anim,j)
 if anim=="Idle" then return rest[j+1] end
 if anim=="Hit" then return flinch[j+1] end
end
function exhaust(j,b)
 -- A puff breaks free at the exhaust rim and thins as it rises.
 local f=({{10,110,2,200},{8,108,3,196},{6,105,4,175},
           {6,101,4,143},{7,96,3,101},{7,92,2,55}})[j+1]
 local x,y,r,a=table.unpack(f)
 local shadow=rgb("493941",a)
 local mid=rgb("927772",a)
 local light=rgb("dfbf91",a)
 if j<2 then h(x,110+b,14-x,mid)end
 disk(x,y,r,shadow,r-1);disk(x,y-1,r-1,mid,r)
 disk(x+r-1,y-r+1,r-1,shadow)
 disk(x+r-1,y-r,r-1,mid)
 h(x-r+1,y-r,r,light);h(x+r-1,y-2*r+1,r,light)
 if j>=2 then h(x+2,y+4,2,mid);dot(x-2,y+3,light)end
end
function hurtFlash(j,b)
 -- Two bright contact drawings, then broken flecks of falling metal.
 local x,y=139,75+b
 if j<2 then
  local a=j==0 and 1 or .74
  local shape={-22,-15,-7,-9,-6,-23,0,-7,14,-21,7,-4,30,-6,10,1,
   19,12,4,6,6,19,-3,6,-19,15,-8,2,-28,0,-6,-3}
  for _,f in ipairs{{1,F[4]},{.76,F[6]},{.46,F[7]}}do
   local ps={}
   for k=1,#shape,2 do
    ps[k]=x+rnd(shape[k]*a*f[1]);ps[k+1]=y+rnd(shape[k+1]*a*f[1])
   end
   poly(f[2],ps)
  end
  disk(x,y,4,rgb("ffffff"))
 end
 if j>=1 and j<=4 then
  for i,d in ipairs{{-5,-3},{-2,-6},{3,-7},{8,-4},{9,1},{6,5},{1,6},{-4,4},{-7,1}}do
   local u=x+d[1]*(j+1);local v=y+d[2]*(j+1)+j*j-4
   local len=(5-j)*.43
   ln(u,v,rnd(u+d[1]*len),rnd(v+(d[2]+2*j-3)*len),j<3 and F[5] or F[4],j==1 and 2 or 1)
   dot(u,v,F[7])
  end
 end
end

