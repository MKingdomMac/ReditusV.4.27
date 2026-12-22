from crest import *
from armor import *
from scene import *
def frame(n,save=False):
    a=Act(n)
    head,eye,jaw=skull(a)
    body=platebody(a)
    shield,spark=crystal(a)
    bg,x,y=scenery(n)
    sky=haze(bg,x,y,n)
    head,body,shield=map(np.array,(head,body,shield))
    rgb=lighting(n,head,body,shield,spark,eye,y)
    mask=(head>0)|(body>0)|(shield>0)
    motes,alpha=fx(n,eye,jaw,spark,mask)
    def layer(col,mask):return Image.fromarray(np.dstack([col,mask]))
    out=Image.fromarray(sky).convert('RGBA')
    if save:out.save(OUT/f'Court{n:03}.png')
    for name,arr in [('Armour',body),('Head',head),('Crystal',shield),('Atmosphere',alpha)]:
        colors=rgb
        if name=='Atmosphere':colors=motes
        if name=='Armour':colors=np.where(((head>0)|(shield>0))[:,:,None],palette[body],rgb)
        if name=='Head':colors=np.where((shield>0)[:,:,None],palette[head],rgb)
        src=layer(colors,arr if name=='Atmosphere' else 255*(arr>0).astype('uint8'))
        if save:src.save(OUT/f'{name}{n:03}.png')
        out.alpha_composite(src)
    if save:out.save(OUT/f'Frame{n:03}.png')
    return out
if __name__=='__main__':
    if len(sys.argv)>1:
        for arg in sys.argv[1:]:
            frame(int(arg)).resize((960,540),Image.Resampling.NEAREST).save(OUT/f'p{arg}.png')
    else:
        for n in range(66):
            frame(n,True)

