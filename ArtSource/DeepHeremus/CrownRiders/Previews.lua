-- Preview stage and sprites are all composed inside Aseprite.
dofile(app.params.root.."/Stage.lua")
local cache,clips={},{}
for row in io.lines(root.."Frames.txt")do
 local a,b,t,w,h,n=row:match('([^|]+)|([^|]+)|([^|]+)|(%d+)|(%d+)|(%d+)')
 local key=a.."_"..b
 local seq={width=tonumber(w),height=tonumber(h),cols=tonumber(n)}
 local i=0
 for n in t:gmatch('%d+')do
  for j=1,tonumber(n)do seq[#seq+1]=i end
  i=i+1
 end
 clips[key]=seq
end
local function drawing(key,k)
 if not cache[key] then cache[key]=Image{fromFile=root.."Sheets/"..key..".png"}end
 local m=clips[key]
 return Image(cache[key],Rectangle(k%m.cols*m.width,(k//m.cols)*m.height,m.width,m.height))
end
local function sequence(key,t,hold)
 local clip=clips[key]
 return drawing(key,clip[hold and math.min(t+1,#clip) or t%#clip+1])
end
local function animate(key,fn,length,dur,zoom)
 local a,l
 for k=0,length-1 do
  local m=scale(fn(k),zoom)
  if not a then a,l=start({key},m.width,m.height)end
  append(a,l,{m},dur)
 end
 a:saveAs(root.."Previews/"..key..".gif");a:close()
 print(key,length)
end
local function ground(m,x,y,t,r)
 layer(m)
 disk(x,y,r,rgb('863e42'),6);disk(x,y,r-7,rgb('593444'),3)
 for i=0,22 do
  local distance=(5*t+13*i)%64
  local u=x-r+14-distance
  local v=y-2-rnd(distance*distance*(.002+i%5*.001))
  if i%3==0 then
   disk(u,v,1+distance//6,rgb('d07752'),1+distance//8)
   h(u-2,v-1-distance//8,3+distance//9,rgb('f1a260'))
  else h(u,v-4-i%7,1+i%5,rgb('ffbe6f'))end
 end
end
local function background(t,width)
 width=width or 416
 local c=canvas(width,244);layer(c)
 box(0,0,width,44,rgb('3a3050'));box(0,19,width,25,rgb('463755'))
 for i=0,38 do dot(47*i%416,(67*i+11)%42,rgb(i%4==1 and 'db8164' or '90556b'))end
 put(c,scale(waste(t,width//2),2),0,44);return c
end
local function cast(t)
 local c=background(math.min(t,16)*.68,464)
 local x,y=31+math.min(t,16),47
 local f=t-8
 local key="ScrapCrew_Throw"
 local dt=f-8
 ground(c,x+95,y+152,t,85)
 local body=f<0 and sequence("ScrapCrew_Drive",t) or sequence(key,f,true)
 if f<0 then put(c,body,x,y)else put(c,body,x-32,y-16)end
 if dt>=0 and dt<#clips.FireFlask_Arc then
  put(c,sequence("FireFlask_Arc",dt),x+98-52,y+22-88)
 elseif dt>=#clips.FireFlask_Arc then
  local i=dt-#clips.FireFlask_Arc
  if i<#clips.FireFlask_Burst then
   put(c,sequence("FireFlask_Burst",i),x+356-64,y+151-104)
  end
 end
 return c
end
local function sweep(t)
 local dt=t-10
 local c=background(math.min(21,t)*.95)
 local x,y=80+math.min(10,t)*2,47
 if dt<0 then
  ground(c,x+95,y+152,t,85)
  put(c,sequence("ScrapCrew_Drive",t),x,y)
 else
  local clip=clips.ScrapCrew_RearWheel
  local n=clip[math.min(#clip,dt+1)]
  local travel=({0,-1,-3,-4,-3,1,8,16,24,32,41,49,56,60,61,61})[n+1]
  local half=({85,85,85,85,85,85,82,69,51,32,40,62,75,80,80,80})[n+1]
  ground(c,x+95+travel,y+152,t,half)
  put(c,drawing('ScrapCrew_RearWheel',n),x-64,y)
 end
 return c
end
local function world(k)
 local c=gravel(284,82)
 for i,d in ipairs{"Left","Front","Back","Right"}do
  local x=5+70*(i-1)
  local y=8
  local src=drawing("ScrapCrewWorld_"..d.."Drive",k)
  layer(c);shadow(x+32,y+60,(i==1 or i==4) and 31 or 17)
  put(c,src,x,y)
 end
 return c
end
local original=Image{fromFile=root.."Original/SlaveCrown.png"}
local improved=Image{fromFile=root.."Sheets/SlaveCrown.png"}
local function before(k)
 local id=({0,1,3,2})[(k//8)%4+1]*3+({1,0,1,2})[k%4+1]
 local b=Rectangle((id%3)*72,(id//3)*72,72,72)
 local c=canvas(162,86)
 layer(c)
 box(0,0,162,86,rgb("2a2032"));box(0,4,162,78,rgb("6a5060"))
 box(0,65,162,15,rgb("82545d"));h(0,64,162,rgb("99655f"));h(0,79,162,rgb("634052"))
 v(80,9,69,rgb("483246"));v(81,9,69,rgb("896572"))
 for i,s in ipairs{original,improved}do
  local x=4+(i-1)*81
  disk(x+36,76,21,rgb("472836"),3)
  put(c,Image(s,b),x,5)
 end
 return c
end
local function moves()
 -- One Aseprite drawing per game key, with the same duration.
 for _,kind in ipairs{"Idle","Drive","Throw","Hit"}do
  local key="ScrapCrew_"..kind
  local clip=clips[key]
  local a,l=start({kind},768,576)
  local contact=canvas(3*216,2*192)
  layer(contact);box(0,0,contact.width,contact.height,rgb('ae9482'))
  local i=1
  while i<=#clip do
   local k=clip[i]
   local first=i
   repeat i=i+1 until i>#clip or clip[i]~=k
   local m=canvas(256,192);layer(m)
   box(0,0,256,192,rgb("ae9482"))
   disk(127,168,86,rgb("8c635c"),6)
   disk(127,168,78,rgb("69444a"),3)
   local body=drawing(key,k)
   put(m,body,(256-body.width)//2,(192-body.height)//2)
   append(a,l,{scale(m,3)},(i-first)/20)
   if kind=='Throw' then put(contact,Image(m,Rectangle(6,0,216,192)),k%3*216,(k//3)*192)end
  end
  a:saveAs(root.."Previews/"..kind..".gif");a:close()
  if kind=='Throw' then write(scale(contact,2),"Previews/RightHandThrow")end
 end
 write(scale(cast(16),2),'Previews/Throw')
 write(scale(cast(35),2),'Previews/Impact')
end
local mode=app.params.preview
if mode=='test' then
 write(scale(cast(16),2),'Previews/Throw')
 write(scale(cast(35),2),'Previews/Impact')
 write(scale(sweep(27),2),'Previews/Tire')
 write(scale(world(2),3),'Previews/Mounted')
 write(scale(before(0),4),'Previews/Crown')
else
 if not mode or mode=='world' then animate('Overworld',world,8,.1,3);animate('Crown',before,32,.13,4)end
 if not mode or mode=='battle' then moves();animate('Battle',cast,54,.05,2)end
 if not mode or mode=='wheel' then animate('RearWheel',sweep,10+#clips.ScrapCrew_RearWheel,.05,2)end
end
