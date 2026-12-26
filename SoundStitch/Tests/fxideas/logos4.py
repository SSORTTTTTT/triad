# Sound Stitch, round 4: two waveforms or two shapes turn into the logo. f(m,u,p): u 0..1 = from the start to the logo, p 0..1 = the loop (what stays alive)
import sys, math, subprocess, random, logos2, logos3
from logos3 import *
from shapely.affinity import translate
L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
def c01(x): return min(1,max(0,x))
def st(u,i,n,sp=.45): return sm(c01(u*(1+sp)-sp*i/max(1,n-1)))      # one after the other
def lp(a,b,t): return tuple(mix(p,q,t) for p,q in zip(a,b))
def br(p,k=0,a=.16): return 1-a+a*sin(TAU*(2*p+k))                       # the waveform breathes
def seg(m,a,b,w,c,al=1): stroke(m,[a,b if math.hypot(a[0]-b[0],a[1]-b[1])>.02 else (a[0]+.02,a[1])],w,c,al)
def cc(m,r): return m.p[r]
WA=(5,11,18,13,23,16,20,10,14,6); WB=(7,12,17,21,19,23,17,12,8,5)
def H20(i): return 15 if i in (0,10) else H5[i%5]
def C20(i): return 'C' if i in (0,10) else 'B' if i<10 else 'A'
def ring20(i,r0=13): a=TAU*i/20-PI/2; return po(r0,a),po(r0+H20(i),a)
def barmorph(m,S,E,q,w,c,bend=0):      # S, E = the two ends of a bar; it moves, turns and changes its length
    (a,b),(d,e)=S,E; m0=((a[0]+b[0])/2,(a[1]+b[1])/2); m1=((d[0]+e[0])/2,(d[1]+e[1])/2); l0=math.dist(a,b)/2; l1=math.dist(d,e)/2; a0=math.atan2(b[1]-a[1],b[0]-a[0]); a1=math.atan2(e[1]-d[1],e[0]-d[0]); da=(a1-a0+PI)%TAU-PI
    x,y=lp(m0,m1,q); k=bend*sin(PI*q); nx,ny=-(m1[1]-m0[1]),m1[0]-m0[0]; x+=nx*k; y+=ny*k; an=a0+da*q; l=mix(l0,l1,q); seg(m,(x-l*cos(an),y-l*sin(an)),(x+l*cos(an),y+l*sin(an)),w,c)
def roll(j,n,u,row,r0,top=0):         # a straight row that bends into a ring; gives the foot and the direction outwards
    k=(j-n/2)/n; c=max(1e-4,u); per=mix(row,TAU*r0,u); R=per/(TAU*c); f=TAU*k*c; return (R*sin(f), mix(top,-r0,u)+R*(1-cos(f))),(sin(f),-cos(f))
def at(p,d,h): return (p[0]+d[0]*h,p[1]+d[1]*h)

# ==== waveforms that become the ring of bars (1140, 1202)
@logo("The waveforms roll up into the ring")
def _(m,u,p):
    for j in range(20):
        i=(10+j)%20; P,d=roll(j,20,u,62,13); w0=((0,)+WA[:9]+(0,)+WB[:9])[j]*.95*br(p,j*.13) if j not in (0,10) else 3; lo=mix(w0,0,u); hi=mix(w0,H20(i),u); seg(m,at(P,d,-lo),at(P,d,hi),4,cc(m,C20(i)))
@logo("One from above, one from below")
def _(m,u,p):
    for k in range(10):
        for s,r,W in ((-1,'A',WA),(1,'B',WB)):
            x=-27+6*k; h=W[k]*.46*br(p,k*.11+(s>0)*.4); a=s*(PI-(k+.5)*PI/10); i=(k+.5)*2; E=(po(13,a),po(13+H5[k%5],a)); barmorph(m,((x,s*15-s*h),(x,s*15+s*h)),E,st(u,abs(k-4.5),5,.3),4,cc(m,r))
@logo("Two towers of bars close to a ring")
def _(m,u,p):
    for i in range(20):
        r=C20(i)
        if r=='C': y=-28 if i==0 else 28; S=((0,y*.94),(0,y))
        else: k=(i-1 if i<10 else 19-i); y=-24+6*k; s=1 if r=='B' else -1; h=(WA if s<0 else WB)[k]*.42*br(p,k*.12); S=((s*17-s*h,y),(s*17+s*h,y))
        barmorph(m,S,ring20(i),st(u,abs((i%10)-5),6,.35),4,cc(m,r))
@logo("Two lines bend, bars grow out")
def _(m,u,p):
    q=sm(c01(u/.62)); g=sm(c01((u-.42)/.58)); N=80
    if g>0:
        for i in range(20): a,b=ring20(i,14.6); seg(m,a,lp(a,b,g*.97),4,cc(m,C20(i)),c01(g*4))
    for s,r,y0,f in ((-1,'A',-12,2.5),(1,'B',12,1.5)): stroke(m,[lp((-30+60*t if s>0 else 30-60*t,y0+7*sin(TAU*(f*t+2*p))),po(10.6,-PI/2+s*(.10+(PI-.20)*t)),q) for t in [i/N for i in range(N+1)]],4.0,cc(m,r))
@logo("Two sounds in one row roll up")
def _(m,u,p):
    n=36
    for j in range(n):
        i=(18+j)%n; r='A' if i%2 else 'B'; a=TAU*(i+.5)/n-PI/2; q=.5-.5*cos(a) if i%2 else .5+.5*cos(a); P,d=roll(j+.5,n,u,61,12.5); W=WA if i%2 else WB; h=W[int(j/n*10)]*(1.0 if i%2 else .8)*br(p,j*.06+(i%2)*.5); seg(m,at(P,d,-h*(1-u)),at(P,d,mix(h,.9+15.6*q**1.25,u)),mix(2.4,3.5,u),cc(m,r))
@logo("Two rows slide into one ring")
def _(m,u,p):
    n=36
    for i in range(n):
        o=i%2; k=i//2; k2=(k+9)%18; x=-29+58*k2/17; s=-1 if o else 1; a=TAU*(i+.5)/n-PI/2; q=.5-.5*cos(a) if o else .5+.5*cos(a); h=(WA if o else WB)[int(k2/18*10)]*.44*br(p,k2*.07+o*.5); barmorph(m,((x,s*14+h),(x,s*14-h)),(po(12.5,a),po(13.4+15.6*q**1.25,a)),st(u,k2 if o else 17-k2,18,.5),mix(3,3.5,u),cc(m,'A' if o else 'B'))
@logo("Two rings push into one")
def _(m,u,p):
    n=36
    for i in range(n):
        o=i%2; s=-1 if o else 1; a=TAU*(i+.5)/n-PI/2; q=.5-.5*cos(a) if o else .5+.5*cos(a); h=mix(4+4.5*(.5+.5*sin(TAU*(3*(i//2)/18+p*2*s))),16.5*q**1.25,u); r0=mix(6,12.5,u); X=mix(s*15.6,0,sm(u)); seg(m,po(r0,a,X),po(r0+max(.9,h),a,X),mix(3,3.5,u),cc(m,'A' if o else 'B'))
@logo("Bar by bar, they fly into the ring")
def _(m,u,p):
    for i in range(20):
        r=C20(i); j=(i-10)%20
        if r=='C': S=((0,-3),(0,3))
        else: k=j-1 if j<10 else j-11; x=(-29.5+3.1*k) if j<10 else (4.2+3.1*k); h=(WA if j<10 else WB)[k]*.95*br(p,k*.12); S=((x,h),(x,-h))
        barmorph(m,S,ring20(i),st(u,j,20,1.6),4,cc(m,r),.45)
@logo("Two combs lock and roll up")
def _(m,u,p):
    n=36; q=sm(c01(u/.42)); v=sm(c01((u-.3)/.7))
    for j in range(n):
        i=(18+j)%n; o=i%2; a=TAU*(i+.5)/n-PI/2; z=.5-.5*cos(a) if o else .5+.5*cos(a); P,d=roll(j+.5,n,v,61,12.5); y=(14.5 if o else -14.5)*(1-q); h=(9+4*sin(TAU*(j/12+2*p)))*(1 if o else 1); P=at(P,d,y*(1-v)); seg(m,at(P,d,-h*(1-v)),at(P,d,mix(h,.9+15.6*z**1.25,v)),mix(2.4,3.5,v),cc(m,'A' if o else 'B'))
@logo("They melt into the solid ring")
def _(m,u,p):
    G=[]; w=4.2*m.th; B=[]
    for j in range(20):
        i=(10+j)%20; P,d=roll(j,20,u,60,13.2); w0=((3,)+WA[:9]+(3,)+WB[:9])[j]*.9*br(p,j*.13); G.append(pill(at(P,d,-w0*(1-u)),at(P,d,mix(w0,3+(15 if i in (0,10) else H5[i%5])*.95,u)),w))
    for j in range(81): B.append(roll(j/4,20,u,60,13.2)[0])
    G.append(LineString(B).buffer(mix(.9,1.9,u),12)); body(m,melt(G,1.5*sm(u)+.02),(-13,0),(13,0))
@logo("Two rows of dots grow into bars")
def _(m,u,p):
    q=sm(c01(u/.65)); g=sm(c01((u-.5)/.5))
    for i in range(20):
        r=C20(i); j=(i-10)%20; o=j<10; k=j if o else j-10; x=-27+6*k; y=(-10 if o else 10)+5.5*sin(TAU*(k/(4.5 if o else 9)+2*p)); a,b=ring20(i); P=lp((x,y),a,st(u/.65 if u<.65 else 1,k,10,.4)); d=(b[0]-a[0],b[1]-a[1]); seg(m,P,(P[0]+d[0]*g,P[1]+d[1]*g),mix(6.4,4,g),lerp(cc(m,'A' if o else 'B'),cc(m,r),g))
@logo("Two swells close round each other")
def _(m,u,p):
    for j in range(20):
        i=(10+j)%20; P,d=roll(j,20,u,61,12); w=abs(sin(PI*j/10))**1.2; h=max(1.2,23*w)*br(p,.3*(j>10)); seg(m,at(P,d,-h*(1-u)),at(P,d,mix(h,3.5+14.5*w,u)),4,cc(m,C20(i)))
@logo("Kick and 808 roll up into the ring")
def _(m,u,p):
    V=(2,22,-23,21,-20,17,-16,12,-9,5,2,9,17,21,19,11,-3,-13,-15,-9)
    for j in range(20): i=(10+j)%20; P,d=roll(j,20,u,61,13); v=V[j]*br(p,j*.05,.12); seg(m,P,at(P,d,mix(v,2.5+abs(V[j])*.64,u)),4,cc(m,C20(i)))

# ==== shapes that become the hit and the tail (1110)
def even(P,n):
    d=[0]
    for a,b in zip(P,P[1:]): d.append(d[-1]+math.dist(a,b))
    out=[]; k=0; T=d[-1] or 1e-9
    for i in range(n):
        s=T*i/(n-1)
        while k<len(d)-2 and d[k+1]<s: k+=1
        out.append(lp(P[k],P[k+1],c01((s-d[k])/max(1e-9,d[k+1]-d[k]))))
    return out
TA=([(-29,20),(-17,-25),(-7,20)],[(-7,20),(-29,20)]); TB=([(-7,20),(-7,-13)]+curve(lambda x:20-33*exp(-(x+7)/13),-7,30),[(30,20),(-7,20)])
def sh_circle(x,y,r): return arc(x,y,r,PI*.75,PI*2.25),arc(x,y,r,PI*.25,PI*.75)
def sh_box(x,y,w,h): return [(x-w,y+h),(x-w,y-h),(x+w,y-h),(x+w,y+h)],[(x+w,y+h),(x-w,y+h)]
def shapes(m,u,A,B,q2=None,wv=None):    # two outlines with light in them turn into the triangle and the tail
    for (S,E,r) in ((A,TA,'A'),(B,TB,'B')):
        up=[lp(a,b,u) for a,b in zip(even(S[0],90),even(E[0],90))]; lo=[lp(a,b,u) for a,b in zip(even(S[1],30),even(E[1],30))]
        m.fill(up+lo,r,.34)
        if u<.999: stroke(m,lo,5,cc(m,r),(1-u))
        stroke(m,up,5,cc(m,r))
@logo("Waveforms become hit and tail")
def _(m,u,p):
    def wf(x0,x1,W,k): n=60; f=lambda t:(3+W[min(9,int(t*9.99))]*.0+17*abs(sin(PI*(k*t+.12)))*(1-.55*t))*sin(PI*c01(t*1.0)*.86+.22)*br(p,t*.6+k*.1,.10); X=[mix(x0,x1,i/n) for i in range(n+1)]; return [(x,1-f(i/n)) for i,x in enumerate(X)],[(x,1+f(i/n)) for i,x in reversed(list(enumerate(X)))]
    shapes(m,u,wf(-30,-3,WA,4),wf(3,30,WB,2))
@logo("Kick and 808 become hit and tail")
def _(m,u,p):
    f=lambda x:-21*hit(x/30)*br(p,0,.10); shapes(m,u,([(x,f(x)) for x in [mix(-30,0,i/140) for i in range(141)]],[(0,0),(-30,0)]),([(x,f(x)) for x in [mix(0,30,i/140) for i in range(141)]],[(30,0),(0,0)]))
@logo("Two circles become hit and tail")
def _(m,u,p): b=2*sin(TAU*2*p); shapes(m,u,sh_circle(-15.5,b,13),sh_circle(15.5,-b,13))
@logo("A square and a circle do it")
def _(m,u,p): b=2*sin(TAU*2*p); shapes(m,u,sh_box(-16,b,12,12),sh_circle(15.5,-b,13))
@logo("Two standing bars lean and fall")
def _(m,u,p): h=2*sin(TAU*2*p); f=lambda x,h:(arc(x,-h+6,6,PI,TAU,30),); mk=lambda x,h:([(x-6,h-2)]+arc(x,-h+6,6,PI,TAU,30)+[(x+6,h-2)],arc(x,h-6,6,0,PI,30)); shapes(m,u,mk(-11,24+h),mk(11,24-h))
@logo("Two half circles come apart")
def _(m,u,p): b=1.6*sin(TAU*2*p)*(1-u); shapes(m,u,(arc(-2.4-b,0,22,PI*.72,1.5*PI)+[(-2.4-b,22)],arc(-2.4-b,0,22,PI/2,PI*.72)),([(2.4+b,22)]+arc(2.4+b,0,22,-PI/2,PI*.28),arc(2.4+b,0,22,PI*.28,PI/2)))
@logo("Two drops land as hit and tail")
def _(m,u,p):
    def dr(x,y): P=drop(x,y,9.5,-PI/2); k=8; Q=P+P[:1]; up=[q for q in P]; i=min(range(60),key=lambda i:abs(math.atan2(P[i][1]-y,P[i][0]-x)-PI*.75)); j=min(range(60),key=lambda i:abs(math.atan2(P[i][1]-y,P[i][0]-x)-PI*.25)); return P[i:]+P[:j+1],P[j:i+1]
    b=3*sin(TAU*2*p); shapes(m,u,dr(-15,6+b),dr(15,6-b))
@logo("Two waves draw hit and tail")
def _(m,u,p):
    for (E,r,y,k) in ((TA,'A',-11,2.5),(TB,'B',11,1.25)): S=[(-30+60*i/89,y+8*sin(TAU*(k*i/89+2*p))) for i in range(90)]; up=[lp(a,b,u) for a,b in zip(S,even(E[0],90))]; m.fill(up,r,.34*sm(c01((u-.4)/.6))); stroke(m,up,5,cc(m,r))
@logo("The bars line up as hit and tail")
def _(m,u,p):
    n=21; env=lambda x:(20-45*(1-abs(x+17.5)/12.2) if x<-6 else 20-36*exp(-(x+6)/13))
    for j in range(n): x=-30+3*j; o=x<-6.5; h=(WA+WB)[min(19,j)]*.95*br(p,j*.13); seg(m,(x,mix(h,20,u)),(x,mix(-h,min(19,env(x)),u)),3.5,cc(m,'A' if j<8 else 'C' if j==8 else 'B') if u>.5 else lerp(cc(m,'A' if j<10 else 'B'),cc(m,'A' if j<8 else 'C' if j==8 else 'B'),u*2))
@logo("The ring opens into hit and tail")
def _(m,u,p):
    env=lambda x:(20-45*(1-abs(x+17.5)/12.2) if x<-6 else 20-36*exp(-(x+6)/13))
    for j in range(20):
        i=(10+j)%20; v=1-u; P,d=roll(j+.5,20,v,61,13,20); x=-30.5+3.05*(j+.5); seg(m,P,at(P,d,mix(H20(i)*br(p,j*.1,.08),20-min(18.6,env(x)),u)),mix(4,3.5,u),lerp(cc(m,'A' if j<10 else 'B'),cc(m,'A' if j<8 else 'B'),u))
@logo("Two diamonds slide into place")
def _(m,u,p): b=1.6*sin(TAU*2*p); mk=lambda x,y,r:([(x-r,y),(x,y-r*1.25),(x+r,y)],[(x+r,y),(x,y+r*1.25),(x-r,y)]); shapes(m,u,mk(-15,b,13.5),mk(15,-b,13.5))
@logo("Hit and tail slide in and melt")
def _(m,u,p): b=1.2*sin(TAU*2*p)*(1-u); d=13*(1-u); T=Polygon([(-7,20)]+curve(lambda x:20-34*exp(-(x+7)/13),-7,26)+[(26,20)]); A=Polygon([(-30+4*u,20),(-17.5+2*u,-26),(-5,20)]); shell(m,melt([translate(A,-d*.42+b),translate(T,d*.5-b)],.05+5*u,.3),(-20,0),(12,0),5)

# ==== more abstract: two things turn into one
@logo("Two clouds of dots, one flower")
def _(m,u,p):
    n=96
    for i in range(n): o=i%2; g=2.399963; k=i//2; a=k*g+(1 if o else -1)*TAU*p*0; S=(( -15.5 if o else 15.5)+13.2*math.sqrt((k+.5)/48)*cos(k*g+(.12*sin(TAU*2*p))),13.2*math.sqrt((k+.5)/48)*sin(k*g+.12*sin(TAU*2*p))); r=28.5*math.sqrt((i+.5)/n); E=po(r,i*g); q=st(u,r,28.5,.6); x,y=lp(S,E,q); X,Y=m.pt(x,y); m.g.new_path(); m.g.arc(X,Y,mix(1.25,2.05,q)*m.k*(1 if m.k>1 else 1.15),0,TAU); m.g.set_source_rgb(*lerp(cc(m,'A' if o else 'B'),cc(m,'C'),q*c01(1.25-r/14))); m.g.fill()
@logo("Straight lines twist into one")
def _(m,u,p):
    f=lambda x,s:-24*s*(1-.15*(x+30)/42)*cos((x+30)/56*TAU)
    for i in range(10): s=1-i*2/9; y0=(-22+3.6*i) if i<5 else (7.6+3.6*(i-5)); stroke(m,[(mix(-30+60*k/80,-30+42*k/80,u),mix(y0+1.6*sin(TAU*(k/80*2+2*p)),f(-30+42*k/80,s),u)) for k in range(81)],2.7,cc(m,'A' if i<5 else 'B'))
    q=sm(c01((u-.6)/.4)); (m.line([(12,0),(12+19*q,0)],5.4,'C'),m.dot(12,0,5.4*q)) if q>0 else None
@logo("Two drops pull together")
def _(m,u,p): b=1.5*sin(TAU*2*p); d=mix(19,10.5,u); body(m,melt([Point(-d,4*u+b*(1-u)).buffer(mix(9.5,16,u)+.4*b*u,48),Point(d*1.3 if u>1 else mix(19,15.5,u),-10*u-b*(1-u)).buffer(mix(9.5,10.2,u)-.4*b*u,48)],.05+12*c01(u*2)),(-16,6*u),(16,-7*u))
@logo("Two sets of rings slide together")
def _(m,u,p):
    for k,r in enumerate((3.6,11.2,18.8,26.4)): stroke(m,arc(mix(-15,0,u),0,r*mix(.56,1,u),0,TAU,80),mix(2.6,4,u),cc(m,'A'))
    for k,r in enumerate((7.4,15,22.6)): stroke(m,arc(mix(15,0,u),0,r*mix(.62,1,u),0,TAU,80),mix(2.6,4,u),cc(m,'B'))
@logo("Two circles slice into each other")
def _(m,u,p):
    R=mix(14.5,21,u); X=mix(16,9,u); A,B=Point(-X,0).buffer(R,64),Point(X,0).buffer(R,64); n=8; h=2*R/n; b=1.2*sin(TAU*2*p)
    for i in range(n):
        for G,r,o in ((A,'A',0),(B,'B',1)):
            q=1 if i%2==o else 1-u
            if q<.03: continue
            y=-R+h*(i+.5); s=box(-60,y-(h/2-.75)*q,60,y+(h/2-.75)*q).intersection(G)
            if not s.is_empty: s=translate(s.buffer(-min(.8,h*q*.2)).buffer(min(.8,h*q*.2),8),(b if i%2 else -b)); trace(m,s); m.src(r); m.g.fill()
    m.g.set_fill_rule(cairo.FILL_RULE_WINDING)
@logo("Two nests of squares, one turn")
def _(m,u,p):
    s=27.0
    for i in range(8): r='A' if i%2==0 else 'B'; X=mix(-15.5 if i%2==0 else 15.5,0,sm(c01(u*1.6))); q=.30*sm(c01((u-.3)/.7)); R=mix(12.8*(1-(i//2)*.25),s*(.806**i),sm(c01(u*1.5))); stroke(m,[po(R*math.sqrt(2),PI/4+PI/2*k+q*i,X) for k in range(6)],2.9,cc(m,r))
    m.dot(0,0,2.6*u)
@logo("Two points push into each other")
def _(m,u,p):
    d=mix(17,0,u)+1*sin(TAU*2*p)*(1-u); k=mix(.62,1,u); A=Polygon([(-30*k-d*.22,-23*k),(-30*k-d*.22,23*k),(13*k-d,0)]); B=Polygon([(-x,y) for x,y in A.exterior.coords[:-1]]); glass(m,list(A.exterior.coords)[:-1],'A',4.6); glass(m,list(B.exterior.coords)[:-1],'B',4.6); I=A.intersection(B)
    if I.area>.3: trace(m,I); m.src('C'); m.g.fill(); trace(m,I); m.src('C'); m.g.set_line_width(4.6*m.th*m.k); m.g.stroke()
@logo("The lines open for one point")
def _(m,u,p):
    R=.01+12.5*u
    def yy(x,c):
        lo,hi=0,60
        for _ in range(26):
            y=(lo+hi)/2; r2=x*x+y*y
            if r2>R*R and y*(1-R*R/r2)>c: hi=y
            else: lo=y
        return hi
    for c in (1.8,7.6,13.6,19.8):
        for s,r in ((-1,'A'),(1,'B')): stroke(m,[(x,s*yy(x,c)+1.3*(1-u)*sin(TAU*(x/24+2*p))) for x in [mix(-30,30,i/90) for i in range(91)]],3.3,cc(m,r))
    m.dot(0,0,7.6*u) if u>.02 else None
@logo("Two pulses make a big one")
def _(m,u,p):
    X=mix(17.5,0,u); W=mix(6.6,12.5,u); e=lambda x,c:exp(-((x-c)/W)**2); w=TAU*(2*p); A=mix(13,14.5,u)
    f=lambda x:-A*(e(x,-X)*cos(TAU*(x+X)/mix(5.6,10.4,u)+w*(1-u))+e(x,X)*cos(TAU*(x-X)/mix(9.5,10.4,u)-w*(1-u))); P=curve(f,-31,31,260); m.path([(-31,0)]+P+[(31,0)],True); grad(m,(-16,0),(16,0),.32); m.g.fill(); m.path(P); m.g.set_line_width(4.4*m.th*m.k); m.g.set_line_cap(cairo.LINE_CAP_ROUND); m.g.set_line_join(cairo.LINE_JOIN_ROUND); grad(m,(-16,0),(16,0)); m.g.stroke()
@logo("Two squares make a room")
def _(m,u,p):
    d=8*u+.0; X=mix(15,0,sm(c01(u*1.5))); r=mix(12.5,18.5,u); b=1.3*sin(TAU*2*p); A=[(-X-d+x*r,-d*.9+y*r+b*(1-u)) for x,y in ((-1,-1),(1,-1),(1,1),(-1,1))]; B=[(X+d+x*r,d*.9+y*r-b*(1-u)) for x,y in ((-1,-1),(1,-1),(1,1),(-1,1))]; q=sm(c01((u-.6)/.4))
    m.fill(B,'B',.20); m.line(B+B[:2],4.4,'B')
    for a,c in zip(A,B): seg(m,lp(a,c,.5-.5*q),lp(a,c,.5+.5*q),3.6,cc(m,'C')) if q>.01 else None
    m.fill(A,'A',.26); m.line(A+A[:2],4.4,'A')
@logo("The bars close into one circle")
def _(m,u,p):
    W=(1.7,2.9,4.2,5.6,12.6,5.6,4.2,2.9,1.7); X=(-27.4,-22.0,-15.9,-9.9+.0,0,9.9,15.9,22.0,27.4); X=(-26.9,-21.6,-15.6,-10.3+.3,0,10.0,15.6,21.6,26.9)
    for i in range(9): x=mix((-29+7.25*i),X[i]*1.03,u); w=mix(4.2,W[i],u); h=mix((9,19,12,24,5,14,22,17,10)[i]*br(p,i*.17),math.sqrt(max(4,29*29-X[i]**2)),u); g=m.g; x0,y0=m.pt(x-w/2,-h); ww,hh=w*m.k,2*h*m.k; R=min(ww/2,mix(2.1,1.1,u)*m.k); g.new_path(); g.arc(x0+ww-R,y0+R,R,-PI/2,0); g.arc(x0+ww-R,y0+hh-R,R,0,PI/2); g.arc(x0+R,y0+hh-R,R,PI/2,PI); g.arc(x0+R,y0+R,R,PI,1.5*PI); g.close_path(); grad(m,(-20,0),(20,0)); g.fill()
@logo("The rings turn until they fit")
def _(m,u,p):
    for k,r in enumerate((8.6,15,21.4,27.8)): a=(1-u)*(PI*(.55+.5*k))*(1 if k%2 else -1)+.16*sin(TAU*2*p)*(1-u); g=.9/r; stroke(m,arc(0,0,r,PI/2+a+g,1.5*PI+a-g),4.2,cc(m,'A'),1,'butt'); stroke(m,arc(0,0,r,-PI/2+a+g,PI/2+a-g),4.2,cc(m,'B'),1,'butt')
    m.dot(0,0,4)
@logo("Two shapes become the same")
def _(m,u,p):
    b=1.4*sin(TAU*2*p)*(1-u); D=lambda x,y,R,e:[(x+R*math.copysign(abs(cos(a))**(2/e),cos(a)),y+R*math.copysign(abs(sin(a))**(2/e),sin(a))) for a in [TAU*k/120 for k in range(120)]]; A=D(mix(-15.5,-6,u),mix(0,-6,u)+b,mix(12.5,21.5,u),mix(12,3.4,u)); B=D(mix(15.5,6,u),mix(0,6,u)-b,mix(13,21.5,u),mix(2,3.4,u)); glass(m,A,'A',4.4); glass(m,B,'B',4.4); I=Polygon(A).buffer(0).intersection(Polygon(B).buffer(0))
    if I.area>.3: trace(m,I); m.src('C',.92); m.g.fill()
random.seed(5); DU=[(random.random(),random.gauss(0,1),random.random(),random.gauss(0,.45),.8+random.random()*.8) for _ in range(190)]
@logo("Dust of two waves gathers in a ring")
def _(m,u,p):
    for k,(a,b,c,d,s) in enumerate(DU):
        o=k%2; x=-30+60*a; y=(-11 if o else 11)+7.5*sin(TAU*(a*(2.5 if o else 1.5)+2*p))+b*1.7; j=(1+k//2%9)+(10 if o else 0) if k%19 else (0 if o else 10); A,B=ring20(j); E=lp(A,B,c); E=(E[0]+d*.8,E[1]+(b*.28)); q=st(u,a*10 if o else 10-a*10,11,.7); P=lp((x,y),E,q); X,Y=m.pt(*P); m.g.new_path(); m.g.arc(X,Y,s*1.15*m.k,0,TAU); m.g.set_source_rgb(*lerp(cc(m,'A' if o else 'B'),cc(m,C20(j)),q)); m.g.fill()
@logo("Your two beams open into the ring")
def _(m,u,p):
    q=sm(c01(u/.45)); g=sm(c01((u-.38)/.62)); x=mix(2,0,u); s=1-q; 
    if s>.02: m.wedge([(x-33*s,-27*s),(x-33*s,-11*s),(x+1,1.6),(x+1,-1.6)],'A'); m.wedge([(x-33*s,27*s),(x-33*s,11*s),(x+1,-1.6),(x+1,1.6)],'B'); m.line([(x,0),(x+27*s,0)],6,'C')
    if g>0:
        for i in range(20): a=TAU*i/20-PI/2; r0=13*g; seg(m,po(r0,a),po(r0+H20(i)*sm(c01(g*1.3-.3)),a),4,cc(m,C20(i)),c01(g*5))
    m.dot(x,0,6.6*(1-sm(c01((u-.5)/.4)))) if u<.9 else None
@logo("Two waves close into one band")
def _(m,u,p):
    N=240; f=TAU*p; P=[]
    for i in range(N+1): t=i/N; o=t<.5; v=t*2 if o else 2-t*2; S=(-30+60*v,(-11 if o else 11)+7*sin(TAU*((2.5 if o else 1.5)*v+2*p))); P.append(lp(S,(-28.5*cos(TAU*t),23*sin(TAU*3*t+f+.5)),u))
    for o in (1,0): Q=P[:N//2+(u>.97)] if o==0 else P[N//2:]; stroke(m,Q,mix(4.6,4.2,u),cc(m,'A' if o==0 else 'B'))
@logo("Two waves close into a crown")
def _(m,u,p):
    N=240; f=TAU*p; P=[]
    for i in range(N+1): t=i/N; o=t<.5; v=t*2 if o else 2-t*2; S=(-30+60*v,(-11 if o else 11)+7*sin(TAU*((2.5 if o else 1.5)*v+2*p))); P.append(lp(S,(-29*cos(TAU*t),(-1 if o else 1)*0-10.5*sin(TAU*t)+9*cos(TAU*7*t+f)),u))
    for o in (1,0): Q=P[:N//2+(u>.97)] if o==0 else P[N//2:]; stroke(m,Q,mix(4.6,4.2,u),cc(m,'A' if o==0 else 'B'))
@logo("Two sets of lines weave a disc")
def _(m,u,p):
    for i in range(7):
        k=i-3
        for s,r in ((-1,'A'),(1,'B')): a=s*PI/4*u; c,z=cos(a),sin(a); o=k*mix(2.9,8.0,u); y=o+(1-u)*s*13+(1-u)*sin(TAU*2*p+k*.5); hl=mix(29,math.sqrt(28.5**2-(k*8.0)**2),sm(c01(u*1.5))); cx,cy=-z*y,c*y; stroke(m,[(cx-hl*c,cy-hl*z),(cx+hl*c,cy+hl*z)],mix(2.6,3.9,u),cc(m,r))
@logo("The lines bend into one spiral")
def _(m,u,p):
    for r in (5,13,21): stroke(m,[lp((-4.5-r*1.18+1.2*sin(TAU*(t+2*p))*(1-u),26-52*t),po(r,PI/2+PI*t,0,-4),u) for t in [i/50 for i in range(51)]],5.8,cc(m,'A'),1,'butt')
    for r in (9,17,25): stroke(m,[lp((-.5+r*1.18+1.2*sin(TAU*(t+2*p+.5))*(1-u),-26+52*t),po(r,-PI/2+PI*t),u) for t in [i/50 for i in range(51)]],5.8,cc(m,'B'),1,'butt')
    m.dot(0,1,4.6*u) if u>.02 else None; m.dot(0,25,2.15*c01(u*5-4),'B') if u>.82 else None
@logo("Every piece turns to the middle")
def _(m,u,p):
    for j in range(7):
        for i in range(7):
            x,y=(i-3)*8.6,(j-3)*8.6
            if math.hypot(x,y)>30: continue
            if i==3 and j==3: m.dot(0,0,mix(2,4.6,u)); continue
            o=i<3 or (i==3 and j<3); a0=(PI/2 if o else 0)+.35*sin(TAU*(2*p+(i+j)*.1))*(1-u); a1=math.atan2(y,x); a1=a0+((a1-a0+PI/2)%PI-PI/2); a=mix(a0,a1,st(u,math.hypot(x,y),30,.6)); l=mix(2.9,3.3,u); seg(m,(x-l*cos(a),y-l*sin(a)),(x+l*cos(a),y+l*sin(a)),3.5,lerp(cc(m,'A' if o else 'B'),side(m,x,16),u))
@logo("Rings turn round one point")
def _(m,u,p):
    for i in range(8): a=TAU*(i+.5)/8+PI; s=(i-3.5)/3.5; x,y=lp((s*17,2.2*sin(TAU*(i/8+2*p))),po(14.4,a),u); stroke(m,arc(x,y,mix(12.2,14.4,u),0,TAU,64),3.0,lerp(col(m,i/7),side(m,cos(a),.95),u))
    m.dot(0,0,4.6*u) if u>.02 else None
@logo("The ball slides into the S")
def _(m,u,p):
    for i,(x0,x1) in enumerate(((-9,15),(-17,-5),(-11,11),(5,17),(-15,9))): y=-24+12*i; q=st(u,i,5,.5); w=(12,22.5,26,22.5,12)[i]; b=2*sin(TAU*2*p)*(1-u)*(-1 if i<2 else 1 if i>2 else 0); m.line([(mix(-w,x0,q)+b,y),(mix(w,x1,q)+b,y)],8.4,'AACBB'[i])
@logo("Two waves bend into a woven ring")
def _(m,u,p):
    n=5; N=300; S=[]
    for s,r in ((1,'A'),(-1,'B')):
        Q=[]
        for i in range(N+1): t=i/N; P,d=roll(i,N,u,50,21.5); Q.append(at(P,d,mix(s*10+5*sin(TAU*((3 if s>0 else 2)*t+2*p)),s*5.8*cos(n*TAU*t),u)))
        S.append((Q,[s*sin(n*TAU*i/N) for i in range(N+1)],flat(m,r)))
    rope(m,S,4.8,mix(4.8,7.6,sm(c01(u*2-1))),10)
@logo("Eight drops run into one ring")
def _(m,u,p):
    G=[]
    for i in range(8): o=i<4; k=i%4; a=PI/2+PI/8+PI/4*i; S=((-1 if o else 1)*(17+2*sin(TAU*(2*p+k*.25))),(19.5-13*k) if o else (-19.5+13*k)); G.append(Point(*lp(S,po(19.5,a),u)).buffer(mix(5,6.6,u)+.5*sin(TAU*(2*p+i/4))*u,32))
    body(m,melt(G,.05+4.2*u),(-20,0),(20,0))
@logo("The waveforms curl together")
def _(m,u,p):
    n=13
    for o,r,W in ((0,'A',WA),(1,'B',WB)):
        for k in range(n): t=k/(n-1); x=-29+58*t; s=-1 if o==0 else 1; h=W[int(t*9.9)]*.46*br(p,k*.1+o*.5); a=o*PI+PI*1.18*t-2.0; rr=mix(8,20.5,t); l=mix(1.2,6.8,t); barmorph(m,((x,s*14+h),(x,s*14-h)),(po(rr-l,a),po(rr+l,a)),st(u,k,n,.5),mix(3.6,4,u),cc(m,r))
    m.dot(0,0,4*u) if u>.02 else None

LOVED=(("A ring of bars",1140,logos3.OLD["A ring of bars"]),("Two sounds share the ring",1202,dict(logos3.L)["Two sounds share the ring"]),("The hit and the tail",1110,logos3.OLD["The hit and the tail"]))
HEADS=("Two waveforms or shapes turn into the ones you love","More abstract: two things turn into one")
def still(pal,title,out):
    logos2.L=[(n,(lambda f:lambda m:f(m,1.0,0.0))(f)) for n,f in L]; keep=logos2.LIKED; logos2.OLD=dict(logos2.OLD); logos2.OLD["Two sounds share the ring"]=LOVED[1][2]; logos2.LIKED=tuple((n,k) for n,k,_ in LOVED); logos2.page(pal,title,out,first=1251,cut=25,heads=HEADS); logos2.LIKED=keep
FIRST,PER,TOP=1251,25,"The ones you love"
def stages(pal,title,out,S=1.7,TW=420,TH=184):
    D=logos.F; X0=10; W=5*TW+2*X0; y1=82+56; y2=y1+TH+66; RW=-(-PER//5); y3=y2+RW*TH+66; H=y3+RW*TH+16; sf=cairo.ImageSurface(cairo.FORMAT_RGB24,int(W*S),int(H*S)); g=cairo.Context(sf); g.scale(S,S); g.set_source_rgb(*hx('030304')); g.paint(); tx=[]
    def box(x,y): g.set_source_rgb(*BG); g.new_path(); R=12; w,h=TW-10,TH-10; g.arc(x+w-R,y+R,R,-PI/2,0); g.arc(x+w-R,y+h-R,R,0,PI/2); g.arc(x+R,y+h-R,R,PI/2,PI); g.arc(x+R,y+R,R,PI,1.5*PI); g.close_path(); g.fill()
    def one(f,cx,cy,k,*a): g.save(); f(M(g,cx,cy,k,PAL[pal],.74 if k>1 else 1.08),*a); g.restore()
    for i,(n,k,f) in enumerate(LOVED): x,y=X0+5+i*TW,y1+5; box(x,y); (one(f,x+TW*.40,y+68,1.85),one(f,x+TW*.72,y+68,.6)) if len(LOVED)==3 else ([one(f,x+66+122*j,y+68,1.72,u,p) for j,(u,p) in enumerate(((0,.05),(.5,.12),(1,.2)))],one(f,x+TW-32,y+TH-34,.5,1,.2)); tx+=[(x+14,y+TH-41,str(k),'b'),(x+64,y+TH-37.5,n,'n')]
    for i,(n,f) in enumerate(L):
        x=X0+5+(i%5)*TW; y=(y2 if i<PER else y3)+((i%PER)//5)*TH+5; box(x,y)
        for j,(u,p) in enumerate(((0,.05),(.5,.12),(1,.2))): one(f,x+66+122*j,y+68,1.72,u,p)
        one(f,x+TW-32,y+TH-34,.5,1,.2); tx+=[(x+14,y+TH-41,str(FIRST+i),'b'),(x+64,y+TH-37.5,n,'n')]
    sf.flush(); im=Image.frombuffer('RGBA',(int(W*S),int(H*S)),bytes(sf.get_data()),'raw','BGRA',sf.get_stride(),1).convert('RGB'); d=ImageDraw.Draw(im); q=lambda f,z:ImageFont.truetype(D+f,int(z*S)); ft={'b':(q('Inter-SemiBold.otf',17),(245,245,247)),'n':(q('Inter-Regular.otf',13),(150,150,156)),'h':(q('Inter-Regular.otf',22),(225,225,229)),'t':(q('Inter-Light.otf',34),(240,240,242)),'s':(q('Inter-Regular.otf',14),(130,130,136))}
    for x,y,t,k in [(26,24,title,'t'),(W-26-S*0,46,"The start, halfway, and the logo",'s'),(26,y1-38,TOP,'h'),(26,y2-40,HEADS[0],'h'),(26,y3-40,HEADS[1],'h')]+tx: d.text((x*S,y*S),t,font=ft[k][0],fill=ft[k][1],anchor='ra' if k=='s' else 'la')
    im.save(out); print(out,im.size,len(L))
T,FPS=5.2,25; NF=int(T*FPS)
def when(k):
    t=k/FPS
    return 0 if t<.7 else sm((t-.7)/1.55) if t<2.25 else 1 if t<4.2 else 1-sm((t-4.2)/1.0)
def movie(pal,title,part,out,Z=1.4):
    from PIL import Image as I; TW,TH,X0=222,168,6; W=5*TW+2*X0; y1=58+34; y2=y1+TH+38; H=y2+-(-PER//5)*TH+6; D=logos.F; PW,PH=int(W*Z)//2*2,int(H*Z)//2*2; base=I.new('RGB',(PW,PH),(3,3,4)); d=ImageDraw.Draw(base); q=lambda f,z:ImageFont.truetype(D+f,round(z*Z)); fb=q('Inter-SemiBold.otf',14); fn=q('Inter-Regular.otf',10.5); fh=q('Inter-Regular.otf',16); ft=q('Inter-Light.otf',25); tx=lambda x,y,t,f,c:d.text((x*Z,y*Z),t,font=f,fill=c)
    tx(16,14,title,ft,(240,240,242)); tx(16,64,TOP,fh,(222,222,226)); tx(16,y2-28,HEADS[part],fh,(222,222,226)); tiles=[(X0+i*TW,y1,n,k,(lambda f:lambda m,u,p:f(m))(f) if len(LOVED)==3 else f) for i,(n,k,f) in enumerate(LOVED)]+[(X0+(i%5)*TW,y2+(i//5)*TH,n,FIRST+PER*part+i,f) for i,(n,f) in enumerate(L[PER*part:PER*part+PER])]
    for x,y,n,k,f in tiles:
        d.rounded_rectangle([v*Z for v in (x+3,y+3,x+TW-4,y+TH-4)],9*Z,fill=(8,8,9)); tx(x+12,y+TH-27,str(k),fb,(245,245,247)); z=10.5; fz=fn
        while fz.getlength(n)>(TW-66)*Z: z-=.25; fz=q('Inter-Regular.otf',z)
        tx(x+52,y+TH-24+(10.5-z)*.8,n,fz,(150,150,156))
    raw=base.convert('RGBA').tobytes('raw','BGRA'); mp=out[:-4]+'.mkv'; pr=subprocess.Popen(['ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','bgra','-s',f'{PW}x{PH}','-r',str(FPS),'-i','-','-c:v','ffv1',mp],stdin=subprocess.PIPE)
    for k in range(NF):
        buf=bytearray(raw); sf=cairo.ImageSurface.create_for_data(buf,cairo.FORMAT_RGB24,PW,PH,PW*4); g=cairo.Context(sf); g.scale(Z,Z); u,p=when(k),k/NF
        for x,y,n,_,f in tiles:
            for cx,cy,z in ((x+TW*.41,y+(TH-24)*.5,1.92),(x+TW*.855,y+(TH-24)*.5,.52)): g.save(); f(M(g,cx,cy,z,PAL[pal],.74 if z>1 else 1.08),u,p); g.restore()
        sf.flush(); pr.stdin.write(bytes(buf))
    pr.stdin.close(); pr.wait(); return mp
if __name__=='__main__':
    O=sys.argv[1]; what=sys.argv[2] if len(sys.argv)>2 else 'still'
    if what=='still': stages('three','Red, blue and purple',f'{O}/Logo round 4 red blue and purple.png'); stages('purple','Only purple',f'{O}/Logo round 4 only purple.png')
    elif what=='sheet':     # five moments of every one, to check them
        for part in (0,1):
            U=(0,.25,.5,.75,1); W,H=5*5*150,5*160; sf=cairo.ImageSurface(cairo.FORMAT_RGB24,W,H); g=cairo.Context(sf)
            for i,(n,f) in enumerate(L[25*part:25*part+25]):
                for j,u in enumerate(U): g.save(); f(M(g,(i%5)*750+j*145+80,(i//5)*160+80,2.0,PAL['three'],.74),sm(u),.1+.15*j); g.restore()
            sf.write_to_png(f'{O}/sheet{part}.png')
    else: print(movie(sys.argv[3],{'three':'Red, blue and purple','purple':'Only purple'}[sys.argv[3]],int(sys.argv[4]),sys.argv[5]))
