import pbase as e, hall, helm
from pbase import *
def frame(n):
    for lib in (e,):
        lib.f=n;lib.pose=n-n%2
    bg,cam,sx,sy=court(n)
    if n<32:
        mid,fore=hall.standoff(cam,n);add(bg,mid);add(bg,fore)
    if 32<=n<60:
        mid,fore,_=helm.visor(n);add(bg,mid);add(bg,fore)
    return bg
if __name__=='__main__':
    for arg in sys.argv[1:]:
        frame(int(arg)).resize((960,540),Image.Resampling.NEAREST).save(cache/f'p{arg}.png')
