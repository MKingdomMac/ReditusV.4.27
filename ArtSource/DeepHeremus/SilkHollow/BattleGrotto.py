"""Scenery for the Silk Hollow battle scene. Coordinates are relative to its floor."""
from pathlib import Path
import random, runpy, unreal as u

tools=runpy.run_path(str(Path(__file__).with_name('AssembleHollow.py')))
asset,spawn,solid,sprite,mesh=[tools[k] for k in ('asset','spawn','solid','sprite','mesh')]
V=u.Vector
art=tools['dest']+'/'
folder='Battle Grotto/'

def build(scene):
    """Place one set of scenery in a clean working copy. Leave the level unsaved."""
    assert u.EditorLevelLibrary.get_editor_world().get_name()=='SilkHollow'
    origin=scene.get_actor_location()
    rng=random.Random(218)
    def at(x,y,z):return origin+V(x,y,z)
    tools['cave_grade'](at(0,0,320),folder+'Light','Grotto colour',(3020,3040,2010))
    def stone(kind,x,y,z,sx,sy,sz,yaw=0,roll=0,group='Shale'):
        a=solid(mesh('Silk_'+kind),'Grotto '+kind,at(x,y,z),folder+group,yaw)
        a.set_actor_scale3d(V(sx,sy,sz))
        if roll:a.set_actor_rotation(u.Rotator(roll,0,yaw),True)
        return a
    def light(name,x,y,z,rgb,power,radius):
        a=spawn(u.PointLight,'Grotto '+name,at(x,y,z),folder+'Light')
        c=a.get_component_by_class(u.PointLightComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_cast_shadows(False)
        c.set_light_color(u.LinearColor(*rgb))
        c.set_intensity(power)
        c.set_attenuation_radius(radius)
    def card(name,x,y,z,size,color):
        a=sprite(asset(art+'S_DH_'+name),'Grotto '+name,at(x,y,z),folder+'Silk and fungi',size)
        c=a.get_component_by_class(u.PaperSpriteComponent)
        c.set_sprite_color(u.LinearColor(*color))
        c.set_mobility(u.ComponentMobility.STATIC)
        return a
    # The camera looks down -Y. Keep both formations and the central jump lane open.
    floor=-10
    for ix in range(-4,5):
        for iy in range(-3,4):
            a=stone('Floor',ix*280,iy*280+150,floor-50,2.8,2.8,1,rng.randrange(4)*90,group='Earth')
            k=rng.choice(['Scree','Loam','Earth']) if abs(ix)>=3 or iy<0 else rng.choice(['Silt','Loam','Loam'])
            a.static_mesh_component.set_material(0,asset(art+'M_DH_Silk'+k))

    # Three staggered planes of broken shale. The opening between the shoulders
    # frames a deeper, cool-lit cleft behind the centre of the battle.
    for i in range(-7,8):
        stone('Crag',i*296,-1320+rng.randint(-72,36),305,3.9,3,5,rng.randrange(4)*90)
    for side in (-1,1):
        def rock(kind,x,y,z,w,d,h,angle=0,roll=0):
            return stone(kind,x*side,y,z,w,d,h,side*angle,roll)
        for i in range(6):
            rock('Spire' if i%2 else 'Crag',355+i*229,-725+i*90,270+rng.randrange(-60,70),
                 2.6,2.9,3.9+rng.random(),rng.randrange(4)*90)
        for j in range(5):
            rock('Crag',1220+side*42,-220+j*297,290,3.3,3,4.4,j*90)
        rock('Crag',675,-378,131,2.9,2.45,2.9,17)
        rock('Spire',392,-570,133,1.2,1.6,2.65,10)
        rock('Shelf',585,-226,5,2.7,1.87,1.22,12)
        rock('Crag',825,-40,120,1.95,2.1,2.63,35)
        rock('Shelf',865,205,13,1.95,1.7,1.5,-20)
        # The ceiling breaks into staggered stalactites around the aperture.
        for k in range(5):
            rock('Spire',103+k*141,-558+32*k,764+(-56 if k%2 else 62)+side*37,
                 1.2+k*.16,1.8,2.5+k*.12,11*k,180)
        rock('Crag',350,-732,776,5.25,3.4,2.1,0)
        for k in range(7):
            x=264+k*100
            y=-329+k*58+side*20
            size=rng.uniform(.48,1.14)
            rock('Outcrop',x,y,15*size,size,1.3*size,1.45*size,k*55)
        # Near silhouettes stay outside the first spawn on each flank.
        rock('Outcrop',714,438,32,1.34,1.5,2.5,10)
        rock('Spire',745,505,47,.83,1.3,1.37,0)
        rock('Lip',547,678,8,1.5,1.35,1.55,0)
        for i,(x,y,z,s) in enumerate([(702,311,floor,1.1),(616,310,floor,.56),(520,-60,floor,.8),
                                      (488,-69,floor,.53),(304,-275,floor,.79),(653,587,floor,1.28),
                                      (472,651,floor,.77),(429,674,floor,.45),(211,-510,floor,.66)]):
            card(('SilkBells','SilkHoney','SilkLantern')[(i+side)%3],
                 x*side,y+side*17,z-.65,s*(1+.12*side),(1.6,1.27,.91,1))
        amber=(1.,.38,.078)
        light('Amber',side*666,329,81,amber,7300,413)
        light('Honey',side*483,-93,92,amber,4900,350)
        light('Blue rim',side*634,-92,380,(.23,.65,.84),23600,747)
        # Decorative sprite webs have no collision, input or encounter behaviour.
        for i,(x,y,z,w) in enumerate([(568,-391,239,365),(864,42,281,291),(366,-570,412,297)]):
            kind=('WebVeil','WebOrb','WebTorn')[(i+side)%3]
            image=asset(art+'S_DH_'+kind)
            card(kind,side*x,y,z+side*23,w*image.get_editor_property('pixels_per_unreal_unit')/64,
                 (.44,.61,.72,1))
    for x,y,z,s in [(-210,-823,76,1.4),(-106,-904,143,1.9),(221,-863,117,1.6),(126,-920,50,.92)]:
        stone('Spire',x,y,z,s,s,s*1.1)
    for x,y,z in [(-134,-707,481),(-98,-703,486),(94,-716,474)]:
        a=spawn(u.Emitter,'Grotto sandfall',at(x,y,z),folder+'Light')
        c=a.get_component_by_class(u.ParticleSystemComponent)
        c.set_template(asset(art+'P_DH_SilkSandfall'))
        c.set_editor_property('auto_activate',True)
        c.set_editor_property('ld_max_draw_distance',3600.)
    light('Cleft',0,-715,255,(.13,.83,1.),63800,915)
    light('High ledge',-67,-296,563,(.46,.78,1.),36700,1060)
    light('Footlight',0,298,344,(1.,.74,.49),21100,875)
    light('Left',-418,443,230,(1.,.65,.32),9800,500)
    light('Right',418,443,230,(1.,.65,.32),9800,500)
    # The surface sky is still present when the chamber streams in. Cap the
    # roof and back the cracks between crags, including behind the orbit camera.
    for i in range(-4,5):
        stone('Crag',i*332,-235,943+rng.randint(-55,55),4.8,6.8,2.2,i*90,180,'Vault')
        stone('Crag',i*350,1690,339,4.9,3.1,5,i*90,0,'Vault')
    for i in (-1,1):
        stone('Crag',i*1034,12,680,5.8,5.8,3.3,0,180,'Vault')
        stone('Spire',i*729,-134,715,2.4,2.7,2.55,15*i,180,'Vault')
    for x,y,z,w,d,h in [(0,0,1170,40,40,1), (0,-1810,425,40,1,15),
                        (0,1950,425,40,1,15),(-1820,0,425,1,40,15),(1820,0,425,1,40,15)]:
        backing=stone('Floor',x,y,z,w,d,h,group='Vault')
        backing.static_mesh_component.set_material(0,asset(art+'M_DH_SilkShale'))
