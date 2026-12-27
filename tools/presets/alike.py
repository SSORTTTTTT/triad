# Which presets come out too alike, in sound and in settings, and which have a fault. python3 alike.py <batch json> <out folder> [redo.json to add to]
import json,sys,os,numpy as np
from lib import rd,SR
from itertools import combinations
new=json.load(open(sys.argv[1])); folder=sys.argv[2]; old=json.load(open('recipes46.json')); BINS=20; edge=np.geomspace(35,17000,BINS+1); HOP=2500; W=5000   # 16 to a quarter's four: 1/32 at 144 is 2500 samples
win=np.hanning(W)[:,None]; f=np.fft.rfftfreq(W,1/SR); M=np.stack([((f>=a)&(f<b))|(np.arange(len(f))==int(round((a*b)**.5/SR*W))) for a,b in zip(edge,edge[1:])]).astype(float)
def print_(x):
    n=(len(x)-W)//HOP; o=[]
    for part in (x.mean(1),(x[:,0]-x[:,1])/2):
        S=np.stack([np.abs(np.fft.rfft(part[i*HOP:i*HOP+W]*win[:,0]))**2 for i in range(n)]); o.append(S@M.T)
    a=10*np.log10(np.stack(o)+1e-5); top=a.max(); return np.maximum(a,top-55)-top   # both sides, time, pitch: dB under the loudest, floor -55
def cut(p,sound):   # basses: their sub is the same on purpose, so what lies over it is compared
    if sound not in ('bass','longbass','808'): return p
    q=p[:,:,5:]; return np.maximum(q-q.max(),-55)
def gap(p,q):   # how far apart in dB: what is heard in either counts
    w=np.maximum(p,q)+55; d=p-q; d=d-np.average(d,weights=w+1e-6); return float(np.sqrt((w*d*d).sum()/w.sum()))
def tag(r): s=[]; [s.append((k,x['t'],x.get('k',{}).get('Mode',x.get('m','')) if isinstance(x,dict) else '')) for k,c in (('b1',r['bands'][0]),('b2',r['bands'][1]),('b3',r['bands'][2]),('post',r['post']),('pre',r['pre'])) for x in c]; return set(map(str,s))
def same(a,b): A,B=tag(a),tag(b); return len(A&B)/max(1,len(A|B))
dry={}; P=[]
for src,rs in ((folder,new),('out',old)):
    for i,r in enumerate(rs):
        p=f'{src}/wav/{i+1:02d}.wav'
        if not os.path.exists(p): 
            p=f'{src}/wav/{i+1}.wav'
            if not os.path.exists(p): continue
        x=rd(p); P.append((r,cut(print_(x),r['sound']),x,src==folder))
faults={}
for r,p,x,n in P:
    if not n: continue
    s=r['sound']; 
    if s not in dry: y=rd(f'src/{s}.wav'); dry[s]=(cut(print_(y),s),y)
    e=np.sqrt((x[:len(x)//1250*1250].reshape(-1,1250,2)**2).mean((1,2))); q=(e<e.max()*10**(-45/20)); run=0; best=0
    for v in q: run=run+1 if v else 0; best=max(best,run)
    y=dry[s][1]; e2=np.sqrt((y[:len(y)//1250*1250].reshape(-1,1250,2)**2).mean((1,2))); q2=(e2<e2.max()*10**(-45/20)); r2=0; b2=0
    for v in q2: r2=r2+1 if v else 0; b2=max(b2,r2)
    g=gap(p,dry[s][0]); hi=0
    if best>max(48,b2+36): faults[r['name']]=f'silent for {best/64:.2f} bars'   # 1250 samples = 1/64
    elif g<3.0 and r['category']!='Vocal Chain': faults[r['name']]=f'hardly changes the sound ({g:.1f} dB)'
    elif not np.isfinite(x).all() or np.abs(x).max()>.97: faults[r['name']]='peak'
    r['_far']=g; r['_hi']=hi
pairs=[]
for a,b in combinations(range(len(P)),2):
    if P[a][0]['sound']!=P[b][0]['sound'] or not (P[a][3] or P[b][3]): continue
    pairs.append((gap(P[a][1],P[b][1]),same(P[a][0],P[b][0]),P[a][0]['category'],P[a][0]['name'],P[b][0]['category'],P[b][0]['name'],P[b][3]))
pairs.sort(); g=np.array([p[0] for p in pairs]); print(len(P),'heard,',len(pairs),'pairs; dB apart: least %.1f, 1%% %.1f, 5%% %.1f, half %.1f'%(g[0],*np.percentile(g,(1,5,50)))); json.dump(pairs,open(folder+'/pairs.json','w')); 
LIM=dict(sound=float(os.environ.get('NEAR','4.5')),both=float(os.environ.get('NEARBOTH','6.5')))
gone={}
for d,s,ca,a,cb,b,bnew in pairs:
    if d>LIM['both']: break
    if a in gone or b in gone: continue
    vocal=ca==cb=='Vocal Chain'; lim=LIM['sound']*(.35 if vocal else 1); 
    if d<lim or (s>=.5 and d<LIM['both']*(.35 if vocal else 1)): gone[b if bnew else a]=f'{d:.1f} dB from {a if bnew else b} ({s:.0%} the same settings)'
for k,v in {**faults,**gone}.items(): print('  again:',k,'-',v)
print(len(faults),'with a fault,',len(gone),'too alike')
if len(sys.argv)>3: 
    q=json.load(open(sys.argv[3])) if os.path.exists(sys.argv[3]) else {}; 
    for k in {**faults,**gone}: q[k]=q.get(k,0)+1
    json.dump(q,open(sys.argv[3],'w'))
