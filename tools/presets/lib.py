import json, sys, numpy as np, wave
from scipy.signal import butter, sosfilt
R=json.load(open('recipes46.json')); SR=48000; BAR=60/144*4
def rd(p):
    w=wave.open(p); n=w.getnframes(); b=w.getsampwidth(); d=w.readframes(n)
    if b==2: x=np.frombuffer(d,'<i2').reshape(-1,2)/32768
    else: a=np.frombuffer(d,np.uint8).reshape(-1,3); x=((a[:,0].astype(np.int32)|(a[:,1].astype(np.int32)<<8)|(a[:,2].astype(np.int8).astype(np.int32)<<16))/8388608.0).reshape(-1,2)
    return x
def bands(x):
    S=np.abs(np.fft.rfft(x.mean(1)))**2+np.abs(np.fft.rfft((x[:,0]-x[:,1])/2))**2; f=np.fft.rfftfreq(len(x),1/SR); return np.array([10*np.log10(S[(f>=a)&(f<b)].sum()+1e-9) for a,b in ((20,120),(120,250),(250,800),(800,2500),(2500,7000),(7000,16000))])
def env(x,ms=10): n=int(SR*ms/1000); m=len(x)//n; return np.sqrt((x[:m*n].reshape(m,n,2)**2).mean((1,2)))+1e-6
def feats(x):
    b=bands(x); e=env(x); q=20*np.log10(e/e.max()); side=(x[:,0]-x[:,1])/2; mid=x.mean(1); w=20*np.log10(np.sqrt((side**2).mean())/np.sqrt((mid**2).mean())+1e-6)
    j=np.abs(np.diff(x[:,0])); return b,w,np.percentile(q,90)-np.percentile(q,10),20*np.log10(np.abs(x).max()/np.sqrt((x**2).mean())),(q<-30).mean()
