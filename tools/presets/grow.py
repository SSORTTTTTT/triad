# Batch after batch: more presets in Triad's 23 categories, by rules (docs/V27-PRESETS.md) and chance. Each batch has its own seed and its own leaning; which come out too alike is found by
# alike.py (from their sound), and those are made again with another seed.   python3 grow.py <batch> <per category> [redo.json]
import sys, json, random, math
from recipes import *   # the shapes, the effects, the first 46
BATCH=int(sys.argv[1]); EACH=int(sys.argv[2]); redo=json.load(open(sys.argv[3])) if len(sys.argv)>3 else {}
OUT=[]; LEAN=True if BATCH==2 else False   # batch 2: gentle distortion in nearly every moving one (Thomas, 27 December, 21:01, "just for the next batch")
r=random.Random()
def u(a,b,n=3): return round(r.uniform(a,b),n)
def lu(a,b): return round(math.exp(r.uniform(math.log(a),math.log(b))),2)
def pick(*a): return r.choice(a)
def some(p): return r.random()<p
# ---- rhythms and lines ----
def euclid(k,n,rot=0): e=[(i*k)%n<k for i in range(n)]; return [e[(i+rot)%n] for i in range(n)]
def bar(k=None,n=16):
    k=k or pick(5,6,7,9,10,11); return ''.join('X' if h and i%4==0 else 'x' if h else '.' for i,h in enumerate(euclid(k,n,pick(0,0,2,3,5))))
def hold(t,p=.35):   # some of the notes last longer
    o=list(t)
    for i in range(1,len(o)):
        if o[i]=='.' and o[i-1] in 'xX-' and some(p): o[i]='-'
    return ''.join(o)
def rhythm(bars,p=.35):   # A A' A B: a bar that comes back, and a last one that answers
    a=hold(bar(),p); b=hold(bar(pick(9,10,11,13)),p*.6); c=hold(a[:12]+bar(pick(9,11,12))[12:],p)
    return {2:a+pick(b,c),4:a+c+a+b,8:a+c+a+b+a+c+hold(bar(),p)+hold(bar(13),.2)}[bars]
def rhythmic(bars,kind=None,off=0.0):
    t=rhythm(bars); kind=kind or pick('gate','gate','decay','decay','soft'); return gate(t,off=off,duty=u(.62,.95,2)) if kind=='gate' else decay(t,off=off,curve=u(-4.5,-1.8,2)) if kind=='decay' else decay(t,off=off,curve=u(-1.2,-.4,2))
def levels(n): 
    x=r.random(); o=[]
    for _ in range(n): x=min(1,max(0,x+pick(-.45,-.3,-.18,.18,.3,.45))); o.append(round(x,2))
    return o
def walk(bars,per=None,glide=None):   # steps that wander: a motif, again, changed, again
    per=per or pick(4,8,8,16); a=levels(per); b=a[:per//2]+levels(per-per//2); s=(a+b)*(bars//2); 
    if bars>2: s=s[:-per]+levels(per)
    return steps(s,glide if glide is not None else pick(0,0,.1,.3,.6))
def swell(bars,humps=None):   # long waves
    humps=humps or {2:pick(1,2),4:pick(1,2,2),8:pick(1,1,2,3)}[bars]; p=[]; lo=u(0,.15,2)
    for h in range(humps):
        a,b=h/humps,(h+1)/humps; m=a+(b-a)*u(.3,.8,2); top=u(.75,1,2); p+=[[a,lo,u(.6,2.6,2)],[m,top,u(-2.4,-.6,2)]]
    return p+[[1,lo,0]]
def rise(bars): e=pick(.94,.97,.985); return [[0,u(0,.1,2),u(1.2,3.2,2)],[e,1,0],[e,0,0],[1,0,0]]
def wob(bars,kinds=('sine','sine','saw','ramp')):
    seq=[]; k=pick(*kinds); motif=[pick(2,4,4,6,8),pick(3,4,6,8,12)]
    for b in range(bars): n=motif[b%2] if b<bars-1 and some(.7) else pick(1,2,3,6,8,12,16); seq.append((1,n,u(0,.18,2),u(.78,1,2),k if some(.75) else pick(*kinds)))
    return wobble(seq)
def shaped(kind,bars): return {'rhythm':lambda: rhythmic(bars,off=u(0,.12,2)),'walk':lambda: walk(bars),'swell':lambda: swell(bars),'rise':lambda: rise(bars),'wob':lambda: wob(bars)}[kind]()
# ---- effects by chance, each within what sounds good ----
MODES=['Tube','Soft Clip','Tape Sat.','Asym','Overdrive','Soft Sat.','Diode 1','Sine Shaper','Stomp Box','Linear Fold','Hard Clip','Diode 2','Sin Fold','Downsample','Rectify','Zero-Square']; ROUGH={'Hard Clip','Diode 1','Diode 2','Linear Fold','Sin Fold','Zero-Square','Downsample','Rectify'}; turn=[0]
def gentle(): m=MODES[turn[0]%16]; turn[0]+=1; return DIST(m,u(.2,.55),u(.2,.5) if m in ROUGH else u(.40,.70),str(int(lu(6000,16000)))),m in ROUGH
def crunch(lo=.25,hi=.55,mix=(.3,.6)): m=pick('Tube','Soft Clip','Overdrive','Asym','Stomp Box','Soft Sat.','Diode 1','Tape Sat.'); return DIST(m,u(lo,hi),u(*mix),str(int(lu(5000,14000))))
def sat(): return SAT(pick('Tape','Tube','Transformer'),u(.25,.55),u(.4,.75),Warmth=u(.3,.85),Color=u(.3,.7))
def shaper(): return fx('Waveshaper',pick('Chebyshev','Asymmetric','Sine fold'),Amount=u(.2,.5),Mix=u(.25,.5))
def mover(slow=False): return pick(lambda: CHORUS(pick('Classic','Wide'),lu(.12,.9),u(.2,.5),u(.22,.5)),lambda: PHASE(pick('4-stage','8-stage'),lu(.05,.6),u(.2,.65),u(.25,.5)),lambda: FLANGE(pick('Classic','Through-zero'),lu(.04,.4),u(.2,.65),u(.2,.45)),lambda: HYPER(u(.15,.5),u(.25,.7),u(.25,.55),pick('Wide','Classic')),lambda: BODE(pick('Stereo spread','Left down, right up'),lu(1.5,14),u(.25,.5),Spread=u(.2,.7),Blur=u(.2,.7)))()
def echo(big=False): return DELAY(pick('Stereo','Ping-pong','Ping-pong'),pick('1/8','1/8 dotted','1/8 dotted','1/4','1/16 dotted','1/8 triplet','1/4 dotted','1/4 triplet'),u(.35,.62) if big else u(.18,.42),u(.24,.42) if big else u(.10,.24))
def verb(kind=None,big=False): k=kind or pick('Plate','Plate','Hall','Hall','Room','Space'); return VERB(k,u(.6,.9) if big else u(.25,.6),lu(3,8) if big else lu(.6,2.8),u(.26,.48) if big else u(.08,.22),pre=pick(0,0,12,24,40),low=int(lu(180,600)),high=int(lu(5500,16000)),Diffusion=u(.4,.9),**({} if k=='Space' else {}))
SPACES={'Spring':['Amp Spring','Two Springs','Long Spring','Loose Coil','Drip','Dub Tank','Dark Spring'],'Room':['Quiet Pool','Small Room','Wood Room','Tiled Bathroom','Studio','Garage','Stairwell','Tunnel','Chapel','Big Hall','Cathedral','Hangar'],'Plate':['Silver Plate','Dark Plate','Bright Plate','Gold Foil','Big Sheet','Slow Plate'],'Metal':['Singing Bowl','Gong','Steel Pipe','Wind Chimes','Oil Drum','Tin Can','Iron Gate'],'Cabs':['Four Speakers','Small Amp','Club Stack','Old Radio','Telephone','Megaphone','Toy Speaker','Next Door'],'Weird':['Kaleidoscope','Backwards','Broken Glass','Chains in a Tunnel','Breathing','Steel Sweep','Under Water','Swarm','Choir in the Wall','Stutter','Rain on Tin','Falling','Black Hole']}
def room(kind,lo=.12,hi=.32,**k): d=SPACE(kind,pick(*SPACES[kind]),u(lo,hi),u(.35,.7),u(.35,.7),**k); d['k']['Gain']='-8' if kind=='Cabs' else '0'; return d
def lpf(a,b): return FILT(pick('Low 6','Low 12','Low 12','Ladder low 6'),int(lu(a,b)),u(.03,.25),u(0,.25))
def comp(a=-28,b=-18): return COMP(pick('Clean','Glue','Punchy'),int(r.uniform(a,b)),u(2,4.5,1),u(1,4,1))
def shelf(db): return EQ(('High shelf',int(lu(5000,11000)),db,.71),('Low cut',int(lu(45,110)),0,.71))
def cross(lo=(170,290),hi=(2000,3900)): return (int(r.uniform(*lo)),int(r.uniform(*hi)))
# ---- characters of the still ones: (band 2, band 3, after) ----
def bright(): return [crunch(.2,.42,(.25,.5)),mover()],[HYPER(u(.2,.45),u(.3,.7),u(.3,.6))],[echo(),VERB('Plate',u(.25,.5),lu(.9,2.2),u(.10,.2),low=int(lu(250,500)),high=int(lu(12000,18000))),shelf(u(1.5,3.5,1))]
def warm(): return [SAT(pick('Tube','Tape'),u(.35,.6),u(.5,.8),Warmth=u(.6,.95)),CHORUS('Classic',lu(.2,.7),u(.2,.4),u(.18,.35))],[lpf(4500,9000)],[VERB('Hall',u(.4,.65),lu(1.8,3.5),u(.12,.24),low=250,high=int(lu(4500,8000)))]
def wide(): return [CHORUS('Wide',lu(.15,.6),u(.3,.55),u(.35,.55)),UTIL(Width='1.35')],[HYPER(u(.3,.6),u(.5,.9),u(.4,.7),'Wide'),UTIL(Width='1.6')],[DELAY('Stereo',pick('1/16','1/16 dotted','1/8'),u(.1,.25),u(.12,.22)),verb('Hall')]
def vintage(): return [SAT('Transformer',u(.35,.6),u(.5,.8)),PHASE('4-stage',lu(.1,.5),u(.2,.5),u(.3,.5))],[lpf(6000,11000),FLANGE('Classic',lu(.06,.3),u(.2,.5),u(.15,.3))],[room('Spring',.14,.3),DELAY('Stereo',pick('1/8','1/4','1/8 dotted'),u(.25,.45),u(.10,.2))]
def gritty(): return [DIST(pick('Diode 1','Hard Clip','Stomp Box','Overdrive','Asym'),u(.4,.62),u(.4,.65),str(int(lu(5000,10000)))),comp()],[DIST(pick('Tube','Overdrive','Diode 2'),u(.3,.5),u(.3,.5),str(int(lu(7000,14000))))],[room('Cabs',.2,.45),VERB('Room',u(.2,.4),lu(.4,1),u(.06,.14),low=300)]
def dreamy(): return [BODE('Stereo spread',lu(1.5,7),u(.3,.5),Spread=u(.4,.8)),VERB(pick('Space','Hall'),u(.65,.9),lu(4,8),u(.28,.45),low=int(lu(220,450)))],[echo(True),mover()],[VERB('Plate',u(.5,.8),lu(2.5,5),u(.14,.26),low=350,high=int(lu(9000,16000)))]
def metallic(): return [room('Metal',.16,.34),PHASE('8-stage',lu(.08,.5),u(.4,.75),u(.25,.45))],[FILT(pick('Comb +','Comb -','Comb high +'),int(lu(900,4000)),u(.25,.55),0,u(.25,.5)),BODE('Left down, right up',lu(6,40),u(.2,.4))],[verb('Plate')]
def tight(): return [comp(-30,-22),sat()],[comp(-34,-26),shelf(u(1,3,1))],[VERB('Room',u(.15,.35),lu(.3,.8),u(.07,.16),low=250)]
def hollow(): return [FILT(pick('Notch 12','Notch 24','Peak 12','Peak + Notch 12','Low + Notch 12'),int(lu(500,1900)),u(.35,.7),u(.05,.3),u(.6,.95)),CHORUS('Wide',lu(.15,.6),u(.2,.5),u(.2,.4))],[room('Plate',.2,.4)],[echo()]
def folded(): return [shaper(),lpf(3500,9000)],[DIST(pick('Sin Fold','Linear Fold','Sine Shaper'),u(.2,.4),u(.25,.45),'12000'),HYPER(u(.2,.4),u(.3,.6),u(.2,.45))],[echo(),verb('Hall')]
CHAR=[bright,warm,wide,vintage,gritty,dreamy,metallic,tight,hollow,folded]
def tone(): return pick(lambda: EQ(('High shelf',int(lu(2500,6000)),u(-9,-5,1),.71),('Low shelf',int(lu(160,320)),u(2,4,1),.71)),lambda: EQ(('High shelf',int(lu(3000,7000)),u(4,7,1),.71),('Low shelf',int(lu(180,400)),u(-6,-3,1),.71)),lambda: EQ(('Bell',int(lu(600,1500)),u(-9,-5,1),.7)),lambda: EQ(('Bell',int(lu(900,2400)),u(5,8,1),1.1),('High shelf',7000,u(-6,-3,1),.71)),lambda: EQ(('Bell',int(lu(350,800)),u(4,7,1),1.0),('High shelf',int(lu(4000,8000)),u(-5,-2,1),.71)),lambda: EQ(('Low cut',int(lu(180,420)),0,.71),('High shelf',5000,u(1,4,1),.71)))()
def bode(deep=False): return BODE(pick('Shift','Shift','Stereo spread','Left down, right up'),pick(1,1,-1)*pick(u(3,12,1),u(22,80,0),u(95,260,0)),u(.45,.85),Spread=u(.15,.6),Blur=u(.1,.5),Drift=u(0,.35),**({'Feedback':u(.25,.55),'Delay':str(u(8,60,1))} if some(.4) else {}))
def bite(moving=False): return DIST(pick(*MODES),u(.3,.65),u(.35,.70),str(int(lu(6000,15000))))
def with_bode(cat,i,q,bars):   # Bode on one-note sounds, on the top end, into the distortion or out of it (Thomas, 27 December, 21:20)
    before={'Synth Bass':(2,7),'808 and Kick':(4,),'Wobble and Growl':(1,4),'Moving Leads':(2,),'Leads':(4,)}; after={'Synth Bass':(5,),'808 and Kick':(1,),'Wobble and Growl':(6,),'Moving Leads':(6,),'Leads':(1,)}; k=i%8; way=1 if k in before.get(cat,()) else 2 if k in after.get(cat,()) else 0
    if not way: return
    keep=q['b3'] if cat in ('Moving Leads','Leads') else []; q['b3']=keep+([bode(),bite()] if way==1 else [bite(),bode()]); g=q.get('gain',(0,0,0)); q['gain']=(g[0],g[1],max(g[2],2)); q['bode']='Bode into distortion' if way==1 else 'Distortion into Bode'
    if q.get('lfos'):
        n=len(keep)+(1 if way==1 else 2); e=q['b3'][n-1]; e['k'].pop('Delay',None); e['k'].pop('Feedback',None); a=u(60,260,0); q['lfos']=[l for l in q['lfos'] if keep or l['band']!=3 or l['to'][0][0]=='Volume']+[L(3,bars,pick(lambda: walk(bars),lambda: swell(bars),lambda: wob(bars))(),(f'{n}:Shift',str(-round(a*u(.1,.8,2))),str(a)))]
def combo(cat,i,q):   # one in four: distortion and reverb; one in four: distortion, reverb and delay (Thomas, 27 December, 21:20)
    want={1:2,3:3}.get((i+{'Leads':1,'Pads':1,'Space':1}.get(cat,0))%4,0)
    if not want or cat=='Vocal Chain': return
    chains=[q['b1'],q['b2'],q['b3'],q.get('pre',[]),q.get('post',[])]; has={('Reverb' if e['t']=='Convolve' else e['t']) for c in chains for e in c}; top=cat in ('Synth Bass','808 and Kick','Wobble and Growl'); b=q['b3'] if top or cat in ('Drums and Loops','Moving Drums') else q['b2']; moving=bool(q.get('lfos'))
    d=[] if 'Distortion' in has else [DIST(pick(*MODES),u(.3,.62),u(.3,.62),str(int(lu(5000,14000))))]; v=[] if 'Reverb' in has else [VERB(pick('Plate','Hall','Room','Space'),u(.4,.8),lu(1.0,4.5),u(.18,.36),pre=pick(0,12,24),low=int(lu(250,600)),high=int(lu(6000,15000)))]; e=[] if want<3 or 'Delay' in has else [DELAY(pick('Ping-pong','Stereo'),pick('1/8','1/8 dotted','1/16 dotted','1/4','1/8 triplet'),u(.3,.55),u(.18,.34))]
    b+=pick(d+e+v,e+d+v,e+v+d,v+d+e); q['combo']='distortion + reverb' if want==2 else 'distortion + reverb + delay'   # clean echoes of a dirty sound, dirty echoes, a dirty room
def few_lows(): return [SAT(pick('Tape','Tube'),u(.2,.4),u(.3,.6))] if some(.08) else []
def melodic(cat,sound,i,big=None):
    c=CHAR[(i+{'Leads':0,'Plucks and Keys':3,'Pads':6}[cat])%len(CHAR)]; b2,b3,post=c(); low=few_lows()
    if cat=='Pads' and some(.6): post=post[:-1]+[verb(pick('Hall','Space'),True)]
    if cat=='Plucks and Keys' and some(.5) and not any(x['t']=='Delay' for x in post): post=[echo()]+post
    return dict(sound=sound,cross=cross(),b1=low,b2=b2,b3=b3,post=post[:3],melodic=True)
def vocal(i):
    k=i%8; cut=int(lu(75,130)); eq=[('Low cut',cut,0,.71),('Bell',int(lu(220,480)),u(-4,-1.5,1),u(.8,1.6,2))]; k8=('High shelf',int(lu(8000,12500)),u(1,4,1),.71)
    st=[('Airy',[*eq,k8],[COMP('Glue',-24,3,3)],[COMP('Clean',-34,5,3),HYPER(u(.08,.18),u(.2,.4),u(.10,.2))],[VERB('Plate',.45,lu(1.2,2.2),u(.10,.18),pre=30,low=350,high=15000)]),
        ('Warm',[*eq],[SAT('Tube',u(.3,.45),u(.4,.6),Warmth=.8),COMP('Glue',-22,2.5,2)],[COMP('Clean',-32,5,1),lpf(9000,14000)],[VERB('Room',.35,lu(.5,1),u(.08,.15),low=250,high=7000)]),
        ('Pop',[*eq,('Bell',int(lu(2500,4500)),u(1.5,3,1),1.0),k8],[COMP('Punchy',-28,5,5),DIST('Soft Sat.',u(.15,.3),u(.2,.35))],[COMP('Clean',-36,7,4)],[DELAY('Stereo',pick('1/8','1/4'),u(.12,.25),u(.05,.10)),VERB('Plate',.35,1.4,u(.07,.13),pre=20,low=350)]),
        ('Dark',[*eq],[COMP('Punchy',-30,6,6),DIST('Tape Sat.',u(.2,.38),u(.3,.5))],[COMP('Clean',-36,6,2),lpf(7000,11000)],[VERB('Room',.2,.4,u(.04,.08),low=300)]),
        ('Close',[('Low cut',cut-15,0,.71),('Low shelf',160,u(1,2.5,1),.71)],[COMP('Clean',-34,4,5)],[COMP('Clean',-38,6,3)],[room('Room',.06,.12)]),
        ('Broadcast',[*eq,('Bell',int(lu(1200,2200)),u(1,2.5,1),.9)],[COMP('Punchy',-26,8,6),SAT('Transformer',u(.3,.5),u(.4,.6))],[COMP('Clean',-34,8,4)],[CLIP('Soft',-2,2)]),
        ('Soft',[*eq,('Bell',3200,u(-2.5,-1,1),1.2)],[COMP('Glue',-28,2.2,3),CHORUS('Wide',lu(.2,.5),u(.12,.25),u(.08,.16))],[COMP('Clean',-36,4,2)],[VERB('Hall',.5,lu(1.8,3),u(.10,.18),pre=40,low=350,high=9000),DELAY('Ping-pong','1/4',u(.15,.25),u(.05,.09))]),
        ('Doubled',[*eq,k8],[COMP('Glue',-26,4,4),HYPER(u(.1,.2),u(.2,.35),u(.18,.3),'Classic')],[COMP('Clean',-34,6,3),HYPER(u(.12,.22),u(.2,.4),u(.2,.35))],[DELAY('Ping-pong','1/8',u(.1,.2),u(.05,.10)),VERB('Plate',.3,1,u(.06,.1),low=400)])][k]
    return dict(sound='voice',cross=(int(r.uniform(140,230)),int(r.uniform(4200,6200))),b1=[COMP('Clean',int(r.uniform(-28,-20)),u(2,4,1),u(0,2,1))],b2=st[2],b3=st[3],pre=[EQ(*st[1])],post=st[4])
def bass(i,sound='bass'):
    clean=i%2==0; k=i//2%4; big=sound=='808'; x=(int(r.uniform(80,125)),int(r.uniform(800,1500)))
    top=[lambda: [CHORUS('Wide',lu(.3,.9),u(.2,.4),u(.25,.45))],lambda: [DIST(pick('Diode 1','Hard Clip','Overdrive'),u(.4,.65),u(.45,.75),'11000')],lambda: [HYPER(u(.2,.4),u(.2,.5),u(.3,.5)),crunch(.35,.6,(.4,.7))],lambda: [FLANGE('Classic',lu(.08,.3),u(.3,.6),u(.25,.4)),DIST('Soft Clip',u(.4,.6),u(.5,.8),'12000')]][k]()
    mid=[lambda: [DIST(pick('Overdrive','Tube','Stomp Box'),u(.4,.65),u(.5,.8),str(int(lu(5000,10000))))],lambda: [shaper(),SAT('Tube',u(.4,.6),u(.5,.8))],lambda: [DIST(pick('Linear Fold','Sin Fold','Asym'),u(.3,.5),u(.35,.6),'8000'),lpf(2500,7000)],lambda: [room('Cabs',.35,.6),DIST('Tape Sat.',u(.4,.6),u(.5,.8))]][(k+(1 if big else 0)+(0 if clean else 2))%4]()
    if clean: low=[UTIL(Width=0.0)]+pick([COMP('Clean',-20,3,1.5)],[COMP('Punchy',-18,3,2)],[],[SAT('Transformer',u(.08,.16),u(.2,.3))]); post=[] if some(.5) else [COMP('Glue',-14,2,1)]
    else: low=[DIST(['Tube','Hard Clip','Asym','Diode 2'][k],u(.38,.66),u(.55,.9),str(int(lu(2500,6000)))),UTIL(Width=0.0)]+([] if some(.5) else [COMP('Punchy',-16,4,2)]); post=[CLIP(pick('Analog','Soft','Hard'),-1.5,u(1,3.5,1))]
    return dict(sound=sound,cross=x,b1=low,b2=mid,b3=top,post=post,gain=(-2,u(1,4,1),u(3,8,1)) if not big else (0,u(1,4,1),u(3,7,1)),sub='Clean Sub' if clean else 'Distorted Sub')
def drums(i):
    k=i%8; kick=[COMP('Punchy',int(r.uniform(-26,-18)),u(3,6,1),u(2,5,1))]; v=lambda t,**q: TT(volume=(pick(2,4),t),**q)
    if k in (2,6): b=pick(2,4); return dict(sound='drums',cross=(int(r.uniform(120,170)),int(r.uniform(2800,4200))),b1=kick,b2=[TT(volume=(b,rhythmic(b,pick('gate','decay')))),crunch(.25,.45,(.25,.5))],b3=[TT(volume=(b,rhythmic(b,'gate',off=u(0,.1,2)))),pick(mover(),HYPER(.2,.4,.3))],post=[VERB('Room',.3,lu(.4,1),u(.06,.14),low=300)],chop=True)
    st=[([crunch(.35,.6,(.4,.7)),COMP('Punchy',-30,8,8)],[COMP('Glue',-30,5,4)],[COMP('Glue',-14,3,2)]),([room('Room',.14,.28)],[shelf(u(2,4,1))],[COMP('Glue',-18,2.5,2)]),None,([DIST('Downsample',u(.25,.45),u(.35,.6),'9000')],[DIST('Downsample',u(.3,.5),u(.3,.5),'11000'),lpf(8000,13000)],[SAT('Tape',.4,.5)]),([room('Metal',.12,.24)],[FLANGE('Classic',lu(.06,.3),u(.3,.6),u(.2,.35))],[COMP('Glue',-16,2,1)]),([SAT('Transformer',.5,.7),lpf(3000,6000)],[lpf(6000,9500)],[room('Weird',.04,.10),EQ(('Low cut',55,0,.71),('Bell',400,2,.8))]),None,([VERB('Plate',u(.3,.5),lu(.7,1.6),u(.14,.26),low=400)],[HYPER(u(.1,.25),u(.3,.6),u(.3,.5)),DELAY('Ping-pong','1/16',.2,u(.10,.2))],[CLIP('Soft',-2,3)])][k]
    return dict(sound='drums',cross=(int(r.uniform(120,180)),int(r.uniform(2800,4500))),b1=kick+([SAT('Tube',u(.2,.4),u(.3,.5))] if some(.5) else []),b2=st[0],b3=st[1],post=st[2])
def lofi(i):
    k=i%8; st=[([SAT('Tape',u(.5,.7),u(.7,.9),Warmth=.9),room('Cabs',.2,.4)],[lpf(3000,5500)],[CHORUS('Classic',lu(.3,.8),u(.3,.5),u(.35,.5)),EQ(('High cut',int(lu(6000,9000)),0,.71),('Low cut',90,0,.71))]),([DIST('Downsample',u(.35,.55),u(.4,.6),'7000')],[DIST('Downsample',u(.4,.6),u(.4,.6),'8000')],[lpf(5500,8500)]),([SPACE('Cabs','Old Radio',u(.6,.85),.5,.5,Gain='-8'),DIST('Diode 1',u(.25,.45),u(.3,.5))],[FILT('Low 24',int(lu(3000,4500)),.1)],[SPACE('Weird','Needle and Dust',u(.06,.14))]),([SAT('Transformer',.5,.7),BODE('Shift',u(-6,6,1),u(.3,.5),Drift=u(.4,.8))],[lpf(3500,6500),mover()],[VERB('Room',.4,1,u(.10,.2),low=300,high=4500)]),
        ([SPACE('Cabs','Toy Speaker',u(.5,.75),.5,.55,Gain='-8')],[lpf(5000,8000)],[room('Room',.12,.26)]),([SAT('Tube',.6,.8,Warmth=.9),FILT('Peak 12',int(lu(600,1400)),.35,.2,.7)],[FILT('Low 12',int(lu(2600,4000)),.15,.2)],[room('Spring',.14,.28)]),([DIST('Tape Sat.',u(.45,.65),u(.6,.85),'5000'),FLANGE('Classic',lu(.05,.2),u(.1,.3),u(.3,.5))],[lpf(4000,7000)],[COMP('Glue',-24,4,3)]),([SPACE('Cabs','Next Door',u(.5,.8),.5,.5,Gain='-8')],[lpf(2500,4000)],[verb('Hall')])][k]
    return dict(sound=pick('loop','pluck','loop'),cross=cross((150,240),(2000,3200)),b1=[],b2=st[0],b3=st[1],post=st[2])
def space(i):
    k=i%8; st=[([VERB('Hall',u(.8,.95),lu(5,10),u(.34,.5),pre=pick(20,40,60),low=300)],[VERB('Hall',u(.7,.95),lu(4,9),u(.4,.6),low=700,high=16000)],[]),([DELAY('Stereo',pick('1/8 dotted','1/4','1/4 dotted'),u(.55,.75),u(.35,.5)),SAT('Tape',.4,.6)],[lpf(4000,8000)],[SPACE('Spring',pick('Dub Tank','Long Spring','Drip'),u(.2,.36))]),([BODE('Shift',pick(4,7,-5,12),u(.3,.45),Delay='180',Feedback=u(.3,.6)),VERB('Space',.8,6,u(.3,.45),low=300)],[HYPER(.4,.8,.6),VERB('Hall',.8,6,.45,low=600)],[]),([SPACE('Weird',pick('Backwards','Breathing','Choir in the Wall'),u(.34,.5),.6)],[verb('Hall',True)],[echo()]),
        ([SPACE('Room',pick('Tunnel','Hangar','Stairwell'),u(.34,.5),.7),DELAY('Ping-pong','1/8',u(.3,.5),u(.15,.28))],[SPACE('Room','Stairwell',.35,.6)],[]),([SPACE('Weird','Under Water',u(.4,.6),.6),lpf(1800,4000)],[lpf(3000,6000),CHORUS('Wide',.2,.5,.5)],[VERB('Space',.7,5,.2,low=250)]),([SPACE('Weird','Black Hole',u(.35,.55),.75)],[DELAY('Ping-pong','1/4 triplet',.6,.45),PHASE('8-stage',.06,.5,.4)],[VERB('Hall',.9,8,.2,low=350)]),([DELAY('Ping-pong',pick('1/16 dotted','1/8 triplet'),u(.55,.75),u(.35,.5)),PHASE('4-stage',lu(.08,.3),.4,.35)],[DELAY('Stereo','1/16',.5,.35),HYPER(.3,.6,.4)],[VERB('Plate',.6,lu(2,4),.22,low=400)])][k]
    return dict(sound=pick('loop','pluck','lead'),cross=cross(),b1=[],b2=st[0],b3=st[1],post=st[2])
# ---- what moves: (the effect, [(knob, from, to), ...], which shapes suit it) ----
MOVES={'low':lambda: (FILT(pick('Low 12','Low 24','Ladder low 12','Ladder low 24','Ladder low 18'),2000,u(.2,.45),u(.05,.3)),[('Cutoff',str(int(lu(220,700))),str(int(lu(6000,15000))))],('rhythm','walk','swell','wob')),
 'band':lambda: (FILT(pick('Band 12','Peak 24','Band + Peak 12','Low + Band 12'),1200,u(.3,.55),u(.05,.3),u(.65,1)),[('Cutoff',str(int(lu(300,600))),str(int(lu(2800,7500))))],('walk','swell','wob')),
 'talk':lambda: (FILT(pick('Low + Peak 12','Peak + Peak 12','Low > Peak > High 12','Low > Notch > High 12'),900,u(.45,.68),u(.1,.35),u(.75,1)),[('Cutoff',str(int(lu(240,420))),str(int(lu(1900,4600))))],('wob','walk')),
 'comb':lambda: (FILT(pick('Comb +','Comb -','Comb low +','Comb high +'),900,u(.35,.6),0,u(.35,.6)),[('Cutoff',str(int(lu(200,500))),str(int(lu(1800,5000))))],('swell','walk','wob')),
 'jet':lambda: (FLANGE(pick('Through-zero','Classic'),lu(.03,.12),.4,.4),[('Feedback',u(.05,.2),u(.65,.88)),('Mix',u(.08,.2),u(.45,.68))],('swell','rise','walk')),
 'phase':lambda: (PHASE(pick('4-stage','8-stage'),lu(.06,.5),.4,.4),[('Feedback',u(.05,.2),u(.65,.9)),('Mix',u(.1,.2),u(.5,.7))],('swell','walk','rhythm')),
 'throw':lambda: (DELAY(pick('Ping-pong','Stereo'),pick('1/8 dotted','1/8','1/4','1/16 dotted','1/8 triplet'),.4,.2),[('Mix',u(.0,.06),u(.45,.68)),('Feedback',u(.15,.3),u(.55,.75))],('walk','rhythm','rise')),
 'bloom':lambda: (VERB(pick('Hall','Plate','Space'),u(.6,.9),lu(2.5,6),.2,low=int(lu(300,600)),high=int(lu(8000,16000))),[('Mix',u(.03,.10),u(.45,.72))],('swell','rhythm','rise')),
 'pan':lambda: (UTIL(Pan='0'),[('Pan',str(-u(.6,1,2)),str(u(.6,1,2)))],('walk','wob')),
 'width':lambda: (UTIL(Width='1'),[('Width',str(u(0,.3,2)),str(u(1.5,2,2)))],('swell','walk')),
 'shift':lambda: (BODE(pick('Shift','Stereo spread','Left down, right up'),0,u(.3,.5),Spread=u(.2,.6)),[('Shift',str(-u(4,45,0)),str(u(6,60,0)))],('walk','swell')),
 'chorus':lambda: (CHORUS('Wide',lu(.2,1.2),.4,.4),[('Depth',u(.05,.2),u(.6,.85)),('Mix',u(.1,.2),u(.5,.7))],('swell','walk')),
 'detune':lambda: (HYPER(.3,u(.4,.8),.4,pick('Wide','Classic')),[('Detune',u(.05,.15),u(.55,.8)),('Mix',u(.1,.25),u(.5,.7))],('swell','walk','rhythm')),
 'place':lambda: (lambda k: (SPACE(k,pick(*SPACES[k]),.2,u(.4,.7),u(.4,.65),**({'Gain':'-8'} if k=='Cabs' else {})),[('Mix',u(.0,.06),u(.45,.7))],('rhythm','walk','rise','swell')))(pick('Metal','Weird','Spring','Room','Plate')),
 'fold':lambda: (fx('Waveshaper',pick('Sine fold','Chebyshev','Asymmetric'),Amount=.3,Mix=u(.35,.6)),[('Amount',u(.02,.12),u(.3,.39))],('wob','walk','swell'))}
SUIT={'Moving Leads':(['low','throw','jet','shift','band','phase','bloom','comb','pan','detune'],('rhythm','walk','swell'),'lead'),'Moving Plucks':(['throw','band','pan','bloom','comb','low','place','shift','phase','detune'],('walk','rhythm','swell'),'pluck'),'Moving Pads':(['low','phase','bloom','chorus','comb','width','jet','place','band','detune'],('swell','swell','rise'),'pad'),'Filter Moves':(['band','comb','talk','low','jet','phase','band','comb','talk','low'],('swell','rise','walk','wob'),'loop'),'Moving Drums':(['bloom','band','place','pan','throw','comb','low','width','jet','phase'],('rhythm','walk','wob'),'drums'),'Vocal FX':(['throw','bloom','place','band','shift','comb','pan','detune','throw','jet'],('rhythm','walk'),'voice')}
def on(kind,fitting,liked,bars): c=[k for k in liked if k in fitting] or list(fitting); return shaped(pick(*c),bars)
def lean(b,lfos,band,bars,shape=None):   # the gentle distortion of batch 2, moved by the same line or one of its own
    if not LEAN: 
        if some(.3): b.append(sat())
        return
    d,rough=gentle(); b.append(d); k=len(b); top=pick(u(.28,.42),u(.42,.56),u(.56,.70)); to=(f'{k}:Mix',u(.0,.10),top) if rough and some(.6) else (f'{k}:Drive',u(.0,.15),top); 
    if shape is not None and some(.6): shape['to'].append(list(to))
    else: lfos.append(L(band,bars,shaped(pick('walk','swell','rhythm'),bars),to))
def moving(cat,i,bars):
    kinds,liked,sound=SUIT[cat]; main=kinds[i%len(kinds)]; second=pick(*[k for k in kinds if k!=main]); lfos=[]; b1=[]; b2=[]; b3=[]; post=[]
    e,to,fits=MOVES[main](); b2.append(e); m=L(2,bars,on(main,fits,liked,bars),*[('1:'+k,a,z) for k,a,z in to]); lfos.append(m); lean(b2,lfos,2,bars,m)
    e,to,fits=MOVES[second](); b3.append(e); lfos.append(L(3,bars,on(second,fits,liked,bars),*[('1:'+k,a,z) for k,a,z in to]))
    if cat in ('Moving Leads','Moving Drums','Vocal FX') and some(.5) or cat=='Moving Plucks' and some(.25): lfos.append(L(3,bars,rhythmic(bars,off=u(0,.2,2)),('Volume',u(0,.2,2))))
    if cat in ('Moving Drums','Vocal FX') and i%2==0: lfos.append(L(2,bars,rhythmic(bars),('Volume',0.0)))
    if cat=='Vocal FX' and i%2==0: lfos.append(L(1,bars,rhythmic(bars),('Volume',0.0)))
    if cat=='Filter Moves' and some(.4): b1=[FILT('High 24',20,.1)]; lfos.append(L(1,bars,rise(bars),('1:Cutoff','20',str(int(lu(300,900))))))
    if cat=='Moving Drums': b1=[COMP('Punchy',int(r.uniform(-24,-18)),u(3,5,1),u(2,4,1))]; post=[COMP('Glue',-18,2.5,2)] if some(.5) else [VERB('Room',.3,.7,u(.05,.12),low=300)]
    elif main not in ('throw','bloom') : post=[echo(),verb()] if some(.6) else [verb()]
    else: post=[verb()] if main=='throw' else [echo()]
    if cat=='Moving Pads': post=[verb(pick('Hall','Space','Plate'),some(.5))]
    if cat=='Vocal FX': post=[echo(some(.5)),verb('Hall')]
    if cat.startswith('Moving') and cat!='Moving Drums' and not b1: b1=few_lows()
    return dict(sound=sound,cross=cross((130,180),(2600,3800)) if cat=='Moving Drums' else cross(),b1=b1,b2=b2,b3=b3,post=post,lfos=lfos,gain=(0,0,u(1,4,1)),melodic=cat.startswith('Moving') and cat!='Moving Drums')
def arp(i,bars):
    b2=[FILT(pick('Ladder low 24','Low 24','Band 12','Ladder low 12','Low + Peak 12','Peak 24'),1500,u(.25,.55),u(.05,.25))]; per=pick(8,8,16); t=['X-X-X-X-X-X-X-X-','X.x.X.x.X.x.X.xx','X--x--x-X--x--x-','x.xXx.xXx.xXx.Xx','X-x-xXx-X-x-xXxx','X..X..X.X..X..X.','XxXxXxXxXxXxXxXx','X-.x-.X-.x-.X-x-'][i%8]*bars; t2=[ '.x'*8,'..X.'*4,'xXx.'*4,'X...x..x..x.x...','.xX.'*4,'x..x..x.x..x..x.','..xX..xX..xX.xXx','X.xxX.xxX.xxXxxx'][(i*3+1)%8]*bars; kind=pick('decay','decay','gate')
    make=lambda s,k: decay(s,curve=u(-4.5,-1.8,2)) if k=='decay' else gate(s,off=0,duty=u(.55,.9,2)); line=walk(bars,per,0); m=L(2,bars,line,('1:Cutoff',str(int(lu(280,520))),str(int(lu(5000,13000))))); lfos=[L(1,bars,gate('X...x...'*2*bars if some(.5) else 'X.......x.x.....'*bars,off=0,duty=.9),('Volume',0.0)),L(2,bars,make(t,kind),('Volume',0.0)),m,L(3,bars,make(t2,pick('decay','gate')),('Volume',0.0))]; lean(b2,lfos,2,bars,m)
    b3=[pick(FILT('High 12',int(lu(2200,4000)),u(.1,.4)),HYPER(u(.2,.5),u(.3,.7),u(.3,.6)),PHASE('4-stage',lu(.1,.6),u(.3,.7),.45),UTIL(Pan='0'))]
    if b3[0]['t']=='Utility': lfos.append(L(3,bars,walk(bars,8,0),('1:Pan','-0.95','0.95')))
    return dict(sound='chords',cross=cross((160,230),(2000,3000)),b1=[],b2=b2,b3=b3,post=[echo(),verb(pick('Plate','Hall')),CLIP('Soft',-3,2)],lfos=lfos,gain=(-3,0,6),melodic=True)
def growl(i,bars):
    e,to,_=MOVES[['low','talk','low','comb','talk','band','low','talk'][i%8]](); e['k']['Drive']=u(.2,.45); w=wob(bars,[('sine',),('sine','saw'),('saw',),('sine','ramp'),('ramp',),('sine',),('saw','sine'),('sine',)][i%8]); b2=[e]; m=L(2,bars,w,*[('1:'+k,str(int(lu(140,260))) if k=='Cutoff' else a,z) for k,a,z in to]); lfos=[m]; lean(b2,lfos,2,bars,m)
    if some(.6): b2.insert(0,fx('Waveshaper',pick('Sine fold','Asymmetric','Chebyshev'),Amount=u(.2,.38),Mix=u(.3,.6))); [t.__setitem__(0,str(int(t[0][0])+1)+t[0][1:]) for l in lfos for t in l['to'] if t[0][0].isdigit()]
    b3=[DIST(pick('Diode 1','Overdrive','Linear Fold','Stomp Box'),u(.30,.65),u(.35,.70),'14000')]+([mover()] if some(.5) else []); lfos.append(L(3,bars,w if some(.6) else rhythmic(bars),('Volume',u(0,.08,2))))
    return dict(sound='longbass',cross=(int(r.uniform(90,130)),int(r.uniform(1600,2400))),b1=[UTIL(Width=0.0)]+([COMP('Clean',-18,3,1)] if some(.5) else []),b2=b2,b3=b3,post=[CLIP('Soft',-1.5,1)],lfos=lfos,gain=(-1,0,u(8,12,1)),sub='Clean Sub')
folder=[0]
def timed(cat,i,bars):
    T=cat.startswith('Time'); V='Volume' in cat; M='Motion' in cat; sound=pick('loop','loop','pluck','loop') if T else pick('pad','chords','loop','pad'); st={}; pre=[]; post=[]; note=''
    if T:
        f=folder[0]%5; folder[0]+=1; ks=r.sample(range(len(pats[f])),min(4,len(pats[f]))); a,b,c,d=ks; plan={2:pick([a,b],[None,a],[a,a]),4:pick([None,a,None,b],[a,b,a,c],[None,None,a,b],[a,None,b,c]),8:pick([None,a,None,b,None,a,c,d],[None,None,None,a,None,None,b,c],[a,None,b,None,a,None,c,d])}[bars]; st['time']=(bars,phrase(f,plan)); note=['Octave down','Octave up','Reverse','Chops','Pitch + chops'][f]+': '+', '.join(names[f][k] for k in dict.fromkeys(x for x in plan if x is not None))
    if V and T: st['volume']=(bars,gate(pick('X---X---X---X---'*(bars-1)+'X-X-X-X-Xxxxxx..','X-------X-------'*(bars-1)+'X---X---X-X-X-..',rhythm(bars,.6)),off=0,duty=u(.86,.97,2)))
    b2=[]; b3=[]; b1=[]; lfos=[]
    if T: tt=TT(smooth=pick(3,4,5),**st); (pre if some(.6) else post).append(tt)
    elif i%3==0: post.append(TT(volume=(bars,rhythmic(bars,off=u(0,.08,2)))))   # over everything
    else: b2.append(TT(volume=(bars,rhythmic(bars)))); b3.append(TT(volume=(bars,rhythmic(bars))))
    if M:
        key=['low','bloom','jet','throw','comb','phase','band','shift'][i%8]; e,to,fits=MOVES[key](); b2.append(e); k=len(b2); m=L(2,bars,on(key,fits,('swell','walk','rise'),bars),*[(f'{k}:'+q,a,z) for q,a,z in to]); lfos.append(m); lean(b2,lfos,2,bars,m); key=pick('pan','detune','chorus','bloom','width','phase'); e,to,fits=MOVES[key](); b3.append(e); k=len(b3); lfos.append(L(3,bars,on(key,fits,('swell','walk'),bars),*[(f'{k}:'+q,a,z) for q,a,z in to])); post+= [verb()] if key!='bloom' else [echo()]
    else: c=CHAR[(i*3+len(cat))%len(CHAR)]; x2,x3,xp=c(); b2+=x2[:1 if V and not T else 2]; b3+=x3[:1]; post+=[q for q in xp if q['t'] in ('Delay','Reverb','Convolve')][:1 if some(.5) else 2]
    return dict(sound=sound,cross=cross(),b1=b1,b2=b2,b3=b3,pre=pre,post=post,lfos=lfos,gain=(0,0,u(1,4,1)),pattern=note)
# ---- names: a picture in two words, from what fits the category; none twice, none as one of the 46 or of his 42 ----
A={'bright':'Neon Silver Chrome Laser Crystal Solar Electric Mirror Platinum Prism Arctic Diamond Halogen Pixel Sapphire Zinc'.split(),'soft':'Velvet Cotton Amber Honey Linen Dusk Peach Cashmere Maple Pearl Feather Willow Cocoa Ivory Satin Moss'.split(),'dark':'Midnight Onyx Obsidian Charcoal Cellar Ravens Eclipse Basalt Shadow Graphite Nocturne Umber Hollow Sunken Indigo Raven'.split(),'space':'Lunar Comet Orbit Nebula Saturn Cosmic Aurora Zenith Stellar Far Distant Polar Astral Drifting Boundless Weightless'.split(),'old':'Rusty Faded Dusty Antique Attic Sepia Worn Vinyl Pawnshop Yellowed Crooked Polaroid Motel Garage Bent Forgotten'.split(),'rough':'Gravel Iron Copper Diesel Concrete Hornet Magnetic Volcanic Static Granite Furnace Raw Jagged Molten Steel Barbed'.split(),'move':'Rolling Swinging Tumbling Spinning Bouncing Flickering Winding Shifting Skating Surfing Sliding Dancing Racing Restless Spiral Zigzag'.split(),'wet':'Liquid Coral Tidal Lagoon Monsoon Harbor Glacier Misty Rainy Oceanic River Deepwater Seaside Marsh Foggy Waterfall'.split(),'time':'Backward Delayed Elastic Broken Folded Late Sudden Second Borrowed Missing Rewound Slipping Turning Upside Paused Stolen'.split()}
N={'Vocal Chain':(['soft','bright','dark'],'Booth Whisper Microphone Verse Chorus Balcony Headline Curtain Sunday Spotlight Letter Studio Voice Breath Hook Line'.split()),'Leads':(['bright','rough','space'],'Siren Arrow Falcon Blade Signal Skyline Rocket Beacon Anthem Streak Needle Voltage Horizon Whistle Lightning Torch'.split()),'Plucks and Keys':(['soft','bright','wet'],'Harp Marble Petals Raindrop Music Box Pebbles Chimes Lantern Teacup Origami Icicle Button Keys Beads Snowflake Bubble Domino'.split()),'Pads':(['space','soft','wet'],'Horizon Blanket Valley Sunrise Canopy Meadow Tide Cathedral Sky Garden Fog Ocean Mountain Haven Dawn Plateau'.split()),'Synth Bass':(['rough','dark','bright'],'Engine Foundation Piston Tunnel Bulldozer Floor Motor Anchor Cable Pillar Generator Bricks Subway Turbine Girder Chassis'.split()),'808 and Kick':(['dark','rough','space'],'Boom Thunder Trunk Quake Cannon Basement Hammer Crater Avalanche Knock Impact Pressure Boulder Drop Rumble Gravity'.split()),'Drums and Loops':(['rough','old','bright'],'Kit Pocket Break Alley Snap Workshop Warehouse Groove Parade Backbeat Clap Garage Rattle Crate Stomp Sticks'.split()),'Lo-fi':(['old','soft','dark'],'Cassette Radio Photograph Jukebox Diary Rooftop Postcard Turntable Camcorder Hallway Sunday Typewriter Arcade Bedroom Notebook Television'.split()),'Space':(['space','wet','dark'],'Canyon Temple Hangar Abyss Planetarium Void Echo Grotto Observatory Drift Chamber Galaxy Well Dome Lighthouse Station'.split()),
 'Moving Leads':(['move','bright','space'],'Serpent Kite Pendulum Firefly Hummingbird Chase Current Ribbon Meteor Runner Swallow Whip Circuit Spark Gust Vapor'.split()),'Moving Plucks':(['move','bright','wet'],'Marbles Stairs Pinball Crickets Hopscotch Carousel Dominoes Jigsaw Fireworks Drizzle Juggler Trampoline Grasshopper Puddles Confetti Coins'.split()),'Moving Pads':(['wet','space','move'],'Clouds Waves Breath Dunes Curtains Lungs Aquarium Weather Silk Swell Glow Jellyfish Current Veil Sails Moon'.split()),'Arps':(['bright','move','space'],'Ladder Staircase Circuit Grid Telegraph Typewriter Sequence Escalator Abacus Metronome Mosaic Checkerboard Clockwork Zipper Matrix Hexagon'.split()),'Wobble and Growl':(['dark','rough','wet'],'Beast Gator Bullfrog Dragon Crocodile Growler Wolf Monster Rhino Bear Mudslide Chainsaw Yeti Panther Kraken Gorilla'.split()),'Filter Moves':(['move','wet','space'],'Shutter Lens Periscope Blinds Tunnel Drawbridge Submarine Elevator Telescope Gate Wormhole Sunroof Hatch Airlock Pipeline Valve'.split()),'Moving Drums':(['move','rough','old'],'Machine Train Shuffle Conveyor Washer Drumline Robot Tumbler Piston Rollercoaster Breaker Skateboard Mixer Factory Blender Traffic'.split()),'Vocal FX':(['time','space','rough'],'Choir Parrot Ghost Stutter Hologram Megaphone Whispers Phantom Robot Séance Echo Chatter Scatter Mantra Glitch Choirboy'.replace('Séance ','Shout ').split()),
 'Time only':(['time','move','space'],'Clock Hourglass Loop Calendar Mirror Tape Corridor Staircase Yesterday Reel Orbit Hallway Dream Memory Tape Escape'.split()),'Volume only':(['bright','move','dark'],'Strobe Shutter Pulse Morse Blinker Heartbeat Lighthouse Flicker Gate Switch Semaphore Turnstile Slicer Fence Picket Beacon'.split()),'Time and Volume':(['time','rough','bright'],'Puzzle Collage Scissors Patchwork Cutout Jumpcut Origami Mosaic Splice Shredder Skip Remix Fragment Detour Tangle Shuffle'.split()),'Time with Motion':(['time','wet','space'],'Vortex Slingshot Whirlpool Boomerang Parachute Undertow Landslide Wormhole Tailspin Cyclone Backflip Freefall Riptide Gravity Drift Avalanche'.split()),'Volume with Motion':(['bright','move','wet'],'Carnival Lanterns Windmill Kaleidoscope Fountain Parade Disco Fireflies Sparkler Pinwheel Lasers Waves Sprinkler Tremor Ripple Dynamo'.split()),'Time and Volume with Motion':(['time','move','rough'],'Hurricane Earthquake Labyrinth Rocket Stampede Meltdown Express Blackout Maze Exodus Machine Voyage Riot Finale Collapse Portal'.split())}
N['Plucks and Keys'][1].remove('Music'); N['Plucks and Keys'][1].remove('Box')
taken={x['name'].lower() for x in R}|{x.lower() for x in "Clean Sub, Dirty Top;Growl Low;Rubber;Slow Swell;Speaker Break;Warm 808;Big Room;Broken Drum;Click Forward;Hard Knock;Round Low;Soft Punch;Attic Radio;Eight Bit;Needle and Dust;Telephone;Worn Tape;Crushed Hat;Dusty Perc;Long Shaker;Rim in a Can;Tight Snap;Wide Clap;Wood Room;Cathedral;Dub Tank;Echo Steps;Metal Hall;Small Pool;Star Field;Bent Down;Old Chorus;Sharp Fold;Silver Comb;Tape Colour;Vowels;Cold Lead;Far Bells;Glass Pluck;Night Pad;Slow Swirl;Wide Keys".split(';')}; used={}
def name(cat):
    groups,nouns=N[cat]
    for _ in range(4000):
        n=pick(*nouns); a=pick(*A[pick(*groups)]); x=f'{a} {n}'
        if x.lower() in taken or a==n or a[:4]==n[:4] or used.get((cat,n),0)>=1+EACH//len(nouns) or used.get(a,0)>=2+EACH//6: continue
        taken.add(x.lower()); used[(cat,n)]=used.get((cat,n),0)+1; used[a]=used.get(a,0)+1; return x
    raise SystemExit('no names left for '+cat)
ORDER=[('Mix',c) for c in ('Vocal Chain','Leads','Plucks and Keys','Pads','Synth Bass','808 and Kick','Drums and Loops','Lo-fi','Space')]+[('Motion',c) for c in ('Moving Leads','Moving Plucks','Moving Pads','Arps','Wobble and Growl','Filter Moves','Moving Drums','Vocal FX')]+[('Time',c) for c in ('Time only','Volume only','Time and Volume','Time with Motion','Volume with Motion','Time and Volume with Motion')]
nth=0
for section,cat in ORDER:
    for i in range(EACH):
        r.seed(f'{BATCH}/{cat}/{i}/names'); title=name(cat); again=redo.get(title,0); r.seed(f'{BATCH}/{cat}/{i}/{again}'); turn[0]=nth*5+i+again; bars=(2,4,8)[(i+ORDER.index((section,cat)))%3]; folder[0]=i+ORDER.index((section,cat))+again*2; nth+=1; st=i+(BATCH-2)*EACH+again*3
        q=vocal(st) if cat=='Vocal Chain' else melodic(cat,{'Leads':'lead','Plucks and Keys':'pluck','Pads':'pad'}[cat],st) if cat in ('Leads','Plucks and Keys','Pads') else bass(i+again*2) if cat=='Synth Bass' else bass(i+again*2,'808') if cat=='808 and Kick' else drums(st) if cat=='Drums and Loops' else lofi(st) if cat=='Lo-fi' else space(st) if cat=='Space' else arp(st,bars) if cat=='Arps' else growl(st,bars) if cat=='Wobble and Growl' else moving(cat,st,bars) if section=='Motion' else timed(cat,st,bars)
        if again and cat not in ('Vocal Chain','Synth Bass','808 and Kick','Wobble and Growl'):   # made again because it was too close to another: a character of its own in tone and balance as well
            q['post']=[tone()]+q.get('post',[]); g=q.get('gain',(0,0,0)); q['gain']=(g[0],round(g[1]+u(-4,4,1),1),round(g[2]+u(-5,5,1),1))
        elif again and cat!='Vocal Chain': q['b3']=q['b3']+[tone()]; g=q['gain']; q['gain']=(g[0],round(g[1]+u(-4,4,1),1),round(g[2]+u(-5,5,1),1))
        if again>=10 and cat=='808 and Kick': g=q['gain']; q['gain']=(-3,round(u(4,10),1),round(u(4,11),1)); q['cross']=(int(r.uniform(62,95)),int(r.uniform(450,900))); q['b2'].insert(0,DIST(pick('Hard Clip','Sin Fold','Linear Fold','Rectify','Overdrive'),u(.45,.7),u(.5,.7),str(int(lu(4000,9000)))))
        with_bode(cat,i,q,bars); combo(cat,i,q)
        d=dict(section=section,category=cat,name=title,sound=q['sound'],cross=list(q['cross']),pre=q.get('pre',[]),bands=[q['b1'],q['b2'],q['b3']],post=q.get('post',[]),lfos=q.get('lfos',[]),gain=list(q.get('gain',(0,0,0))),trim=0,melodic=q.get('melodic',False),words='',quick=True,nopicture=True,gentle=LEAN,batch=BATCH)
        for k in ('sub','pattern','bode','combo'): 
            if q.get(k): d[k]=q[k]
        OUT.append(d)
json.dump(OUT,open(f'batch{BATCH}.json','w')); print(len(OUT),'in batch',BATCH,'; names twice:',len(OUT)-len({x['name'] for x in OUT}))
