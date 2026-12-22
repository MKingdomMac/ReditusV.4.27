"""Render the preview loop and master, with quiet stereo foley."""
from pen import ROOT,OUT
import numpy as np, wave, subprocess as sp, imageio_ffmpeg
def sound():
    rate=48000
    t=np.arange(132000)/rate
    f=np.fft.rfftfreq(len(t),1/rate)
    rng=np.random.default_rng(731)
    track=np.zeros((len(t),2))
    def mix(signal,pan=0):
        track[:]+=signal[:,None]*np.sqrt([1-pan,1+pan])
    def noise(hz,width):
        v=rng.normal(size=len(f))+1j*rng.normal(size=len(f))
        x=np.fft.irfft(v*np.exp(-((f-hz)/width)**2)*np.minimum(1,f/60))
        return x/x.std()
    def puff(at,w):return np.exp(-((t-at)/w)**2)
    def note(at,rise,tail):
        x=np.maximum(0,t-at)
        return -np.expm1(-x/rise)*np.exp(-x/tail)
    # Air above stone, fabric shifting under plates.
    for side in [-.8,.8]:
        mix((.013*noise(146,100)+.004*noise(515,350))*(.48+.55*puff(.43,.58)+.4*puff(1.6,.7)),side)
    mix((.043*noise(247,150)+.012*noise(1205,830))*(puff(1.06,.203)+.55*puff(1.37,.135)),-.27)
    for a,hz,gain in [(1.38,271,.42),(1.58,171,1),(1.659,323,.32)]:
        phase=2*np.pi*(t-a)*hz
        mix(gain*(note(a,.003,.04)*(.068*noise(1180,880)+.18*noise(154,117))+
                  note(a,.002,.093)*(.034*np.sin(phase*1.36)+.022*np.sin(phase*3.84)+.008*np.sin(phase*5.75))),-.38)
    # Air through the opening jaw and a low, irregular voiced onset.
    ph=2*np.pi*np.cumsum(83-18*puff(2.41,.23)+1.9*noise(9,8))/rate
    mix((.040*noise(415,210)+.013*noise(1635,920)+.021*noise(128,68))*note(1.90,.108,.39)*(1+.15*noise(17,11))*2.95,.12)
    mix(.033*puff(2.13,.17)*(.87+.13*noise(13,14))*(np.sin(ph)+.6*np.sin(2*ph)+.23*np.sin(4*ph)))
    track*=np.clip(np.minimum(t/.16,(2.75-t)/.24),0,1)[:,None]
    track*=.63/np.abs(track).max()
    with wave.open(str(OUT/'mix.wav'),'wb') as w:
        w.setparams((2,2,rate,len(t),'NONE','not compressed'))
        w.writeframes((track*32767).astype('<i2').tobytes())
def run(*args):
    sp.run([imageio_ffmpeg.get_ffmpeg_exe(),'-hide_banner','-loglevel','error','-y',*map(str,args)],check=True)
if __name__=='__main__':
    assert all((OUT/f'shot{n:03}.png').is_file() for n in range(66))
    sound()
    src=OUT/'shot%03d.png'
    run('-framerate',24,'-i',src,'-i',OUT/'mix.wav','-vf','scale=out_color_matrix=bt709','-pix_fmt','yuv420p','-c:v','libx264','-threads',6,'-preset','fast','-crf',15,'-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-c:a','aac','-b:a','224k','-movflags','+faststart',ROOT/'Gamacia - Pastel v2.mp4')
    run('-framerate',24,'-i',src,'-filter_complex','scale=640:360:flags=lanczos,split[a][b];[a]palettegen=max_colors=256[map];[b][map]paletteuse=dither=bayer:bayer_scale=4','-an','-loop',0,ROOT/'Preview-v2.gif')
