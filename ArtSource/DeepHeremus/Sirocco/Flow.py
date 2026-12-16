"""Build a periodic linear RGB lookup table for the sand shader using numpy."""
from pathlib import Path
import struct
import numpy as np

size = 512
rng = np.random.default_rng(4471)
y, x = np.mgrid[0:size,0:size] / size
def noise(f):
    field = rng.random((f, f))
    u, v = x*f, y*f
    i, j = u.astype(int), v.astype(int)
    a, b = u-i, v-j
    a, b = a*a*(3-2*a), b*b*(3-2*b)
    return ((field[j,i]*(1-a)+field[j,(i+1)%f]*a)*(1-b)
            + (field[(j+1)%f,i]*(1-a)+field[(j+1)%f,(i+1)%f]*a)*b)

def billow(f):
    # Unequal overlapping domes with a crisp, shadowed valley between lobes.
    seeds = rng.random((f,f,3))
    height = np.full_like(x, -10.)
    u, v = x*f, y*f
    for i in (-1,0,1):
        for j in (-1,0,1):
            a, b = np.floor(u).astype(int)+i, np.floor(v).astype(int)+j
            p, q, r = seeds[b%f,a%f].transpose(2,0,1)
            d = (u-a-.15-.7*p)**2 + (v-b-.15-.7*q)**2
            height = np.maximum(height, .93+.28*r-1.38*d)
    return height

def encode(data):
    return np.uint8(np.clip(128+47*(data-data.mean())/data.std(),0,255))

red = sum(noise(6*2**i)*(.54**i) for i in range(6))
green = sum(billow(6*2**i)*(.55**i) for i in range(5))
blue = sum(noise(5*2**i)*(.61**i) for i in range(6))
pixels = np.stack([encode(v) for v in (blue,green,red)],axis=-1)
header = struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,size,size,24,32)
Path(__file__).with_name('T_DH_SandFlow.tga').write_bytes(header+pixels.tobytes())
