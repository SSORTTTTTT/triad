# Sound Stitch, round 9: 1405 with the very thin rays of 1407 and long ones like 1408; cosmic dust drifts out of the ring into the beam; rays through the beam
import sys, math, random, logos6, logos7, logos9
from logos9 import *
OLD9=dict(logos9.L); L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
logos7.go=lambda far,end: None
logos6.lit.__defaults__=(6.0,14,1)
def go10(): RUN[0]=AX[0]-14; RUN[1]=AX[1]+92
def head(p): return RUN[0]+p*(RUN[1]-RUN[0])
random.seed(77); RD=[tuple(random.random() for _ in range(8)) for _ in range(640)]
def mixs(m,p,n=110,w=.36,r1=31,nl=15,rl=37.5,wl=.50,b=21,tw=.10,amt=.27,right=12,left=38):      # very many, very thin rays, and a few long ones
    burst(m,p,n=n,w=w,r1=r1,b=b,tw=tw,amt=amt,right=right,left=left); burst(m,p,n=nl,w=wl,r1=rl,b=b,tw=tw*1.6,amt=amt,right=right,left=left,lens=(1.0,.80,.92,.76,.97,.84,.90),hot=.7)
def cone_h(x,h1=12.5,x1=18.5): return 1.7 if x<x1 else mix(1.7,h1,(x-x1)/(AX[1]-x1))
def dust(m,p,n=260,src='hole',h1=12.5,size=.56,swirl=0,beyond=0,al=1.0,sparks=0,late=0,life=1.0,k0=0):
    x=head(p); g=m.g; big=m.k>1; n=int(n*1.35)
    for i in range(n):
        if not big and i%2: continue
        r=RD[(i+k0)%640]; hb=late-2+34*r[0]**1.3; t=(x-hb)/((84+56*r[1])*life)
        if t<=0 or t>=1: continue
        a=TAU*r[2]
        if src=='hole': q=9.5*math.sqrt(r[3]); x0,y0=q*cos(a),q*sin(a)
        elif src=='ring':
            a=-PI*.72+PI*1.44*r[2] if r[7]<.8 else a; q=mix(10,19,r[3]); x0,y0=po(q,a)
        else: q=mix(5.2,9.4,r[3]); a=TAU*(int(r[2]*12)+.5)/12-PI/2; x0,y0=po(q,a)
        X1=mix(30,AX[1]*(1.0+beyond),r[4]**.8); X=mix(x0,X1,1-(1-t)**2.0); H=cone_h(X,h1)*.93; u=2*r[5]-1; dep=1
        if swirl: f=TAU*(r[5]+swirl*t); u=sin(f); dep=.62+.38*cos(f)
        Y=mix(y0,u*H,sm(c01(t*2.9)))+(1.1*sin(TAU*(r[6]+1.6*t))*min(1,t*3) if not swirl else 0); A=min(1,t*12)*min(1,(1-t)/.62)**1.2*(.62+.38*r[7])*(.78+.22*sin(TAU*(r[6]+9*t)))*al*dep; R=size*(.36+1.0*r[6]**3)*(1-.25*t)*dep*(1 if big else 1.5); c=lerp(lerp(soft(m,a),lerp(cc(m,'C'),WHITE,.25),sm(c01(t*3))),WHITE,.34+.10*t)
        px,py=m.pt(X,Y)
        if R>size*.95 and big: glow(m,X,Y,R*5.0,c,A*.45)
        if sparks and i%sparks==0:
            m.path(spark(X,Y,R*3.6,0,3.0),True); g.set_source_rgba(*lerp(c,WHITE,.4),A); g.fill(); continue
        g.new_path(); g.arc(px,py,R*m.k,0,TAU); g.set_source_rgba(*c,A); g.fill()
def clouds(m,p,n=10,h1=12.5,al=.34):            # soft clouds in the dust
    x=head(p)
    for i in range(n):
        r=RD[300+i]; t=(x-(4+22*r[0]))/(96+30*r[1])
        if 0<t<1: X=mix(12,66*(.5+.5*r[4]),1-(1-t)**1.6); H=cone_h(X,h1); glow(m,X,(2*r[5]-1)*H*.55,(4+8*t)*(.8+.5*r[3]),lerp(cc(m,'C'),soft(m,(r[5]-.5)*2.4),.35),al*min(1,t*6)*(1-t)**1.1)
def inray(m,p,n=13,h1=12.5,al=.16,w=.62,over_=0,wavy=0,twist=0,x0=19,hit=.85,fan=.93):   # thin rays through the beam
    s0=swell(p,.27); a0=18.5*s0+.5; e=AX[1]*(1+over_)
    for i in range(n):
        r=RD[200+i]; s=(i+.5)/n*2-1; P=[]
        for j in range(41):
            x=mix(a0,e,j/40); u=(x-a0)/(AX[1]-a0); H=mix(1.6,h1,u)*fan
            y=H*(sin(PI*s+TAU*twist*u+TAU*p*0) if twist else s)+(wavy*sin(TAU*(x/27+r[2]+p))*min(1,u*3) if wavy else 0); P.append((x,y))
        m.path(P); g=m.g; g.set_line_width(w*(.7+.6*r[3])*m.th*m.k*(1 if m.k>1 else 1.4)); g.set_line_cap(cairo.LINE_CAP_BUTT); z=cairo.LinearGradient(*m.pt(a0,0),*m.pt(e,0))
        for j in range(25): t=j/24; x=mix(a0,e,t); l=lit(x,p,4,16); z.add_color_stop_rgba(t,*lerp(lerp(cc(m,'C'),WHITE,.35),WHITE,.6*l),min(1,(al*(.6+.8*r[1])*(1.6-t)+hit*l)*(1-t**5)))
        g.set_source(z); g.stroke()
def D(m,p,star=None,ring_=None,over=None,b=30,halo=11,**kw):       # everything in its order: star, ring, beam, rays in the beam, the small ring, the dust
    go10(); S(m,p,star or (lambda m:mixs(m,p,b=b)),inner=(lambda m:(ring_(m) if ring_ else None,over(m) if over else None)),mids=lambda m:core(m,p,halo=halo,b=b),**kw)
op=lambda p,**k:(lambda m:opens(m,p,**k)); ay=lambda p,**k:(lambda m:stays(m,p,**k))
def turn(p): return dict(rot=PI*sm(c01((head(p)+14)/60)),h=(3.0,1.8,2.5,1.8))

# ==== 1405 with the thin rays of 1407 and long ones
@logo("1405 with 1407 and long rays")
def _(m,p): D(m,p,ring_=op(p),b=22)
@logo("More long rays")
def _(m,p): D(m,p,lambda m:mixs(m,p,b=22,nl=28,rl=38,wl=.44),ring_=op(p),b=22)
@logo("Twice as many, even thinner")
def _(m,p): D(m,p,lambda m:mixs(m,p,b=22,n=200,w=.26,nl=20,wl=.40),ring_=op(p),b=22)
@logo("The long rays twinkle")
def _(m,p): D(m,p,lambda m:mixs(m,p,b=24,tw=.24,nl=20),ring_=op(p),b=24)
@logo("Four long points in the thin rays")
def _(m,p): D(m,p,lambda m:(mixs(m,p,b=22,nl=10),points(m,p,((-90,36),(90,36),(0,15),(180,14)),1.35)),ring_=op(p),b=22)
@logo("Without the small ring")
def _(m,p): D(m,p,b=22)
@logo("The star glows on for longer")
def _(m,p): D(m,p,ring_=op(p),b=42)
@logo("Twelve strong bars, thin rays")
def _(m,p): D(m,p,ring_=op(p,n=8,h=(3.2,2.2),w=2.8),b=22,amt=.22,x1=23,**S12b)

# ==== cosmic dust drifts out of the ring into the beam
@logo("Cosmic dust into the beam")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:dust(m,p))
@logo("The whole ring gives off dust")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:dust(m,p,240,'ring'))
@logo("Very much, very fine dust")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:dust(m,p,460,size=.40))
@logo("The dust whirls through the beam")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:dust(m,p,250,swirl=1.4))
@logo("Dust with soft clouds of light")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:(clouds(m,p),dust(m,p,190)))
@logo("Dust with small stars in it")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:dust(m,p,190,sparks=9))
@logo("The dust flies on past the beam")
def _(m,p): D(m,p,over=lambda m:dust(m,p,240,beyond=.12,h1=15,life=1.05))
@logo("Dust, without the small ring")
def _(m,p): D(m,p,over=lambda m:dust(m,p,220))

# ==== thin rays through the beam as well
@logo("Thin rays through the beam")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:inray(m,p),b=24)
@logo("Rays through the beam, and dust")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:(inray(m,p),dust(m,p,180)))
@logo("Very many fine rays in the beam")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:(inray(m,p,n=30,w=.36,al=.14),dust(m,p,130,size=.45)))
@logo("The rays in the beam wave a little")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:(inray(m,p,wavy=1.1),dust(m,p,150)))
@logo("The rays twist in the beam")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:(inray(m,p,n=12,twist=.8),dust(m,p,160,swirl=.8)))
@logo("Rays and clouds of dust")
def _(m,p): D(m,p,ring_=op(p),over=lambda m:(clouds(m,p),inray(m,p,n=11),dust(m,p,220,'ring')))
@logo("Rays, dust, no small ring")
def _(m,p): D(m,p,over=lambda m:(inray(m,p),dust(m,p,190)))
@logo("The beam comes out of the star")
def _(m,p): D(m,p,over=lambda m:(inray(m,p),dust(m,p,190)),mid=True)

# ==== with a small ring in the ring
@logo("The small ring is always there, dust")
def _(m,p): D(m,p,ring_=ay(p),over=lambda m:dust(m,p))
@logo("The small ring turns, dust")
def _(m,p): D(m,p,ring_=ay(p,**turn(p)),over=lambda m:dust(m,p,220,swirl=.9))
@logo("The small ring falls to dust")
def _(m,p):
    def fall(m): x=head(p); q=1-sm(c01((x-7)/20)); (small_ring(m,p,1.20*sm(c01(lit(0,p,8,60)*1.25)),al=q,**SK) if x<28 else None)
    D(m,p,ring_=fall,over=lambda m:(dust(m,p,190,'small',late=6),dust(m,p,90,k0=200)))
@logo("Many small bars, dust")
def _(m,p): D(m,p,ring_=op(p,n=22,w=1.25,h=(3.0,1.8,2.4,1.6)),over=lambda m:dust(m,p,210))
@logo("Red and blue change places, dust")
def _(m,p): D(m,p,ring_=op(p,c=lambda m,a:updown(m,-a)),over=lambda m:dust(m,p,230,'ring'))
@logo("The small ring stays, rays and dust")
def _(m,p): D(m,p,ring_=ay(p),over=lambda m:(inray(m,p),dust(m,p,180)))
@logo("The small ring turns, rays, clouds")
def _(m,p): D(m,p,ring_=ay(p,**turn(p)),over=lambda m:(clouds(m,p),inray(m,p,n=11),dust(m,p,180)))
@logo("Everything in one")
def _(m,p): D(m,p,lambda m:(mixs(m,p,b=30,nl=18),points(m,p,((-90,35),(90,35),(0,14),(180,13)),1.2)),ring_=op(p),over=lambda m:(clouds(m,p),inray(m,p,wavy=.7),dust(m,p,240,'ring',sparks=14)))

if __name__=='__main__':
    logos6.L=L; logos6.FIRST=1437; logos6.HEADS=("1405 with the thin rays of 1407 and long ones like 1408","Cosmic dust drifts out of the ring into the beam","Thin rays through the beam as well","With a small ring in the ring"); logos6.T=5.2; logos6.NF=130; logos6.hd="The ones you like"
    logos6.SENT=tuple((k,n,(lambda f:lambda m,u,p:(go10(),f(small(m,-7,0,1.0),p)))(OLD9[n])) for k,n in ((1405,"1404, long beam, a star lights up"),(1407,"Very many, very thin rays"),(1408,"Few rays, very long"),(1418,"The small ring flies out in the beam")))
    O,what=sys.argv[1:3]; TT={'three':'Red, blue and purple','purple':'Only purple'}; go10(); at_=lambda x:(x-RUN[0])/(RUN[1]-RUN[0])
    if what=='still': logos6.L=[(n,(lambda f,q:lambda m,p:f(m,q))(f,at_(3 if i<8 else 60))) for i,(n,f) in enumerate(L)]; [logos6.still(k,t,f'{O}/Logo round 9 {t.replace(",","").lower()}.png',p=at_(4)) for k,t in TT.items()]
    elif what=='sheet':
        U=[at_(x) for x in (-30,3,20,40,62,90,125)]; R=(0,8,9,11,12,17,20,26,31); sf=cairo.ImageSurface(cairo.FORMAT_RGB24,7*300,len(R)*130); g=cairo.Context(sf)
        for r,i in enumerate(R):
            for j,u in enumerate(U): g.save(); L[i][1](small(M(g,j*300+150,r*130+65,1.9,PAL['three'],.74),-15,0,1),u); g.restore()
        sf.write_to_png(f'{O}/sheet.png')
    else: print(logos6.movie(sys.argv[3],TT[sys.argv[3]],((0,1),(2,3))[int(sys.argv[4])],sys.argv[5]))
