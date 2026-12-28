-- Aseprite 1.3: --batch --script-param root=<Boarmaug folder> --script-param slam=1 --script Draw.lua
-- Pose data at 20 Hz. Hocks carry the weight during the rise. Keep the world pivot fixed.
return function(bone,pt,leg,flank,mane,head,nap,outline)
 local W,H,base=384,288,96
 local poses={
 -- ticks, hip dx,dy, pitch, nod, jaw, paw curl, sprawl, hackles, ear
  {2,0,0,0,0,0,0,0,0,0},
  {2,-2,4,2,4,1,0,0,1,3},
  {2,-6,9,4,8,2,0,0,2,6},
  {2,-8,12,4,8,3,0,0,3,8},
  {1,-9,8,-1,0,5,1,0,3,4},
  {1,-8,2,-8,-5,7,4,0,2,-3},
  {1,-5,1,-13,-8,10,10,0,1,-9},
  {1,-3,2,-20,-9,14,16,0,1,-12},
  {2,-1,4,-25,-7,18,21,0,2,-10},
  {2,0,6,-28,-4,19,23,0,2,-5},
  {2,0,7,-29,-1,17,24,0,2,2},
  {3,0,7,-29,3,14,23,0,3,5},
  {2,0,6,-28,7,10,20,0,2,7},
  {1,1,4,-25,11,6,13,0,1,8},
  {1,3,5,-18,16,2,5,0,1,9},
  {1,5,12,-7,14,0,0,8,2,6},
  -- The first compressed pose launches the wave, six ticks before the hit.
  {2,7,36,1,2,0,0,32,3,-12,impact=true},
  {1,6,37,1,3,0,0,34,1,-8},
  {1,5,33,0,2,0,0,32,-3,1},
  {2,4,29,-1,0,2,0,30,-4,10},
  {2,4,31,-1,-1,2,0,29,-2,6},
  {2,3,31,-1,0,1,0,28,0,2},
  {2,1,24,0,0,0,0,20,2,-2},
  {2,-1,13,-1,-2,0,0,9,3,-5},
  {2,-1,4,-2,-3,0,0,2,1,-6},
  {2,0,-1,-1,-2,0,0,0,0,-2},
  {2,0,0,0,0,0,0,0,0,0}
 }
 local function pose(p)
  local _,dx,dy,angle,nod,jaw,curl,splay,rise,ear=table.unpack(p)
  local function body()bone(56,100,68+dx,base+100+dy,angle)end
  local function joint(x,y)body();return pt(x,y)end
  local layers={}
  local function part()local m=canvas(W,H);layers[#layers+1]=m;layer(m)end
  local function foot(x,y,hind,far)
   local X,Y=joint(x,y)
   local step=hind and (12+x-X-splay*.78) or (splay*.97+curl*.45)
   local lift=hind and 0 or math.max(0,base+y-Y+curl*.78)
   bone(x,y,X,Y,0)
   -- Account for the translated origin so the hocks stay on the floor.
   leg(x,y,hind,far,step,lift+Y-y-base)
  end
  part()
  local span=83+math.floor(angle*.55)+math.floor(splay*.6)
  disk(111+math.floor(angle*.65),base+161,span,rgb('170f18',104),6)
  disk(116+math.floor(angle*.65),base+161,span-14,rgb('140e16',192),4)
  part();foot(74,105,true,true);foot(157,101,false,true)
  part();foot(46,103,true,false);nap(im,.2)
  part();body();flank(dy,ear);nap(im,.45)
  part();foot(128,106,false,false);nap(im,.2)
  part();body();mane(rise);nap(im,-.45)
  local hx,hy=joint(155,80)
  local sx,sy=joint(116,11-rise)
  part();bone(155,80,hx,hy,angle+nod)
  head(jaw,angle<-19 and 1 or 0,ear,false,0);nap(im,-.7)
  local mx,my=pt(232,107+jaw*.35)
  local all=canvas(W,H)
  for i=2,#layers do put(all,layers[i])end
  local edge=outline(all)
  local ink=canvas(W,H)
  for pixel in edge:pixels()do if pixel()~=0 and all:getPixel(pixel.x,pixel.y)==0 then ink:drawPixel(pixel.x,pixel.y,pixel())end end
  table.insert(layers,2,ink)
  return layers,{p[1],sx,sy,mx,my,p.impact and 1 or 0}
 end
 local spr,ls=start({'Ground shadow','Ink edges','Far legs','Hind leg','Hide and tail','Foreleg','Mane and bronze','Head and ivory'},W,H)
 local ticks,impact,rows=0,0,{}
 for i,p in ipairs(poses)do
  local parts,sockets=pose(p)
  if p.impact then impact=ticks end
  ticks=ticks+p[1]
  append(spr,ls,parts,p[1]/20)
  rows[i]=table.concat(sockets,',')
 end
 tag(spr,'BellySlam',1,#poses);save(spr,'BellySlam')
 local function atlas(name,cols)
  local a=app.open(root..name..'.aseprite')
  local w,h=a.width,a.height
  local m=canvas(cols*w,math.ceil(#a.frames/cols)*h)
  for n=1,#a.frames do
   local cel=frame(a,n);local b=cel:shrinkBounds()
   if b.x<=0 or b.y<=0 or b.x+b.width>=w or b.y+b.height>=h then
    print('CLIP',name,n,b.x,b.y,b.width,b.height)
   end
   put(m,cel,((n-1)%cols)*w,((n-1)//cols)*h)
  end
  write(m,name);return a
 end
 local boss=atlas('BellySlam',6)
 local file=io.open(root..'BellySlam.txt','w')
 file:write(table.concat(rows,';')..'\n');file:close()

 local a=Sprite(384,288,ColorMode.RGB)
 local n=0
 for i,p in ipairs(poses)do
  for j=1,p[1]do
   local m=canvas(384,288);layer(m)
   box(0,0,384,288,rgb('bba881'));box(0,252,384,36,rgb('8c705b'))
   put(m,frame(boss,i),0,0)
   n=n+1;if n>1 then a:newEmptyFrame()end
   a:newCel(a.layers[1],n,m);a.frames[n].duration=.05
  end
 end
 a.frames[n].duration=.48
 a:setPalette(boss.palettes[1]);a:resize(768,576);a:saveAs(root..'BellySlam.gif')
 print('BELLY',#poses,ticks,impact,impact+6)
end
