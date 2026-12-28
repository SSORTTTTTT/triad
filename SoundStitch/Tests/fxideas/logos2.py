# Sound Stitch, second round: the five he liked on top, 25 out of those shapes, 25 where two things become one. Colors: red blue purple, and only purple
import sys, math, logos
from logos import *
OLD=dict(logos.L); L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
cos,sin,exp=math.cos,math.sin,math.exp
def po(r,a,x=0,y=0): return (x+r*cos(a), y+r*sin(a))
def lerp(a,b,t): return tuple(mix(p,q,t) for p,q in zip(a,b))
def col(m,t): t=min(1,max(0,t)); A,B,C=m.p['A'],m.p['B'],m.p['C']; return lerp(A,C,t*2) if t<.5 else lerp(C,B,t*2-1)   # 0 the first, .5 joined, 1 the second
def side(m,x,e=.16): return col(m,.5+.5*max(-1,min(1,x/e)))
def stroke(m,pts,w,c,a=1.0,cap='round'): m.path(pts); g=m.g; g.set_line_width(w*m.th*m.k); g.set_line_cap(getattr(cairo,'LINE_CAP_'+cap.upper())); g.set_line_join(cairo.LINE_JOIN_ROUND); g.set_source_rgba(*c,a); g.stroke()
def run(m,pts,w,t0=0,t1=1):     # a line whose color goes from one to the other; w can be a function of 0..1 (gets thinner)
    W=w if callable(w) else (lambda t:w); n=len(pts)-1
    for i in range(n): stroke(m,pts[i:min(n,i+2)+1] if i<n-1 else pts[i:],W(i/n),col(m,mix(t0,t1,i/n)),1,'round' if callable(w) or i in (0,n-1) else 'butt')
def across(m,x0,x1,a=1.0):      # a color that goes from left to right
    X0,_=m.pt(x0,0); X1,_=m.pt(x1,0); z=cairo.LinearGradient(X0,0,X1,0)
    for i in range(9): z.add_color_stop_rgba(i/8,*col(m,i/8),a)
    m.g.set_source(z)
def aline(m,pts,w,x0,x1,a=1.0,cap='round'): m.path(pts); g=m.g; g.set_line_width(w*m.th*m.k); g.set_line_cap(getattr(cairo,'LINE_CAP_'+cap.upper())); g.set_line_join(cairo.LINE_JOIN_ROUND); across(m,x0,x1,a); g.stroke()
def afill(m,pts,x0,x1,a): m.path(pts,True); across(m,x0,x1,a); m.g.fill()
def curve(f,x0,x1,n=80): return [(mix(x0,x1,i/n),f(mix(x0,x1,i/n))) for i in range(n+1)]
def glass(m,pts,r,w=4.4,a=.34,solid=False):
    if solid: m.fill(pts,'K')
    m.fill(pts,r,a); m.line(pts+pts[:2],w,r)
def drop(x,y,r,d,k=2.15): q=math.acos(1/k); return [po(r,d+q+(TAU-2*q)*i/60,x,y) for i in range(61)]+[po(r*k,d,x,y)]
def petal(x,y,l,w,d): c,s=cos(d),sin(d); P=bez((0,0),(l*.30,w),(l*.72,w*.86),(l,0),30)+bez((l,0),(l*.72,-w*.86),(l*.30,-w),(0,0),30); return [(x+u*c-v*s,y+u*s+v*c) for u,v in P]
def spark(x,y,r,d=0,p=3): 
    P=[(abs(cos(a))**p*math.copysign(1,cos(a))*r,abs(sin(a))**p*math.copysign(1,sin(a))*r) for a in [TAU*i/160 for i in range(160)]]; return [(x+u*cos(d)-v*sin(d),y+u*sin(d)+v*cos(d)) for u,v in P]
def small(m,x,y,s): X,Y=m.pt(x,y); return M(m.g,X,Y,m.k*s,m.p,m.th*(1.0/s)**.45)
def moon(x,y,r,d,o,ri):         # a crescent: a disc less another disc that sits a bit further to its side d
    P=[po(r,a,x,y) for a in [TAU*i/360 for i in range(360)]]; cx,cy=x+o*cos(d),y+o*sin(d); K=[a for a in range(360) if math.hypot(P[a][0]-cx,P[a][1]-cy)>=ri]
    s=next(a for a in K if (a-1)%360 not in K); out=[P[(s+i)%360] for i in range(len(K))]; a0=math.atan2(out[-1][1]-cy,out[-1][0]-cx); a1=math.atan2(out[0][1]-cy,out[0][0]-cx); far=d+PI
    def near(a): return far+((a-far+PI)%TAU-PI)
    return out+[po(ri,mix(near(a0),near(a1),i/80),cx,cy) for i in range(81)]

# ==== out of the ring of bars
@logo("A ring of bars round a point")
def _(m):
    n=24
    for i in range(n): a=TAU*i/n-PI/2; h=3.5+12*abs(sin(a))**2.2; stroke(m,[po(13,a),po(13+h,a)],4,side(m,cos(a)))
    m.dot(0,0,5.4)
@logo("Your sound bent into a ring")
def _(m):
    R=18.5; f=lambda t:R+(9.5*sin(TAU*4.5*t/.5)*(1-.5*t) if t<.5 else 8*sin(TAU*2*(t-.5)/.5)*(1-.45*(t-.5))); P=lambda a,b,q:[po(q(mix(a,b,i/260)),-PI/2-TAU*mix(a,b,i/260)) for i in range(261)]
    for a,b,r in ((0,.5,'A'),(.5,1,'B')): m.path(P(a,b,f)+list(reversed(P(a,b,lambda t:R))),True); m.src(r,.36); m.g.fill(); m.line(P(a,b,lambda t:R),2.4,r); m.line(P(a,b,f),3.8,r)
    m.dot(0,R,3.8); m.dot(0,-R,3.8)
@logo("It dies away round the ring")
def _(m):
    n=26
    for i in range(n): a=TAU*i/n-PI/2; stroke(m,[po(11.5,a),po(12.4+17*exp(-i/9.5),a)],3.9,col(m,i/(n-1)))
@logo("A ring inside a ring")
def _(m):
    for i in range(16): a=TAU*i/16-PI/2; m.line([po(18.5,a),po((28.5,24.5)[i%2],a)],4,'A'); b=a+PI/16; m.line([po(8.6,b),po((13,15.6)[i%2],b)],3.6,'B')
    m.dot(0,0,3.8)
@logo("Half bars, half smooth")
def _(m):
    for i in range(9): a=PI/2+.16+(PI-.32)*i/8; m.line([po(12,a),po(12+(14,7,12,9,16,9,12,7,14)[i],a)],4.2,'A')
    for r in (12.6,20,27.2): m.ring(0,0,r,4.4,'B',-PI/2+.06,PI/2-.06)
    m.dot(0,0,5)
@logo("The hit and the tail in a ring")
def _(m):
    n=30
    for i in range(n): a=TAU*i/n-PI/2; stroke(m,[po(22,a),po(24+(5.5,2,4,1.5,3)[i%5],a)],2.9,side(m,cos(a),.3))
    OLD["The hit and the tail"](small(m,-.4,1.2,.47))
@logo("A circle of bars, a wave between")
def _(m):
    for i in range(7):
        x=-25.2+8.4*i; c=math.sqrt(29.5**2-x*x)-1.5; y=6.4*sin(x/25.2*PI); m.line([(x,-c),(x,min(-c+.1,y-4.4) if y-4.4<-c else y-4.4)],5.4,'A'); m.line([(x,c),(x,y+4.4)],5.4,'B')
@logo("The ring turns")
def _(m):
    n=14
    for i in range(n): a=TAU*i/n-PI/2; P=[po(mix(10,28,t),a+.95*t**1.1) for t in [k/16 for k in range(17)]]; stroke(m,P,4.2,side(m,cos(a+.5),.7))
@logo("A ring of dots")
def _(m):
    for r,q,o in ((9.5,1.9,0),(17.6,2.9,.5),(26.6,2.1,0)):
        for i in range(12): a=TAU*(i+o)/12-PI/2; x,y=po(r,a); X,Y=m.pt(x,y); m.g.new_path(); m.g.arc(X,Y,q*m.k,0,TAU); m.g.set_source_rgb(*side(m,x,9)); m.g.fill()
    m.dot(0,0,4)
# ==== out of the hit and the tail
@logo("The hit and the tail, both ways")
def _(m):
    f=lambda x:22*exp(-(x+5)/12)+1.6; glass(m,[(-30,0),(-18.5,-26),(-9.5,0),(-18.5,26)],'A',4.8); glass(m,[(x,-y) for x,y in curve(f,-4,30)]+list(reversed(curve(f,-4,30))),'B',4.8)
@logo("One hit, two tails")
def _(m):
    f=lambda x:21-45*exp(-(x+27)/19); g=lambda x:21-45*exp(-(x+27)/5.4); m.fill([(-27,21)]+curve(f,-27,30)+[(30,21)],'B',.32); m.line(curve(f,-27,30)+[(30,21),(-27,21)],4.8,'B'); m.fill([(-27,21)]+curve(g,-27,-4)+[(-4,21)],'C',.55); m.line([(-4,21),(-27,21)]+curve(g,-27,-4),4.8,'A')
@logo("Rise and fall")
def _(m):
    f=lambda x:21-42*exp(-abs(x)/10.5); 
    for s,r in ((-1,'A'),(1,'B')): P=curve(lambda x:f(x),s*3.4,s*30); m.fill([(s*3.4,21)]+P+[(s*30,21)],r,.34); m.line([(s*30,21),(s*3.4,21)]+P,4.6,r)
    m.line([(0,-27),(0,21)],3.6,'C')
@logo("The wave inside its tail")
def _(m):
    e=lambda x:25*exp(-(x+29)/30); P=curve(lambda x:-e(x),-29,30); Q=curve(e,-29,30); m.fill(P+list(reversed(Q)),'B',.26); m.line(P+list(reversed(Q))+P[:1],3.2,'B'); f=lambda x:-.80*e(x)*sin(TAU*3.4*((x+29)/59)**.72); m.line(curve(f,-29,30,200),4.6,'A')
@logo("Three hits, dying away")
def _(m):
    for x0,h,r,x1 in ((13,17,'B',30),(-8,30,'C',14),(-29,44,'A',-7)): f=lambda x:21-h*exp(-(x-x0)/8.5); P=curve(f,x0,x1); glass(m,[(x0,21)]+P+[(x1,21)],r,4.4,.36)
@logo("The bars curl inwards")
def _(m):
    n=40
    for i in range(n): t=i/(n-1); a=-PI*.62+TAU*1.62*t**.92; r=mix(17.5,5.4,t); h=13.5*exp(-2.1*t); stroke(m,[po(r,a),po(r+h*.98,a)],mix(3.9,2.5,t),col(m,t))
@logo("The tail and its twin")
def _(m):
    P=[(-2.6,-3)]+curve(lambda x:-3-25*exp(-(x+2.6)/10.5),-2.6,30)+[(30,-3)]; glass(m,P,'A',4.6); glass(m,[(-x,-y) for x,y in P],'B',4.6)
# ==== out of the kick that turns into an 808
@logo("From fast to slow")
def _(m): f=lambda x:-24*exp(-.95*(x+30)/60)*sin(TAU*3.0*((x+30)/60)**.62); run(m,curve(f,-30,30,260),6.4)
@logo("Two waves fade together")
def _(m):
    f=lambda x:-25*exp(-(x+30)/42)*sin(TAU*1.5*(x+30)/60); h=lambda x:-f(x); m.fill(curve(f,-30,30)+list(reversed(curve(h,-30,30))),'C',.26); m.line(curve(h,-30,30),5,'B'); m.line(curve(f,-30,30),5,'A'); m.dot(-10,0,5); m.dot(10,0,4.2); m.dot(30,0,3.4)
@logo("Kick into an 808, standing")
def _(m): g=m.g; g.save(); g.translate(m.cx,m.cy); g.rotate(PI/2); OLD["Kick into an 808"](M(g,0,0,m.k,m.p,m.th)); g.restore()
@logo("A coil round a line")
def _(m):
    e=lambda t:24*exp(-1.0*t); n=300; P=[(-29+54*t+5.2*cos(TAU*3*t),e(t)*sin(TAU*3*t),cos(TAU*3*t)) for t in [i/n for i in range(n+1)]]
    def part(front,r,w,hal=0):
        q=[]
        for x,y,z in P+[(0,0,-9 if front else 9)]:
            if (z>=0)==front: q.append((x,y))
            elif len(q)>2:
                if hal: m.line(q,hal,'K',cap='butt')
                m.line(q,w,r); q=[]
            else: q=[]
    part(False,'B',4.6); m.line([(-31,0),(31,0)],3.6,'C'); part(True,'A',4.6,4.6)
@logo("Fast bars, slow bars")
def _(m):
    V=(22,-24,20,-21,17,-15,6,13,17,15,7,-4,-11,-12,-6); 
    for i,v in enumerate(V): x=-29.4+4.2*i; m.line([(x,0),(x,-v)],3.6,'A' if i<6 else 'B')
    m.line([(-31,0),(31,0)],2.6,'C')
@logo("Three pieces, one wave")
def _(m): f=lambda x:20*sin(PI*x/20.5); m.fn(f,-30,-13.6,7,'A'); m.fn(f,-6.6,6.6,7,'C'); m.fn(f,13.6,30,7,'B')
# ==== out of the S and the twist
@logo("A round S out of bars")
def _(m):
    R=28
    for i,(l,r,c) in enumerate(((1,1,'A'),(1,0,'A'),(1,1,'C'),(0,1,'B'),(1,1,'B'))): y=-22+11*i; w=math.sqrt(R*R-(abs(y)+1.2)**2); x0=-w if l else 6; x1=w if r else -6; m.rr(x0,y-3.7,x1-x0,7.4,3.7,c)
@logo("S out of bars and dots")
def _(m): m.line([(-4,-23),(16,-23)],9,'A'); m.dot(-15,-11.5,4.4,'A'); m.line([(-10.5,0),(10.5,0)],9,'C'); m.dot(15,11.5,4.4,'B'); m.line([(-16,23),(4,23)],9,'B')
@logo("They twist, calm down, are one")
def _(m):
    f=lambda x:-24*exp(-(x+30)/25)*cos(TAU*(x+30)/27); h=lambda x:-f(x); e=3.75; m.line(curve(h,-30,e,140),5.4,'B'); m.line(curve(f,-30,e,140),5.4,'A')
    for c,q,r in ((-23.25,f,'A'),(-9.75,h,'B')): m.line(curve(q,c-1.9,c+1.9,20),7.8,'K',cap='butt'); m.line(curve(q,c-3.4,c+3.4,20),5.4,r,cap='butt')
    m.line([(e,0),(30,0)],6.2,'C'); m.dot(e,0,5.4)
# ==== two things become one
@logo("Sun and moon")
def _(m):
    for i in range(7): a=PI+(i-3)*.36; m.line([po(15.6,a),po((24.5,29)[i%2],a)],4,'A')
    m.fill(moon(0,0,28.5,PI,11,27),'B'); m.dot(0,0,9.8)
@logo("Two streams make one drop")
def _(m): run(m,bez((-26,-27),(-10,-27),(-1.6,-20),(-1.6,-8),60),4.8,0,.42); run(m,bez((26,-27),(10,-27),(1.6,-20),(1.6,-8),60),4.8,1,.58); P=drop(0,12.5,15.4,-PI/2,1.72); m.fill(P,'K'); glass(m,P,'C',4.8,.42); m.line([po(8.6,a,0,12.5) for a in [mix(PI*.62,PI*1.02,i/20) for i in range(21)]],3.2,'C')
@logo("The flask")
def _(m):
    R=19.5; cy=9; hw=5.6; q=math.asin(hw/R); B=[(-hw,-25),(-hw,cy-R*cos(q))]+[po(R,-PI/2-q-(TAU-2*q)*i/90,0,cy) for i in range(1,90)]+[(hw,cy-R*cos(q)),(hw,-25)]
    top=[(x,6+2.6*sin(x/15.5*PI)) for x in [mix(-15.6,15.6,i/40) for i in range(41)]]; low=[po(16,a,0,cy) for a in [mix(-.19,PI+.19,i/60) for i in range(61)]]; afill(m,top+low,-9,9,.80); aline(m,B,4.6,-9,9); aline(m,[(-9.6,-26.4),(9.6,-26.4)],4.6,-9,9); m.dot(-2.4,-2.2,2.6); m.dot(2.0,-10.6,2.0)
@logo("Fire and water, one stone")
def _(m):
    for s,r in ((-1,'A'),(1,'B')): T=[(0,s*30),(25,s*4.4),(-25,s*4.4)]; glass(m,T,r,4.4); m.line([(-9,s*4.4),(0,s*30),(9,s*4.4)],2.6,r)
    m.line([(-30,0),(30,0)],3.2,'C')
@logo("Two flames, one fire")
def _(m):
    A=bez((0,28),(-28,28),(-27,2),(-11,-9))+bez((-11,-9),(-5,-14),(-4,-21),(-7,-30))+bez((-7,-30),(9,-22),(9,-6),(2,3))+bez((2,3),(-5,11),(-5,20),(0,28)); B=bez((0,28),(28,28),(26,8),(15,-3))+bez((15,-3),(11,-7),(11,-12),(13,-18))+bez((13,-18),(3,-13),(1,-4),(3,3))+bez((3,3),(6,12),(6,20),(0,28))
    glass(m,B,'B',4.4); glass(m,A,'A',4.4,.40,True); m.fill(drop(0,20.5,5.4,-PI/2,2.5),'C')
@logo("The eclipse")
def _(m):
    m.dot(-3.4,0,26.4,'A'); g=m.g; X,Y=m.pt(3.4,0); g.new_path(); g.arc(X,Y,26.4*m.k,0,TAU); across(m,-7,7); g.fill(); g.save(); x0,y0=m.pt(-40,-40); g.rectangle(x0,y0,40*m.k,80*m.k); g.clip(); X,Y=m.pt(-3.4,0); g.new_path(); g.arc(X,Y,26.4*m.k,0,TAU); across(m,-7,7); g.fill(); g.restore(); m.dot(0,0,23.4,'K'); m.fill(spark(0,-25,13,0,2.6),'K'); m.fill(spark(0,-25,9.6,0,3),'C')
@logo("Two moons close round a star")
def _(m): m.fill(moon(-3.4,0,26.4,0,12,28.2),'A'); m.fill(moon(3.4,0,26.4,PI,12,28.2),'B'); m.fill(spark(0,0,14,0,2.7),'C')
@logo("Two circles open an eye")
def _(m):
    R=19; d=10.5; q=math.acos(d/R); lens=[po(R,PI/2-q+2*q*i/40,0,-d) for i in range(41)]+[po(R,-PI/2-q+2*q*i/40,0,d) for i in range(41)]; m.fill(lens,'C',.42); m.ring(0,-d,R,4.6,'A'); m.ring(0,d,R,4.6,'B'); m.dot(0,0,5.2)
@logo("Two spirals, one center")
def _(m):
    for o,r in ((PI,'A'),(0,'B')): m.line([po(4+24.5*t,o+TAU*1.55*t-.35) for t in [i/150 for i in range(151)]],5,r)
    m.dot(0,0,6)
@logo("Two snakes, one ring")
def _(m):
    for o,r in ((-PI*.42,'B'),(PI*.58,'A')):
        P=[(21.5,o+PI*.995*t) for t in [i/90 for i in range(91)]]
        for i in range(90): t=1-i/90; stroke(m,[po(*P[i]),po(*P[i+1])],2.0+9.4*(1-t)**.62,m.p[r])
        x,y=po(21.5,o+PI*.985); m.dot(x,y,5.1,r); ex,ey=po(22.9,o+PI*.975); m.dot(ex,ey,1.15,'K')
    m.dot(0,0,5)
@logo("The stone of the alchemists")
def _(m): m.ring(0,0,28,3.8,'A'); m.line([(0,-27),(23.4,13.5),(-23.4,13.5),(0,-27),(23.4,13.5)],3.8,'B'); m.line([(-10.8,-8.2),(10.8,-8.2),(10.8,13.5),(-10.8,13.5),(-10.8,-8.2),(10.8,-8.2)],3.8,'C'); m.dot(0,2.7,5.4,'A')
@logo("As above, so below")
def _(m):
    m.fill(arc(0,-4,11,PI,TAU),'A')
    for i in range(7): a=PI+.10+(PI-.20)*i/6; m.line([po(16,a,0,-4),po((22,24.5,22,26,22,24.5,22)[i],a,0,-4)],4,'A')
    m.line([(-30,0),(30,0)],3.6,'C'); 
    for y,w in ((7.5,19),(14,13.5),(20.5,8),(27,2.4)): m.line([(-w,y),(w,y)],4.6,'B')
@logo("Light at the end of the gate")
def _(m):
    for w,a in ((25,.55),(16.5,.8)): aline(m,[(-w,27)]+arc(0,-2,w,PI,TAU)+[(w,27)],4.8,-w*.8,w*.8,a)
    m.fill([(-8,29)]+arc(0,-2,8,PI,TAU)+[(8,29)],'C')
@logo("Rings fall into one point")
def _(m):
    for r in (27.5,20.5,13.8,7.6): aline(m,arc(0,28-r,r,0,TAU,90),4,-r*.75,r*.75)
    m.dot(0,27.4,4.6)
@logo("The lotus opens")
def _(m):
    for d,l,w in ((62,34,9),(33,41,10)):
        for s,r in ((-1,'A'),(1,'B')): glass(m,petal(0,20,l,w,-PI/2+s*d*PI/180),r,4.2,.34,True)
    glass(m,petal(0,20,46,11.5,-PI/2),'C',4.2,.45,True)
@logo("Eight petals, one heart")
def _(m):
    for i in range(8): r='AB'[i%2]; P=petal(0,0,29,8.6,-PI/2+TAU*i/8); m.fill(P,r,.30); m.line(P+P[:2],3.2,r)
    m.dot(0,0,8,'K'); m.dot(0,0,5.4)
@logo("What sand does on a drum")
def _(m):
    for R,a,n,r in ((24.4,.14,8,'A'),(15,.20,8,'C'),(6.6,.24,4,'B')): P=[po(R*(1+a*cos(n*q)),q) for q in [TAU*i/300 for i in range(301)]]; m.line(P,4.2,r)
@logo("The field round a point")
def _(m):
    for R in (30,20.5,11.5):
        for s,r in ((-1,'A'),(1,'B')): m.line([(s*R*sin(q)**3,1.95*R*sin(q)**2*cos(q)) for q in [PI*i/120 for i in range(121)]],4,r)
    m.dot(0,0,5)
@logo("The phoenix")
def _(m):
    sc=lambda p,q,a,b: bez(p,(p[0]+a[0],p[1]+a[1]),(q[0]+b[0],q[1]+b[1]),q,24)
    for s,r in ((-1,'A'),(1,'B')):
        W=bez((4.4,-1),(11,3),(22,-3),(29.4,-25),40)+sc((29.4,-25),(22.6,-1.5),(1.6,11),(4.6,-1))+sc((22.6,-1.5),(14.6,10.5),(.6,8),(5,1))+sc((14.6,10.5),(4.4,18),(-.6,6),(4,2)); W=[(s*x,y) for x,y in W]; glass(m,W,r,4.2)
        m.line([(s*x,y) for x,y in bez((5.4,5),(12,7),(18,4),(22.6,-1.5),20)],2.6,r); m.line([(s*x,y) for x,y in bez((5.4,11.5),(9,13),(12,12.4),(14.6,10.5),20)],2.6,r)
    m.fill(drop(0,2,5.2,PI/2,5.4),'C'); m.dot(0,-11.4,4.6)
@logo("Roots and branches")
def _(m):
    for s,r in ((-1,'A'),(1,'B')):
        for a,R in ((18,27),(54,28.5),(90,29),(126,28.5),(162,27)): x,y=po(R,a*PI/180); y=max(y,10.5); m.line([(u,s*v) for u,v in bez((0,2),(0,13),(x*.62,y*.42+4),(x,y))],3.8,r); m.dot(x,s*y,3.1,r)
    m.dot(0,0,6)
@logo("Two comets circle a star")
def _(m):
    for o,r in ((PI*.72,'A'),(-PI*.28,'B')):
        P=[po(mix(26,21.5,t),o+PI*.86*t) for t in [i/80 for i in range(81)]]
        for i in range(80): stroke(m,P[i:i+2],1.2+7.4*(i/80)**1.1,m.p[r])
        m.dot(*P[-1],5.2,r)
    m.fill(spark(0,0,12.5,0,2.7),'C')
@logo("Three swirls, one point")
def _(m):
    for o,r in ((-PI/2,'C'),(PI*5/6,'A'),(PI/6,'B')):
        c=po(16.6,o); m.line([(0,0)]+[po(mix(12.6,2.2,t**.9),o+PI+TAU*1.45*t,*c) for t in [i/100 for i in range(101)]],4.8,r)
    m.dot(0,0,5)
@logo("The hourglass")
def _(m):
    q=bez((19,25),(19,10),(2.4,8),(2.4,0)); 
    for s,r in ((-1,'A'),(1,'B')): P=[(x,s*y) for x,y in q]; Q=[(-x,y) for x,y in reversed(P)]; m.fill(P+Q,r,.24); m.line(P,4.4,r); m.line(Q,4.4,r); m.line([(-22,s*26.6),(22,s*26.6)],4.8,r)
    m.fill([(x,-y) for x,y in q if y<14.5]+[(-x,-y) for x,y in reversed([p for p in q if p[1]<14.5])],'A'); m.fill([(-14.5,24.6),(14.5,24.6)]+bez((14.5,24.6),(7,22),(5,13.5),(0,13))+bez((0,13),(-5,13.5),(-7,22),(-14.5,24.6)),'B'); m.line([(0,-3),(0,14)],3.4,'C'); m.dot(0,0,4)
@logo("Two stars, one light")
def _(m): glass(m,spark(0,0,27,PI/4,3.5),'B',3.8,.42); glass(m,spark(0,0,31,0,3.7),'A',3.8,.55,True); m.dot(0,0,6.2)
@logo("The bowl sings")
def _(m):
    P=[(26*cos(a),6+22*sin(a)**.86) for a in [PI*i/60 for i in range(61)]]; afill(m,P,-14,14,.40); aline(m,P+P[:2],4.6,-14,14)
    for i,h in enumerate((5,12,19,27,19,12,5)): x=-19.5+6.5*i; stroke(m,[(x,-2),(x,-2-h)],4.2,m.p['AAACBBB'[i]])

LIKED=(("A ring of bars",1140),("The hit and the tail",1110),("Kick into an 808",1105),("They twist into one",1103),("S out of bars",1117))
def page(pal, title, out, S=2, cols=5, tw=330, th=236, hh=66, first=1151, cut=25, heads=("New: out of those shapes","New: two things become one")):
    secs=(("The ones you liked",[(n,k,OLD[n]) for n,k in LIKED]),(heads[0],[(n,first+i,f) for i,(n,f) in enumerate(L[:cut])]),(heads[1],[(n,first+cut+i,f) for i,(n,f) in enumerate(L[cut:])]))
    W=cols*tw+20; H=82+sum(hh+th*((len(q)+cols-1)//cols) for _,q in secs)+14; sf=cairo.ImageSurface(cairo.FORMAT_ARGB32,W*S,H*S); g=cairo.Context(sf); g.scale(S,S); g.set_source_rgb(*hx('030304')); g.paint(); txt=[]; y0=82
    for head,q in secs:
        txt.append((26,y0+20,head,'h')); y0+=hh
        for i,(name,num,f) in enumerate(q):
            x=10+(i%cols)*tw+6; y=y0+(i//cols)*th+6; w,h=tw-12,th-12; g.set_source_rgb(*BG); g.new_path(); R=14; g.arc(x+w-R,y+R,R,-PI/2,0); g.arc(x+w-R,y+h-R,R,0,PI/2); g.arc(x+R,y+h-R,R,PI/2,PI); g.arc(x+R,y+R,R,PI,1.5*PI); g.close_path(); g.fill()
            for cx,cy,k in ((x+w*.40,y+h*.42,2.25),(x+w*.84,y+h*.42,.60)): g.save(); f(M(g,cx,cy,k,PAL[pal],.74 if k>1 else 1.08)); g.restore()
            txt+= [(x+14,y+th-43,str(num),'b'),(x+64,y+th-39.5,name,'n')]
        y0+=th*((len(q)+cols-1)//cols)
    sf.flush(); im=Image.frombuffer('RGBA',(W*S,H*S),bytes(sf.get_data()),'raw','BGRA',0,1).convert('RGB'); d=ImageDraw.Draw(im); D=logos.F; ft={'b':(ImageFont.truetype(D+'Inter-SemiBold.otf',17*S),(245,245,247)),'n':(ImageFont.truetype(D+'Inter-Regular.otf',int(12.5*S)),(150,150,156)),'h':(ImageFont.truetype(D+'Inter-Regular.otf',22*S),(225,225,229)),'t':(ImageFont.truetype(D+'Inter-Light.otf',34*S),(240,240,242))}
    for x,y,t,k in [(26,24,title,'t')]+txt: d.text((x*S,y*S),t,font=ft[k][0],fill=ft[k][1])
    im.save(out); print(out,im.size,len(L))
if __name__=='__main__':
    O=sys.argv[1]; page('three','Red, blue and purple',f'{O}/Logo round 2 red blue and purple.png'); page('purple','Only purple',f'{O}/Logo round 2 only purple.png')
