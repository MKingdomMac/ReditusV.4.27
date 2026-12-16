"""Swept pipe sections with continuous reflection bands and pixel-cut timber."""
from math import pi, sin, cos, acos, tan
from mathutils import Vector, Matrix
from foundry_art import profiles, plank_uv, metal_uv

def board(poly,x,y,z,width,height,angle,style):
    w,left,right=profiles[style]
    h=len(left)
    xf=Matrix.Rotation(angle,3,'Y')
    center=Vector((x,y-.046,z))
    def flat(i,j,d=0):
        return center+xf@Vector(((i/w-.5)*width,d,(.5-j/h)*height))
    # Opaque row strips. No opacity mask or floating 3D nail geometry.
    for row,(l,r) in enumerate(zip(left,right)):
        r=w-r
        coords=[(l,row+1),(r,row+1),(r,row),(l,row)]
        tex=[plank_uv(style,i,j) for i,j in coords]
        poly([flat(*p) for p in coords],'plate',tex)
        poly([flat(*p,.019) for p in reversed(coords)],'plate',tex[::-1])
        # Only the exposed steps get an edge. Keep the outline dark.
        def edge(a,b):
            poly([flat(*a),flat(*a,.019),flat(*b,.019),flat(*b)],'ink')
        edge((l,row),(l,row+1))
        edge((r,row+1),(r,row))
        if not row:edge((r,row),(l,row))
        if row==h-1:edge((l,row+1),(r,row+1))
        if row:
            a,b=left[row-1],w-right[row-1]
            if l!=a:edge((a,row),(l,row))
            if r!=b:edge((r,row),(b,row))

def swept(poly,points,r,metal):
    # Round the route without changing its endpoints. Use a transported frame
    # so reflected bands follow a bend, including turns into a wall.
    path=list(map(Vector,points))
    seg=[q-p for p,q in zip(path,path[1:])]
    dirs=[v.normalized() for v in seg]
    frame=Vector((0,-1,0))
    k=next((i for i,v in enumerate(dirs) if abs(v.y)<.1),0)
    if abs(dirs[k].y)>.98:frame=Vector((0,0,1))
    frame=(frame-frame.dot(dirs[k])*dirs[k]).normalized()
    for j in range(k,0,-1):frame=dirs[j].rotation_difference(dirs[j-1])@frame
    sections=[(path[0],dirs[0],frame)]
    for k,corner in enumerate(path[1:-1]):
        before,after=dirs[k:k+2]
        turn=acos(max(-1,min(1,before.dot(after))))
        axis=before.cross(after).normalized()
        offset=min(1.79*r*tan(turn/2),seg[k].length*.58,seg[k+1].length*.58)
        radius=offset/tan(turn/2)
        assert radius>r and offset<=seg[k].length*.58+1e-5
        start=corner-before*offset
        center=start+axis.cross(before)*radius
        for step in range(7):
            rot=Matrix.Rotation(turn*step/6,3,axis)
            sections.append((center+rot@(start-center),rot@before,rot@frame))
        frame=rot@frame
    sections.append((path[-1],dirs[-1],frame))
    n=16 if r<.14 else 24
    def ring(section,size):
        pt,d,f=section
        side=d.cross(f)
        # Move the sky reflection towards the upper left on straight stock.
        phase=.50*side.dot(Vector((-.78,0,.83)))
        return [pt+size*(cos(a)*f+sin(a)*side)
                for a in (phase+2*pi*(i/n-.5) for i in range(n))]
    def bridge(a,b,finish,u,v):
        for i in range(n):
            j=(i+1)%n
            uv=[metal_uv(finish,s,t) for s,t in [(u,i/n),(u,(i+1)/n),(v,(i+1)/n),(v,i/n)]]
            poly([a[i],a[j],b[j],b[i]],'caution',uv)
    def cap(verts):
        poly(verts,'iron',[(.5+.36*cos(2*pi*j/n),.5+.36*sin(2*pi*j/n)) for j in range(n)])
    def collar(pt,d,f):
        a=None
        # Dark joint, bevel, sunlit bronze lip, recessed centre, lip, bevel.
        trim='brass' if metal=='copper' else 'copper'
        for h,rad,finish,lo,hi in [
           (-.65,.96,metal,0,.02),(-.58,1.19,metal,.01,.05),
           (-.42,1.30,'brass',.12,.26),(-.27,1.30,'brass',.45,.53),
           (-.18,1.22,trim,.98,1),(.24,1.22,trim,.42,.62),
           (.31,1.31,trim,0,.03),(.49,1.31,'brass',.2,.3),
           (.58,1.14,trim,.74,.83),(.64,.96,metal,.98,1)]:
            b=ring((pt+d*h*r,d,f),rad*r)
            if a:bridge(a,b,finish,lo,hi)
            a=b
    first=ring(sections[0],r)
    cap(first[::-1])
    a=first
    dist=0
    for s,t in zip(sections,sections[1:]):
        p,d,f=s
        length=(t[0]-p).length
        assert length>.0001
        b=ring(t,r)
        if d.dot(t[1])>.9999:
            # Long, quiet glints along the barrel, narrower glints on the bends.
            span=min(.89,.16+length/(r*24))
            bridge(a,b,metal,.058,.058+span)
            if length>3.8*r:
                for end in (.78*r,length-.78*r):collar(p+d*end,d,f)
                if length>24*r:
                    for j in [1,2]:collar(p+d*(length*j/3),d,f)
                elif length>14*r:collar(p+d*length*.51,d,f)
        else:
            bridge(a,b,metal,.264+dist,.264+dist+.043)
            dist=(dist+.043)%.516
        a=b
    cap(a)

