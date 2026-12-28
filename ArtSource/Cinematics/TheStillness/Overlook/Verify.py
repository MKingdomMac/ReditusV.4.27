from pathlib import Path
import struct, json,sys
out=Path(__file__).parent
def verts(k):
 return [p for p in struct.iter_unpack('<7f4B',(out/(k+'.tri')).read_bytes())]
g={(int(p[0]),int(p[1])):p[2] for p in verts('Summit')}
def ground(x,y):
 a=int(x//10)*10;b=int((y+300)//8)*8-300
 u=(x-a)/10;v=(y-b)/8
 return g[a,b]*(1-max(u,v))+g[a+10,b+8]*min(u,v)+g[a+10,b]*max(0,u-v)+g[a,b+8]*max(0,v-u)
for x,y,z in json.loads((out/'posts.json').read_text()):
 dep=ground(x,y)-z+14
 print("Post (%d,%d) embedded %.1f cm"%(x,y,dep))
 assert dep>11.
q=verts('OldOak')
x=min(a[0] for a in q)*.53+max(a[0] for a in q)*.47
y=q[0][1]
dep=ground(x,y)-min(a[2] for a in q)
print("Old oak embedded %.2f cm"%dep)
assert dep>=8.
print('seated: ground',ground(20,5),'heel',1-12*2.04)
for path in out.glob('*.tri'):
 a=verts(path.stem)
 assert all(-100000<t<100000 for p in a for t in p)
 assert len(a)%3==0 and len(a)>0
print('Geometry passed')
