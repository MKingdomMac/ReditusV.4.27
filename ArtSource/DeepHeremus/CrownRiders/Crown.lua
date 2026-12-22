-- Crown-only correction. Each original cell stays registered to the same baseline.
dofile(app.params.root.."/Pixel.lua")
local src=app.open(root.."Original/SlaveCrown.png")
local raw=frame(src,1)
src:close()
local a,l=start{'Rediit | original pixels','Iron band and gold relay','Verdigris tips'}
local sheet=canvas(216,288)
local strips=canvas(192,256)
local anchor={38,38,38,41,37,38,40,40,34,38,38,38}
local border={18,18,18,20,17,20,20,17,20,18,18,18}
local names={'Front','Left','Right','Back'}
local glow={a=G[1],b=G[3],c=G[4],d=G[5],e=G[6],g=B[5],k=K}
local relay={k=K,g=B[3],G=B[5],s=B[6],w=B[7],t=M[3],c=M[4],d=M[5],v=M[6],b=B[2],a=M[2],y=B[4]}
local function crest(m,g,x,y,side,back)
 layer(m)
 -- Dark mount sitting just inside the silhouette of the head.
 box(x-13,y-4,26,4,K);box(x-10,y-6,20,2,K);box(x-7,y-7,14,2,K)
 box(x-9,y-5,18,3,back and M[3] or S[2])
 box(x-6,y-6,12,2,back and M[4] or S[3])
 if not back then h(x-5,y-6,5,S[4]);h(x-9,y-5,7,S[3]);h(x+3,y-5,4,S[3])end
 local off=side and -7 or 0
 local function fin(px,py,w,reverse)
  local d=reverse and -1 or 1
  local yd=math.max(0,py)
  local height=y-yd-3
  for j=0,height-1 do
   local sx=px+d*math.floor(j*.39)
   layer(m);h(sx-2,yd+j,5,K)
   if j>0 then
    h(sx-1,yd+j,3,B[2]);dot(sx-1,yd+j,B[4])
    if j<=height-2 or j<3 then
    layer(g);h(sx-1,yd+j,3,G[2]);dot(sx-1,yd+j,G[4]);dot(sx,yd+j,j==1 and G[6] or G[5])end
   end
  end
 end
 fin(x-14,y-8,3,false);fin(x+13,y-8,3,true)
 if not back then fin(x+off-1,y-11,4,false)else fin(x-1,y-10,3,false)end
 layer(m)
 -- The brow band has a black lower rim and a small inset highlight on the top.
 box(x-16,y-5,32,5,K);box(x-15,y-4,30,3,M[2])
 h(x-14,y-4,27,M[4]);h(x-13,y-4,7,M[5]);h(x+4,y-4,5,M[5])
 h(x-12,y-3,8,M[3]);h(x-11,y-4,3,M[6]);h(x+8,y-3,4,M[3])
 for _,dx in ipairs({-14,12})do
 box(x+dx,y-4,2,3,B[2]);h(x+dx,y-4,2,B[5]);dot(x+dx,y-3,B[4])end
 if back then
 stamp(x-5,y-6,{'..kk..kk..','kkddkkddkk','kcttggttck','kattyyttak','kkttkkttkk','..kk..kk..'},relay)
 layer(g);h(x-1,y-4,2,G[5])
 else
 stamp(x+off-4,y-7,{'...kkk...','.kkcvckk.','kktGsGttk','ktyswGgtk','katGGygak','.kkbgakk.','...kkk...'},relay)
 end
end
local total=0
for i=0,11 do
 local x0,y0=i%3*72,i//3*72
 local old=Image(raw,Rectangle(x0,y0,72,72))
 local body,band,light=canvas(),canvas(),canvas()
 local y=border[i+1]
 for j=y,71 do for x=0,71 do
  local c=old:getPixel(x,j)
  if pc.rgbaA(c)>0 then assert(x>=4 and x<68);body:drawPixel(x-4,j-8,c)end
 end end
 -- Preserve the dark outside contour in the two profile poses.
 if i>=3 and i<9 then
  for j=y-3,y-1 do for x=4,67 do
   local c=old:getPixel(x,j)
   if c==rgb("181818") then body:drawPixel(x-4,j-8,c)end
  end end
 end
 local side=i>=3 and i<9
 local cx=anchor[i+1]-4
 if i>=6 and i<9 then
  crest(band,light,64-cx,y-8,side,false)
  band:flip(FlipType.HORIZONTAL);light:flip(FlipType.HORIZONTAL)
 else crest(band,light,cx,y-8,side,i>=9) end
 local n=append(a,l,{body,band,light},2/15)
 assert(n==i+1)
 local fr=frame(a,n)
 put(sheet,fr,x0+4,y0+8);put(strips,fr,i%3*64,i//3*64)
 for yy=y,71 do for xx=0,71 do
  local oldp,newp=old:getPixel(xx,yy),sheet:getPixel(xx+x0,yy+y0)
  assert(oldp==newp or (pc.rgbaA(oldp)==0 and pc.rgbaA(newp)==0),string.format("%d %d %d",i,xx,yy))
  total=total+1
 end end
 if i%3==2 then tag(a,names[i//3+1],i-1,i+1)end
end
print("Verified outside crown",total)
write(sheet,"Sheets/SlaveCrown")
write(strips,"Sheets/SlaveCrown64")
save(a,"SlaveCrown")
write(scale(strips,3),"Previews/Walkers")

