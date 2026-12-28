"""Carpentry and furnishings for the original two-storey High Priest house."""
from pathlib import Path
source=Path(__file__).with_name('BuildCamp.py').read_text()
exec(source[:source.index('# Open livestock shelter.')])
random.seed(411)
# Main upright, corbels, brass cuffs and corbel keys.
for x in [-1,1]:
    box(x*9,0,66,4,16,100,'Oak')
    beam((x*8,0,86),(x*37,0,119),8,13,'Oak')
    beam((x*8,0,100),(x*27,0,119),5,16,'Wood')
box(0,0,62,15,19,124,'Wood')
for z,w,h,mat in [(5,26,10,'Rock'),(13,24,6,'Oak'),(17,25,2,'Iron'),(20,21,3,'Wood'),(86,22,4,'Iron'),(108,23,7,'Oak'),(113,27,3,'Wood'),(119,29,9,'Oak')]:
    box(0,0,z,w,w,h,mat)
for z in (20,85,111):box(0,12,z,4,2,4,'Brass')
export('AislePost')
# Shallow cutaway platform lip in 100 cm sections.
for z,d,h,mat in [(-3,9,6,'Wood'),(-12,6,12,'Oak'),(-20,9,4,'Iron'),(-25,11,6,'Oak')]:
    box(0,0,z,100,d,h,mat)
for x in (-46,46):box(x,4,-12,3,3,3,'Brass')
export('Fascia')
# Two shelves. Vary book spines, missing books, end caps, glints of leaf gilding.
for x in [-43,43]:box(x,0,43,6,22,86,'Oak')
for z in [6,42,77,84]:box(0,0,z,96 if z>80 else 89,25,5,'Wood')
box(0,-11,44,86,2,74,'Oak')
for z in [9,45]:
    x=-39
    for k in range(10):
        w=random.randint(4,8)
        h=random.randint(18,28)
        if x+w>40:break
        x+=w/2
        box(x,0,z+h/2,w-.35,17,h,random.choice(['Oak','Red','Iron','Wood','Sage']))
        for h2 in (4,h-4):box(x,8.6,z+h2,w-.5,.6,1,'Brass')
        x+=w/2
export('Scriptorium')
# Manuscript with split parchment pages, sewn spine and small brass clasps.
box(0,0,1.5,44,26,3,'Red')
for x in [-10,10]:
    box(x,0,4,19,24,3,'Paper')
    for y in (-7,-3,1,5,8):box(x, y,5.6,13 if y!=-3 else 8, .65,.35,'Oak')
    for y in (-11,11):box(x*2.05,y,3,3,4,2,'Brass')
box(0,5,5,1.9,22,2,'Red')
export('Annals')
# Tall woven runner and stylised inlaid sunrise over the altar.
box(0,0,47,55,2,87,'Red')
box(0,0,92,72,5,5,'Oak')
for x in (-34,34):box(x,0,92,5,7,8,'Brass')
for x in (-23,23):box(x,1.3,48,1.5,1,77,'Brass')
for z in (12,81,84):box(0,1.3,z,45,1,1,'Brass')
for i in range(-4,5):
    a=math.pi*i/9
    beam((10*math.sin(a),2,37+10*math.cos(a)),(19*math.sin(a),2,37+19*math.cos(a)),2,1,'Brass')
for x in range(-7,8,2):
    box(x,2,37,2.1,1,math.sqrt(64-x*x)*2,'Brass')
for z,w in ((26,32),(22,21),(18,10)):box(0,2,z,w,1,1.5,'Brass')
export('Clerestory')
(out/'ChapelMaterials.json').write_text(json.dumps(materials,indent=2))