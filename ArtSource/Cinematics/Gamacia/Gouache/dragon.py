from pen import *
shadow='34577a'

def join(x,y,u):
    return x+(y-x)*u

def crown(b,a):
    u=a.turn
    # Horns fan out from the centre ridge in the front drawing.
    profile=[(295,77,34,.65),(282,62,30,.6),(268,60,16,.85),(249,55,-1,1),(225,54,-14,1),(207,63,-32,1),(192,80,-50,.91),(187,102,-65,.83),(183,116,-74,.67)]
    full=[(307,89,85,.55),(300,74,71,.65),(288,62,51,.75),(270,54,32,.93),(250,51,16,1.05),(230,54,2,.93),(212,62,-20,.75),(200,74,-41,.65),(193,89,-54,.55)]
    for side,face in zip(profile,full):
        x,y,r,s=[join(m,n,u) for m,n in zip(side,face)]
        h=b.move(x,y,r,s)
        h.outline(grad(-15,-8,8,-16,'7a5d64','cc9473','f6db9f','fff9d9'),'M-11 2 Q-6 -14 -15 -46 Q3 -31 10 -1 Q7 7 -11 2Z',1.15)
        h.shape('896469','M-14 -44 Q-5 -25 -2 -9 L-3 -18 Q2 -6 7 -3 L8 3 -10 2 Q-5 -16 -14 -44Z')
        h.shape('f4c487','M-11 -39 Q-3 -27 -1 -16 L-5 -23Z')
        h.line('634556',.65,'M-9 -6 Q-6 -9 -1 -9 M-8 -3 Q-4 -6 2 -6 M-8 -17 L-6 -10')
        h.line('fff4c9',.9,'M-13 -43 Q1 -25 6 -11')
        h.pop()
    # Gills at the jaw taper towards the neck.
    for k in (-1,1):
        w=1 if k<0 else u
        for i in range(5):
            x=join(179+3*i,189+4*i,u) if k<0 else join(280,311-4*i,u)
            h=b.move(x,91+10*i,k*(-4*i-3*sin((a.n-i*2)*.16)),.91-i*.05)
            h.c.scale(-k*(.1+.9*w),1)
            h.outline(shadow,'M0 -7 Q-5 6 -23 14 Q-9 15 -4 13 L-7 17 Q7 14 14 0 L11 -6Z')
            h.shape('6396ae','M-18 13 Q-7 10 -2 3 L7 3 Q-1 12 -18 13Z')
            h.line('9bdbde',.65,'M-18 13 Q-7 8 -5 6')
            h.pop()

def mandible(b,a):
    # Both lips follow these control points. Only the lower jaw moves on the exhale.
    t=a.snout
    gap=.7+1.73*a.jaw
    j=Brush(b.c,t)
    j.outline(grad(222,110,220,162+gap,'cb947c','ffe7bb','ebc097','945f60'),
        f'M178 99 Q173 {134+gap*.12} 198 {143+gap*.2} Q213 {150+gap*.28} 236 {146+gap*.36} C259 {142+gap*.52} 285 {157+gap*.85} 302 {157+gap} Q321 {157+gap} 321 {131+gap*.96} L313 110 236 95Z',1.25,
        alt=f'M188 99 Q187 {126+gap*.1} 202 {136+gap*.4} Q214 {144+gap*.7} 223 {150+gap*.8} C234 {158+gap} 266 {158+gap} 277 {150+gap*.8} Q313 {132+gap*.3} 312 106 L300 99 220 95Z')
    q=b.move(0,gap*.69)
    q.amt=t
    q.shape('99675e','M180 113 Q182 135 204 138 Q222 142 240 140 Q259 140 274 148 Q302 159 313 149 L304 156 Q293 160 254 148 Q242 144 225 147 Q180 151 180 113Z',
            alt='M193 117 Q203 134 221 139 Q231 146 243 148 Q269 152 278 143 Q289 142 295 137 L278 148 Q268 156 250 155 Q232 155 220 147 Q197 133 193 117Z')
    q.line('fff1bf',1.47,'M319 137 Q317 152 305 155',alt='M305 123 Q300 132 281 144')
    q.shape('fff1cd','M195 115 L203 116 Q213 119 221 117 L238 123 Q247 124 255 130 L215 124 206 130Z',alt='M205 123 L214 126 Q225 136 232 137 L250 142 Q262 143 277 138 L250 148 238 145Z')
    q.line('9a6c63',.61,'M188 119 L195 124 201 124 M201 131 Q209 129 214 135 M217 118 Q229 121 231 125 M257 133 L269 138 275 137 M278 142 L291 145',alt='M200 124 L208 130 213 131 M219 136 Q225 136 229 141 M232 140 Q239 140 242 144 M261 145 L271 143 279 138 M283 135 L290 131')
    q.line('a26e67',.56,'M192 120 Q196 122 196 125 M217 120 L220 122 223 121 228 125 M233 135 Q240 131 249 137 M268 141 L277 142',alt='M204 126 Q210 127 211 131 M218 134 L221 135 224 135 227 137 M248 149 Q255 149 264 145 M280 136 L286 133')
    q.line('82595a',.45,'M191 127 L195 131 M193 127 L197 130 M226 139 L230 138 M228 141 L234 139',alt='M205 130 L209 134 M209 131 L213 135 M234 146 L239 147 M240 148 L246 148')
    q.pop()
    j.outline('452337',f'M186 101 L319 109 321 {133+gap} Q316 {138+gap} 302 {135+gap} C276 {129+gap*.83} 247 {112+gap*.5} 221 {111+gap*.26} Q198 108 186 101Z',.86,
        alt=f'M192 107 L308 108 300 116 Q284 {125+gap*.55} 274 {130+gap*.72} C264 {136.5+gap*.78} 236 {136.5+gap*.78} 226 {130+gap*.72} Q215 {125+gap*.55} 192 107Z')
    j.shape('995461',f'M225 111 Q253 108 314 {135+gap} Q303 {137+gap} 280 {126+gap}Z',alt=f'M221 120 Q250 116 279 120 Q250 {142+gap*.64} 221 120Z')

    side=[(208,106,1.4,4),(222,107,1.7,5.3),(237,110,3.5,10),(248,112,1.9,5.7),(259,115,2.2,6.7),(272,120,3.4,9),(284,125,2.2,7),(297,130,2,6),(309,133,2.7,7),(319,132,1.6,4.5)]
    front=[(204,118,1.6,4),(213,122,1.7,5),(221,127,3.25,8.8),(232,131,1.8,4.7),(244,133,1.9,4.6),(256,133,1.9,4.6),(268,131,1.8,4.7),(279,127,3.25,8.8),(287,122,1.7,5),(296,118,1.6,4)]
    for i,(v0,v1) in enumerate(zip(side,front)):
        x,y,w,l=[join(p,q,t) for p,q in zip(v0,v1)]
        e=b.move(x,y-2,join(6,2*(i-4.5),t))
        e.outline('fff0cf',f'M{-w} -1 L{w} -1 Q{w} {l*.36} .12 {l+2} Q{-w} {l*.66} {-w} -1Z',.77)
        e.shape('bb8274',f'M{-w} -1 L{w} -1 {w-.15} 3 -.43 2.7 .1 {l+1} Q{-w} {l*.5} {-w} -1Z')
        e.pop()

def fans(b,a,other):
    u=a.turn
    for i,(x,y,l,r) in enumerate([(169,48,42,14),(162,65,53,7),(157,81,63,3),(170,103,49,-13)]):
        bend=r+1.85*sin(a.n*.15-i)*sin(a.n*pi/66)
        if other:
            extent=ease(.24,.975,u)
            if extent<.001:continue
            x=join(310,500-x-8,extent)
            h=b.move(x,y,-bend,l/60*extent)
            h.c.scale(-1,1)
        else:
            h=b.move(x+8*u,y,bend,l/60)
        h.outline(grad(4,1,3,13,'93ced7','427ca2','284866'), 'M0 -1 Q12 6 25 2 Q42 -1 57 9 Q37 9 34 15 Q19 16 0 -1Z',1)
        h.shape('9bdbdb','M4 1 Q22 9 43 5 Q33 6 27 10 Q10 6 4 1Z')
        h.line('fff1c3',1,'M2 0 Q7 3 16 3')
        h.line('316383',.68,'M17 9 Q33 8 42 6')
        h.pop()

def face(b,a):
    u=a.turn
    t=a.snout
    d=Brush(b.c,t)
    side='M181 107 Q205 104 222 107 C245 108 260 115 271 119 Q302 134 315 134 Q320 134 322 132'
    front='M185 108 Q205 118 221 127 C230 132 239 133 250 133 Q266 133 279 127 Q296 118 315 108'
    outline=side+' Q330 106 315 99 Q307 84 307 75 Q307 62 278 56 Q256 44 233 47 Q197 47 182 69 Q169 87 181 107Z'
    pose=front+' Q318 103 317 96 Q318 84 313 73 Q301 54 272 48 Q250 42 228 48 Q199 54 187 73 Q178 88 185 108Z'
    d.outline(grad(259,46,246,131,'8fced0','479dbe','376f99','263c60'),outline,1.35,alt=pose)
    d.mask(outline,pose)
    d.shape('285475','M155 67 Q208 94 237 85 L262 99 317 89 340 102 332 144 150 133Z',alt='M166 71 Q200 94 230 85 L250 102 270 85 333 71 328 144 157 144Z')
    d.shape('72b9cf','M268 58 Q283 62 313 68 L318 92 302 86 289 82Z',alt='M250 52 Q289 52 320 79 L318 99 284 85 258 78Z')
    cheek(b,a,False)
    cheek(b,a,True)
    d.line('ffefc9',1.7,'M295 63 Q307 68 311 83 M318 101 Q328 112 321 132',alt='M287 55 Q308 66 314 78 M315 89 Q319 100 314 107')
    d.pop()
    fans(b,a,True)
    d.mask(outline,pose)
    eye(b,a,other=True,brow=False)
    d.pop()
    eye(b,a,other=True,brow=True)
    fans(b,a,False)
    eye(b,a)
    d.mask(outline,pose)
    bridge(b,a)
    nose(b,a)
    d.shape('223d60',side+' L319 128 Q298 127 273 115 Q231 99 181 104Z',
            alt=front+' L308 107 Q274 125 250 127 Q226 125 192 107Z')
    d.pop()
    d.line('292438',1.34,side,alt=front)

def cheek(b,a,other):
    u=a.turn
    if other:
        p=b.move(320-6*u,0)
        p.c.scale(-(.25+.75*u),1)
    else:
        p=b.move(176+10*u,0)
        p.c.scale(1.42-.42*u,1)
    p.shape('488fb1','M-5 95 Q3 81 19 80 L34 95 Q52 102 59 120 L38 116 Q22 106 -1 105Z')
    p.shape('86ccd1','M-4 94 L16 84 28 95 29 101 20 98 16 101 13 96 4 99Z M24 99 Q37 94 44 103 L50 113 37 107 39 111Z')
    p.shape('346284','M-3 103 L9 99 7 103 Q17 97 20 99 L19 102 Q37 101 45 114 Q20 104 5 107Z')
    p.line('324f71',.71,'M1 94 L7 90 10 91 M10 88 L15 86 20 87 M4 104 L14 102 12 106 17 105')
    for x,y,w in [(0,90,7),(7,87,6),(9,94,8),(18,96,7),(23,102,9),(32,101,7),(37,108,9),(1,99,6)]:
        p.shape('4389a9',f'M{x} {y} Q{x+w*.5} {y-3} {x+w} {y+2} L{x+w*.45} {y+4}Z')
        p.line('2c536d',.51,f'M{x} {y+1} Q{x+w*.24} {y+5} {x+w*.54} {y+4} L{x+w} {y+2}')
        p.line('abe1dc',.87,f'M{x+1} {y} L{x+w*.48} {y-1}')
    p.line('f5e6c1',.72,'M3 91 L7 89 M17 94 L23 96 M27 99 L33 98')
    p.line('2d5779',.49,'M21 96 L26 97 29 100 M30 101 L27 104 M38 108 L41 107 45 110')
    p.line('8bced0',.75,'M31 106 L34 108 M38 104 L43 107')
    p.pop()

def eye(b,a,other=False,brow=None):
    u=a.turn
    h=a.lid
    if other:
        e=b.move(293.3-7.3*u+4.5*sin(u*pi),79.4+4.6*u,-2-6*u)
        e.c.scale(-(.425+.485*u),.873+.037*u)
    else:
        e=b.move(239-25*u,80+4*u,2+6*u,1-u*.09)
    if brow is not True:
        socket(e,a,other)
    if brow is False:
        e.pop()
        return
    y=(1-h)*3.7
    e=e.move(0,y,-2*h)
    e.outline(grad(-9,-29,-11,3,'9fd5d9','579fc0','326189'),'M-47 -28 Q-28 -24 -19 -26 Q-27 -29 -30 -35 Q-16 -30 -8 -30 Q9 -30 19 -17 Q28 -8 32 4 Q29 13 17 9 C7 4 5 -12 -10 -11 Q-21 -11 -33 -7 L-27 -13 Q-41 -14 -47 -22 L-38 -20Z',.93)
    e.shape('306284','M-40 -21 Q-10 -23 0 -15 Q10 -13 16 -4 L13 -10 Q25 -3 26 7 Q18 11 9 -2 Q2 -16 -28 -10 L-23 -14Z')
    e.shape('a0e3de','M-33 -25 C-9 -27 11 -22 18 -10 Q11 -15 1 -16 L7 -14 Q-5 -19 -16 -19 L-9 -21Z')
    e.shape('fff4d6','M-17 -26 Q0 -28 12 -19 L5 -21Z')
    e.line('283c5b',.76,'M-43 -20 Q-33 -15 -27 -15 M-14 -16 Q2 -18 10 -9 M-17 -27 L-5 -26 M22 -8 Q25 -2 26 0')
    e.line('6198ad',.53,'M-12 -22 L-6 -22 M-15 -21 L-10 -21 M-2 -23 L5 -20')
    if other:
        e.line('fff1cc',1.45,'M-46 -27 Q-30 -23 -19 -25 M-28 -34 Q-16 -29 -8 -29 M-45 -21 Q-40 -15 -29 -14')
    e.pop();e.pop()

def socket(e,a,other):
    h=a.lid
    # Both lids meet along the same arc, including the last sliver of the blink.
    x=(-.55-.85*a.gaze) if other else a.gaze-.12
    lower=12.2+2.8*h
    upper=lower-25.7*h
    arc=f'M-15 -1 Q-2 {upper} 13 6'
    rim=f'M-15 -1 Q-2 {lower} 13 6'
    e.shape('284665','M-23 -8 L-6 -19 12 -9 19 9 Q14 16 2 14 L-10 11 -5 9 Q-14 7 -17 1Z')
    e.shape('385e80',f'M-18 -3 Q-4 -12 15 -2 L16 7 Q-2 {lower+4} -18 -3Z')
    if h>.01:
        e.mask(arc+f' Q-2 {lower} -15 -1Z')
        e.shade(grad(0,-5,0,11,'903638','de762e','fed45f','ffe9a3'))
        e.dot('f4a634',x,0,8,10)
        e.shape('fff097',f'M{x-7} 4 Q{x} 7 {x+7} 1 Q{x+5} 10 {x-1} 10Z')
        # The eye openings slope into the bridge. Keep the slit pupils parallel.
        slant=math.tan(radians(2+6*a.turn))
        if other: slant*=(.873+.037*a.turn)/(.425+.485*a.turn)
        e.shape('291b30',f'M{x-12*slant} -9 Q{x+4.7-3*slant} 0 {x+6*slant} 9 Q{x-4.7-3*slant} 0 {x-12*slant} -9Z')
        e.shape('51233b',f'M-18 -9 L14 -8 16 6 Q-2 {upper+6} -19 1Z',a=.43)
        side=-1 if other else 1
        e.dot('fffbed',x+side*2.65,3.98+side*.36,1.32,1.05)
        e.dot('fff5b7',x-side*3.3,5.6,.83,.53)
        e.pop()
    e.line('20233b',1.15,rim)
    e.line('25304a',.89,'M-15 4 Q-9 13 5 12 M6 12 L14 10 M15 7 L21 12')
    e.line('9acecb',.87,'M-7 10 Q-3 12 3 11')
    e.shape('26354f',f'M-15 -1 L-22 -6 Q-4 -15 13 -3 L17 9 13 6 Q-2 {upper} -15 -1Z')
    e.line('18233b',1.68,arc)
    e.line('1c2842',1.08,'M-15 -1 L-19 -4 M13 6 L16 8')
    e.line('263852',.62,'M-17 2 L-14 5 M-16 2 L-13 4 M9 10 L17 9')

def bridge(b,a):
    d=Brush(b.c,a.snout)
    d.outline(grad(265,43,262,112,'a2e5df','65b4cf','36769e','34587c'),
        'M229 42 Q245 48 257 45 L262 48 Q296 51 301 73 L307 87 Q310 92 314 101 L317 110 Q301 117 274 106 L257 93 263 87 Q268 78 255 65 Q245 56 229 42Z',.88,
        alt='M231 44 Q240 45 250 39 L259 42 Q271 43 266 63 L260 83 Q261 92 271 101 L272 110 Q249 126 228 110 L229 101 240 83 Q239 72 234 62 Q230 49 231 44Z')
    d.shape('285379','M244 53 Q278 67 280 85 L276 80 281 91 300 101 Q282 99 278 96 L265 88 Q269 74 244 53Z',
        alt='M233 52 Q246 68 245 82 L241 79 245 90 251 100 Q242 98 240 96 L237 91 Q242 82 233 52Z')
    d.shape('86cdd3','M257 54 Q273 57 284 68 L278 65 283 76 270 63Z M289 77 Q297 82 300 93 L293 92Z',
        alt='M241 48 Q255 46 261 54 L255 53 253 66 247 59Z M255 74 Q256 81 259 91 L252 86Z')
    d.line('fcf1c1',1.33,'M264 53 Q290 57 296 68 M299 76 L302 84',alt='M246 48 Q258 46 263 53 M262 57 L259 68')
    d.line('386283',.77,'M264 54 L272 61 278 62 Q285 72 290 73 L296 73 M288 69 L290 74 287 82 M278 79 L292 88 301 87 M273 89 L285 96',alt='M237 52 L245 60 250 64 Q254 60 256 58 L262 55 M250 64 L250 70 247 73 M242 74 L250 81 258 75 M244 88 L250 92')
    d.line('b8ede1',1.13,'M268 60 L277 67 M285 68 L288 71 M292 84 L298 88 M271 85 L275 86 M281 94 L286 96',alt='M242 60 L249 66 M255 61 L253 63 M253 79 L257 76 M243 78 L247 81 M249 94 L257 88')
    d.shape('4387a9','M257 92 Q279 98 300 111 L321 119 318 135 Q297 129 273 119 L259 109Z',alt='M239 88 Q250 100 261 88 L281 107 270 129 Q250 140 230 129 L219 107Z')

def nose(b,a):
    t=a.snout
    # The wings of the nose share a centre and tip, with independent perspective.
    x=join(315,250,t)
    for right in (True,False):
        h=b.move(x,join(116,115,t),0)
        h.c.scale(-(.36+.64*t) if right else (1.24-.24*t),1.)
        h.shape(grad(-12,-18,-15,19,'95d9dc','539ec3','35698a','294e72'),
            'M-35 -5 Q-28 -20 -15 -16 Q-6 -14 0 -5 L2 16 Q-20 17 -32 4Z')
        h.shape('33638b','M-36 -5 Q-27 2 -18 3 L-23 3 Q-16 9 -9 10 L-12 7 -2 12 1 17 Q-18 17 -36 5Z')
        h.line('283653',.9,'M-35 -5 Q-28 -19 -17 -16 Q-10 -15 -6 -11')
        h.shape('265072','M-31 -6 Q-17 -15 -9 1 L-8 4 -16 0 Q-27 1 -31 -6Z')
        h.shape('18273b','M-25 -7 C-18 -10 -12 -4 -10 1 Q-17 -2 -23 -2 Q-27 -3 -25 -7Z')
        h.line('b4efdf',1.19,'M-30 -9 Q-24 -17 -17 -13 M-23 -3 Q-19 1 -14 1')
        h.line('3b6181',.56,'M-8 -6 L-6 -2 -4 -3 M-34 0 L-29 4 -26 4 M-17 6 L-12 10')
        h.line('92d6d9',.89,'M-30 1 L-27 3 M-5 4 L-8 6 M-11 8 L-8 9')
        if right:h.line('fff4cb',1.64,'M-34 -6 Q-26 -18 -17 -15')
        h.pop()
    d=Brush(b.c,t)
    d.shape('569bbe','M310 106 Q316 111 316 121 L314 125 309 115Z',alt='M243 104 Q250 111 257 104 L250 119 246 116Z')
    d.line('3d6281',.65,'M307 108 Q312 112 314 119 L313 123',alt='M244 109 Q250 117 256 109 L257 108')
    d.line('98dcd6',.84,'M310 113 L312 116',alt='M246 114 L250 117')

def dragon(b,a):
    # Separate arcs for the temple and the nose as the head turns.
    from copy import copy
    a=copy(a)
    u=a.turn=key(a.n,(0,.987),(11,.946),(17,.999),(33,0),(42,.024),(62,0))
    a.snout=u-.36*u*(1-u)
    h=b.move(a.facing-6*u,a.lift,a.pitch-4.1*u,a.scale,239,103)
    crown(h,a)
    mandible(h,a)
    face(h,a)
    h.pop()

