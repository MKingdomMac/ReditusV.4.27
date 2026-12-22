from dragon import *
from plate import *
from paint import *
import time,sys
def render(n,width=960):
    a=Pose(n)
    surface=sk.Surface(width,width*9//16)
    c=surface.getCanvas()
    c.scale(width/480,width/480)
    b=Brush(c)
    c.clear(sk.ColorTRANSPARENT)
    armour(b,a)
    dragon(b,a)
    shield(b,a)
    if n>=46:
        for i in range(2):
            q=ease(46+i*4,66+i*5,n)
            if q>0:
                h=b.move(290+q*70,139-q*(26+22*i),-8*q,.42+.56*q)
                h.shape(grad(0,0,161,0,'00fffcdf','ebfff8da','00ffffff'),'M0 1 Q24 5 30 9 C54 27 71 7 87 6 Q134 8 170 -25 Q136 1 108 0 C72 -2 59 20 34 7 Q23 2 0 1Z',a=sin(q*pi)*.37)
                h.pop()
    ink=surface.makeImageSnapshot().toarray(colorType=sk.ColorType.kRGBA_8888_ColorType)
    return painted(n,ink,a)
def frame(n):
    rgb=render(n,1920)
    file=str(OUT/f'shot{n:03}.png')
    if not cv.imwrite(file,rgb[:,:,::-1],[cv.IMWRITE_PNG_COMPRESSION,1]):raise RuntimeError(file)
if __name__=='__main__':
    if len(sys.argv)==1:
        from concurrent.futures import ProcessPoolExecutor
        with ProcessPoolExecutor(3) as pool:
            for i,_ in enumerate(pool.map(frame,range(66))):
                if i%16==0:print(i,flush=True)

    for arg in sys.argv[1:]:
        start=time.perf_counter()
        cv.imwrite(str(OUT/f'look{arg}.png'),render(int(arg))[:,:,::-1])
        print(time.perf_counter()-start)

