"""Render preview and deliver the 66-frame shot, with a procedural stereo mix."""
from pixel import *
import wave, subprocess, imageio_ffmpeg
ff=imageio_ffmpeg.get_ffmpeg_exe()
def foley():
    sr=48000
    t=np.arange(132000)/sr
    pr=np.random.default_rng(124)
    out=np.zeros((t.size,2))
    def mix(x,pan=0):
        out[:,0]+=x*sqrt(1-pan)
        out[:,1]+=x*sqrt(1+pan)
    def noise(hz,width):
        f=np.fft.rfftfreq(len(t),1/sr)
        a=pr.normal(size=f.size)+1j*pr.normal(size=f.size)
        sig=np.fft.irfft(a*np.exp(-((f-hz)/width)**2)*np.minimum(1,f/40))
        return sig/sig.std()
    def hit(at,rise,tail):
        x=np.maximum(0,t-at)
        return -np.expm1(-x/rise)*np.exp(-x/tail)
    def bell(at,tone,volume,pan):
        for i,m in enumerate([1,1.004,1.52,2.413,3.6,5.4]):
            x=t-at
            mix(np.sin(2*pi*x*tone*m+sin(m))*volume*hit(at,.003,.49/(1+.42*i))/(1+i*.74),pan)
    for side in (-.64,.64):
        mix(.028*noise(86,46)+.01*noise(450,182),side)
    for base in [55,82.41,110.25,164.81,220]:
        mix(.028*np.sin(2*pi*t*base+cos(base))*(1+.45*np.sin(5*t+base)))
    for at,amp in [(0,.17),(.87,.36),(1.4,.25)]:
        d=(t-at).clip(0)
        mix(amp*np.sin(2*pi*(50*d+2.1*(1-np.exp(-d*16))))*hit(at,.01,.34))
    mix(.125*noise(340,254)*np.exp(-((t-.95)/.24)**2),-.45)
    mix(.04*noise(1600,920)*np.exp(-((t-.97)/.19)**2),-.6)
    bell(.618,660,.07,-.6)
    bell(1.04,987.77,.053,.37)
    bell(1.33,246.94,.091,-.35)
    for i in range(13):
        at=pr.uniform(1.22,1.47)
        mix(noise(2350,1490)*hit(at,.0006,.017)*.063,-.44)
    # Throaty exhale and air
    x=t-1.77
    phi=2*pi*(70*x+1.6*np.sin(x*6)+.068*np.sin(x*87))
    mix((np.sin(phi)+np.sin(2*phi)*.32+.19*np.sin(3*phi))*hit(1.764,.11,.35)*.29,.15)
    mix((noise(220,115)*.117+noise(1030,510)*.056)*hit(1.849,.09,.32),.33)
    dry=out.copy()
    for d in range(33):
        i=int(sr*pr.uniform(.018,.38))
        out[i:]+=dry[:-i,::-1]*pr.uniform(-.074,.074)*exp(-i/11500)
    out*=np.minimum(1,t/.06)[:,None]*np.minimum(1,(2.75-t)/.24)[:,None]
    out=np.tanh(out*1.4)
    with wave.open(str(OUT/'mix.wav'),'wb') as wav:
        wav.setparams((2,2,sr,0,'NONE','NONE'))
        wav.writeframes(np.int16(out*27400/abs(out).max()).tobytes())
def run(*args):
    subprocess.run([ff,'-hide_banner','-loglevel','error','-y',*map(str,args)],check=True)
foley()
frm=OUT/'Frame%03d.png'
run('-framerate',24,'-i',frm,'-i',OUT/'mix.wav','-vf','scale=1920:1080:flags=neighbor:out_color_matrix=bt709','-pix_fmt','yuv420p','-c:v','libx264','-profile:v','high','-preset','fast','-crf',14,'-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-c:a','aac','-b:a','224k','-movflags','+faststart',ROOT/'Gamacia - Defiance.mp4')
run('-framerate',24,'-i',frm,'-filter_complex','split[a][b];[a]palettegen=max_colors=256[map];[b][map]paletteuse=dither=bayer:bayer_scale=4','-loop',0,ROOT/'Preview.gif')

