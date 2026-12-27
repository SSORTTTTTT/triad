# The first 46: two of each category (Thomas, 27 December 19:23). Everything is one of Triad's own effects; the rules are in docs/V27-PRESETS.md.
import json, math, re
R=[]
# ---- shapes ----
def steps(vals, glide=0.0):   # each value held for its share; glide: how much of a step is spent going to the next
    n=len(vals); p=[]
    for i,v in enumerate(vals):
        a,b=i/n,(i+1)/n; p+=[[a,v,0],[b-glide/n if glide and i<n-1 else b,v,0]]
    return p
def gate(text, on=1.0, off=0.0, duty=.82):   # x: on, X: louder and longer, -: goes on, .: off
    n=len(text); p=[]; i=0
    while i<n:
        c=text[i]
        if c=='.': p+=[[i/n,off,0]]; i+=1; p+=[[i/n,off,0]]; continue
        j=i+1
        while j<n and text[j]=='-': j+=1
        v=on if c=='X' else on*.8; e=(j-1+duty)/n; p+=[[i/n,v,0],[e,v*.92,0],[e,off,0],[j/n,off,0]]; i=j
    return p
def decay(text, on=1.0, off=0.0, curve=-3.2):   # as gate, each one dies away
    n=len(text); p=[]; i=0
    while i<n:
        if text[i]=='.': p+=[[i/n,off,0],[(i+1)/n,off,0]]; i+=1; continue
        j=i+1
        while j<n and text[j] in '-': j+=1
        p+=[[i/n,on if text[i]=='X' else on*.75,curve],[j/n,off,0]]; i=j
    return p
def wobble(parts):   # parts of the length, each (share, how many swings, lowest, highest, 'sine' | 'saw' | 'ramp')
    total=sum(q[0] for q in parts); at=0; p=[]
    for share,n,lo,hi,kind in parts:
        w=share/total
        for k in range(n):
            a=at+w*k/n; b=at+w*(k+1)/n; m=(a+b)/2
            if kind=='saw': p+=[[a,hi,-2.0],[b,lo,0]]
            elif kind=='ramp': p+=[[a,lo,2.0],[b,hi,0]]
            else: p+=[[a,lo,0],[a+(m-a)/2,(lo+hi)/2,0]] and [[a,lo,1.6],[a+(m-a)*.5,lo+(hi-lo)*.5,-1.6],[m,hi,1.6],[m+(b-m)*.5,lo+(hi-lo)*.5,-1.6],[b,lo,0]]
        at+=w
    return p
def slow(*pts): return [list(q)+[0]*(3-len(q)) for q in pts]
# ---- Triad Time's patterns, by chance from its folders: a phrase of several bars, each bar one pattern (None: as it is) ----
pats=[[json.loads('['+l.strip().split('|')[2].rstrip(',')+']') for l in open(f'pat/{f}.txt')] for f in range(5)]; names=[[l.split('|')[1] for l in open(f'pat/{f}.txt')] for f in range(5)]
DOWN,UP,REVERSE,CHOPS,PITCHCHOPS=range(5)
def holds(p):   # a line half a sixteenth long or more that holds the sound still (a freeze is silence), or one that hardly moves
    return any(b[0]-a[0]>=1/16 and abs(1+(b[1]-a[1])/(b[0]-a[0]))<.2 and abs(a[2])<.01 for a,b in zip(p,p[1:]))
for f in range(5):
    keep=[i for i,p in enumerate(pats[f]) if not holds(p) and len(p)>4]; pats[f]=[pats[f][i] for i in keep]; names[f]=[names[f][i] for i in keep]
print('patterns left', [len(p) for p in pats])
def phrase(folder, plan):
    n=len(plan); p=[]
    for i,k in enumerate(plan):
        for x,y,c in ([[0,1,0],[1,1,0]] if k is None else pats[folder][k]): p.append([round((i+x)/n,6),round(1-(1-y)/n,6),c])
    return p
def BARS(n): return f"{n} Bars"
# ---- effects ----
def fx(t,mode=None,mix=None,note=None,space=None,start=None,eq=None,**k):
    d={'t':t,'k':{a.replace('_',' ').replace('Pre delay','Pre-delay'):v for a,v in k.items()}}
    for a,v in (('mode',mode),('mix',mix),('note',note),('space',space),('start',start),('eq',eq)):
        if v is not None: d[a]=v
    return d
def sec(s): return round(max(0,min(1,math.log10(s/.2)/2)),4)
def EQ(*b): return fx('EQ',eq=[[t,f,g,q] for t,f,g,q in b])
def SAT(mode,drive,mix,**k): return fx('Saturation',mode,Drive=drive,Mix=mix,**k)
def DIST(mode,drive,mix,tone='18000'): return fx('Distortion',mode,Drive=drive,Mix=mix,Tone=tone)
def COMP(mode,th,ratio,gain): return fx('Compressor',mode,Thresh=str(th),Ratio=str(ratio),Gain=str(gain))
def FILT(mode,cut,res=.15,drive=0.0,mix=1.0): return fx('Filter',mode,Cutoff=str(cut),Res=res,Drive=drive,Mix=mix)
def DELAY(mode,note,fb,mix): return fx('Delay',mode,note={'Time':note},Feedback=round(fb/.95,4),Mix=mix)
def VERB(mode,size,s,mix,pre=0,low='180',high='9000',**k):
    if mode=='Space': return fx('Reverb',mode,Size=size,Feedback=min(.92,.35+s/14),Mix=mix,Pre_delay=str(pre),Low_cut=str(low),High_cut=str(high),**k)
    return fx('Reverb',mode,Size=size,Decay=sec(s),Mix=mix,Pre_delay=str(pre),Low_cut=str(low),High_cut=str(high),**k)
def SPACE(mode,space,mix,size=.5,tone=.5,**k): return fx('Convolve',mode,space=space,Mix=mix,Size=size,Tone=tone,**k)
def CHORUS(mode,rate,depth,mix): return fx('Chorus',mode,Rate=str(rate),Depth=depth,Mix=mix)
def FLANGE(mode,rate,fb,mix): return fx('Flanger',mode,Rate=str(rate),Feedback=fb,Mix=mix)
def PHASE(mode,rate,fb,mix): return fx('Phaser',mode,Rate=str(rate),Feedback=fb,Mix=mix)
def HYPER(det,size,mix,mode='Wide'): return fx('Hyper / Dimension',mode,Detune=det,Size=size,Mix=mix)
def UTIL(**k): return fx('Utility',**k)
def BODE(mode,shift,mix,**k): return fx('Bode',mode,Shift=str(shift),Mix=mix,**k)
def CLIP(mode,ceil,gain,knee=.35): return fx('Clipper',mode,Ceiling=str(ceil),Gain=str(gain),Knee=knee)
def TT(time=None,volume=None,**k):
    d={'t':'Triad Time'}
    if time: d['time']={'shape':time[1],'len':BARS(time[0])}
    if volume: d['volume']={'shape':volume[1],'len':BARS(volume[0])}
    d.update(k); return d
def L(band,bars,shape,*to,**k): return {'band':band,'len':BARS(bars),'shape':shape,'to':[list(t) for t in to]}
def P(section,category,name,sound,cross,b1,b2,b3,words,pre=(),post=(),lfos=(),gain=(0,0,0),melodic=False,**k):
    R.append(dict(section=section,category=category,name=name,sound=sound,cross=list(cross),pre=list(pre),bands=[list(b1),list(b2),list(b3)],post=list(post),lfos=list(lfos),gain=list(gain),trim=0,melodic=melodic,words=words,**k))

# ==== MIX ====
P('Mix','Vocal Chain','Studio Take','voice',(200,5000),
  [COMP('Clean',-26,2.5,1)],[COMP('Glue',-22,3,3),SAT('Tape',.20,.35)],[COMP('Clean',-34,6,2)],
  'Clean and close: evens it out, tames the S sounds, a short plate',
  pre=[EQ(('Low cut',85,0,.71),('Bell',320,-2.5,1.1),('High shelf',10000,2,.71))],post=[VERB('Plate',.35,1.1,.10,pre=22,low=320)])
P('Mix','Vocal Chain','Front Row','voice',(160,4500),
  [COMP('Punchy',-28,4,1)],[COMP('Punchy',-30,6,6),SAT('Tube',.34,.45)],[COMP('Clean',-36,6,4),DIST('Soft Sat.',.22,.25)],
  'For rap: hard, bright and up front, nearly dry',
  pre=[EQ(('Low cut',100,0,.71),('Bell',250,-3,1.0),('Bell',3200,2.5,.9),('High shelf',9000,3,.71))],post=[CLIP('Soft',-1,1.5),VERB('Room',.22,.45,.07,low=300)])
P('Mix','Leads','Chrome Edge','lead',(220,3200),[],[DIST('Soft Clip',.38,.45,'8000'),CHORUS('Wide',.5,.32,.30)],[HYPER(.32,.45,.45),DIST('Overdrive',.25,.25,'9000')],
  'Bright and wide, a little dirt, echoes from side to side',post=[DELAY('Ping-pong','1/8 dotted',.34,.20),VERB('Plate',.32,1.6,.14,low=300)],melodic=True)
P('Mix','Leads','Velvet Siren','lead',(250,3600),[],[SAT('Tube',.48,.60,Warmth=.65),PHASE('4-stage',.22,.35,.35)],[FILT('Low 12',8500,.1),CHORUS('Classic',.6,.40,.35)],
  'Warm and round, slow phaser, a long hall behind it',post=[DELAY('Stereo','1/4',.28,.14),VERB('Hall',.58,2.8,.22,pre=30,low=250,high=7000)],melodic=True)
P('Mix','Plucks and Keys','Glass Drops','pluck',(250,2800),[],[CHORUS('Classic',.45,.30,.28),DELAY('Ping-pong','1/8 dotted',.40,.26)],[HYPER(.25,.5,.40),VERB('Plate',.55,2.4,.34,low=400,high=14000)],
  'Clear and wet: every note leaves small echoes and a shining tail',post=[EQ(('High shelf',8000,2,.71),('Low cut',60,0,.71))],melodic=True)
P('Mix','Plucks and Keys','Paper Keys','pluck',(200,3000),[],[SAT('Tape',.45,.70,Warmth=.7),COMP('Glue',-26,3,2)],[FILT('Low 12',4600,.08)],
  'Soft and close, like keys in a small wooden room',post=[SPACE('Room','Wood Room',.24,.45,.4),CHORUS('Classic',.3,.18,.18)],melodic=True)
P('Mix','Pads','Cloud Bank','pad',(180,2600),[],[CHORUS('Wide',.22,.48,.42),VERB('Space',.80,6,.38,low=220)],[HYPER(.42,.65,.55),VERB('Hall',.75,5,.45,low=500,high=16000)],
  'Huge and airy, the highs wide open',post=[EQ(('Low cut',110,0,.71),('High shelf',7000,2,.71))],melodic=True)
P('Mix','Pads','Slow Ember','pad',(220,2400),[SAT('Tape',.30,.55)],[SAT('Tube',.40,.50,Warmth=.75),PHASE('8-stage',.09,.42,.30)],[FILT('Low 12',6500,.06)],
  'Dark and warm down to the lows, breathing slowly',post=[SPACE('Room','Chapel',.28,.55,.38)],melodic=True)
P('Mix','Synth Bass','Clean Floor','bass',(110,1300),[UTIL(Width=0.0),COMP('Clean',-20,3,1.5)],[DIST('Overdrive',.58,.75,'9000')],[DIST('Diode 1',.55,.70,'11000'),CHORUS('Wide',.6,.35,.35)],
  'Clean Sub: the low end stays pure and mono, all the dirt is above it',gain=(-2,3,8),sub='Clean Sub')
P('Mix','Synth Bass','Rust Engine','bass',(130,1100),[DIST('Tube',.56,.80,'3500'),UTIL(Width=0.0)],[fx('Waveshaper','Asymmetric',Amount=.55,Mix=.50)],[DIST('Hard Clip',.55,.65,'9000')],
  'Distorted Sub: the low end itself growls',post=[CLIP('Analog',-1.5,2)],gain=(-2,3,6),sub='Distorted Sub')
P('Mix','808 and Kick','Deep Clean','808',(90,900),[UTIL(Width=0.0),COMP('Punchy',-18,3,2)],[SAT('Tube',.46,.55)],[DIST('Soft Sat.',.40,.60),EQ(('High shelf',4000,4,.71))],
  'Clean Sub: solid lows, just enough grit to hear it on a phone',gain=(0,2,4),sub='Clean Sub')
P('Mix','808 and Kick','Red Line','808',(110,1200),[DIST('Hard Clip',.48,.70,'4000'),UTIL(Width=0.0)],[DIST('Overdrive',.55,.70,'6000')],[DIST('Diode 2',.50,.60,'7000')],
  'Distorted Sub: pushed into the red, loud and rude',post=[CLIP('Hard',-1.5,3)],gain=(0,1,2),sub='Distorted Sub')
P('Mix','Drums and Loops','Knuckle Room','drums',(150,4000),[COMP('Punchy',-24,4,4),SAT('Transformer',.35,.50)],[COMP('Glue',-28,4,4),SPACE('Room','Garage',.20,.4,.5)],[DIST('Tape Sat.',.28,.45),EQ(('High shelf',9000,3,.71))],
  'Punch in the kick, a garage around the snare, brighter hats',post=[COMP('Glue',-16,2,1)])
P('Mix','Drums and Loops','Scissor Kit','drums',(140,3500),[COMP('Punchy',-22,4,3)],[DIST('Downsample',.30,.35,'9000'),TT(volume=(2,gate('X-x.X.xxX-.xX.x.'+'X-x.X.xxXxxxX-..',off=.0,duty=.9)))],[TT(volume=(2,gate('xxX.xxX.xxX.X.xx'+'xxX.xxX.xxXxxxxx',off=.05))),FLANGE('Classic',.2,.35,.25)],
  'Chopped up: snare and hats cut into a new pattern, the kick stays whole',post=[VERB('Room',.25,.5,.08,low=300)],pictureOfVolume=True)
P('Mix','Lo-fi','Basement Tape','loop',(160,3000),[],[SAT('Tape',.58,.80,Warmth=.8),DIST('Downsample',.22,.28,'6000')],[FILT('Low 12',4200,.1)],
  'An old cassette: dull, a little crushed, slightly out of tune',post=[CHORUS('Classic',.55,.38,.40),EQ(('Low cut',95,0,.71),('Bell',900,2.5,.8),('High cut',7500,0,.71))])
P('Mix','Lo-fi','Fogged Window','loop',(200,2200),[],[FILT('Low 12',2600,.22,.25),SAT('Tube',.35,.50)],[FILT('Low 24',3200,.1),DIST('Quantize' if False else 'Downsample',.35,.35,'5000')],
  'Everything behind glass, with a small amp and a dark spring',post=[SPACE('Cabs','Small Amp',.45,.5,.55,Gain='-8'),SPACE('Spring','Dark Spring',.16,.5,.35)])
P('Mix','Space','Blue Cavern','loop',(260,2600),[],[DELAY('Stereo','1/4 dotted',.42,.28),VERB('Space',.90,8,.45,pre=40,low=250)],[VERB('Hall',.85,7,.50,low=600,high=13000),CHORUS('Wide',.25,.35,.30)],
  'A very large cave, the lows left dry so it never turns to mud')
P('Mix','Space','Orbit Echo','pluck',(250,3000),[],[DELAY('Ping-pong','1/8 dotted',.62,.40),BODE('Stereo spread',6,.45,Spread=.5)],[DELAY('Ping-pong','1/16 dotted',.50,.35),HYPER(.3,.6,.4)],
  'Echoes that circle around you and drift apart',post=[VERB('Plate',.60,3,.24,low=350)])
# ==== MOTION ====
P('Motion','Moving Leads','Laser Tide','lead',(220,3000),[],[FILT('Ladder low 24',2000,.35,.30),DIST('Soft Clip',.42,.55,'14000')],[PHASE('4-stage',.4,.5,.4)],
  'The filter snaps shut on every beat and opens up at the end of each second bar',post=[DELAY('Ping-pong','1/8',.32,.20),VERB('Plate',.35,1.6,.14,low=300)],melodic=True,
  lfos=[L(2,2,wobble([(6,6,.05,1,'saw'),(1,2,.25,1,'saw'),(1,1,.1,1,'ramp')]),('1:Cutoff','500','15000')),L(3,2,gate('X.xxX.xxX.xxX.xx'*2,off=0,duty=.9),('Volume',.25))],gain=(0,0,6))
P('Motion','Moving Leads','Heat Shimmer','lead',(240,2800),[],[FLANGE('Through-zero',.08,.45,.40),SAT('Tape',.4,.5)],[CHORUS('Wide',.4,.3,.4),VERB('Hall',.6,3.5,.2,low=600,high=14000)],
  'Slow heat haze: flanger and reverb swell over eight bars and fall back',post=[DELAY('Stereo','1/8 dotted',.35,.18)],melodic=True,
  lfos=[L(2,8,slow([0,0,1.5],[.5,1,-1.5],[1,0]),('1:Feedback',.10,.78),('1:Mix',.18,.60)),L(3,8,slow([0,.1,1.8],[.75,1,-2],[1,.1]),('2:Mix',.08,.62),('1:Depth',.15,.75))])
P('Motion','Moving Plucks','Skipping Stones','pluck',(250,2600),[],[FILT('Low 24',2500,.30,.10),DELAY('Ping-pong','1/8 dotted',.35,.25)],[HYPER(.25,.5,.35)],
  'Some notes stay dry, others skip away in echoes, a new step every beat',post=[VERB('Plate',.45,2,.18,low=350)],melodic=True,gain=(0,0,5),
  lfos=[L(2,4,steps([.1,.1,.75,.15,.1,.55,.1,.95, .1,.1,.75,.15,.3,.1,.85,1.0],.10),('2:Mix',.06,.52),('2:Feedback',.20,.62)),L(2,4,steps([.55,.35,.75,.45,.9,.5,.65,1.0,.4,.6,.3,.8,.5,.95,.7,1.0],.35),('1:Cutoff','900','17000')),L(3,4,steps([.2,.8]*8,.2),('1:Mix',.10,.70))])
P('Motion','Moving Plucks','Prism Walk','pluck',(240,2400),[],[PHASE('8-stage',.3,.55,.45),UTIL(Pan='0')],[UTIL(Pan='0'),BODE('Stereo spread',0,.40,Spread=.3)],
  'Each eighth jumps to another side, middle and highs the opposite way',post=[DELAY('Stereo','1/8',.28,.16),VERB('Plate',.4,1.8,.16,low=350)],melodic=True,
  lfos=[L(2,2,steps([.5,.15,.8,.3,.7,.05,.6,.95]*2,.12),('2:Pan','-0.9','0.9'),('1:Feedback',.2,.8)),L(3,2,steps([.5,.9,.1,.75,.25,1,.35,0]*2,.12),('1:Pan','-1','1')),])
P('Motion','Moving Pads','Tidal Glow','pad',(200,2600),[],[FILT('Ladder low 12',1500,.28,.12),CHORUS('Wide',.2,.4,.35)],[VERB('Hall',.75,5,.3,low=700,high=15000)],
  'A wave of light: opens over five bars, sinks over three',melodic=True,post=[VERB('Space',.7,4.5,.20,low=250)],
  lfos=[L(2,8,slow([0,.02,2.0],[.62,1,-1.2],[1,.02]),('1:Cutoff','260','7500'),('2:Mix',.15,.60)),L(3,8,slow([0,.05,2.4],[.66,1,-1.6],[1,.05]),('Volume',.05),('1:Mix',.15,.70))])
P('Motion','Moving Pads','Breathing Glass','pad',(220,2500),[],[PHASE('8-stage',.12,.4,.4),SAT('Tape',.35,.5)],[HYPER(.4,.6,.5),CHORUS('Wide',.3,.4,.4)],
  'The highs breathe in and out twice in four bars while the middle stays',melodic=True,post=[SPACE('Plate','Slow Plate',.24,.6,.62)],gain=(0,0,6),
  lfos=[L(3,4,wobble([(1,2,0,1,'sine')]),('Volume',.10),('1:Detune',.10,.65)),L(2,4,slow([0,.2,1],[.5,1,-1],[1,.2]),('1:Feedback',.15,.80),('1:Mix',.2,.6))])
P('Motion','Arps','Stepladder','chords',(180,2400),[],[FILT('Ladder low 24',1800,.38,.20)],[FILT('High 12',3000,.15)],
  'Turns held chords into an arp: eighths in the middle, sixteenths on top, climbing for four bars',melodic=True,post=[DELAY('Ping-pong','1/8 dotted',.36,.20),VERB('Plate',.4,1.7,.14,low=350),CLIP('Soft',-3,1)],gain=(-3,0,7),
  lfos=[L(1,4,gate('X...x...'*8,off=0,duty=.9),('Volume',.04)),L(2,4,decay('X-X-X-X-X-X-X-X-'*4),('Volume',.0)),L(2,4,steps([.20,.45,.30,.55,.35,.60,.45,.70, .30,.55,.40,.65,.45,.70,.55,.80, .40,.65,.50,.75,.55,.80,.65,.90, .50,.75,.60,.85,.70,.95,.85,1.0],0),('1:Cutoff','320','13000')),L(3,4,decay(('X.xxx.xxx.xxX.xx')*4,curve=-4),('Volume',.0))])
P('Motion','Arps','Neon Stairs','chords',(200,2200),[],[FILT('Band 12',1200,.45,.25),DIST('Soft Clip',.25,.35,'9000')],[HYPER(.3,.5,.4)],
  'Fast sixteenths: a narrow filter runs up and down the stairs',melodic=True,post=[DELAY('Ping-pong','1/16 dotted',.40,.22),VERB('Hall',.45,2,.14,low=400),CLIP('Soft',-4,5)],gain=(-4,2,8),
  lfos=[L(1,2,gate('X.......x...x...'*2,off=0,duty=.9),('Volume',.0)),L(2,2,steps([.10,.30,.50,.70,.90,.70,.50,.30, .15,.35,.55,.80,1.0,.80,.55,.35, .20,.45,.65,.90,.65,.45,.20,.45, .30,.55,.80,1.0,.80,1.0,.60,.40],0),('1:Cutoff','380','7000')),L(2,2,decay('XxxxXxxxXxxxXxxx'*2,off=.05,curve=-2.4),('Volume',.05)),L(3,2,decay('..X...X...X...Xx'*2,curve=-3),('Volume',.0))])
P('Motion','Wobble and Growl','Swamp Talker','longbass',(110,1800),[UTIL(Width=0.0),COMP('Clean',-18,3,1)],[DIST('Overdrive',.48,.60,'9000'),FILT('Ladder low 24',900,.48,.40)],[DIST('Diode 1',.55,.70,'14000')],
  'The sub stands still, the wobble above it changes speed every bar: quarters, eighths, triplets, sixteenths',post=[CLIP('Soft',-1.5,1)],sub='Clean Sub',gain=(-1,0,10),
  lfos=[L(2,4,wobble([(1,4,0,1,'sine'),(1,8,0,1,'sine'),(1,12,0,1,'sine'),(.5,8,0,1,'sine'),(.5,2,0,1,'saw')]),('2:Cutoff','170','7500'),('1:Drive',.30,.62)),L(3,4,wobble([(1,4,0,1,'sine'),(1,8,0,1,'sine'),(1,12,0,1,'sine'),(.5,8,0,1,'sine'),(.5,2,0,1,'saw')]),('Volume',.03))])
P('Motion','Wobble and Growl','Iron Throat','longbass',(100,2000),[UTIL(Width=0.0)],[fx('Waveshaper','Sine fold',Amount=.4,Mix=.65),FILT('Low + Peak 12',700,.60,.30)],[DIST('Lin' if False else 'Linear Fold',.35,.45,'8000'),FLANGE('Classic',.15,.6,.35)],
  'A mouth that opens and shuts: growls that never repeat within eight bars',post=[CLIP('Soft',-1.5,1)],sub='Clean Sub',gain=(-1,0,12),
  lfos=[L(2,8,wobble([(1,2,.1,.8,'sine'),(1,4,0,.7,'saw'),(1,2,.2,1,'sine'),(1,6,0,.9,'sine'),(1,2,.1,.8,'sine'),(1,8,0,.75,'saw'),(1,3,.2,1,'sine'),(1,8,0,1,'ramp')]),('2:Cutoff','240','4200'),('1:Amount',.15,.80)),L(3,8,wobble([(2,8,0,.8,'saw'),(2,12,0,1,'sine'),(2,8,0,.8,'saw'),(1,12,0,1,'sine'),(1,16,0,1,'sine')]),('Volume',.05))])
P('Motion','Filter Moves','Long Climb','loop',(200,2600),[FILT('High 24',20,.15)],[FILT('High 24',20,.22)],[FLANGE('Through-zero',.05,.55,.35)],
  'A rise over eight bars: the lows thin out, the noise of the flanger grows, and it drops back on the one',post=[VERB('Hall',.7,3,.15,low=350)],
  lfos=[L(1,8,slow([0,0,3.2],[.985,1,0],[.985,0,0],[1,0]),('1:Cutoff','20','900')),L(2,8,slow([0,0,3.0],[.985,1,0],[.985,0,0],[1,0]),('1:Cutoff','20','2600')),L(3,8,slow([0,0,2.0],[.985,1,0],[.985,0,0],[1,0]),('1:Mix',.05,.75),('1:Feedback',.2,.85))])
P('Motion','Filter Moves','Jet Door','loop',(220,2600),[],[FILT('Low 24',2500,.32,.15),FLANGE('Through-zero',.1,.5,.4)],[FILT('Low 24',9000,.25)],
  'A door that swings open and shuts twice in two bars, with a jet behind it',post=[VERB('Plate',.4,1.8,.12,low=350)],
  lfos=[L(2,2,slow([0,1,-2],[.44,.05,2.4],[.5,1,0],[.5,.9,-1.4],[.72,.1,1.6],[.94,1,0],[1,1]),('1:Cutoff','240','11000'),('2:Feedback',.75,.15)),L(3,2,slow([0,1,-2.6],[.44,0,2.6],[.5,1,0],[.5,.9,-1.8],[.72,0,1.6],[.94,1,0],[1,1]),('1:Cutoff','3000','20000'))],gain=(0,0,3))
P('Motion','Moving Drums','Loose Wires','drums',(140,3200),[COMP('Punchy',-22,4,3)],[DIST('Tape Sat.',.35,.5),VERB('Plate',.5,1.4,.1,low=400)],[UTIL(Pan='0'),DELAY('Ping-pong','1/16',.3,.2)],
  'Chopped: the snare opens into reverb on the last beat, the hats jump from side to side',
  lfos=[L(2,2,gate('X-X-xxX-X-X-xxxx'+'X-X-xxX-XxXxX---',off=0,duty=.88),('Volume',.0)),L(2,2,slow([0,.05],[.84,.05],[.875,1],[.99,1],[1,.05]),('2:Mix',.06,.72)),L(3,2,steps([.5,.1,.9,.3,.7,0,1,.5]*2,0),('1:Pan','-0.95','0.95')),L(3,2,slow([0,0],[.72,0],[.75,1],[1,.8]),('2:Mix',.02,.55))])
P('Motion','Moving Drums','Drain Pipe','drums',(150,2800),[COMP('Punchy',-20,3,2)],[FILT('Band 12',1200,.35,.2,.75),SPACE('Metal','Steel Pipe',.1,.35,.5)],[FILT('Low 12',12000,.2)],
  'The loop slides through a pipe, all of it rings in the fourth bar',post=[COMP('Glue',-18,2.5,2)],
  lfos=[L(2,4,wobble([(1,1,.1,.9,'sine'),(1,1,.2,1,'sine'),(1,2,.1,.9,'sine'),(1,4,.2,1,'saw')]),('1:Cutoff','320','5200')),L(2,4,slow([0,0],[.70,0],[.76,1],[.97,1],[1,0]),('2:Mix',.03,.62)),L(3,4,wobble([(2,2,.3,1,'saw'),(1,4,.2,1,'saw'),(1,8,.1,1,'saw')]),('1:Cutoff','2800','18000'))])
P('Motion','Vocal FX','Chop Shop','voice',(180,3000),[],[DIST('Soft Clip',.40,.45,'8000'),DELAY('Ping-pong','1/8 dotted',.45,.30)],[DIST('Overdrive',.45,.60,'16000')],
  'Vocal chops: cut into sixteenths, dirty, echoes filling the holes',post=[DELAY('Ping-pong','1/16 dotted',.42,.24),VERB('Hall',.6,2.8,.28,low=400,high=14000)],gain=(-2,0,6),
  lfos=[L(1,2,gate('X-.xX.x.X-.xx.xx'+'X-.xX.x.Xxxxx-..',off=0),('Volume',.0)),L(2,2,gate('X-.xX.x.X-.xx.xx'+'X-.xX.x.Xxxxx-..',off=0),('Volume',.0)),L(3,2,gate('x.X..xX.x.Xx.xX.'*2,off=0),('Volume',.0))])
P('Motion','Vocal FX','Ghost Throw','voice',(200,3200),[],[SAT('Tape',.45,.6),DELAY('Stereo','1/4 dotted',.55,.2),VERB('Space',.8,5,.2,low=350)],[BODE('Stereo spread',10,.4,Spread=.6),VERB('Hall',.8,5,.3,low=700,high=14000)],
  'Nearly dry, then a word is thrown into a cloud of echo at the end of every second bar, longer each time',post=[DIST('Tape Sat.',.25,.35)],
  lfos=[L(2,8,slow([0,.02],[.19,.02],[.22,.6],[.25,.05],[.44,.02],[.47,.75],[.52,.05],[.68,.02],[.71,.85],[.78,.05],[.90,.02],[.92,1],[.985,1],[1,.02]),('2:Mix',.02,.70),('3:Mix',.06,.75)),L(3,8,slow([0,.1],[.19,.1],[.22,.7],[.25,.1],[.44,.1],[.47,.8],[.52,.1],[.68,.1],[.71,.9],[.78,.1],[.9,.1],[.92,1],[1,.1]),('2:Mix',.10,.80))])
# ==== TIME ====
P('Time','Time only','Falling Floor','loop',(220,2800),[],[SAT('Tape',.35,.45)],[CHORUS('Wide',.4,.3,.3)],
  'Octave down: a bar as it is, then the floor gives way, twice over',pre=[TT(time=(4,phrase(DOWN,[None,0,None,1])),smooth=4)],post=[VERB('Plate',.45,2,.16,low=300)],pattern=f'{names[DOWN][0]} / {names[DOWN][1]}')
P('Time','Time only','Card Cutter','loop',(220,2800),[],[COMP('Glue',-24,3,2)],[HYPER(.25,.4,.3)],
  'Chops: the loop is cut up and dealt again, every two bars',post=[TT(time=(2,phrase(CHOPS,[3,4])),smooth=3),VERB('Room',.3,.8,.10,low=300)],pattern=f'{names[CHOPS][3]} / {names[CHOPS][4]}')
P('Time','Volume only','Gate Keeper','pad',(220,2400),[],[TT(volume=(2,gate('X-.X-.X-X-.X-.xx'*2,off=0,duty=.75)))],[TT(volume=(2,decay('x.xXx.xXx.xXxxxX'*2,curve=-3)))],
  'Volume in two bands: the middle plays the rhythm, the highs answer it, the lows hold on',post=[DELAY('Ping-pong','1/8 dotted',.35,.18),VERB('Hall',.5,2.4,.16,low=350,high=14000)],pictureOfVolume=True,gain=(-1,0,6))
P('Time','Volume only','Strobe Choir','chords',(200,2600),[],[CHORUS('Wide',.35,.45,.4)],[HYPER(.35,.6,.5)],
  'Volume over everything: slow pulses that double their speed until the eighth bar flickers',pre=[],post=[TT(volume=(8,decay('X-------'*4+'X---'*8+'X-X-'*4+'X-X-X-X-Xxxxxxxx',off=0,curve=-1.4))),VERB('Hall',.6,3,.22,low=300,high=13000),CLIP('Soft',-3,2)],pictureOfVolume=True)
P('Time','Time and Volume','Rewind Room','loop',(220,2800),[],[SAT('Tube',.3,.4)],[VERB('Plate',.5,2,.25,low=600,high=14000)],
  'Reverses, cut short by the volume before each one lands',post=[TT(time=(4,phrase(REVERSE,[None,1,0,2])),volume=(4,gate('X---X---X---X---'+'X---X---X-X-X-..'+'X---X---X---X---'+'X-X-X-X-XxxxX-..',off=0,duty=.94)),smooth=4),VERB('Room',.35,1,.12,low=300)],pattern=f'{names[REVERSE][1]} / {names[REVERSE][0]} / {names[REVERSE][2]}')
P('Time','Time and Volume','Rubber Clock','pluck',(230,2600),[],[CHORUS('Classic',.5,.35,.3)],[HYPER(.25,.5,.35)],
  'Pitch and chops: the melody stretches, jumps and stutters over eight bars',pre=[TT(time=(8,phrase(PITCHCHOPS,[None,0,None,1,None,0,2,3])),volume=(8,gate('X-------X-------'*3+'X---X---X-X-X-X-'+'X-------X-------'*2+'X---X---X---X---'+'X-X-X-X-Xxxxxx..',off=0,duty=.96)),smooth=4)],post=[DELAY('Ping-pong','1/8 dotted',.3,.18),VERB('Plate',.45,2,.16,low=350)],pattern=f'{names[PITCHCHOPS][0]} / {names[PITCHCHOPS][1]} / {names[PITCHCHOPS][2]} / {names[PITCHCHOPS][3]}')
P('Time','Time with Motion','Sky Elevator','pluck',(230,2600),[],[FILT('Ladder low 12',2500,.3,.1)],[VERB('Hall',.7,4,.3,low=700,high=15000)],
  'Jumps up an octave now and then, while the filter opens for eight bars',pre=[TT(time=(8,phrase(UP,[None,None,0,None,None,1,None,2])),smooth=4)],post=[DELAY('Ping-pong','1/8 dotted',.35,.2)],gain=(0,0,4),pattern=f'{names[UP][0]} / {names[UP][1]} / {names[UP][2]}',
  lfos=[L(2,8,slow([0,.05,1.6],[.94,1,0],[1,.05]),('1:Cutoff','420','12000')),L(3,8,slow([0,0,1.8],[.94,1,0],[1,0]),('1:Mix',.10,.70),('Volume',.15))])
P('Time','Time with Motion','Melted Tape','loop',(220,2400),[],[SAT('Tape',.5,.6),PHASE('4-stage',.2,.4,.3)],[FILT('Low 12',9000,.1)],
  'The tape sinks an octave and the highs melt with it',pre=[TT(time=(4,phrase(DOWN,[None,2,3,None])),smooth=5)],post=[VERB('Plate',.5,2.4,.18,low=300)],pattern=f'{names[DOWN][2]} / {names[DOWN][3]}',
  lfos=[L(3,4,slow([0,1],[.25,1,-1.5],[.5,.15],[.72,.1,1.5],[.78,1],[1,1]),('1:Cutoff','1500','16000')),L(2,4,slow([0,.1],[.25,.1],[.5,1],[.75,1],[.8,.1],[1,.1]),('2:Mix',.10,.70),('2:Feedback',.2,.75))])
P('Time','Volume with Motion','Pulse Garden','pad',(210,2400),[],[TT(volume=(4,decay('X--X--X-X--X--X-'*3+'X--X--X-XxXxXxXx',curve=-1.8))),FILT('Low 24',2000,.3,.1)],[TT(volume=(4,decay('..x...x...x...xX'*4,curve=-3))),PHASE('8-stage',.3,.5,.4)],
  'A pad becomes a rhythm, the filter opens and closes over it',post=[DELAY('Ping-pong','1/8 dotted',.4,.22),VERB('Hall',.6,3,.2,low=350,high=14000)],pictureOfVolume=True,gain=(-1,0,9),
  lfos=[L(2,4,slow([0,.1,1.2],[.5,1,-1.2],[1,.1]),('2:Cutoff','380','13000')),L(3,4,slow([0,0],[.5,1],[1,0]),('2:Feedback',.15,.85))])
P('Time','Volume with Motion','Cut Glass','chords',(220,2600),[],[TT(volume=(2,gate('XxX.xxX.XxX.xXxx'*2,off=0,duty=.7))),DIST('Soft Clip',.3,.35,'9000')],[TT(volume=(2,gate('.xX.x.Xx.xX.x.XX'*2,off=0,duty=.6))),UTIL(Pan='0')],
  'Sharp sixteenth cuts, the highs thrown left and right',post=[DELAY('Ping-pong','1/16 dotted',.35,.2),VERB('Plate',.4,1.6,.16,low=400),CLIP('Soft',-3,2)],gain=(-4,0,3),pictureOfVolume=True,
  lfos=[L(3,2,steps([.1,.9,.3,.7,0,1,.4,.6]*2,0),('2:Pan','-1','1')),L(2,2,slow([0,.1,1],[.5,1,-1],[1,.1]),('2:Drive',.10,.65))])
P('Time','Time and Volume with Motion','Last Train','loop',(200,2600),[],[FILT('High 12',20,.2),VERB('Space',.8,5,.2,low=350)],[FLANGE('Through-zero',.08,.5,.3)],
  'Builds for eight bars: reverses and cuts get closer, the sound thins out, then everything is back',pre=[TT(time=(8,phrase(REVERSE,[None,None,3,None,4,None,1,5])),volume=(8,gate('X---------------'*4+'X-------X-------'*2+'X---X---X---X---'+'X-X-X-X-Xxxxxx..',off=0,duty=.97)),smooth=4)],pattern=f'{names[REVERSE][3]} / {names[REVERSE][4]} / {names[REVERSE][1]} / {names[REVERSE][5]}',
  lfos=[L(2,8,slow([0,0,2.4],[.98,1],[.98,0],[1,0]),('1:Cutoff','20','1400'),('2:Mix',.08,.60)),L(3,8,slow([0,0,2.0],[.98,1],[.98,0],[1,0]),('1:Mix',.08,.70))])
P('Time','Time and Volume with Motion','Paper Planes','loop',(230,2600),[],[FILT('Band 12',1400,.3,.2,.7),DELAY('Ping-pong','1/8 dotted',.4,.25)],[UTIL(Pan='0'),HYPER(.3,.5,.4)],
  'Small and quick: up an octave, cut, thrown across the room',pre=[TT(time=(2,phrase(UP,[None,3])),volume=(2,gate('X-X-xxX-X-X-xxxx'+'X-X-XxXxX-XxXxx.',off=0,duty=.85)),smooth=3)],post=[VERB('Plate',.45,1.8,.18,low=350)],pattern=names[UP][3],
  lfos=[L(2,2,wobble([(1,2,.1,.9,'sine'),(1,4,.2,1,'saw')]),('1:Cutoff','450','6000')),L(3,2,steps([.2,.8,.4,.6,0,1,.3,.7]*2,.1),('1:Pan','-1','1'))])
json.dump(R,open('recipes46.json','w')); print(len(R),'presets,',len({r['category']+r['section'] for r in R}),'categories; names twice:',len(R)-len({r['name'] for r in R}))
