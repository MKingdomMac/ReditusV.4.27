"""The abandoned rose coupe at the foot of the Clock House. Coordinates in metres, nose +X."""
from pathlib import Path
import sys
from math import cos,sin,pi,radians
from mathutils import Vector as V
import bpy
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
sys.dont_write_bytecode=True
import Square as sq
from Square import box,beam,poly,drum
sq.start()

# Sweep a bevelled rectangular cross-section along the length. Cap each end.
def coachwork(rows,finish):
    def ring(x,r,b,t,bevel):
        c=bevel
        return [(x,y,z) for y,z in [(-r+c,b),(r-c,b),(r,b+c),(r,t-c),(r-c,t),(-r+c,t),(-r,t-c),(-r,b+c)]]
    loops=[ring(*q) for q in rows]
    for a,b in zip(loops,loops[1:]):
        for j in range(8):
            u=(j+1)%8
            poly([a[j],a[u],b[u],b[j]],finish if j!=0 else 'iron')
    for idx,s in [(0,-1),(-1,1)]:
        x,r,b,t,_=rows[idx]
        p=loops[idx][::s]
        poly(p,finish,[(.5+y/(2*r),1-(z-b)/(t-b)) for _,y,z in p])

def side(s,points,t):
    ids=[0,1,2,3][::s]
    poly([points[i] for i in ids],t,[[(0,1),(1,1),(1,0),(0,0)][i] for i in ids])

def glass(points,t):
    poly(points,t)
    poly(points[::-1],t,[(0,0),(1,0),(1,1),(0,1)][:len(points)])

# Rails, belly pan and axles.
box(0,0,.336,3.071,.952,.144,'iron')
for s in [-1,1]:
    box(-.126,s*.433,.294,3.06,.087,.126,'iron')
    box(-.017,s*.645,.339,1.524,.374,.071,'wine',top='step')
    beam((-.775,s*.842,.345),(.709,s*.842,.345),.041,'molding')
for x in [-1.116,1.111]:
    drum(x,0,.359,.061,1.343,'iron',axis=1,N=8)
    for s in [-1,1]:
        y=s*.682
        drum(x,y,.352,.356,.195,'whitewall','spoke',1,24)
        drum(x,s*.789,.352,.083,.041,'molding','wine',1,12)
        drum(x,s*.814,.352,.044,.027,'brass',axis=1,N=8)
        for i in range(6):
            a=i*pi/3
            drum(x+.067*cos(a),s*.815,.352+.067*sin(a),.012,.012,'steel',axis=1,N=6)

# Tail, seat bucket, tapering bonnet and raised centre bead.
coachwork([(-1.61,.352,.42,.534,.044),(-1.528,.496,.384,.691,.079),
           (-1.271,.565,.364,.871,.084),(-.82,.573,.357,.951,.052),
           (.361,.579,.359,.936,.048),(.509,.476,.369,.902,.08)],'lacquer')
coachwork([(.376,.484,.463,.932,.078),(.612,.435,.471,.95,.069),
           (1.411,.361,.475,.909,.071),(1.564,.323,.486,.823,.047)],'lacquer')
beam((.427,0,.956),(1.427,0,.919),.021,'molding')
beam((1.427,0,.919),(1.56,0,.833),.021,'molding')
for s in [-1,1]:
    side(s,[(.527,.465*s,.655),(1.245,.401*s,.658),(1.245,.401*s,.859),(.527,.465*s,.887)],'louvre')
    beam((.535,s*.451,.899),(1.46,s*.359,.864),.029,'molding')
    box(-.151,.587*s,.663,1.017,.041,.536,'doorRose',s='wine',top='wine')
    box(-.149,.607*s,.934,1.081,.042,.049,'molding')
    for x in [-.658,.365]:
        box(x,s*.604,.664,.026,.025,.531,'boot')
    box(-.471,s*.639,.851,.158,.043,.026,'brass')
    drum(-.533,s*.633,.845,.031,.055,'copper',axis=1,N=8)
    beam((-.667,s*.582,.889),(-1.285,s*.567,.821),.028,'molding')
    beam((.37,s*.582,.889),(.515,s*.451,.871),.025,'brass')
    # Hand-rolled sweeping fender with an inset seam following the tyre.
    for x in [-1.116,1.111]:
        direction=1 if x>0 else -1
        points=[(-.599,.364),(-.504,.415),(-.431,.562),(-.33,.698),(-.172,.782),(.015,.807),(.197,.773),(.346,.696),(.422,.61),(.459,.501),(.484,.402)]
        for i,((u,a),(v,b)) in enumerate(zip(points,points[1:])):
            if s==1 and x>0 and i==9:break
            def pt(p,z,r):
                dent=.052 if i>=8 and s==1 and x>0 else 0
                return (x+p*direction,s*r,z-dent)
            beam(pt(u,a,.608),pt(v,b,.608),.062,'wine' if i<2 else 'lacquer',.509)
            beam(pt(u,a-.028,.851),pt(v,b-.028,.851),.086,'wine',.039)
            beam(pt(u,a+.012,.869),pt(v,b+.012,.869),.019,'molding')
            if i in [5,6,7] and x>0:
                beam(pt(u,a+.034,.681),pt(v,b+.034,.681),.018,'brass')

# Cream fabric top above a real compartment with missing windows and split windscreen.
coachwork([(-1.146,.424,.835,1.012,.074),(-1.04,.511,.844,1.242,.074),(-.804,.536,.854,1.506,.082),(-.69,.54,.857,1.518,.086)],'canopy')
coachwork([(-.958,.451,1.35,1.487,.049),(-.743,.582,1.431,1.59,.073),(-.427,.613,1.485,1.62,.049),
           (.157,.607,1.479,1.591,.049),(.316,.551,1.484,1.536,.022)],'canopy')
box(-.299,0,.984,.606,.972,.136,'boot',top='ruby')
box(-.57,0,1.069,.139,1.035,.368,'wine',ang=(0,-11,0))
for j in range(11):box(-.491,(j-5)*.086,1.079,.025,.067,.294,'ruby',ang=(0,-11,0))
box(.346,0,.99,.135,1.037,.117,'oak')
for s in [-1,1]:
    beam((-.697,s*.531,.903),(-.73,s*.507,1.489),.074,'canopy')
    beam((.423,s*.527,.911),(.177,s*.517,1.53),.066,'molding')
    beam((-.843,s*.566,1.416),(.259,s*.564,1.479),.047,'wine')
    beam((-.795,s*.56,1.452),(.206,s*.563,1.513),.018,'brass')
    beam((-.354,s*.549,.954),(-.362,s*.542,1.454),.043,'wine')
    side(s,[(-.697,s*.532,.957),(-.363,s*.548,.957),(-.367,s*.542,1.45),(-.724,s*.524,1.458)],'windscreen')
    # Broken-out side windows with low glass teeth.
    for i,h in enumerate([.093,.041,.064,.027,.053,.151]):
        x=-.316+i*.11
        p=[(x,s*.54,.945),(x+.111,s*.54,.945),(x+.038,s*.542,.947+h)]
        glass(p,'glass')
        beam(p[1],p[2],.007,'lime')
    beam((.291,s*.538,1.027),(.233,s*.725,1.132),.022,'molding')
    drum(.233,s*.726,1.135,.072,.058,'brass','steel',0,N=10)
    def wind(y,v):return (.42-.229*v,s*y,.964+.53*v)
    points=[wind(.0,0),wind(.512,0),wind(.501,1),wind(.0,1)]
    if s==1:
        glass(points,'windscreen')
        beam(wind(.33,.019),wind(.099,.451),.017,'iron')
    else:
        for j in range(5):
            a=wind(.092*j,.01)
            b=wind(.092*j+.092,.01)
            c=wind(.092*j+.057,[.32,.12,.15,.08,.26][j])
            glass([a,b,c],'windscreen')
            beam(a,c,.009,'lime')
beam((.423,0,.935),(.189,0,1.522),.037,'brass')
beam((.419,-.534,.949),(.419,.534,.949),.045,'wine')
beam((.312,.247,.965),(.103,.247,1.116),.027,'iron')
for j in range(12):
    def wheel(a):return (.094-.051*cos(a),.247+.123*sin(a),1.122+.108*cos(a))
    beam(wheel(j*pi/6),wheel((j+1)*pi/6),.014,'oak')
# Spare, rolled tool kit and leather luggage with metal corners on the tail.
drum(-1.573,0,.834,.33,.143,'whitewall','spoke',0,N=20)
drum(-1.653,0,.834,.099,.051,'molding','wine',0,N=10)
box(-1.248,0,1.003,.273,.706,.322,'boot',ang=(0,-8,0))
for s in [-1,1]:
    box(-1.248,s*.254,1.01,.286,.039,.335,'oak',ang=(0,-8,0))
    box(-1.249,s*.254,1.185,.074,.053,.016,'molding',ang=(0,-8,0))
    drum(-1.537,s*.52,.639,.081,.103,'molding','ruby',0,N=10)
    for x in [-1.693,1.671]:
        beam((x*.838,s*.343,.361),(x,s*.423,.379),.064,'iron')
        beam((x,s*.403,.311),(x,s*.403,.494),.051,'molding')
for x in [-1.719,1.687]:
    for z in [.368,.434]:
        beam((x,-.511,z),(x,.511,z),.041,'steel')
        for s in [-1,1]:
            beam((x,s*.5,z),(x*.956,s*.731,z),.043,'steel')
box(1.562,0,.678,.074,.651,.509,'wine',s='rad')
for s in [-1,1]:
    beam((1.598,s*.331,.444),(1.598,s*.331,.897),.028,'molding')
    beam((1.584,s*.335,.912),(1.58,0,.962),.033,'molding')
    beam((1.213,s*.337,.688),(1.316,s*.539,.833),.044,'brass')
    drum(1.344,s*.528,.884,.137,.164,'molding','lamplens',0,N=16)
    drum(1.431,s*.528,.884,.118,.035,'iron','lamplens',0,N=16)
# An ornament in the shape of two flared leaves.
for s in [-1,1]:beam((1.528,0,.947),(1.422,s*.047,1.036),.024,'brass')
sq.finish('RoseCoupe')
(here/'Coupe.json').write_text(sq.json.dumps(sq.data,indent=2))
if '--proof' in sys.argv:
    sc=sq.sc
    sc.world=bpy.data.worlds.new('Pale sand')
    sc.world.color=(.65,.58,.53)
    bpy.ops.object.light_add(type='SUN')
    sun=bpy.context.object
    sun.data.energy=2.82
    sun.data.angle=.128
    sun.rotation_euler=V((-.38,-.63,-1.08)).to_track_quat('-Z','Y').to_euler()
    cam=bpy.data.cameras.new('Coachwork')
    c=bpy.data.objects.new('Coachwork',cam)
    sc.collection.objects.link(c)
    sc.camera=c
    cam.type='ORTHO'
    cam.ortho_scale=4.81
    sc.render.engine='CYCLES'
    sc.cycles.samples=4
    sc.cycles.max_bounces=1
    sc.cycles.use_denoising=True
    sc.render.resolution_x=1100
    sc.render.resolution_y=668
    sc.render.resolution_percentage=100
    sc.view_settings.view_transform='Standard'
    for im in bpy.data.images:
        if im.source=='FILE' and im.filepath:im.filepath='//'+Path(im.filepath).name
    c.location=(5.12,-7.43,3.79)
    c.rotation_euler=(V((0,0,.766))-c.location).to_track_quat('-Z','Y').to_euler()
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(here/'RoseCoupe.blend'),compress=True)
    sc.render.filepath=str(here/'RoseCoupe.png')
    bpy.ops.render.render(write_still=True)

