"""Common coordinates in cm. The positive northing becomes -Y on import."""
from math import sin,cos,exp
import random

def smooth(x):
    t=max(0.,min(1.,x))
    return t*t*(3.-2.*t)

def height(x,n):
    d=n-2400
    roll=(78*cos(x/440.+d/380.)+52*sin(x/262.-d/518.)+22*sin(x/153.+d/128.))
    valley=exp(-((x+1730-330*sin(d/510.))/605.)**2)
    return (2+smooth((d-60)/410.)*(21+.65*roll)+smooth((d-535)/2100.)*(214+.52*roll-182*valley)
           +smooth((d-2200)/820.)*52+smooth(d/212.)*9*(1+sin(x/183.)))

def design():
    r=random.Random(7614)
    trees=[];shrubs=[]
    # Outline an open, winding sightline in the gap west of the house.
    for rank,(low,high,lo,hi,interval) in enumerate(((2690,3250,340,570,410),(3340,3990,435,705,361),(4140,4930,410,625,347),(5120,6030,335,545,306))):
        x=-5400-520*rank
        while x<5400+520*rank:
            x+=r.randint(int(interval*.55),int(interval*1.35))
            n=r.randint(low,high)
            if abs(x+1730-330*sin((n-2400)/510.))<430-rank*44:continue
            if abs(x-2950)<330 and rank==0:continue
            kind=r.choice((['GardenPear','BluffOak','BluffOak','SilverBirch','SilverBirch','SaltPine'] if rank<2 else
                           ['GardenPear','Green','BluffOak','SaltPine','SilverBirch','SaltPine','SaltPine']))
            h=r.randint(lo,hi)
            if kind=='Green': h=int(.81*h)
            trees.append((x,n,kind,h,r.uniform(.76,1.14),r.choice([-1,1]),r.uniform(.79,1.03),rank))
    for i,(x,n,k,h,*_) in enumerate(trees):
        if n>3900 or (n>3160 and r.random()<.55):continue
        start=x+r.randint(-180,50)
        for j in range(r.randint(1,3)):
            shrubs.append((start+j*104,n-r.randint(55,175),r.randint(1,3),r.uniform(.86,1.63)))
    # Short groups of shrubs leave stretches of the bank exposed.
    for x in (-3950,-3115,-2440,-1350,-751,-175,540,1040,1930,2460,3435,4220):
        for j in range(r.randint(2,4)):
            shrubs.append((x+j*87,2590+r.randint(-62,105),r.randint(1,3),r.uniform(.68,1.17)))
    # Offset the small plants across and into the slope, in groups of mixed height.
    clump=random.Random(821)
    shrubs=[(x+clump.randint(-33,33),max(2492,n+clump.randint(-66,75)),j,s*clump.uniform(.67,1.12)) for x,n,j,s in shrubs]
    # Let a few older trees break the silhouette. Grow saplings around the large trunks.
    stands=[]
    for x,n,k,h,f,sign,light,rank in trees:
        if rank==0 and x in (-3009,-2367,-879,671,2505,3539):
            k='BluffOak' if x in (-2367,-879,3539) else 'SaltPine'
            h=clump.randint(650,795)
        if rank>0 and k!='Green':
            h=round(h*clump.uniform(1.0,1.31))
        if k=='Green':h=round(h*.9)
        stands.append((x,n,k,h,f,sign,light,rank))
        if rank in (1,2,3) and clump.random()<.52:
            stands.append((x+clump.choice((-171,187)),n-clump.randint(150,260),clump.choice(('GardenPear','SaltPine','SilverBirch')),round(h*clump.uniform(.54,.91)),clump.uniform(.75,1.15),-sign,clump.uniform(.73,.97),rank))
        if (n<3840 or clump.random()<.12) and clump.random()<.74:
            shrubs.append((x+clump.choice((-117,89)),n-clump.randrange(30,92),clump.randrange(1,4),clump.uniform(.60,1.16)))
    return stands,shrubs

