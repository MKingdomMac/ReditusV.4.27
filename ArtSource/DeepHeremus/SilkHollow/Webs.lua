-- Silk Hollow. Run with Aseprite -b --script-param root=... --script Webs.lua
-- The coordinates of the anchors, hub and torn gores belong to each drawing.
local forms={
  {"Orb",30,30,{{2,1},{22,8},{38,2},{54,9},{63,22},{58,35},{63,51},{50,63},{30,58},{14,63},{4,48},{0,30},{8,18}}, {[1]=4,[5]=4,[6]=3,[9]=4,[12]=4}},
  {"Veil",35,34,{{0,6},{17,9},{32,2},{48,10},{63,0},{58,23},{63,41},{55,58},{40,63},{28,59},{10,63},{0,46},{6,26}}, {[1]=3,[2]=4,[4]=4,[8]=4,[10]=4,[12]=3}},
  {"Torn",26,35,{{0,18},{11,3},{25,10},{42,2},{55,15},{63,25},{52,38},{63,55},{43,63},{29,58},{10,63},{3,46}}, {[1]=4,[3]=4,[5]=3,[6]=2,[7]=3,[8]=4,[10]=4}}
}
local col=app.pixelColor.rgba
local palette={col(111,125,152,126),col(135,149,169,155),col(159,172,190,179),col(185,197,213,197),col(210,222,232,223),col(255,249,218,244)}
local function pt(image,x,y,k)
 x,y=math.floor(x+.5),math.floor(y+.5)
 if x>=0 and x<64 and y>=0 and y<64 then image:drawPixel(x,y,palette[k]) end
end
local function line(im,x,y,xx,yy,k)
 local n=math.max(1,math.ceil(math.max(math.abs(xx-x),math.abs(yy-y))))
 for i=0,n do pt(im,x+(xx-x)*i/n,y+(yy-y)*i/n,k) end
end
for id,f in ipairs(forms) do
 local name,cx,cy,ends,damaged=table.unpack(f)
 local s=Sprite(64,64,ColorMode.RGB)
 local function layer(name,first)
  local l=first and s.layers[1] or s:newLayer()
  l.name=name
  return (first and l:cel(1) or s:newCel(l,1)).image
 end
 local spiral=layer("Scalloped capture thread",true)
 local ribs=layer("Radials and stays")
 local dew=layer("Dew and knots")
 local function node(i,j)
  local p=ends[(i-1)%#ends+1]
  local dx,dy=p[1]-cx,p[2]-cy
  local radius=math.min(30,math.sqrt(dx*dx+dy*dy))
  local r=({.19,.34,.51,.71,.92})[j]*radius + math.sin(i*1.5+j*.7)*.6
  local m=r/math.sqrt(dx*dx+dy*dy)
  return cx+dx*m,cy+dy*m
 end
 for i,p in ipairs(ends) do
  local x,y=node(i,5)
  line(ribs,cx,cy,x,y,2+(i+id)%2)
  line(ribs,x,y,p[1],p[2],(i%3==0) and 2 or 3)
  for j=1,damaged[i] or 5 do
   local a,b=node(i,j)
   local c,d=node(i+1,j)
   local bend=.038*j+.03
   local u=(a+c)*.5
   local v=(b+d)*.5
   local m=u+(cx-u)*bend*.76
   local n=v+(cy-v)*bend*.76+.6
   local k=1+(j+i*3+id)%3
   line(spiral,a,b,m,n,k)
   line(spiral,m,n,c,d,k==3 and 2 or k)
   if (i*5+j+id)%7==0 then
    pt(dew,m,n,5)
    if (i+j)%2==0 then pt(dew,m,n+1,3) end
   end
   if (i+j)%3==0 then pt(dew,a,b,4) end
  end
  if damaged[i] and damaged[i]<4 then
   local a,b=node(i,damaged[i]+1)
   line(spiral,a,b,a+1,b+4,1)
   pt(dew,a+1,b+4,4)
  end
 end
 for _,p in ipairs({{0,0},{-1,1},{1,-1},{0,2},{1,1}}) do pt(dew,cx+p[1],cy+p[2],p[1]==1 and 5 or 3) end
 local out=app.fs.joinPath(app.params.root,"T_DH_Web"..name)
 s:saveAs(out..".aseprite")
 s:saveCopyAs(out..".png")
 if app.params.proofs then
  local preview=Sprite(64,64,ColorMode.RGB)
  local img=preview.layers[1]:cel(1).image
  img:clear(col(31,23,37,255))
  img:drawSprite(s,1)
  preview:resize(384,384)
  preview:saveCopyAs(app.fs.joinPath(app.params.proofs,name..".png"))
  preview:close()
 end
 s:close()
end
print("Silk Hollow | three web sprite masters")
