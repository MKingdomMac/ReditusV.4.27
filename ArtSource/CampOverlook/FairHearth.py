"""Original architecture for the north end of the camp. Blender 4.5, +Y points away from camera."""
from pathlib import Path
exec((Path(__file__).parent/'Craft.py').read_text(encoding='utf-8-sig'))
rng.seed(421)
ink='291c20'; dark='472622'; beamwood='61342a'; terra='99492f'; oak='a15c3d'; brick='ac6a49'; ivory='ffdda4'; sand='da9a62'
# Rendered fire and smoke are separate UE4 particle emitters, independently editable.
for i in range(15):
 a=i*2*pi/15
 box(47*cos(a),47*sin(a),6,16,19,13,choice(['ad7d5e','c39c73','754834','e3bc90']),a)
rod(0,0,1,4,40,'463232')
for a in (.4,1.3,2.6):box(0,0,7,64,13,8,iron,a)
for i in range(38):
 box(rand(-22,22),rand(-21,21),10,rand(3,9),6,4,choice(['f85524','f29731','933320']),g=.18)
for s in (-1,1):beam((54*s,0,0),(35*s,0,90),5,ink)
beam((-46,0,82),(46,0,82),5,iron)
hull(0,0,24,82,82,56)
emit('FairHearth')

