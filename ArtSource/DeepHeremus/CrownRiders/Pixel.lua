-- Aseprite 1.3 Lua. Pixel brushes for the Rediit, metalwork and cel effects.
root=app.params.root.."/"
pc=app.pixelColor
function rgb(hex,a)
 local n=tonumber(hex,16)
 return pc.rgba((n>>16)&255,(n>>8)&255,n&255,a or 255)
end
function ramp(s)
 local t={}
 for h in s:gmatch("%x+") do t[#t+1]=rgb(h) end
 return t
end
K=rgb('170f1b')
M=ramp('201b27 312b35 454044 61585a 858180 b7b6a2 f4ebc5')
B=ramp('3f221f 784026 a35b30 d08838 f4ba56 ffdf88 fff2b2')
G=ramp('102727 17453e 207061 35a877 82df83 d9ff9e')
R=ramp('290f20 501823 782328 a5362a cb4b32 eb7240 ffb763')
S=ramp('43222a 71372c 9e5842 c37a55 e29e6a f3c28e')
C=ramp('27202d 3b3137 574342 82614a ab875d e6bc78')
T=ramp('19202a 26333b 364d51 4d6965 73917d b7c490')
I=ramp('211824 312633 473b44 58494c 8b6b58')
F=ramp('9c2229 da3824 fc6b25 ff9d33 ffd655 fff6ae')
function rnd(n)return math.floor(n+.5)end
function canvas(n,h)return Image(n or 64,h or n or 64,ColorMode.RGB)end
function layer(m) im=m end
function dot(x,y,c)
 x,y=rnd(x),rnd(y)
 if x>=0 and y>=0 and x<im.width and y<im.height then im:drawPixel(x,y,c)end
end
function box(x,y,w,h,c)
 x,y=rnd(x),rnd(y)
 for v=y,y+h-1 do for u=x,x+w-1 do dot(u,v,c)end end
end
function h(x,y,w,c)box(x,y,w,1,c)end
function v(x,y,l,c)box(x,y,1,l,c)end
function ln(x,y,X,Y,c,t)
 local n=math.max(1,math.abs(rnd(X)-rnd(x)),math.abs(rnd(Y)-rnd(y)))
 t=t or 1;local d=(t-1)//2
 for i=0,n do box(x+(X-x)*i/n-d,y+(Y-y)*i/n-d,t,t,c)end
end
function line(c,ps,t)
 for i=1,#ps-2,2 do ln(ps[i],ps[i+1],ps[i+2],ps[i+3],c,t)end
end
function poly(c,p)
 local l,r=im.height,-1
 for i=2,#p,2 do l=math.min(l,p[i]);r=math.max(r,p[i])end
 for y=math.max(0,rnd(l)),math.min(im.height-1,rnd(r)) do
 local cuts={}
 for i=1,#p,2 do
 local j=i+2;if j>#p then j=1 end
 local a,b=p[i+1],p[j+1]
 if (y>=a and y<b) or (y>=b and y<a) then
 cuts[#cuts+1]=rnd(p[i]+(y-a)*(p[j]-p[i])/(b-a))end end
 table.sort(cuts);for i=1,#cuts-1,2 do h(cuts[i],y,cuts[i+1]-cuts[i]+1,c)end end
 line(c,p);ln(p[1],p[2],p[#p-1],p[#p],c)
end
function disk(x,y,r,c,ry)
 ry=ry or r
 for i=-ry,ry do
 local w=math.floor((r+.28)*math.sqrt(math.max(0,1-(i/(ry+.28))^2)))
 h(x-w,y+i,2*w+1,c)
 end
end
function stamp(x,y,rows,pal)
 for i,s in ipairs(rows)do for j=1,#s do local b=s:sub(j,j)
  if b~='.' and b~=' ' then dot(x+j-1,y+i-1,assert(pal[b],b))end end end
end
function shift(ps,x,y)
 local t={};for i=1,#ps,2 do t[i]=ps[i]+x;t[i+1]=ps[i+1]+y end;return t
end
function put(dst,src,x,y)
 dst:drawImage(src,Point(x or 0,y or 0))
end
function scale(src,s)
 local m=src:clone()
 m:resize{width=m.width*s,height=m.height*s}
 return m
end
local ranges={}
function tag(a,key,f,t)
 ranges[#ranges+1]={key,f,t}
end
function start(names,w,h)
 local a=Sprite(w or 64,h or 64,ColorMode.RGB)
 local layers={a.layers[1]};layers[1].name=names[1]
 for i=2,#names do layers[i]=a:newLayer();layers[i].name=names[i]end
 return a,layers
end
function append(a,layers,frames,dur)
 local n=#a.frames
 if layers[1]:cel(1).data~='first' then n=1;layers[1]:cel(1).data='first'
 else n=n+1;a:newEmptyFrame() end
 a.frames[n].duration=dur
 for i,fr in ipairs(frames)do
 local r=fr:shrinkBounds()
 if r.width>0 then
 local clipped=Image(fr,r)
 if n==1 and i==1 then
 local cel=layers[i]:cel(1);cel.image=clipped;cel.position=Point(r.x,r.y)
 else a:newCel(layers[i],n,clipped,Point(r.x,r.y)) end
 end end
 return n
end
function frame(a,n)
 local m=canvas(a.width,a.height);m:drawSprite(a,n);return m
end
-- Keep the actual drawing ramps handy in the Aseprite colour bar.
function finish(a,name)
 local function color(p)
  return Color{r=pc.rgbaR(p),g=pc.rgbaG(p),b=pc.rgbaB(p),a=pc.rgbaA(p)}
 end
 local colors,seen={0},{[0]=true}
 local function add(p)
  if not seen[p] and pc.rgbaA(p)==255 and #colors<256 then
   seen[p]=true;colors[#colors+1]=p
  end
 end
 for _,group in ipairs{{K},M,B,G,S,R,T,C,I,F}do for _,p in ipairs(group)do add(p)end end
 for _,l in ipairs(a.layers)do
  local s=l.name:lower()
  local accent=(s:find('crown') or s:find('verdigris') or s:find('gold')) and G[4]
   or s:find('driver') and R[5] or s:find('pillion') and B[5]
   or (s:find('flask') or s:find('ember')) and F[3] or T[4]
  l.color=color(accent)
  for _,cel in ipairs(l.cels)do for p in cel.image:pixels()do add(p()) end end
 end
 local pal=Palette(#colors)
 for i,p in ipairs(colors)do pal:setColor(i-1,color(p)) end
 a:setPalette(pal)
 local accents={G[4],B[5],R[5],T[5],M[5],S[5],F[3],M[6]}
 for i,t in ipairs(a.tags)do t.color=color(accents[i])end
 print("Swatches",name,#colors)
end
function save(a,n)
 -- Appending frames at a tag boundary in Aseprite can also extend the earlier tag.
 for _,r in ipairs(ranges)do local ta=a:newTag(r[2],r[3]);ta.name=r[1] end
 ranges={}
 finish(a,n)
 a:saveAs(root..n..".aseprite");a:close()
end
function write(m,n)m:saveAs(root..n..".png")end
function same(a,b)
 return a.width==b.width and a.height==b.height and a.bytes==b.bytes
end
