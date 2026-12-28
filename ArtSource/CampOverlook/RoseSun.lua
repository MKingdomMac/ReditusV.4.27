-- One Rediit seal for cloth, stone and glass. The spiral folds of the
-- flower are inked on a 15 px grid so the small pennant keeps its petals.
local rgba=app.pixelColor.rgba
local rose={
 '.....11111.....',
 '...116777511...',
 '..16754335661..',
 '.1564357653411.',
 '.1643722354361.',
 '154263451534651',
 '163352266324551',
 '157435333456341',
 '145775445643241',
 '.1345566542351.',
 '.1523343323511.',
 '..14652234531..',
 '...135666431...',
 '....1133311....',
 '......111......'}
local colors={}
for c in ('290f23 570d28 8d142f b31937 dd2340 ff5040 ffad68 6f2b24 c26128 f5aa36 ffdb63 fff3ab'):gmatch('%x%x%x%x%x%x') do
 colors[#colors+1]=rgba(tonumber(c:sub(1,2),16),tonumber(c:sub(3,4),16),tonumber(c:sub(5,6),16),255)
end
local abs,cos,sin,pi=math.abs,math.cos,math.sin,math.pi
return function(pixel,x,y,r,lit)
 local n=math.max(7,math.floor(.49*r))
 for j=-r,r do for i=-r,r do
  local d=math.sqrt(i*i+j*j)
  local a=math.atan(j,i)
  local angle=(a+pi/8)%(pi/4)-pi/8
  local v=d*cos(angle)
  local t=d*sin(angle)
  local band=r*.94-v-abs(t)*2.23
  local c,z
  if d<r*.53 then c=1;z=.81
  elseif band>=0 or d<=r*.58 then
   c=(t<0 and 12 or 10);z=1.53
   if d<.61*r then c=9 end
   if d<.56*r then c=11 end
  elseif band>=-1.35 or d<=r*.61 then c=1;z=.67
  elseif d<=r then
   c=(d>r-1 and 8 or d>r-1.95 and (j<0 and 11 or 9) or 2);z=.64
  end
  if abs(i)<=n and abs(j)<=n then
   local function cell(q) return 1+math.floor((q+n+.5)*15/(n*2+1)) end
   local p=cell(i)
   local k=tonumber(rose[cell(j)]:sub(p,p))
   if k then c=k;z=.73+k*.16 end
  end
  if c then
   local e=lit and (c>=10 and 182 or c==9 and 87 or c>=4 and c<=7 and c*14 or 0) or 0
   pixel(x+i,y+j,colors[c],z,e)
  end
 end end
end
