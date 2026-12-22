-- Aseprite batch script for the shelter quest's inventory and exploration art.
local dir=app.params["out"] or app.fs.filePath(app.scriptPath)
local function save(s,name)
 local path=app.fs.joinPath(dir,'T_DH_'..name)
 s:saveAs(path..'.aseprite')
 s:saveCopyAs(path..'.png')
end
local p={
  k=0x140f1b, d=0x302536, v=0x534455, l=0x87777a, w=0xfff9cf, a=0xffda83,
  b=0x66302b, r=0x93392f, t=0xd15b39, s=0xff9860, h=0xe09f55, f=0x94533b,
  y=0xffba2e, o=0xec621e, u=0xffef72, m=0x8f5c35, j=0x50463c, c=0xd8b783
}
local function paint(name,size,parts)
 local s=Sprite(size,size,ColorMode.RGB)
 for idx,part in ipairs(parts) do
  local l=idx==1 and s.layers[1] or s:newLayer()
  l.name=part[1]
  local im=(idx==1 and l:cel(1) or s:newCel(l,1)).image
  for yy,line in ipairs(part[4]) do
   for xx=1,#line do
    local tag=line:sub(xx,xx)
    if tag~='.' then
     local col=assert(p[tag],tag)
     local x,y=part[2]+xx-1,part[3]+yy-1
     assert(x<size and y<size)
     im:drawPixel(x,y,app.pixelColor.rgba((col>>16)&255,(col>>8)&255,col&255,255))
    end
   end
  end
 end
 save(s,name)
end
paint('SalvagedFuel',32,{
{'Folded paper',3,3,{
 '.............kkk',
 '...........kkwwak',
 '.........kkwwaahk....kk',
 '.......kkwwaaahhkk.kkak',
 '.....kkwwaaachhfkckwahk',
 '....kwaaaacchffkwwaahfk',
 '....kaaacchffmkwaachhk',
 '....kacchffmkkacchhhfk',
 '.....kchfmkkchhhhffk',
 '......kkkbhhffmmkkk',
 '.......kffmmmkkk',
 '........kkkkk'}},
{'Salvaged coal',2,9,{
 '.....kkk...kkk',
 '...kklvvkkklvlk',
 '..klvvvdkkvvvdk',
 '..kvvdddkkvdddk',
 '.kkvddkkkddkdk',
 'kllkkkvddkkkk',
 'kvvddkddkk',
 'kddkkkdk',
 '.kkkkkk'}},
{'Frayed canvas',1,13,{
 '.............kkk.....kkkkkk',
 '..kkkkk...kkkstrkkkkktrtttrk',
 '.ksttttkkkstrrrrsttsrtrrbkk',
 'ktttrrrttsrrrbbrrttrrbkkddk',
 'ktrrttrrtrrrbbbbrtbbkkddvvk',
 'krrtbrrrbrrrbbrbbkkkddvvddk',
 '.krrbbbbrrbbrrbkkddvvdddddk',
 '..krbbrbrbbtkkkddvvddddddkk',
 '..kbbbbrrrkkdddvvdddddkkk',
 '...kbrrbkkdddvvddddkkk',
 '....kbkkddddvdddkkk',
 '....kkdddvdddkkk',
 '.....kddddkkk',
 '......kkkk'}},
{'Braided twine',6,10,{
 '.....kkkk..kk',
 '....kwahbkkahk',
 '.....kahmkhmfk',
 '.....khhfhmhk',
 '.....khmhahk',
 '....kwhaakmhk',
 '...kwhahhmkhhk',
 '..khhmkhhm.kack',
 '.kahmk.kahk.kahk',
 'kwhmk..kack..khhk',
 'khmk....khmk..khmk',
 'kkk......khk...kkk',
 '.........kack',
 '..........kahk',
 '..........khk',
 '...........kk'}},
{'Flame badge',18,15,{
 '......k',
 '.....kok',
 '....koyok',
 '....koyyok',
 '..kkouyyyok',
 '.kokuyyyookk',
 '.koyyyuyyoyk',
 'koyyyuwuyyyok',
 'koyyuwwwuyyok',
 'koyyuwuwuyyok',
 '.koyyuwwuyok',
 '..kooyyuook',
 '...kkkoook',
 '......kkk'}}
})
paint('SalvageGlint',24,{
{'Glint',1,0,{
 '..................a',
 '.................awa',
 '........a.........a',
 '........a',
 '........w',
 '.......awa',
 '.......awa',
 '......awwwa',
 '....aawwwwwaa',
 '..aawwwwwwwwwaa',
 '....aawwwwwaa',
 '......awwwa',
 '.......awa',
 '.......awa.....a',
 '........w.....awa',
 '........a...aawwwaa',
 '........a.....awa',
 '...............a',
 '...a',
 '..awa',
 '...a'}}
})

