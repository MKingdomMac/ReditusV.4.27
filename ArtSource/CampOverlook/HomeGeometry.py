# Select just these two exports from the camp builders.
from pathlib import Path
import json
A=Path(__file__).parent
def load(s):return (A/(s+'.py')).read_text(encoding='utf-8-sig')
town=load('Town').split('home(0,True,family=True)')[0]
one={'__file__':str(A/'HomeGeometry.py')}
exec(town+'\nhome(0,True,family=True)\n',one)
over=load('Overlook')
two={'__file__':str(A/'HomeGeometry.py')}
exec(over.split('def rag')[0]+over[over.index('for x in [-176,176]:'):over.index("emit('Shade')")+13],two)
(A/'HomeGeometry.json').write_text(json.dumps(dict(one['meta'],**two['meta'])))

