# Sound Stitch, round 7: after 1352. One light at a time: it runs in through the two beams, the ring grows, thin hairs of light go all through it, and it goes out as a beam. f(m,p)
import sys, math, random, logos6
from logos6 import *
L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
RUN=[-50,102]
logos6.heads=lambda p:[RUN[0]+p*(RUN[1]-RUN[0])]                 # only one light; the next one starts when it has left at the right
def go(far,end): RUN[0]=far-12; RUN[1]=end+34
lit=logos6.lit; heads=logos6.heads
def swell(p,amt): return 1+amt*lit(0,p,9,19)
def rg(m,p,amt=.40,r0=8.8,k=.58,w=3.6,h=None,skip=away(44),X=0,al=1,jump=.04,**kw):
    s=swell(p,amt); ring(m,p,r0=r0*s,k=k*s,w=w*(1+.45*(s-1)),h=(lambda i,a:h(i,a)*s) if h else None,skip=skip,jump=jump,X=X,al=al,**kw); return s
random.seed(11); RND=[(random.random(),random.random(),random.random()) for _ in range(80)]
def hairs(m,p,far,end,n=14,yl=24,yr=10,pin=4.5,mode='fan',w=.85,al=.34,wob=1.0,e=1.2,amt=.4,over=0,lite=.85):
    s0=swell(p,amt); g=m.g
    for i in range(n):
        s=(i+.5)/n*2-1; r=RND[i]; P=[]; N=56; f2=far*(1-.22*r[0]); e2=end*(1+over)*(1-.20*r[1]); Q=pin*s0
        for j in range(N+1):
            x=mix(f2,e2,j/N); t=(-x/-far if x<0 else x/end); u=abs(x)/(abs(far) if x<0 else end); W=wob*sin(TAU*(x/(31+14*r[2])+r[0]+p*(1 if i%2 else -1)))*min(1,abs(x)/16)
            if mode=='fan': y=s*mix(Q,yl if x<0 else yr,u**e)
            elif mode=='cross': y=(-1 if x>0 else 1)*s*mix(0,yl if x<0 else yr,u**.95)+s*1.2*(1-min(1,abs(x)/8))*0
            elif mode=='wind': y=s*yl*(1-.35*exp(-(x/20)**2))
            elif mode=='braid': y=mix(2.2,yl if x<0 else yr,u**1.1)*sin(PI*s+TAU*(x/46)+TAU*p)
            elif mode=='round': y=s*mix(yl*.55,yl,abs(s))*exp(-(x/30)**2)*1.15+s*mix(1.2,yl if x<0 else yr,u**1.6)*.8
            P.append((x,y+W))
        m.path(P); g.set_line_width(w*(.7+.6*r[2])*m.th*m.k*(1.0 if m.k>1 else 1.5)); g.set_line_cap(cairo.LINE_CAP_ROUND); g.set_line_join(cairo.LINE_JOIN_ROUND); z=cairo.LinearGradient(*m.pt(f2,0),*m.pt(e2,0)); a0=al*(.55+.7*r[1])
        for j in range(33):
            t=j/32; x=mix(f2,e2,t); l=lit(x,p,5,17); c=col(m,.5+.5*max(-1,min(1,s*1.5))) if x<0 else lerp(cc(m,'C'),col(m,.5+.5*s),.35); c=lerp(c,cc(m,'C'),sm(c01(1+x/14)) if x<0 else 0) if x<0 else c; z.add_color_stop_rgba(t,*lerp(c,WHITE,.70*l*min(1,lite*1.3)),min(1,sin(PI*min(1,max(0,t)))**.55*(a0+lite*l)))
        g.set_source(z); g.stroke()
def around(m,p,n=34,r0=3,r1=30,w=.8,al=.42,amt=.4,left=36):          # hairs of light that go out through the gaps of the ring
    s=swell(p,amt); l=lit(0,p,8,20)
    for i in range(n):
        a=TAU*(i+.5)/n-PI/2
        if away(left)(a) or abs((a+PI)%TAU-PI)<.24: continue
        r=RND[i]; R=mix(r0,r1*(.68+.42*r[0]),1)*(.80+.30*l); C=soft(m,a); z=cairo.RadialGradient(*m.pt(0,0),0,*m.pt(0,0),R*m.k); front=heads(p)[0]
        for j in range(13): t=j/12; d=R*t; q=exp(-((d-(front+2))/(4 if d>front+2 else 10))**2); z.add_color_stop_rgba(t,*lerp(C,WHITE,.6*q),min(1,(al*(1-t)**.7+.8*q*(1-t*.75))*(1 if t<1 else 0)))
        b=a+.05*sin(TAU*(p+r[1])); m.path([po(r0,a),po(mix(r0,R,.5),(a+b)/2),po(R,b)]); m.g.set_line_width(w*(.7+.6*r[2])*m.th*m.k*(1 if m.k>1 else 1.4)); m.g.set_line_cap(cairo.LINE_CAP_ROUND); m.g.set_source(z); m.g.stroke()
def inbeams(m,p,far,y0=27,y1=11,tip=-2.5,tw=1.3,base=.10): beams(m,p,tip=tip,tw=tw,y0=y0,y1=y1,base=base,far=far)
def out(m,p,x0,end,h1=11,h0=1.6,a=lambda t:.86*(1-t)**.95+.06): cone(m,p,x0,end,h0,h1,a=a)
noside=lambda deg:(lambda a:abs((a+PI)%TAU-PI)>deg*PI/180)
A=(-38,68); E=(-54,54)
S12b=dict(n=12,w=6.0,h=lambda i,a:(10.4,6.2,8.6)[i%3],skip=away(46)); 
def small_ring(m,p,s,al=1,n=12,r0=4.0,h=(3.3,2.1,2.8),w=2.0,rot=0,c=updown,inward=False,X=0):
    if s<.22: return
    for i in range(n):
        a=TAU*(i+.5)/n-PI/2+rot; l=lit(X,p,6,16); H=h[i%len(h)]*s; R=r0*s; q=(po(R,a,X),po(R+H,a,X)) if not inward else (po(R+H,a,X),po(R,a,X)); seg(m,q[0],q[1],w*min(1,.35+.65*s),lerp(c(m,a),WHITE,.28*l),al)

# ==== 1352, the ring grows, thin hairs of light all through it
@logo("1352, it grows, with thin rays")
def _(m,p): go(*A); hairs(m,p,*A); inbeams(m,p,A[0]); s=rg(m,p); out(m,p,18.5*s,A[1])
@logo("The thin rays cross in the middle")
def _(m,p): go(*A); inbeams(m,p,A[0]); hairs(m,p,*A,mode='cross',n=16,yl=26,yr=13,wob=.8); s=rg(m,p); out(m,p,18.5*s,A[1])
@logo("The rays blow through like wind")
def _(m,p): go(*A); inbeams(m,p,A[0]); hairs(m,p,A[0],A[1],mode='wind',n=15,yl=22,wob=1.9,al=.26,lite=.42); s=rg(m,p); out(m,p,18.5*s,A[1])
@logo("The rays twist round each other")
def _(m,p): go(*A); inbeams(m,p,A[0]); hairs(m,p,*A,mode='braid',n=12,yl=19,yr=11,wob=.3,al=.42); s=rg(m,p); out(m,p,18.5*s,A[1])
@logo("Thin rays all round the ring")
def _(m,p): go(*A); around(m,p); inbeams(m,p,A[0]); hairs(m,p,*A,n=8,yr=9); s=rg(m,p); out(m,p,18.5*s,A[1])
@logo("The rays bend round the ring")
def _(m,p): go(*A); hairs(m,p,*A,mode='round',n=16,yl=25,yr=12,wob=.5,al=.40); inbeams(m,p,A[0]); s=rg(m,p); out(m,p,18.5*s,A[1])
@logo("Very many, very thin rays")
def _(m,p): go(*A); inbeams(m,p,A[0],base=.06); hairs(m,p,*A,n=34,w=.55,al=.36,yl=27,yr=12,wob=1.4); s=rg(m,p,h=lambda i,a:(8.4,4.6,6.8,5.2)[i%4],n=36,w=2.0,c=soft,skip=away(42)); out(m,p,18.5*s,A[1])
@logo("The beam starts inside the ring")
def _(m,p): go(*A); hairs(m,p,*A,yr=9); inbeams(m,p,A[0]); s=rg(m,p,part=noside(13)); out(m,p,3,A[1],11,1.3)

# ==== the ring in the middle, all beams the same length
@logo("All beams the same length")
def _(m,p): go(*E); hairs(m,p,*E,yr=10); inbeams(m,p,E[0]); s=rg(m,p,part=noside(14)); out(m,p,2.8,E[1],12,1.3)
@logo("The beams touch the ring at both sides")
def _(m,p): go(*E); hairs(m,p,*E,yr=9); s=swell(p,.40); inbeams(m,p,E[0],tip=-18.8*s,tw=1.7); rg(m,p,skip=None); out(m,p,18.8*s,E[1],14,1.7)
@logo("The way out is as wide as the way in")
def _(m,p): go(*E); hairs(m,p,*E,yr=24,n=18); inbeams(m,p,E[0]); s=rg(m,p,part=noside(28)); out(m,p,2.8,E[1],27,1.3,a=lambda t:.72*(1-t)**.95+.05)
@logo("The angles of 1303, equal beams")
def _(m,p): q=small(m,0,0,.73); go(*E); hairs(q,p,*E,yl=34,yr=13); inbeams(q,p,E[0],37.5,15.5); s=rg(q,p,part=noside(16)); out(q,p,2.8,E[1],15,1.3)
@logo("Twelve strong bars in the middle")
def _(m,p): go(*E); hairs(m,p,*E,yr=9); inbeams(m,p,E[0]); s=rg(m,p,.32,part=noside(14),**S12b); out(m,p,2.8,E[1],12,1.3)
@logo("Two sounds in the middle")
def _(m,p): go(*E); hairs(m,p,*E,yr=9); inbeams(m,p,E[0]); s=rg(m,p,.38,part=noside(14),**TWO); out(m,p,2.8,E[1],12,1.3)
@logo("Thin rays all round, equal beams")
def _(m,p): go(*E); around(m,p,r1=31); inbeams(m,p,E[0]); hairs(m,p,*E,mode='cross',n=12,yl=26,yr=13,wob=.7); s=rg(m,p,part=noside(14)); out(m,p,2.8,E[1],12,1.3)
@logo("Long and slim")
def _(m,p): F=(-62,62); q=small(m,0,0,.875); go(*F); hairs(q,p,*F,yl=18,yr=7); inbeams(q,p,F[0],20,9); s=rg(q,p,part=noside(12)); out(q,p,2.8,F[1],9,1.2)
# ==== a small ring opens in the ring
@logo("A small ring opens in the ring")
def _(m,p): go(*A); hairs(m,p,*A,al=.26,lite=.42); inbeams(m,p,A[0]); s=rg(m,p); small_ring(m,p,1.24*sm(c01(lit(0,p,8,19)*1.25))); out(m,p,18.5*s,A[1])
@logo("The small ring is always there")
def _(m,p): go(*A); hairs(m,p,*A,al=.26,lite=.42); inbeams(m,p,A[0]); s=rg(m,p); small_ring(m,p,.86+.36*lit(0,p,8,19)); out(m,p,18.5*s,A[1])
@logo("The small ring turns in the light")
def _(m,p): go(*A); hairs(m,p,*A,al=.26,lite=.42); inbeams(m,p,A[0]); s=rg(m,p); t=sm(c01((heads(p)[0]+14)/46)); small_ring(m,p,.86+.36*lit(0,p,8,19),rot=PI*t,h=(3.3,2.0,2.8,2.0)); out(m,p,18.5*s,A[1])
@logo("The small ring grows into the big one")
def _(m,p):
    go(*A); hairs(m,p,*A,al=.26,lite=.42); inbeams(m,p,A[0]); h=heads(p)[0]; s=rg(m,p,.30)
    for d in (0,9,18): t=c01((h-d+4)/30); (small_ring(m,p,mix(.15,3.5,t),al=(1-t)**1.2*min(1,t*8)*.9,n=20,r0=3.6,h=(1.9,1.2,1.6,1.1,1.5),w=2.2) if 0<t<1 else None)
    out(m,p,18.5*s,A[1])
@logo("Red and blue change places inside")
def _(m,p): go(*A); hairs(m,p,*A,al=.26,lite=.42); inbeams(m,p,A[0]); s=rg(m,p); small_ring(m,p,1.24*sm(c01(.35+lit(0,p,8,19))),c=lambda m,a:updown(m,-a)); out(m,p,18.5*s,A[1])
@logo("Two small rings, one in the other")
def _(m,p): go(*A); hairs(m,p,*A,al=.26,lite=.42); inbeams(m,p,A[0]); s=rg(m,p,.55); l=lit(0,p,8,19); small_ring(m,p,.55+.85*l,n=16,r0=4.6,h=(2.4,1.5,2.0,1.4),w=1.9); small_ring(m,p,.55+.85*lit(3,p,8,19),n=8,r0=1.7,h=(1.4,1.0),w=1.6,c=lambda m,a:cc(m,'C')); out(m,p,18.5*s,A[1])
@logo("The small ring flies out in the beam")
def _(m,p):
    go(*A); hairs(m,p,*A,al=.26,lite=.42); inbeams(m,p,A[0]); s=rg(m,p); out(m,p,18.5*s,A[1]); x=heads(p)[0]-1; t=c01((x-0)/(A[1]-12)); 
    if x<=0: small_ring(m,p,.92+.35*lit(0,p,8,19))
    elif t<1: z=mix(1.25,1.9,t); small_ring(m,p,z,al=(1-t)**.8,X=x,c=lambda m,a:lerp(updown(m,a),cc(m,'C'),t)); small_ring(m,p,.92*sm(c01(t*3-.4)))
    else: small_ring(m,p,.92)
@logo("Strong bars, a strong small ring")
def _(m,p): go(*A); hairs(m,p,*A,al=.26,lite=.42); inbeams(m,p,A[0]); s=rg(m,p,.32,**S12b); small_ring(m,p,1.22*sm(c01(.15+lit(0,p,8,19)*1.1)),n=8,r0=3.6,h=(3.6,2.6),w=3.0); out(m,p,23*s,A[1])

# ==== a small ring in the ring, the ring in the middle, all beams the same length
@logo("Equal beams, a small ring opens")
def _(m,p): go(*E); hairs(m,p,*E,yr=9,al=.28,lite=.42); inbeams(m,p,E[0]); s=rg(m,p,part=noside(14)); out(m,p,2.8,E[1],12,1.3); small_ring(m,p,1.24*sm(c01(lit(0,p,8,19)*1.25)))
@logo("Equal beams, it is always there")
def _(m,p): go(*E); hairs(m,p,*E,yr=9,al=.28,lite=.42); inbeams(m,p,E[0]); s=rg(m,p,part=noside(14)); out(m,p,2.8,E[1],12,1.3); small_ring(m,p,.86+.36*lit(0,p,8,19))
@logo("Equal beams, the two rings turn")
def _(m,p):
    go(*E); hairs(m,p,*E,yr=9,al=.28,lite=.42); inbeams(m,p,E[0]); t=sm(c01((heads(p)[0]+14)/50)); s=swell(p,.40); out(m,p,2.8,E[1],12,1.3)
    for i in range(20):
        a=TAU*i/20-PI/2+TAU/20*4*t; q=min(1,max(0,(abs((a-PI+PI)%TAU-PI)*180/PI-38)/9),max(0,(abs((a+PI)%TAU-PI)*180/PI-10)/7)); l=lit(8*cos(a),p,5,15); (seg(m,po(8.8*s,a),po((8.8+(8.7 if i%10==0 else H5[i%5]*.58))*s,a),3.6,lerp(soft(m,a),WHITE,.42*l),q) if q>.02 else None)
    small_ring(m,p,.86+.36*lit(0,p,8,19),rot=-PI*t,c=soft,h=(3.3,2.0,2.8,2.0))
@logo("Equal beams, small grows into big")
def _(m,p):
    go(*E); hairs(m,p,*E,yr=9,al=.28,lite=.42); inbeams(m,p,E[0]); h=heads(p)[0]; s=rg(m,p,.30,part=noside(14)); out(m,p,2.8,E[1],12,1.3)
    for d in (0,9,18): t=c01((h-d+4)/30); (small_ring(m,p,mix(.15,3.5,t),al=(1-t)**1.2*min(1,t*8)*.9,n=20,r0=3.6,h=(1.9,1.2,1.6,1.1,1.5),w=2.2) if 0<t<1 else None)
@logo("Equal beams, the small one flies out")
def _(m,p):
    go(*E); hairs(m,p,*E,yr=9,al=.28,lite=.42); inbeams(m,p,E[0]); s=rg(m,p,part=noside(16)); out(m,p,2.8,E[1],14,1.3); x=heads(p)[0]-1; t=c01(x/(E[1]-12))
    if x<=0: small_ring(m,p,.92+.35*lit(0,p,8,19))
    elif t<1: small_ring(m,p,mix(1.25,2.2,t),al=(1-t)**.8,X=x,c=lambda m,a:lerp(updown(m,a),cc(m,'C'),t)); small_ring(m,p,.92*sm(c01(t*3-.4)))
    else: small_ring(m,p,.92)
@logo("The beams touch it, a small ring opens")
def _(m,p): go(*E); hairs(m,p,*E,yr=9,al=.28,lite=.42); s=swell(p,.40); inbeams(m,p,E[0],tip=-18.8*s,tw=1.7); rg(m,p,skip=None); out(m,p,18.8*s,E[1],14,1.7); small_ring(m,p,1.24*sm(c01(.35+lit(0,p,8,19))))
@logo("Two sounds, a small ring opens")
def _(m,p): go(*E); hairs(m,p,*E,yr=9,al=.28,lite=.42); inbeams(m,p,E[0]); s=rg(m,p,.38,part=noside(14),**TWO); out(m,p,2.8,E[1],12,1.3); small_ring(m,p,1.22*sm(c01(lit(0,p,8,19)*1.25)),n=12)
@logo("Rays all round, and two rings")
def _(m,p): go(*E); around(m,p,r1=31); hairs(m,p,*E,mode='cross',n=12,yl=26,yr=13,wob=.7); inbeams(m,p,E[0]); s=rg(m,p,part=noside(14)); out(m,p,2.8,E[1],12,1.3); small_ring(m,p,1.24*sm(c01(lit(0,p,8,19)*1.25)))

SENT7=((1352,"Empty, and out as a beam",dict(logos6.L)["Empty, and out as a beam"]),)
def fit():      # where the middle of each mark is, and a wrapper that puts it there
    out_=[]
    for i,(n,f) in enumerate(L): shift=(0 if (8<=i<16 or i>=24) else -15); out_.append((n,(lambda f,s:lambda m,p:f(small(m,s+15,0,1.0),p))(f,shift)))
    return out_
if __name__=='__main__':
    logos6.L=fit(); logos6.FIRST=1373; logos6.HEADS=("1352: the ring grows, thin rays of light go all through it","The ring in the middle, all beams the same length","A small ring in the ring","A small ring, and all beams the same length"); logos6.T=3.8; logos6.NF=int(3.8*25)
    old=SENT7[0][2]
    def o52(m,u,p): go(*A); old(small(m,-7,0,1.0),p)
    logos6.SENT=((1352,"Empty, and out as a beam",o52),); O,what=sys.argv[1:3]; TT={'three':'Red, blue and purple','purple':'Only purple'}
    logos6.hd="The one you sent"
    if what=='still':
        LL=logos6.L; logos6.L=[(n,(lambda f,q:lambda m,p:f(m,q))(f,.4416 if (8<=i<16 or i>=24) else .342)) for i,(n,f) in enumerate(LL)]; [logos6.still(k,t,f'{O}/Logo round 7 {t.replace(",","").lower()}.png',p=float(sys.argv[3]) if len(sys.argv)>3 else .47) for k,t in TT.items()]
    elif what=='sheet':
        for part in (0,1):
            U=(.18,.36,.42,.52,.75); sf=cairo.ImageSurface(cairo.FORMAT_RGB24,5*300,16*110); g=cairo.Context(sf)
            for i,(n,f) in enumerate(logos6.L[16*part:16*part+16]):
                for j,u in enumerate(U): g.save(); f(small(M(g,j*300+150,i*110+55,1.8,PAL['three'],.74),-15,0,1),u); g.restore()
            sf.write_to_png(f'{O}/sheet{part}.png')
    else: print(logos6.movie(sys.argv[3],TT[sys.argv[3]],((0,1),(2,3))[int(sys.argv[4])],sys.argv[5]))
