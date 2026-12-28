-- Painted one pixel at a time, on a transparent 32 px canvas.
local dir=app.params.dir or app.fs.filePath(app.scriptPath)
local s=Sprite(32,32,ColorMode.RGB)
s.filename=dir.."/Lantern.aseprite"
local swatches={
 k="1b121c", d="39202a", b="643332", c="9d5836", t="d88b43", p="ffd486",
 r="db481a", a="ff7920", o="ffa42d", y="ffda56", w="fff098", h="fff9d4"}
local order="kdbctpraoywh"
local pal=Palette(#order+1)
pal:setColor(0,Color(0,0,0,0))
local inks={}
for i=1,#order do
 local ch=order:sub(i,i)
 local v=swatches[ch]
 inks[ch]=Color(tonumber(v:sub(1,2),16),tonumber(v:sub(3,4),16),tonumber(v:sub(5,6),16))
 pal:setColor(i,inks[ch])
end
s:setPalette(pal)
local function layer(name,first)
 local l=first and s.layers[1] or s:newLayer()
 l.name=name
 local cel=l:cel(1) or s:newCel(l,1)
 return cel.image
end
local metal=layer("Oxidised iron and brass",true)
local glass=layer("Amber glass",false)
local flame=layer("Wick and flame",false)
local function row(y,line)
 assert(#line<=20,line)
 local x=(32-#line)//2
 for i=1,#line do
  local ch=line:sub(i,i)
  if ch~="." then
   assert(inks[ch],ch)
   local art=ch:find("[raoy]") and glass or ch:find("[wh]") and flame or metal
   art:drawPixel(x+i-1,y,inks[ch])
  end
 end
end
-- Empty space inside the bail and under the handles stays transparent.
local pixels={
 "kk",
 "ktbk",
 "kckk",
 "kk",
 "kkkkkk",
 "kctccdbk",
 "ktk..kdk",
 "kbk..kdk",
 "kkctbbkk",
 "kkctptcckk",
 "kkdbccbbddkk",
 "kkbcttppptccbdkk",
 "kcttbdbbbdbbbbdddk",
 "kkkkkkkkkkkkkkkkkkkk",
 ".kkcroooyyyoooackk.",
 "kkdkaywwyyyyyoakdkk",
 "kcdkoywyyyyyyookdbk",
 "kbdkoyyyyyyyyoakddk",
 "kbdkoyyyywyyyoakddk",
 "kcdkoyyywwyyyoakdbk",
 "kbdkoyyywhwyyoakddk",
 "kbdkoyywhhwyyookddk",
 "kddkoyywhhhwyookddk",
 ".kkkayywhhhwyoakkk.",
 "..kkraooywooaarkk..",
 ".kkdkkkkkkkkkkkdkk.",
 "kdbctcccccccbbdddk",
 "kctppptctccbdddddk",
 "kkdbbdbbbbddkk",
 "kkkdbbbddkkk",
 "kdbbdk",
 "kkkk"
}
assert(#pixels==32)
for y,seq in ipairs(pixels) do row(y-1,seq) end
s:saveAs(dir.."/Lantern.aseprite")
local img=Image(s.spec)
img:drawSprite(s,1)
img:saveAs(dir.."/T_RC2_Lantern.png")
print("Lantern",#s.layers,"layers")

