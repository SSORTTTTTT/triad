# Sound Stitch, round 5: his ring where the two beams meet (1290), and more of 1251, 1255 and 1263. f(m,u,p) as in logos4
import sys, math, logos2, logos3, logos4
from logos4 import *
OLD4=dict(logos4.L); L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
def beam(m,tip,s,r,p,far=-31,y0=27,y1=11,tw=1.6,k=1.0,vert=False,lo=.13,al=1.0,run_=True):   # a beam that gets brighter towards its point, with light running along it
    fx=mix(tip[0],far,k); a,b=tip[1]+s*(y0)*k,tip[1]+s*(y1)*k; P=[(fx,a),(fx,b),(tip[0],tip[1]-s*tw*0+(-tw if s<0 else tw)*0+tw),(tip[0],tip[1]-tw)] if s>0 else [(fx,a),(fx,b),(tip[0],tip[1]+tw),(tip[0],tip[1]-tw)]
    f=(lambda q:(q[1],q[0])) if vert else (lambda q:q); m.path([f(q) for q in P],True); z=cairo.LinearGradient(*m.pt(*f((fx,0))),*m.pt(*f((tip[0],0)))); c=m.p[r]; w=(2*p)%1*1.3-.15
    for i in range(17): t=i/16; z.add_color_stop_rgba(t,*lerp(c,(1,1,1),.35*exp(-((t-w)/.10)**2) if run_ else 0),al*min(1,lo+(.98-lo)*t**1.08+(.40*exp(-((t-w)/.11)**2) if run_ else 0)))
    m.g.set_source(z); m.g.fill()
def updown(m,a): return cc(m,'A') if sin(a)<-.09 else cc(m,'B') if sin(a)>.09 else cc(m,'C')
def leftright(m,a): return cc(m,'A') if cos(a)<-.09 else cc(m,'B') if cos(a)>.09 else cc(m,'C')
def soft(m,a): return col(m,.5+.5*sin(a))
def Hn(i,n): return H5[i%5]
def rb(m,X,r0,k,g,p,n=20,w=3.6,c=updown,h=None,skip=lambda a:False,rot=0,Y=0,rip=.13,swirl=0):   # the ring of bars; it opens out of a point with g
    if g<=.01: return
    for i in range(n):
        a=TAU*i/n-PI/2+rot
        if skip(a): continue
        H=(h(i,a) if h else (15 if i in (0,n//2) else H5[i%5])*k)*(1+rip*sin(TAU*2*p-3*a)); R=r0*g; q=sm(c01(g*1.35-.35)); C=c(m,a)
        if swirl: P=[po(R+H*q*t,a+swirl*t,X,Y) for t in [j/8 for j in range(9)]]; stroke(m,P,w,C)
        else: seg(m,po(R,a,X,Y),po(R+H*q,a,X,Y),w,C)
def two(m,X,u,p,tip1,line=(24,31),**kw):    # his two beams; the point where they meet moves back to the edge of the ring when it opens
    g=sm(u); tx=mix(X,tip1,g); beam(m,(tx,0),-1,'A',p,**kw); beam(m,(tx,0),1,'B',p,**kw)
    if line: x0=mix(X,line[0],g); m.line([(x0,0),(line[1],0)],5.2,'C')
def dot(m,X,u,r=6.4,Y=0): g=sm(c01(u/.55)); (m.dot(X,Y,r*(1-g)) if g<.98 else None)
away=lambda deg:(lambda a:abs((a-PI+PI)%TAU-PI)<deg*PI/180)      # no bars where the beams come in

# ==== the two beams meet in the ring
@logo("The ring where the dot was")
def _(m,u,p): X=8; two(m,X,u,p,-9.2,(25.6,31),tw=1.7); rb(m,X,7.6,.62,sm(u),p); dot(m,X,u)
@logo("The beams go in to the middle")
def _(m,u,p): X=6; two(m,X,u,p,X-4.5,(24,31),tw=1.3); rb(m,X,8.4,.62,sm(u),p,skip=away(44)); dot(m,X,u)
@logo("The point stays inside the ring")
def _(m,u,p): X=7; two(m,X,u,p,X,(24.5,31),tw=1.5); rb(m,X,8.8,.58,sm(u),p,skip=away(44)); m.dot(X,0,mix(6.4,4.4,sm(u)))
@logo("A big ring, short beams")
def _(m,u,p): X=mix(2,9,sm(u)); g=sm(u); tx=mix(X,-12,g); beam(m,(tx,0),-1,'A',p,y0=mix(27,21,g),y1=mix(11,8,g)); beam(m,(tx,0),1,'B',p,y0=mix(27,21,g),y1=mix(11,8,g)); m.line([(X,0),(mix(29,X,sm(c01(u/.5))),0)],5.6,'C') if u<.49 else None; rb(m,X,10,.75,g,p,w=4); dot(m,X,u)
@logo("Two sounds share the ring there")
def _(m,u,p): X=8; n=32; two(m,X,u,p,-8.6,(25.2,31),tw=1.6); rb(m,X,7.8,1,sm(u),p,n=n,w=2.9,rot=PI/n,c=lambda m,a:cc(m,'A' if round((a+PI/2)/TAU*n-.5)%2 else 'B'),h=lambda i,a:1.4+7.6*((.5-.5*sin(a)) if i%2 else (.5+.5*sin(a)))**1.2); dot(m,X,u)
@logo("The 808 plays out of the ring")
def _(m,u,p): X=-1; g=sm(u); two(m,X,u,p,-15.6,None,tw=1.6); rb(m,X,6.8,.56,g,p); x0=mix(X,15.2,g); f=lambda x:-mix(0,11.5,g)*exp(-(x-x0)/22)*sin(TAU*((x-x0)/11.5-2*p))*sm(c01((x-x0)/4)); m.fn(f,x0,31,4.8,'C'); dot(m,X,u)
@logo("The rays are the bars")
def _(m,u,p):
    X=6; g=sm(u); n=9
    for s,r in ((-1,'A'),(1,'B')):
        for i in range(n):
            y=s*(8+2.65*i); a=math.atan2(y,-31-X); e=po(mix(0,8.4,g),a,X); w=(2*p*1+i*.09)%1*1.3-.15; A=(-31,y); K=12
            for j in range(K): t=(j+.5)/K; q0,q1=lp(A,e,j/K),lp(A,e,(j+1)/K); stroke(m,[q0,q1],2.5,lerp(cc(m,r),(1,1,1),.35*exp(-((t-w)/.12)**2)),min(1,.16+.84*t+.35*exp(-((t-w)/.12)**2)),'round' if j==K-1 else 'butt')
    rb(m,X,8.4,.62,g,p,n=22,w=3.0,skip=away(40)); m.line([(mix(X,24.6,g),0),(31,0)],4.6,'C'); dot(m,X,u)
@logo("The beams from left and right")
def _(m,u,p):
    g=sm(u); t=mix(0,17.5,g)
    for s,r in ((-1,'A'),(1,'B')):
        P=[(s*31,-14),(s*31,14),(s*t,1.6),(s*t,-1.6)]; m.path(P,True); z=cairo.LinearGradient(*m.pt(s*31,0),*m.pt(s*t,0)); w=(2*p)%1*1.3-.15
        for i in range(17): q=i/16; z.add_color_stop_rgba(q,*lerp(cc(m,r),(1,1,1),.35*exp(-((q-w)/.1)**2)),min(1,.1+.82*q**1.25+.4*exp(-((q-w)/.11)**2)))
        m.g.set_source(z); m.g.fill()
    rb(m,0,7.6,.62,g,p,c=leftright); dot(m,0,u)
@logo("From above and from below")
def _(m,u,p):
    g=sm(u); t=mix(0,17.6,g)
    for s,r in ((-1,'A'),(1,'B')):
        P=[(-14,s*31),(14,s*31),(1.6,s*t),(-1.6,s*t)]; m.path(P,True); z=cairo.LinearGradient(*m.pt(0,s*31),*m.pt(0,s*t)); w=(2*p)%1*1.3-.15
        for i in range(17): q=i/16; z.add_color_stop_rgba(q,*lerp(cc(m,r),(1,1,1),.35*exp(-((q-w)/.1)**2)),min(1,.1+.82*q**1.25+.4*exp(-((q-w)/.11)**2)))
        m.g.set_source(z); m.g.fill()
    rb(m,0,7.6,.62,g,p,rot=PI/2); dot(m,0,u)
@logo("The beams melt into a solid ring")
def _(m,u,p):
    X=8; g=sm(u); w=3.8*m.th; tx=mix(X,X-9.0,g); B=[Polygon([(-29,s*25),(-29,s*12),(tx,-s*1.6),(tx,s*1.8)]).buffer(.8,8) for s in (-1,1)]; G=[LineString([(X+9*g,0),(30,0)]).buffer(2.0,12)]
    if g>.02: G+= [Point(X,0).buffer(9.4*g+.01,48).difference(Point(X,0).buffer(6.2*g,48))]+[pill(po(8*g,TAU*i/20-PI/2,X),po((8+(6.2 if i==5 else 5.4*H5[i%5]/9))*g,TAU*i/20-PI/2,X),w) for i in range(20) if abs(((TAU*i/20-PI/2)-PI+PI)%TAU-PI)>.85]
    if u<.55: G.append(Point(X,0).buffer(6.4*(1-sm(c01(u/.55)))+.01,32))
    q=melt(G+B,1.6); trace(m,q); z=cairo.LinearGradient(*m.pt(0,-13),*m.pt(0,13))
    for i in range(9): z.add_color_stop_rgba(i/8,*col(m,i/8),1)
    m.g.set_source(z); m.g.fill(); m.g.set_fill_rule(cairo.FILL_RULE_WINDING)
@logo("In as two, out as one wide beam")
def _(m,u,p):
    X=0; g=sm(u); two(m,X,u,p,-17,None,tw=1.6,y0=25,y1=10); t=mix(0,17,g); P=[(31,-9.5),(31,9.5),(t,1.7),(t,-1.7)]; m.path(P,True); z=cairo.LinearGradient(*m.pt(31,0),*m.pt(t,0)); w=1.15-((2*p+.5)%1)*1.3
    for i in range(17): q=i/16; z.add_color_stop_rgba(q,*lerp(cc(m,'C'),(1,1,1),.35*exp(-((q-w)/.1)**2)),min(1,.12+.8*q**1.2+.4*exp(-((q-w)/.11)**2)))
    m.g.set_source(z); m.g.fill(); rb(m,X,7.4,.62,g,p); dot(m,X,u)
@logo("The beams are waveforms")
def _(m,u,p):
    X=9; g=sm(u); e=mix(X-5,X-18.6,g); n=8
    for s,r,W in ((-1,'A',WA),(1,'B',WB)):
        for i in range(n): t=i/(n-.2); x=mix(-30,e,t); y=s*19*(X-x)/(X+30); h=max(.6,(1-t)*W[(i*1+1)%10]*.46+.5)*br(p,i*.15+(s>0)*.4,.22); seg(m,(x,y-h),(x,y+h),3.1,cc(m,r),mix(.45,1,t))
    rb(m,X,7.6,.62,g,p); m.line([(mix(X,26.4,g),0),(31,0)],5,'C'); dot(m,X,u)
@logo("Kick and 808 run in as waves")
def _(m,u,p):
    X=9; g=sm(u); e=mix(X,X-16.8,g)
    for s,r,k in ((-1,'A',4.2),(1,'B',1.9)): N=90; run_=[(mix(-30,e,i/N),s*19*(X-mix(-30,e,i/N))/(X+30)+8.2*(1-i/N)**1.0*sin(TAU*(k*i/N-2*p))) for i in range(N+1)]; stroke(m,run_,4.4,cc(m,r))
    rb(m,X,7.6,.62,g,p); m.line([(mix(X,26.4,g),0),(31,0)],5,'C'); dot(m,X,u)
@logo("Two streams of dots run in")
def _(m,u,p):
    X=8; g=sm(u); e=mix(X,X-17.2,g); n=9
    for s,r in ((-1,'A'),(1,'B')):
        for j,sp in enumerate((-1,0,1)):
            for i in range(n):
                t=((i+(j%2)*.5)/n+2*p/n*2)%1; x=mix(-31,e,t); y=s*(19*(X-x)/(X+31))+sp*6.6*(1-t); c=cc(m,r); X1,Y1=m.pt(x,y); m.g.new_path(); m.g.arc(X1,Y1,mix(1.9,1.0,t)*m.k,0,TAU); m.g.set_source_rgba(*c,min(1,t*6)*mix(.45,1,t)); m.g.fill()
    rb(m,X,7.6,.62,g,p); m.line([(mix(X,25.4,g),0),(31,0)],5,'C'); dot(m,X,u)
@logo("The light blows the bars out")
def _(m,u,p): X=2; two(m,X,u,p,X-10.4,None,tw=1.5); rb(m,X,7.4,1,sm(u),p,n=22,w=3.4,h=lambda i,a:2.6+19*max(0,.5+.5*cos(a))**1.7*(1 if i%2 else .72)); dot(m,X,u)
@logo("The ring turns in the light")
def _(m,u,p): X=8; two(m,X,u,p,-8.8,(25.4,31),tw=1.6); rb(m,X,6.4,1,sm(u),p,n=15,w=3.5,rot=TAU*p*2/15*3,swirl=.85,h=lambda i,a:10.0,rip=0,c=soft); dot(m,X,u)
@logo("The beams meet inside a big ring")
def _(m,u,p):
    g=sm(u); k=mix(1,.56,g); q=small(m,mix(0,-.4,g),0,k); beam(q,(2,0),-1,'A',p); beam(q,(2,0),1,'B',p); q.line([(2,0),(29,0)],6,'C'); q.dot(2,0,6.6)
    if g>.01:
        for i in range(24): a=TAU*i/24-PI/2; r0=mix(33,19.6,g); H=(9.8 if i%6==0 else (4,7.4,5.4,8.2,3.6)[i%5])*(1+.15*sin(TAU*2*p-3*a)); seg(m,po(r0,a),po(r0+H*g,a),3.6,updown(m,a),g)
@logo("The beams burst into half a ring")
def _(m,u,p):
    X=0; g=sm(u); beam(m,(X,0),-1,'A',p); beam(m,(X,0),1,'B',p); 
    if g<1: m.line([(X,0),(mix(28,X+8,g),0)],6,'C',1-g)
    for i in range(13):
        a=-PI*.47+PI*.94*i/12; H=(8,14,10,17,12,16,20,16,12,17,10,14,8)[i]*(1+.13*sin(TAU*2*p-abs(i-6)*.6)); (seg(m,po(9.6*g,a,X),po(9.6*g+H*sm(c01(g*1.3-.3)),a,X),3.9,updown(m,a) if i!=6 else cc(m,'C')) if g>.02 else None)
    m.dot(X,0,mix(6.6,5.2,g))
@logo("Only the ring sends on the light")
def _(m,u,p): X=6; two(m,X,u,p,-13.4,None,tw=1.6); rb(m,X,9,.72,sm(u),p,w=4,c=leftright); (m.line([(X,0),(mix(29,X,sm(c01(u/.5))),0)],5.6,'C') if u<.49 else None); dot(m,X,u)
@logo("Thin beams, a fine ring")
def _(m,u,p): X=8; g=sm(u); tx=mix(X,-10,g); beam(m,(tx,0),-1,'A',p,y0=23,y1=16,tw=1.2,lo=.2); beam(m,(tx,0),1,'B',p,y0=23,y1=16,tw=1.2,lo=.2); rb(m,X,8.2,.66,g,p,n=30,w=2.3,c=soft); m.line([(mix(X,26.4,g),0),(31,0)],3.6,'C'); dot(m,X,u,5)

# ==== more of 1251, 1255 and 1263
def rolled(m,u,p,n,row,r0,lo,hi,c,w,yc=0,top=0,X=0):       # lo, hi: length below and above the row; at the end inwards and outwards
    for j in range(n):
        P,d=roll(j+(.5 if n%2==0 and n>24 else 0),n,u,row,r0,top); P=(P[0]+X*u,P[1]); a0,a1=lo(j); b0,b1=hi(j); seg(m,at(P,d,-mix(a0,a1,u)),at(P,d,mix(b0,b1,u)),mix(w[0],w[1],u) if isinstance(w,tuple) else w,cc(m,c(j)))
def W2(j,n): t=(j%(n/2))/(n/2)*9.99; W=WA if j<n/2 else WB; i=int(t); return mix(W[i],W[min(9,i+1)],t-i)
half=lambda n:(lambda j:'A' if j<n/2 else 'B')
c20=lambda j:'C' if j in (0,10) else 'A' if j<10 else 'B'
@logo("The ring keeps the waveforms")
def _(m,u,p): h=lambda j:W2(j,20)*br(p,j*.13) if j not in (0,10) else 3; rolled(m,u,p,20,62,11.5,lambda j:(h(j)*.95,0),lambda j:(h(j)*.95,2.5+h(j)*.66),c20,4)
@logo("The waveforms lie on the ring")
def _(m,u,p): h=lambda j:W2(j,24)*br(p,j*.11); rolled(m,u,p,24,62,18.5,lambda j:(h(j)*.95,h(j)*.40),lambda j:(h(j)*.95,h(j)*.46),half(24),(3.6,3.9))
@logo("Few bars, strong and simple")
def _(m,u,p): V=(6,13,20,15,22,10,6,14,21,16,19,9); h=lambda j:V[j]*br(p,j*.2); rolled(m,u,p,12,60,12,lambda j:(h(j),0),lambda j:(h(j),(16,10,15,11,16,12)[j%6]),half(12),(5.6,6.4))
@logo("Many bars, fine as hair")
def _(m,u,p): h=lambda j:(5+15*abs(sin(PI*((j%30)+.5)/30))*(.55+.45*abs(sin(j*2.3))))*br(p,j*.05); rolled(m,u,p,60,61,13.5,lambda j:(h(j)*1.05,0),lambda j:(h(j)*1.05,1.5+h(j)*.72),half(60),(1.5,1.9))
@logo("Red goes in, blue goes out")
def _(m,u,p): n=40; h=lambda j:(WA if j%2 else WB)[int(j/n*10)]*br(p,j*.06+(j%2)*.5); rolled(m,u,p,n,61,18,lambda j:(h(j)*1.15,1.5+h(j)*.52) if j%2 else (-1,-1.6),lambda j:(-1,-1.6) if j%2 else (h(j)*1.1,1.5+h(j)*.52),lambda j:'A' if j%2 else 'B',(2.4,3.2))
@logo("Both lie on the ring")
def _(m,u,p): n=36; h=lambda j:(WA if j%2 else WB)[int(j/n*10)]*(1 if j%2 else .62)*br(p,j*.06+(j%2)*.5); rolled(m,u,p,n,61,18.5,lambda j:(h(j),h(j)*.42),lambda j:(h(j),h(j)*.46),lambda j:'A' if j%2 else 'B',(2.4,3.1))
@logo("Fewer bars share the ring")
def _(m,u,p):
    n=20
    for j in range(n): i=(10+j)%n; o=i%2; a=TAU*(i+.5)/n-PI/2; q=.5-.5*cos(a) if o else .5+.5*cos(a); P,d=roll(j+.5,n,u,60,12); h=(WA if o else WB)[int(j/n*10)]*(1 if o else .75)*br(p,j*.1+o*.5); seg(m,at(P,d,-h*(1-u)),at(P,d,mix(h,2+15.6*q**1.1,u)),mix(4,5.2,u),cc(m,'A' if o else 'B'))
@logo("Three colors share the ring")
def _(m,u,p):
    n=36; 
    for j in range(n): i=(18+j)%n; k=i%3; a=TAU*(i+.5)/n-PI/2; q=(.5-.5*cos(a),.5+.5*cos(a),.5-.5*abs(cos(a)))[k]; P,d=roll(j+.5,n,u,61,12.5); h=(WA,WB,WA)[k][(int(j/n*10)+3*(k==2))%10]*(1,.8,.55)[k]*br(p,j*.06+k*.33); seg(m,at(P,d,-h*(1-u)),at(P,d,mix(h,1.4+15*q**1.15,u)),mix(2.4,3.5,u),cc(m,'ABC'[k]))
KV=(2,22,-23,21,-20,17,-16,12,-9,5,2,9,17,21,19,11,-3,-13,-15,-9)
@logo("Kick and 808, in and out")
def _(m,u,p):
    for j in range(20): i=(10+j)%20; P,d=roll(j,20,u,61,17.5); v=KV[j]*br(p,j*.05,.14); seg(m,P,at(P,d,mix(v,v*.52+(1.2 if v>0 else -1.2),u)),4,cc(m,C20(i)))
    N=80; stroke(m,[roll(20*t/N,20,u,61,17.5)[0] for t in range(N+1)],2.4,cc(m,'C'),.9)
@logo("The point sits in the ring")
def _(m,u,p):
    for j in range(20): i=(10+j)%20; P,d=roll(j,20,u,62,13); w0=((0,)+WA[:9]+(0,)+WB[:9])[j]*.95*br(p,j*.13) if j not in (0,10) else 3; seg(m,at(P,d,-w0*(1-u)),at(P,d,mix(w0,H20(i)*(1+.12*sin(TAU*2*p-j*.6)),u)),4,cc(m,C20(i)))
    q=sm(c01((u-.55)/.45)); (m.dot(0,0,(5.6+.7*sin(TAU*2*p))*q) if q>.01 else None)
@logo("A bold kick and a bold 808")
def _(m,u,p):
    V=(20,-21,17,-14,9,3,12,20,15,-4,-14,-10)
    for j in range(12): P,d=roll(j+.5,12,u,60,12); v=V[j]*br(p,j*.08,.12); seg(m,P,at(P,d,mix(v,5+abs(V[j])*.58,u)),mix(5.4,6.2,u),cc(m,'A' if j<5 else 'C' if j==5 else 'B'))
@logo("Rolled up, then it plays on")
def _(m,u,p):
    X=-11*sm(u); v=sm(c01(u/.8)); q=sm(c01((u-.6)/.4))
    for j in range(20): i=(10+j)%20; P,d=roll(j,20,v,61,8.2); P=(P[0]+X,P[1]); w0=((0,)+WA[:9]+(0,)+WB[:9])[j]*.95*br(p,j*.13) if j not in (0,10) else 3; seg(m,at(P,d,-w0*(1-v)),at(P,d,mix(w0,H20(i)*.66,v)),mix(4,3.6,v),cc(m,C20(i)))
    if q>.01: x0=X+19.4; x1=mix(x0,31,q); m.fn(lambda x:-9*q*exp(-(x-x0)/20)*sin(TAU*((x-x0)/10.5-2*p))*sm(c01((x-x0)/4)),x0,x1,4.4,'C')
@logo("Each rolls up, then they join")
def _(m,u,p):
    a=sm(c01(u/.55)); b=sm(c01((u-.5)/.5)); n=18
    for s,r,W in ((-1,'A',WA),(1,'B',WB)):
        for j in range(n): i=(9+j)%n; ang=TAU*(i+(.25 if s<0 else -.25))/n-PI/2; P,d=roll(j+(.25*s*-1),n,a,28,5.6+6.9*b); q=.5-.5*cos(ang) if s<0 else .5+.5*cos(ang); h=W[int(j/n*10)]*.8*br(p,j*.1+(s>0)*.5); P=(P[0]+s*15.6*(1-b),P[1]); seg(m,at(P,d,-h*(1-a)),at(P,d,mix(mix(h,7,a),1.4+15.4*q**1.25,b)),mix(2.4,3.5,u),cc(m,r))
@logo("The bars run along the beams")
def _(m,u,p):
    X=9; g=sm(u); n=9; R=14.0
    for s,r in ((-1,'A'),(1,'B')):
        for i in range(n):
            t=((i+(2*p*1.0)%1)/n); x=mix(-32,X-15.5,t); y=s*mix(17,2.5,sm(t)**.9); a=s*-1*0; h=mix(9.5,2.2,t)*(1+.35*sin(i*2.4+TAU*0)); al=min(1,t*5)*min(1,(1-t)*6); nx=.38*s*t; seg(m,(x-h*nx*.6,y-h*.55),(x+h*nx*.6,y+h*.55),3.3,cc(m,r),al)
    rb(m,X,7.6,.62,g,p); m.line([(mix(X,26.4,g),0),(31,0)],5,'C'); dot(m,X,u)
@logo("The waveforms fly down the beams")
def _(m,u,p):
    X=7
    for k in range(18):
        s=-1 if k<9 else 1; j=k%9; W=WA if s<0 else WB; x=-30+4.1*j; y=s*mix(17,9,j/8); h=W[j]*.44*mix(1.1,.7,j/8)*br(p,j*.13); i=(19-j if s<0 else 11-0-9+j-0) if 0 else (j+11 if s<0 else 9-j); a=TAU*i/20-PI/2; a=(-PI+PI*(j+.6)/9.2) if s<0 else (PI-PI*(j+.6)/9.2); barmorph(m,((x,y-s*h*-1*-1),(x,y+s*h)),(po(8.6,a,X),po(8.6+H5[j%5]*.85,a,X)),st(u,8-j,9,.7),mix(3.4,3.9,u),cc(m,'A' if s<0 else 'B'))
    q=sm(c01((u-.55)/.45))
    if q>.01: beam(m,(X-19,0),-1,'A',p,y0=22,y1=9,al=q); beam(m,(X-19,0),1,'B',p,y0=22,y1=9,al=q); m.line([(X+18.6,0),(X+18.6+5.4*q,0)],5,'C',q)
@logo("Half rolled up, a fan of light")
def _(m,u,p):
    v=.5*sm(u)
    for j in range(21): P,d=roll(j,20,v,mix(61,40,u),13,mix(0,-3,u)); w0=(W2(min(19,j),20))*.95*br(p,j*.13); lo=mix(w0,-1.5,u); hi=mix(w0,(15,9,13,7,11)[j%5]*.92,u); seg(m,at((P[0],P[1]+4*u),d,-lo),at((P[0],P[1]+4*u),d,hi),4,cc(m,'A' if j<10 else 'C' if j==10 else 'B'))
    m.dot(0,mix(-60,14.5,u),5.4*sm(c01(u*2-1))) if u>.5 else None
@logo("The ring opens and sends one line")
def _(m,u,p):
    X=-10*sm(u); 
    for j in range(20): i=(10+j)%20; P,d=roll(j,20,sm(c01(u/.85)),61,9); v=KV[j]*br(p,j*.05,.12); U=sm(c01(u/.85)); seg(m,(P[0]+X,P[1]),at((P[0]+X,P[1]),d,mix(v,2+abs(KV[j])*.46,U)),mix(4,3.7,U),cc(m,C20(i)))
    q=sm(c01((u-.6)/.4)); (m.line([(X+19.5,0),(mix(X+19.5,30,q),0)],5.4,'C'),) if q>.01 else None
@logo("1290 with the two sounds")
def _(m,u,p):
    q=sm(c01(u/.45)); g=sm(c01((u-.38)/.62)); s=1-q; x=mix(2,0,u); n=36
    if s>.02: beam(m,(x+1,0),-1,'A',p,far=x-33,k=s); beam(m,(x+1,0),1,'B',p,far=x-33,k=s); m.line([(x,0),(x+27*s,0)],6,'C')
    if g>.01: [m.line([po(12.5*g,a),po(12.5*g+(.9+15.6*z**1.25)*sm(c01(g*1.3-.3)),a)],3.5,'A' if i%2 else 'B') for i in range(n) for a in [TAU*(i+.5)/n-PI/2] for z in [.5-.5*cos(a) if i%2 else .5+.5*cos(a)]]
    m.dot(x,0,6.6*(1-sm(c01((u-.5)/.4)))) if u<.9 else None
@logo("The ring gets the beams for a tail")
def _(m,u,p):
    X=12*sm(u); v=sm(c01(u/.8)); b=sm(c01((u-.55)/.45))
    if b>.01: beam(m,(X-19.4,0),-1,'A',p,y0=24,y1=9.5,k=b); beam(m,(X-19.4,0),1,'B',p,y0=24,y1=9.5,k=b)
    for j in range(20): i=(10+j)%20; P,d=roll(j,20,v,61,9.4); P=(P[0]+X,P[1]); w0=((0,)+WA[:9]+(0,)+WB[:9])[j]*.95*br(p,j*.13) if j not in (0,10) else 3; seg(m,at(P,d,-w0*(1-v)),at(P,d,mix(w0,H20(i)*.68,v)),mix(4,3.7,v),cc(m,C20(i)))
@logo("Two sounds roll up in the beams")
def _(m,u,p):
    X=12*sm(u); v=sm(c01(u/.8)); b=sm(c01((u-.55)/.45)); n=32
    if b>.01: beam(m,(X-19.4,0),-1,'A',p,y0=24,y1=9.5,k=b); beam(m,(X-19.4,0),1,'B',p,y0=24,y1=9.5,k=b)
    for j in range(n): i=(16+j)%n; o=i%2; a=TAU*(i+.5)/n-PI/2; q=.5-.5*cos(a) if o else .5+.5*cos(a); P,d=roll(j+.5,n,v,61,9.2); P=(P[0]+X,P[1]); h=(WA if o else WB)[int(j/n*10)]*(1 if o else .8)*br(p,j*.06+o*.5); seg(m,at(P,d,-h*(1-v)),at(P,d,mix(h,1+9.4*q**1.2,v)),mix(2.4,3.0,v),cc(m,'A' if o else 'B'))

LIKED5=tuple((n,k,OLD4[n]) for n,k in (("Your two beams open into the ring",1290),("The waveforms roll up into the ring",1251),("Two sounds in one row roll up",1255),("Kick and 808 roll up into the ring",1263)))
if __name__=='__main__':
    logos4.L=L; logos4.FIRST=1301; logos4.PER=20; logos4.LOVED=LIKED5; logos4.HEADS=("The two beams meet in the ring","More of 1251, 1255 and 1263"); logos4.TOP="The ones you like"; O=sys.argv[1]; what=sys.argv[2]
    print(len(L))
    if what=='still': logos4.stages('three','Red, blue and purple',f'{O}/Logo round 5 red blue and purple.png'); logos4.stages('purple','Only purple',f'{O}/Logo round 5 only purple.png')
    elif what=='sheet':
        for part in (0,1):
            U=(0,.3,.55,.8,1); sf=cairo.ImageSurface(cairo.FORMAT_RGB24,4*600,5*130); g=cairo.Context(sf)
            for i,(n,f) in enumerate(L[20*part:20*part+20]):
                for j,u in enumerate(U): g.save(); f(M(g,(i%4)*600+j*118+62,(i//4)*130+65,1.75,PAL[sys.argv[3] if len(sys.argv)>3 else 'three'],.74),u,.1+.15*j); g.restore()
            sf.write_to_png(f'{O}/sheet{part}.png')
    else: print(logos4.movie(sys.argv[3],{'three':'Red, blue and purple','purple':'Only purple'}[sys.argv[3]],int(sys.argv[4]),sys.argv[5]))
