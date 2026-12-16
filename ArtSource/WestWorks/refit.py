"""Additional fixed details on pre-existing western Heremus silhouettes."""
from math import sin,cos,pi
from mathutils import Matrix

def fit(name,box,tube,beam,line,cyl,valve):
    def flange(x,y,z,r):
        def disk(lo,hi,rad,metal,n=24):
            tube((x,y-lo,z),(x,y-hi,z),rad,metal,n)
        disk(0,.27*r,r,'iron')
        disk(.25*r,.36*r,.94*r,'brass')
        disk(.33*r,.39*r,.78*r,'ink')
        disk(.38*r,.52*r,.63*r,'copper')
        for j in range(8):
            a=j*pi/4
            xx=x+.83*r*cos(a)
            zz=z+.83*r*sin(a)
            tube((xx,y-.35*r,zz),(xx,y-.46*r,zz),.088*r,'steel',6)
    if name=='Derrick':
        # Cockpit, window muntins, louvered gearbox and gabled rivet plates.
        for x in [-.319,.153,.692,1.09]:
            box(x,-1.223,3.325,.058,.084,1.151,'strut')
        for z in [2.796,3.574,3.838]:
            box(.39,-1.233,z,1.497,.089,.057,'iron')
        for x in [-.341,1.123]:
            for y in [-.743,-.19,.394]:
                box(x,y,3.334,.07,.056,1.11,'strut')
            for z in [2.79,3.572,3.846]:
                box(x,-.38,z,.068,1.72,.061,'steel')
        box(.39,-1.24,3.878,1.761,.343,.06,'copper')
        box(.506,-1.157,2.087,.876,.076,.769,'iron')
        for j in range(7):
            box(.508,-1.216,1.78+.097*j,.761,.105,.048,'steel',Matrix.Rotation(.34,3,'X'))
        for y in [-1.04,1.04]:
            for j in range(6):
                x=-.96+j*.667
                z=3.071+j*.67
                box(x,y,z,.264,.062,.245,'iron',Matrix.Rotation(.785,3,'Y'))
                tube((x,y-.06,z),(x,y+.06,z),.068,'brass',8)
        for s in [-1,1]:
            flange(3.6,-1.20 if s<0 else 1.305,7.02,.215)
        for j in range(14):
            x=1.416*sin(pi*j/7)
            y=1.416*cos(pi*j/7)
            box(x,y,1.151,.102,.092,.133,'iron',Matrix.Rotation(-j*pi/7,3,'Z'))
        for z in [.19,.781]:
            box(0,-1.472,z,2.59,.112,.12,'strut')
    if name=='Tanks':
        for i,x in enumerate([-2.55,0,2.55]):
            h=[6.86,7.79,5.26][i]
            # Paired sight glass guard rods, blind ports and pressure lines.
            xx=x+.71
            mid=h*.68
            box(xx,-.96,mid,.204,.184,1.245,'iron')
            box(xx,-1.065,mid,.124,.038,1.084,'glass')
            for s in [-1,1]:
                cyl(xx+s*.096,-1.084,mid-.538,.024,1.076,'brass',10)
                box(xx,-1.052,mid+s*.55,.261,.164,.097,'copper')
            for j in range(6):
                box(xx-.028,-1.09,mid-.35+.126*j,.069,.024,.022,'white')
            flange(x-.51,-1.229,2.104+.172*i,.167)
            flange(x+.154,-1.087,1.56,.201)
            tube((x+.154,-1.145,1.56),(x+.154,-1.295,1.56),.086,'steel')
            for a in [-.68,.68]:
                cyl(x+a,-.94,.17,.082,.411,'iron')
            for j in range(2):
                yy=-1.202-j*.061
                line([(x+.22,yy,h*.67-.25),(x+.22,yy,h*.5+.52),(x-.084-j*.09,yy,h*.5+.52),(x-.084-j*.09,yy,h*.5+.095)],.027,'brass')
    if name=='WaterTower':
        # A drain, a broken access step, short side braces and paired splice plates.
        for s in [-1,1]:
            for z in [.826,3.098]:
                box(1.07*s,-1.197,z,.338,.068,.298,'iron')
                for off in [-.084,.084]:
                    tube((1.07*s+off,-1.213,z),(1.07*s+off,-1.264,z),.041,'brass',6)
            for j in range(6):
                box(s*1.609,-1.37+.539*j,3.555,.148,.098,.265,'iron')
        line([(-.651,-1.08,4.351),(-.651,-1.485,4.351),(-.651,-1.485,3.958),(-.28,-1.485,3.958),(-.28,-1.485,3.407)],.052,'steel')
        flange(-.651,-1.168,4.351,.153)
        for j in range(12):
            a=j*pi/6
            beam((1.637*cos(a),1.637*sin(a),6.978),(.313*cos(a),.313*sin(a),7.729),.041,'iron')
    if name in ('OreMill','Foundry','Portal'):
        # A substantial boss at each service port and a backing collar at the valve.
        if name=='OreMill':
            for x in [-6.21,-1.58,1.604,6.22]:
                flange(x,-3.851,2.522,.111)
                box(x,-3.853,2.244,.155,.163,.323,'lamp')
                for z in [2.068,2.408]:
                    box(x,-3.856,z,.204,.212,.039,'brass')
        elif name=='Foundry':
            for s in [-1,1]:
                flange(s*.962,-1.052,2.937,.186)
                flange(s*2.402,-1.393,2.183,.176)
                valve(s*2.402,-1.544,2.183,.147)
        else:
            for s in [-1,1]:
                flange(s*4.361,-1.754,2.01,.171)
    if name=='PipeRun':
        for x in [-3.61,0,3.61]:
            for z in [1.46,2.35]:
                box(x,-.497,z,.296,.061,.267,'iron')
                for off in [-.076,.076]:
                    tube((x+off,-.505,z),(x+off,-.539,z),.036,'brass',6)
        flange(-1.49,-.06,2.65,.276)
        valve(-1.49,-.313,2.65,.236)

    if name=='OreMill':
        # Broken gantry, hanging chain, an abandoned flywheel just visible through the gap.
        for z in [5.11,5.38]:
            box(3.02,-1.06,z,5.53,.18,.157,'strut')
        for i in range(10):
            x=.31+i*.535
            beam((x,-1.155,5.09),(x+.273,-1.155,5.36),.072,'steel')
        tube((3.18,-1.93,5.104),(3.18,-2.29,5.104),.255,'iron',24)
        tube((3.18,-2.25,5.104),(3.18,-2.361,5.104),.18,'brass',16)
        for j in range(18):
            a=j*pi/9
            def rim(y,r,t):return (3.18+r*cos(t),y,5.104+r*sin(t))
            if j not in [1,2,3]:
                beam(rim(-2.204,.963,a),rim(-2.204,.963,a+pi/9),.135,'copper')
                beam(rim(-2.302,.963,a),rim(-2.302,.963,a+pi/9),.062,'brass')
            if j%3==0 and j!=3:beam(rim(-2.22,.15,a),rim(-2.22,.96,a),.091,'strut')
        beam((.44,-3.42,6.388),(3.615,-3.784,4.191),.13,'strut')
        for j in range(10):
            x=3.932+.015*j
            z=6.394-.136*j
            if j%2:box(x,-3.716,z,.031,.072,.17,'iron')
            else:
                for s in [-1,1]:
                    box(x+s*.057,-3.716,z,.033,.042,.14,'copper')
                    box(x,-3.716,z+s*.069,.141,.04,.03,'copper')
        # One-sided service riser rounds off into a blind outlet.
        line([(-5.96,-3.878,3.867),(-5.96,-3.878,5.589),(-5.433,-3.878,5.589),(-5.433,-3.524,5.589)],.072,'copper')
        flange(-5.433,-3.536,5.589,.182)
        for idx in range(4):
            box(-5.79+idx*.307,-4.558,3.814,.14,.088,.126,'iron')
    if name=='Foundry':
        # Damaged ridge braces and a crooked exterior vent on the empty bay.
        beam((.695,-1.167,4.052),(2.186,-1.128,4.563),.086,'strut')
        for i in range(7):
            box(-.624+i*.099,-1.111,3.375,.071,.185,.416,'iron',Matrix.Rotation(.14+i*.06,3,'Y'))
        for s in [-1,1]:
            for h in [.75,1.036,1.321,1.607,1.893,2.185]:
                box(s*3.093,.411,h,.146,1.141,.158,'strut',Matrix.Rotation(.35*s,3,'Y'))
            beam((s*3.182,-.221,.732),(s*3.182,1.091,2.38),.092,'copper')

