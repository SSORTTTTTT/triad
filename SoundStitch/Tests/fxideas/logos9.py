# Sound Stitch, round 8 as sent: after 1404. A star lights up in the middle when the light arrives, its thin rays go out through the ring; one long beam at the right; before that the ring is empty
import sys, math, random, logos6, logos7, logos8_kit
OLD6=logos8_kit.OLD6; OLD7=list(logos7.L)
from logos8_kit import *
L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
random.seed(23); RR=[(random.random(),random.random(),random.random()) for _ in range(140)]
def en(p,f=7,b=21): return sm(c01(lit(0,p,f,b)*1.12))
def spike(m,a,R,w,c,e,hot=.6,r0=0,al=1):          # one thin ray: widest in the middle, nothing at its tip
    if R<=r0+.5: return
    n=w*.62/(R*.68); P=[po(w,a+PI/2),po(R*.68,a+n),po(R,a),po(R*.68,a-n),po(w,a-PI/2)]
    m.path(P,True); z=cairo.RadialGradient(*m.pt(0,0),0,*m.pt(0,0),R*m.k)
    for t,q in ((0,1),(.3,.95),(.6,.88),(.8,.66),(1,.08)): z.add_color_stop_rgba(t,*lerp(c,WHITE,hot*(1-t*.40)),q*e*al)
    m.g.set_source(z); m.g.fill()
def burst(m,p,n=46,r1=33,w=.62,lens=None,rot=0,tw=.10,c=soft,hot=.62,left=38,right=12,al=1.0,amt=.27,f=7,b=21,both=False):
    e=en(p,f,b)
    if e<.02: return
    s=swell(p,amt); W=w*(1 if m.k>1 else 1.45)
    for i in range(n):
        r=RR[i%140]; a=TAU*(i+.5+(.55*(r[0]-.5)))/n-PI/2+rot; d1=abs((a-PI+PI)%TAU-PI)*180/PI; d2=abs((a+PI)%TAU-PI)*180/PI; k=lens[i%len(lens)] if lens else .58+.46*r[1]**1.3
        R=r1*k*(.30+.70*e)*(1+tw*sin(TAU*(6*p+r[2]))); 
        if d1<left and not both: R=min(R,8.0*s)
        if d2<right: R=min(R,9.5*s)
        spike(m,a,R,W*(.7+.7*r[2]),c(m,a),min(1,e*(.60+.40*r[2])),hot*e,al=al)
def core(m,p,r=3.3,halo=13,amt=.27,f=7,b=21):
    e=en(p,f,b)
    if e<.02: return
    C=cc(m,'C'); glow(m,0,0,halo*(.5+.5*e),lerp(C,WHITE,.35*e),.90*e); glow(m,0,0,r*2.1*(.5+.5*e),lerp(C,WHITE,e),.85*e); g=m.g; x,y=m.pt(0,0); g.new_path(); g.arc(x,y,r*(.3+.7*e)*m.k,0,TAU); g.set_source_rgba(*lerp(C,WHITE,.92*e),e); g.fill()
def points(m,p,A=((-90,34),(90,34),(0,15),(180,13)),w=1.7,c=soft,rot=0):
    e=en(p); [spike(m,a*PI/180+rot,R*(.3+.7*e),w,c(m,a*PI/180+rot),e,.7) for a,R in A] if e>.02 else None
def S(m,p,star=None,amt=.27,inner=None,behind=None,touch=False,mid=False,h1=12.5,x1=18.5,mids=None,**kw):
    m=small(m,-1.5,0,.905); logos7.go(*AX); (behind(m) if behind else None); s=swell(p,amt)
    if touch: inbeams(m,p,AX[0],tip=-18.8*s,tw=1.7,y0=27,y1=10)
    else: inbeams(m,p,AX[0],y0=28.4,y1=11.6)
    if mid: out(m,p,3,AX[1],h1,1.3)
    (star or (lambda m:burst(m,p,amt=amt)))(m)
    if touch: rg(m,p,amt,skip=None,**kw)
    else: rg(m,p,amt,**({**dict(part=noside(13)),**kw} if mid else kw))
    if not mid: out(m,p,x1*s,AX[1],h1,1.7)
    (mids or (lambda m:core(m,p,halo=10 if inner else 13)))(m)
    if inner: inner(m)
SK=dict(r0=5.0,h=(3.0,1.8,2.5),w=2.2)
def opens(m,p,**k): small_ring(m,p,1.20*sm(c01(lit(0,p,8,19)*1.25)),**{**SK,**k})
def stays(m,p,**k): small_ring(m,p,.82+.36*lit(0,p,8,19),**{**SK,**k})

# ==== 1404 with the long beam: a star lights up in the middle
@logo("1404, long beam, a star lights up")
def _(m,p): S(m,p,inner=lambda m:opens(m,p))
@logo("Only the star, no small ring")
def _(m,p): S(m,p)
@logo("Very many, very thin rays")
def _(m,p): S(m,p,lambda m:burst(m,p,n=110,w=.36,r1=33),inner=lambda m:opens(m,p))
@logo("Few rays, very long")
def _(m,p): S(m,p,lambda m:burst(m,p,n=26,w=.72,r1=38),inner=lambda m:opens(m,p))
@logo("A star with four long points")
def _(m,p): S(m,p,lambda m:(burst(m,p,r1=29),points(m,p,((-90,36),(90,36),(0,16),(180,14)))))
@logo("A star with eight points")
def _(m,p): S(m,p,lambda m:(burst(m,p,r1=27,w=.5),points(m,p,((-90,35),(90,35),(-45,31),(45,31),(-135,26),(135,26),(0,15),(180,13)),1.5)))
@logo("The tall star of 1363, thin rays")
def _(m,p): S(m,p,lambda m:(burst(m,p,n=60,w=.45,r1=31),star(m,p,0,1.06)),k=.53)
@logo("The beam comes out of the star")
def _(m,p): S(m,p,lambda m:burst(m,p,right=9),mid=True)

# ==== the star and the small ring
@logo("The small ring is always there")
def _(m,p): S(m,p,inner=lambda m:stays(m,p))
@logo("The small ring turns round the star")
def _(m,p): t=sm(c01((logos6.heads(p)[0]+14)/46)); S(m,p,inner=lambda m:stays(m,p,rot=PI*t,h=(3.3,2.0,2.8,2.0)))
@logo("Red and blue change places inside")
def _(m,p): S(m,p,inner=lambda m:opens(m,p,c=lambda m,a:updown(m,-a)))
@logo("Many small bars round the star")
def _(m,p): S(m,p,inner=lambda m:opens(m,p,n=22,w=1.25,h=(3.4,2.0,2.7,1.8)))
@logo("The small ring grows into the big one")
def _(m,p):
    def gr(m):
        h=logos6.heads(p)[0]
        for d in (0,10): t=c01((h-d+4)/30); (small_ring(m,p,mix(.15,3.4,t),al=(1-t)**1.2*min(1,t*8)*.9,n=20,r0=3.6,h=(1.9,1.2,1.6,1.1,1.5),w=2.0) if 0<t<1 else None)
    S(m,p,inner=gr)
@logo("The small ring flies out in the beam")
def _(m,p):
    def fl(m):
        x=logos6.heads(p)[0]-1; t=c01(x/(AX[1]-12))
        if x<=0: stays(m,p)
        elif t<1: small_ring(m,p,mix(1.18,1.8,t),al=(1-t)**.8,X=x,**SK,c=lambda m,a:lerp(updown(m,a),cc(m,'C'),t)); small_ring(m,p,.82*sm(c01(t*3-.4)),**SK)
        else: stays(m,p)
    S(m,p,inner=fl)
@logo("Strong bars, strong small ring, star")
def _(m,p): S(m,p,amt=.22,x1=23,inner=lambda m:opens(m,p,n=8,r0=5.0,h=(3.2,2.2),w=3.0),**S12b)
@logo("Four long points and the small ring")
def _(m,p): S(m,p,lambda m:(burst(m,p,r1=29),points(m,p,((-90,36),(90,36),(0,16),(180,14)))),inner=lambda m:opens(m,p))

# ==== other ways the star lights up
@logo("The star twinkles")
def _(m,p): S(m,p,lambda m:burst(m,p,tw=.34,n=54),inner=lambda m:opens(m,p))
@logo("The star turns while it shines")
def _(m,p): t=sm(c01((logos6.heads(p)[0]+20)/70)); S(m,p,lambda m:(burst(m,p,rot=.9*t),points(m,p,((-90,34),(90,34),(0,14),(180,14)),1.4,rot=.9*t)))
@logo("The rays fly out and are gone")
def _(m,p):
    def fly(m):
        x=logos6.heads(p)[0]+2; t=c01(x/40)
        if x<-6 or t>=1: return
        for i in range(54):
            r=RR[i]; a=TAU*(i+.5+.5*(r[0]-.5))/54-PI/2; d1=abs((a-PI+PI)%TAU-PI)*180/PI
            if d1<38 or abs((a+PI)%TAU-PI)*180/PI<11: continue
            R=c01((x+6)/22)**.8*36*(.62+.42*r[1]); q=max(0,R-(7+9*r[2])*(1+t)); al=(1-t)**1.1; C=lerp(soft(m,a),WHITE,.55); X0,Y0=m.pt(*po(q,a)); X1,Y1=m.pt(*po(R,a)); z=cairo.LinearGradient(X0,Y0,X1,Y1); z.add_color_stop_rgba(0,*C,0); z.add_color_stop_rgba(.75,*C,al); z.add_color_stop_rgba(1,*lerp(C,WHITE,.6),al); m.path([po(q,a),po(R,a)]); m.g.set_source(z); m.g.set_line_width(.9*m.th*m.k*(1 if m.k>1 else 1.4)); m.g.set_line_cap(cairo.LINE_CAP_ROUND); m.g.stroke()
    S(m,p,lambda m:(fly(m),burst(m,p,n=30,r1=15,w=.6)))
@logo("A star with a wave of light round it")
def _(m,p):
    def wv(m):
        x=logos6.heads(p)[0]; t=c01((x+2)/34)
        if 0<t<1: pts=[po(4+30*t,a) for a in [mix(-PI*.77,-PI*.07,i/50) for i in range(51)]]; [stroke(m,[(px,s*py) for px,py in pts],1.5*(1-t)+.35,lerp(cc(m,r),WHITE,.45),(1-t)**1.2) for s,r in ((1,'A'),(-1,'B'))]
    S(m,p,lambda m:(wv(m),burst(m,p)))
@logo("The star fills the whole ring")
def _(m,p): S(m,p,lambda m:burst(m,p,n=70,w=.9,r1=32),mids=lambda m:core(m,p,5.6,18))
@logo("A sharp four point star")
def _(m,p):
    def sp(m): e=en(p); (glow(m,0,0,13*e,lerp(cc(m,'C'),WHITE,.35),.8*e),m.path(spark(0,0,12.5*(.3+.7*e),0,3.2),True),m.g.set_source_rgba(*lerp(cc(m,'C'),WHITE,.86),e),m.g.fill()) if e>.02 else None
    S(m,p,mids=sp)
@logo("The bars throw the light on")
def _(m,p): S(m,p,lambda m:burst(m,p,n=20,r1=35,w=1.0,lens=(1.03,.88,.97,.84,.93)))
@logo("Slow star: it glows on for a while")
def _(m,p): S(m,p,lambda m:burst(m,p,b=38),mids=lambda m:core(m,p,b=38),inner=lambda m:opens(m,p))

# ==== the two he sent, and other rings, with the star
@logo("1358 with a beam and the star")
def _(m,p): S(m,p,lambda m:burst(m,p,n=30,r1=18),behind=lambda m:spokes58(m,p))
@logo("1363 with a beam, empty before")
def _(m,p): S(m,p,lambda m:star(m,p,0,1.06),k=.53,mids=lambda m:pt(m,p))
@logo("Twelve strong bars and the star")
def _(m,p): S(m,p,lambda m:burst(m,p,r1=35),amt=.22,x1=23,**S12b)
@logo("Two sounds and the star")
def _(m,p): S(m,p,x1=20,**TWO)
@logo("A fine ring and the star")
def _(m,p): S(m,p,lambda m:burst(m,p,n=80,w=.42),**FINE)
@logo("The whole ring, a star inside")
def _(m,p): S(m,p,lambda m:burst(m,p,left=14,n=54),touch=True,inner=lambda m:opens(m,p))
@logo("A wider beam goes out")
def _(m,p): S(m,p,h1=21,inner=lambda m:opens(m,p))
@logo("The ring grows much more")
def _(m,p): S(m,p,lambda m:burst(m,p,r1=37,amt=.5),amt=.5,k=.50,inner=lambda m:small_ring(m,p,1.42*sm(c01(lit(0,p,8,19)*1.25)),**SK))

if __name__=='__main__':
    logos7.L=L; logos6.L=L; logos6.FIRST=1405; logos6.HEADS=("1404 with the long beam: a star lights up in the middle","The star and the small ring","Other ways the star lights up","1358, 1363 and other rings, with the star"); logos6.T=3.8; logos6.NF=95; logos6.hd="The ones you sent"
    src={n:f for n,f in OLD6}; o7=dict(OLD7); f04=o7["Rays all round, and two rings"]
    logos6.SENT=((1404,"Rays all round, and two rings",lambda m,u,p:f04(small(m,8,0,1.0),p)),)+tuple((k,n,(lambda f:lambda m,u,p:(go(*A),f(small(m,-7,0,1.0),p)))(src[n])) for k,n in ((1358,"Rays all round behind it, empty"),(1363,"A tall star of light behind it")))
    O,what=sys.argv[1:3]; TT={'three':'Red, blue and purple','purple':'Only purple'}
    if what=='still': LL=logos6.L; logos6.L=[(n,(lambda f:lambda m,p:f(m,.3395))(f)) for n,f in LL]; [logos6.still(k,t,f'{O}/Logo round 8 {t.replace(",","").lower()}.png',p=.355) for k,t in TT.items()]
    elif what=='sheet':
        U=(.10,.29,.33,.38,.50,.75); sf=cairo.ImageSurface(cairo.FORMAT_RGB24,6*300,8*130); g=cairo.Context(sf)
        for r,i in enumerate((0,4,7,13,18,19,24,31)):
            for j,u in enumerate(U): g.save(); L[i][1](small(M(g,j*300+150,r*130+65,1.9,PAL['three'],.74),-15,0,1),u); g.restore()
        sf.write_to_png(f'{O}/sheet.png')
    else: print(logos6.movie(sys.argv[3],TT[sys.argv[3]],((0,1),(2,3))[int(sys.argv[4])],sys.argv[5]))
