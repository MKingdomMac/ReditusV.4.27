-- Re-export the saved cast and the projectile from Aseprite.
local path=(app.params.root or ".").."/"
local orb=app.open(path.."PoisonBall.aseprite")
local im=Image(32,32)
im:drawSprite(orb,1)
im:saveAs(path.."T_DH_PoisonBall.png")
orb:close()
local s=app.open(path.."SpiderBossCast.aseprite")
assert(#s.frames==20 and s.width==256 and s.height==256)
local t=Image(5120,256)
for i=1,20 do t:drawSprite(s,i,Point(256*(i-1),0))end
t:saveAs(path.."SpiderBossCast.png")
print("Poison Ball, 20 keys and a 32px orb")
s:close()

