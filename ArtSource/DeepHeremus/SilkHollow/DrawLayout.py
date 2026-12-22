"""Create the editor's route reference from the saved tile layout."""
import sys,json
from pathlib import Path
from Brood import solve, distance, DETOURS
root=Path(__file__).parent
layout=json.loads((root/'Layout.json').read_text(encoding='utf-8-sig'))
path=Path(sys.argv[1]) if len(sys.argv)>1 else root.parents[2]/'ConceptArt/DeepHeremus/SilkHollow/Layout.svg'
svg=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 820 1344" width="820" height="1344" role="img">',
'<title>Silk Hollow | Deep Heremus</title><desc>Map of the two approaches to the matriarch, with patrols, sandfalls, pits, jump gaps and the webs guarding their walking detours.</desc>',
'<rect width="820" height="1344" fill="#1b1722"/>',
'<g font-family="Segoe UI, sans-serif" fill="#f8e1bd">']
add=svg.append
def text(x,y,words,size=15,color='#f8e1bd',weight=400,anchor='start',spacing=0):
    add(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}" text-anchor="{anchor}" letter-spacing="{spacing}">{words}</text>')
def line(d,color='#56414b',w=1):
    add(f'<path d="{d}" stroke="{color}" stroke-width="{w}" fill="none"/>')
def xy(x,y):return round(410+13*x,2),round(1165-13*y,2)
def dot(x,y,r,c):
    add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" stroke="#201520" stroke-width="1.7"/>')
def web(x,y):
    dot(x,y,7.5,'#30203e')
    line(f'M{x-6} {y}h12m-6 -6v12m-4 -2l8 -8m0 8l-8 -8M{x-4.5} {y}l1.5 -3 3 -1.5 3 1.5 1.5 3 -1.5 3 -3 1.5 -3 -1.5Z','#e5c1ff',1)
def label(x,y,name,sign,dy=0,col='#ffdfae'):
    end=410+sign*221
    line(f'M{x} {y}l{sign*16} {dy}H{end}', '#ae8473')
    text(end+sign*10,y+dy+5,name,16,col,600,'start' if sign>0 else 'end')
def sand(x,y):
    for dx,h in [(-4,4),(0,8),(4,5)]:
        line(f'M{x+dx} {y-7}v{h+7}','#322333',4)
        line(f'M{x+dx} {y-7}v{h+7}','#ffdf89',2)
text(40,39,'DEEP HEREMUS    /    FIELD MAP',13,'#dcab7e',600,spacing=3)
text(38,88,'Silk Hollow',42,'#ffe6be',700)
text(778,47,'Landing to matriarch',16,anchor='end')
d=[distance(solve(layout['walk'],s,j)) for j in (True,False) for s in (-1,1)]
text(778,77,f'{d[0]}–{d[1]} tiles with jumps   /   {d[2]}–{d[3]} on foot',17,'#e1b28e',600,'end')
line('M40 110H780')
for x,y,*_ in layout['edges']:
    a,b=xy(x,y)
    add(f'<rect x="{a-6.5}" y="{b-6.5}" width="13" height="13" rx="2" fill="#483946"/>')
for x,y,h,kind,skin,z in layout['floor']:
    a,b=xy(x,y)
    color={-1:'#835747',0:'#ac7252',1:'#cb9160'}[h]
    add(f'<rect x="{a-6.6}" y="{b-6.6}" width="13.2" height="13.2" fill="{color}"/>')
    if kind!='Floor':
        angle={'UpSouth':180,'UpNorth':0,'UpEast':90,'UpWest':-90}[kind]
        add(f'<path d="M-5 2L0 -2L5 2" transform="translate({a},{b}) rotate({angle})" fill="none" stroke="#e9b17c" stroke-width="2"/>')
for kind,c in [('holes','#ff827b'),('gaps','#8ce6ea')]:
    for x,y in layout[kind]:
        a,b=xy(x,y)
        add(f'<rect x="{a-6}" y="{b-6}" width="12" height="12" fill="#261b28" stroke="{c}" stroke-width="1.4"/>')
for x,y,z in layout['falls']:sand(*xy(x,y))
for k,(name,x,y,pair) in enumerate(layout['sites']):
    a,b=xy(x,y)
    label(a,b,name,1 if x>0 or name in ('Guard','Shelf') else -1,10 if name=='Gallery' else 0)
    dot(a,b,9,'#a63242' if pair else '#352437')
    text(a,b+4,str(1+pair),12,'#fff2d3',700,'middle')
for x,y,name,side,dy in [(13,28,'East alcove',1,0),(12,52,'East hollow',1,0),(-13,52,'West loop',-1,0),(0,75.77,'Matriarch',-1,8),(2,77.17,'Far exit',1,-5),(0,1.188,'Landing',-1,-14),(0,-.27,'Return',1,13)]:
    a,b=xy(x,y)
    label(a,b,name,side,dy,'#94dfce')
    add(f'<path d="M{a} {b-8}l8 8 -8 8 -8 -8Z" fill="#91e3d0" stroke="#221827" stroke-width="2"/>')
for x,y,*_ in DETOURS.values():web(*xy(x,y))
line('M40 1220H780')
for x,t,n,c in [(50,'Solo patrol','1','#352437'),(188,'Pair patrol','2','#a63242')]:
    dot(x,1255,10,c)
    text(x,1259,n,12,'#fff2d3',700,'middle')
    text(x+18,1260,t)
for x,t,c in [(316,'Jump','#8ce6ea'),(409,'Pit','#ff827b')]:
    add(f'<rect x="{x}" y="1248" width="13" height="13" fill="#261b28" stroke="{c}" stroke-width="2"/>')
    text(x+24,1260,t)
sand(490,1255)
text(509,1260,'Sandfall')
web(610,1255)
text(628,1260,'Webbed detour')
text(40,1307,'Each patrol has four points. Pale dirt marks higher ground. Each tile spans 2.4 m.',16,'#d4af97')
add('</g></svg>')
path.write_text('\n'.join(svg),encoding='utf8')
