import math as m, numpy as np, wave, subprocess as sp, imageio_ffmpeg, skia as s
from math import sin
from pathlib import Path
root=Path(__file__).resolve().parent
ff=imageio_ffmpeg.get_ffmpeg_exe()

def sound():
    """Original synthesized audio. All cues in seconds."""
    sr=48000
    t=np.arange(sr*5)/sr
    R=np.random.default_rng(730)
    bus=np.zeros((len(t),2))
    def add(x,p=0):
        bus[:,0]+=x*np.sqrt(1-p)
        bus[:,1]+=x*np.sqrt(1+p)
    def air(lo,hi):
        f=np.fft.rfftfreq(len(t),1/sr)
        a=R.standard_normal(len(f))+R.standard_normal(len(f))*1j
        x=np.fft.irfft(a*np.exp(-(f/hi)**2)*(1-np.exp(-(f/lo)**2)))
        return x/x.std()
    def env(start,rise,fall):
        d=np.maximum(t-start,0)
        return -np.expm1(-d/rise)*np.exp(-d/fall)
    def ring(at,base,gain,tail,pan=0):
        for j,k in enumerate([1,1.003,1.498,2.007,2.81,3.99,5.216]):
            a=t-at
            add(np.sin(2*np.pi*base*k*a)*env(at,.003+j*.001,tail/(1+.6*j))*gain/(1+.61*j),pan)
    for pan in (-.67,.67):
        add(air(40,165)*.041+air(390,1470)*.009,pan)
        add(air(128,510)*(.025+.025*np.sin(t*3.3+pan)),pan)
    for f in [55,82.4,110.18,164.8,220]:
        add(.03*np.sin(2*m.pi*t*f+sin(f))*(.7+np.cos(t*3.22+f)*.27))
    for at,pitch,amp in [(0,49,.22),(1.32,56,.32),(1.81,72,.5),(2.53,49,.19),(3.32,55,.22)]:
        a=t-at
        add(amp*np.sin(2*m.pi*(a*pitch+2.5*(1-np.exp(-a.clip(0)*19))))*env(at,.005,.28))
        add(air(90,360)*env(at,.004,.17)*amp*.41)
    for center,duration,gain,pan in [(.51,.21,.14,-.4),(1.27,.135,.19,.34),(1.81,.15,.15,-.54),(2.92,.21,.21,.19),(4.08,.23,.065,.5)]:
        add((air(150,740)+.25*air(750,4000))*np.exp(-((t-center)/duration)**2)*gain,pan)
    ring(.615,659.25,.067,.82,-.26)
    ring(1.81,987.77,.134,.96,.28)
    ring(1.842,493.88,.082,1.11)
    ring(3.18,329.63,.093,1.24,-.3)
    ring(3.24,659.26,.087,.8,-.23)
    for i in range(12):
        a=R.uniform(2.97,3.36)
        add(air(1150,5500)*env(a,.0003,.017)*.054,-.4)
    # A low rasp and breath below the rumble
    ph=2*m.pi*(77*t+1.72*np.sin(t*10.8)+.067*np.sin(t*43))
    add((np.tanh(1.9*np.sin(ph))+.29*np.sin(2*ph)+.32*air(180,609))*.088*env(3.6,.1,.75)*2)
    add((air(340,1610)+.37*air(1650,3600))*env(3.86,.08,.4)*.092,.35)
    # Early reflections
    direct=bus.copy()
    for i in range(32):
        offset=int(sr*R.uniform(.027,.47))
        bus[offset:]+=direct[:-offset,::-1]*R.uniform(-.092,.092)*np.exp(-offset/13500)
    bus*=np.minimum(1,t/.08)[:,None]*np.clip((5-t)*2.45,0,1)[:,None]
    bus=np.tanh(bus*1.43)
    with wave.open(str(root/'LastLight.wav'),'wb') as out:
        out.setparams((2,2,sr,0,'NONE','NONE'))
        out.writeframes((bus*(28000/abs(bus).max())).astype('<i2').tobytes())
def export(render):
    sound()
    common=[ff,'-v','error','-y','-f','rawvideo','-pixel_format','rgba','-s','1920x1080','-framerate','24','-i','-', '-i',str(root/'LastLight.wav')]
    encode=['-c:v','libx264','-threads','6','-preset','fast','-crf','15','-profile:v','high','-pix_fmt','yuv420p','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-movflags','+faststart','-c:a','aac','-b:a','224k']
    output=str(root/'LastLight.mp4')
    proc=sp.Popen(common+['-vf','scale=out_color_matrix=bt709']+encode+[output],stdin=sp.PIPE)
    try:
        for n in range(120):
            if n%24==0:print(n,flush=True)
            canvas=render(n,1920)
            pixels=canvas.toarray(colorType=s.ColorType.kRGBA_8888_ColorType)
            proc.stdin.write(pixels.tobytes())
    finally:
        proc.stdin.close()
    if proc.wait():raise RuntimeError('encoder')
    # Pixel sample. Reduce each channel to 32 values before the nearest-neighbor pass.
    vf='scale=480:270:flags=area,format=rgb24,lutrgb=r=round(val/8)*8:g=round(val/8)*8:b=round(val/8)*8,scale=1920:1080:flags=neighbor:out_color_matrix=bt709'
    sp.run([ff,'-v','error','-y','-i',output,'-i',str(root/'LastLight.wav'),'-map','0:v','-map','1:a','-vf',vf]+encode+[str(root/'LastLight_Pixel.mp4')],check=True)
    gf='fps=12,scale=608:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=256[map];[b][map]paletteuse=dither=bayer:bayer_scale=3'
    sp.run([ff,'-v','error','-y','-i',output,'-an','-filter_complex',gf,'-loop','0',str(root/'Preview.gif')],check=True)

