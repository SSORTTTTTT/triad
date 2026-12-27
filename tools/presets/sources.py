# The sounds the presets are heard on: 8 bars at 144 BPM, 48 kHz, peak -6 dB . None of them goes into the repository.
import numpy as np, wave
from scipy.signal import lfilter, butter, sosfilt
SR=48000; BPM=144.0; BEAT=60/BPM; BAR=4*BEAT; N=int(round(8*BAR*SR)); rng=np.random.default_rng(5)
def hz(m): return 440*2**((m-69)/12)
def save(n,L,R=None):
    R=L if R is None else R; x=np.stack([L,R],1); x=x/np.abs(x).max()*0.5
    with wave.open(f'src/{n}.wav','wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes())
def saw(f,ph=0.0):   # band-limited enough: polyBLEP
    f=np.asarray(f,float); dt=f/SR; p=(ph+np.cumsum(dt))%1.0; y=2*p-1; a=p<dt; y[a]-=(2*p[a]/dt[a]-(p[a]/dt[a])**2-1); b=p>1-dt; q=(p[b]-1)/dt[b]; y[b]-=q*q+2*q+1; return y
def lp(x,f,o=2): return sosfilt(butter(o,f/(SR/2),output='sos'),x)
def hp(x,f,o=2): return sosfilt(butter(o,f/(SR/2),'high',output='sos'),x)
def svf(x,fc,q):   # low pass with a moving cutoff
    y=np.empty_like(x); a=b=0.0; g=np.tan(np.pi*np.minimum(fc,18000)/SR); k=1/q
    for i in range(len(x)):
        gi=g[i]; v1=(a+gi*(x[i]-b))/(1+gi*(gi+k)); v2=b+gi*v1; a=2*v1-a; b=2*v2-b; y[i]=v2
    return y
def put(b,at,x):
    i=int(round(at*SR)); n=min(len(x),len(b)-i)
    if n>0: b[i:i+n]+=x[:n]
def adsr(n,a,d,s,r,hold):
    t=np.arange(n)/SR; e=np.minimum(1,t/a); e=np.where(t>a,s+(1-s)*np.exp(-(t-a)/d),e); return e*np.where(t>hold,np.exp(-(t-hold)/r),1)
CH=[[57,60,64,67],[53,57,60,64],[48,55,60,64],[55,59,62,67]]   # Am7 Fmaj7 C G, a bar each
# lead: one voice, saws and a square, glide and vibrato
L=np.zeros(N); mel=[(0,69,1.5),(1.5,72,.5),(2,71,1),(3,67,1),(4,69,1.5),(5.5,64,.5),(6,65,1),(7,67,1),(8,72,1.5),(9.5,74,.5),(10,76,1),(11,74,.5),(11.5,72,.5),(12,71,2),(14,67,1),(15,71,1)]
f=np.zeros(N); g=np.zeros(N)
for rep in range(2):
    for b,m,d in mel:
        i=int((b+16*rep)*BEAT*SR); j=min(N,int((b+16*rep+d)*BEAT*SR)); f[i:j]=hz(m); t=np.arange(j-i)/SR; g[i:j]=np.minimum(1,t/.006)*(.72+.28*np.exp(-t/.12))*np.minimum(1,(len(t)/SR-t)/.012)
f=lfilter([1-np.exp(-1/(.012*SR))],[1,-np.exp(-1/(.012*SR))],f-f[0])+f[0]; f*=2**(np.sin(2*np.pi*5.4*np.arange(N)/SR)*.12/12)
y=saw(f)+.7*saw(f*1.0065,.3)+.5*np.sign(saw(f*.5,.1)); save('lead',lp(y*g,7500))
# plucks: an eighth-note figure over the chords
L=np.zeros(N); R=np.zeros(N)
for bar in range(8):
    c=CH[bar%4]; fig=[c[0],c[2],c[3],c[1]+12,c[2],c[3],c[2]+12,c[1]+12]
    for k,m in enumerate(fig):
        n=int(.55*SR); t=np.arange(n)/SR; x=saw(np.full(n,hz(m)))+.6*saw(np.full(n,hz(m)*1.004),.4); x=svf(x,350+6500*np.exp(-t/.07),1.4)*np.exp(-t/.16)*np.minimum(1,t/.002); p=.35*(-1)**k; at=(bar*4+k*.5)*BEAT; put(L,at,x*(1-p)); put(R,at,x*(1+p))
save('pluck',L,R)
# pad: wide saws, slow
L=np.zeros(N); R=np.zeros(N)
for k in range(4):
    n=int(2*BAR*SR+.8*SR); e=adsr(n,.55,1,.9,.4,2*BAR)
    for m in [CH[k][0]-12]+CH[k]:
        for d,s in ((-.09,0),(.0,1),(.08,0),(-.05,1)):
            x=saw(np.full(n,hz(m+d)),rng.random())*e; put(L if s==0 else R,k*2*BAR,x); put(R if s==0 else L,k*2*BAR,x*.35)
save('pad',lp(L,4200,1),lp(R,4200,1))
# chords held, for what turns them into arps
L=np.zeros(N); R=np.zeros(N)
for bar in range(8):
    n=int(BAR*SR); e=np.minimum(1,np.arange(n)/SR/.004)*np.minimum(1,(n-np.arange(n))/SR/.006)
    for i,m in enumerate(CH[bar%4]+[CH[bar%4][0]+12]):
        x=(saw(np.full(n,hz(m)))+saw(np.full(n,hz(m)*1.005),.5))*e; put(L,bar*BAR,x*(1.2 if i%2 else .8)); put(R,bar*BAR,x*(.8 if i%2 else 1.2))
save('chords',lp(L,9000,1),lp(R,9000,1))
# bass: saw, square and a sine under it
B=np.zeros(N); root=[33,29,36,31]
for bar in range(8):
    r=root[bar%4]
    for b,m,d in ((0,r,.9),(1,r,.45),(1.5,r+12,.4),(2,r,.9),(3,r+7,.45),(3.5,r+12,.45)):
        n=int(d*BEAT*SR); t=np.arange(n)/SR; x=.75*saw(np.full(n,hz(m)))+.35*np.sign(saw(np.full(n,hz(m)),.25)); x=svf(x,300+2600*np.exp(-t/.18),1.2)+.9*np.sin(2*np.pi*hz(m)*t); put(B,(bar*4+b)*BEAT,x*np.minimum(1,t/.004)*np.minimum(1,(n-np.arange(n))/SR/.008))
save('bass',B)
# a long bass for wobbles
B=np.zeros(N)
for bar in range(8):
    n=int(BAR*SR); m=root[bar%4]; x=saw(np.full(n,hz(m)))+.8*saw(np.full(n,hz(m)*1.006),.4)+.6*saw(np.full(n,hz(m+12)),.2)+.9*np.sin(2*np.pi*hz(m)*np.arange(n)/SR); put(B,bar*BAR,x*np.minimum(1,np.arange(n)/SR/.004)*np.minimum(1,(n-np.arange(n))/SR/.008))
save('longbass',B)
# 808 with its kick
def kick(a=1.0):
    n=int(.32*SR); t=np.arange(n)/SR; return a*(np.sin(2*np.pi*(47*t+ 9.5*(1-np.exp(-t/.028))))*np.exp(-t/.11)+.25*lp(rng.standard_normal(n),6000)*np.exp(-t/.004))
E=np.zeros(N)
for bar in range(8):
    for b,m,d in ((0,33,1.4),(1.5,33,.5),(2.75,36,1.2)) if bar%2==0 else ((0,29,1.4),(1.75,29,.7),(2.5,31,.75),(3.25,31,.75)):
        n=int((d*BEAT+.12)*SR); t=np.arange(n)/SR; e=np.exp(-t/.75)*np.minimum(1,t/.003)*np.where(t>d*BEAT,np.exp(-(t-d*BEAT)/.03),1); f0=hz(m); x=np.tanh(1.7*np.sin(2*np.pi*(f0*t+ 1.6*(1-np.exp(-t/.02)))))*e; put(E,(bar*4+b)*BEAT,x); put(E,(bar*4+b)*BEAT,kick(.55))
save('808',E)
# drums
L=np.zeros(N); R=np.zeros(N)
def noise(n): return rng.standard_normal(n)
def snare():
    n=int(.28*SR); t=np.arange(n)/SR; return .55*np.sin(2*np.pi*(185*t+2.2*(1-np.exp(-t/.02))))*np.exp(-t/.07)+.5*hp(noise(n),1400)*np.exp(-t/.085)
def hat(d): n=int(max(.06,d*4)*SR); t=np.arange(n)/SR; return .30*hp(noise(n),7500,4)*np.exp(-t/d)
for bar in range(8):
    for b in ((0,1.5,2.5) if bar%2==0 else (0,.75,2.5,3.25)): x=kick(1.1); put(L,(bar*4+b)*BEAT,x); put(R,(bar*4+b)*BEAT,x)
    for b in (1,3): x=snare(); put(L,(bar*4+b)*BEAT,x); put(R,(bar*4+b)*BEAT,x)
    for k in range(16):
        if k%2==0 or (bar%2 and k in (7,13,15)): x=hat(.09 if k==14 else .022)*(1 if k%4==0 else .65); put(L,(bar*4+k*.25)*BEAT,x*.8); put(R,(bar*4+k*.25)*BEAT,x*1.15)
save('drums',L,R)
# a voice: pulses through the formants of vowels, breath, syllables. A stand-in, there is no recording of a singer here.
V=np.zeros(N); F={'a':(800,1180,2800,3500),'e':(480,1900,2550,3500),'i':(310,2250,3000,3600),'o':(480,850,2650,3300),'u':(340,720,2450,3300)}
song=[(0,57,.9,'a'),(1,60,.45,'e'),(1.5,62,.45,'i'),(2,64,1.4,'o'),(4,62,.45,'a'),(4.5,60,.45,'e'),(5,57,1.3,'u'),(6.5,55,.45,'a'),(7,57,.9,'e'),(8,60,.9,'i'),(9,64,.45,'a'),(9.5,65,.45,'o'),(10,64,1.6,'e'),(12,62,.45,'o'),(12.5,60,.45,'a'),(13,59,.9,'i'),(14,57,1.6,'a')]
for rep in range(2):
    for b,m,d,v in song:
        n=int((d*BEAT+.06)*SR); t=np.arange(n)/SR; f0=hz(m)*2**((np.sin(2*np.pi*5.2*t)*.22*np.minimum(1,t/.25)-1.2*np.exp(-t/.035))/12); ph=np.cumsum(f0)/SR%1; gl=np.where(ph<.6,.5*(1-np.cos(np.pi*ph/.6)),np.maximum(0,np.cos(np.pi*(ph-.6)/.5))); gl=np.diff(gl,prepend=0)*22+.035*noise(n); y=np.zeros(n)
        for k,(fc,bw) in enumerate(zip(F[v],(90,110,150,220))):
            r=np.exp(-np.pi*bw/SR); y+=lfilter([1-r],[1,-2*r*np.cos(2*np.pi*fc/SR),r*r],gl)*(1,.75,.42,.3)[k]*fc/500
        e=np.minimum(1,t/.02)*np.where(t>d*BEAT,np.exp(-(t-d*BEAT)/.02),1); put(V,(b+16*rep)*BEAT,y*e)
        s=int(.075*SR); put(V,(b+16*rep)*BEAT-.05 if b+rep>0 else 0,.10*hp(noise(s),4800,4)*np.sin(np.pi*np.arange(s)/s))
save('voice',V)
# (his own loop, which some presets are heard on, is not in the repository: src/loop.wav)
def bands(n):
    w=wave.open(f'src/{n}.wav'); x=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2).mean(1)/32768; S=np.abs(np.fft.rfft(x))**2; f=np.fft.rfftfreq(len(x),1/SR); e=[S[(f>=a)&(f<b)].sum() for a,b in ((0,250),(250,2500),(2500,24000))]; return [round(10*np.log10(v/sum(e)+1e-9),1) for v in e], round(20*np.log10(np.sqrt((x**2).mean())),1)
for n in ('lead','pluck','pad','chords','bass','longbass','808','drums','voice'): print(n,*bands(n))
