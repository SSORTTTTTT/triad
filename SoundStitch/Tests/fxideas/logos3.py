# Sound Stitch, third round: the five he liked on top, 20 close to them, 30 abstract ones where things melt, cut or twist into each other
import sys, math, logos, logos2
from logos2 import *
from shapely.geometry import Point, LineString, Polygon, box, MultiPolygon
from shapely.ops import unary_union
OLD=logos2.OLD; L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
def polys(g): return [p for p in (g.geoms if hasattr(g,'geoms') else [g]) if p.geom_type=='Polygon' and not p.is_empty]
def melt(gs,r,rnd=0): u=unary_union(gs).buffer(r,32).buffer(-r,32); return u.buffer(-rnd,32).buffer(rnd,32) if rnd else u
def grad(m,p0,p1,a=1.0,t0=0,t1=1):
    z=cairo.LinearGradient(*m.pt(*p0),*m.pt(*p1))
    for i in range(9): z.add_color_stop_rgba(i/8,*col(m,mix(t0,t1,i/8)),a)
    m.g.set_source(z)
def trace(m,g):
    c=m.g; c.new_path()
    for p in polys(g):
        for ring in [p.exterior]+list(p.interiors):
            for i,q in enumerate(ring.coords): (c.line_to if i else c.move_to)(*m.pt(*q[:2]))
            c.close_path()
    c.set_fill_rule(cairo.FILL_RULE_EVEN_ODD)
def body(m,g,p0=(-20,0),p1=(20,0),t0=0,t1=1): trace(m,g); grad(m,p0,p1,1,t0,t1); m.g.fill(); m.g.set_fill_rule(cairo.FILL_RULE_WINDING)
def shell(m,g,p0=(-20,0),p1=(20,0),w=4.4,a=.36): trace(m,g); grad(m,p0,p1,a); m.g.fill(); m.g.set_fill_rule(cairo.FILL_RULE_WINDING); trace(m,g); c=m.g; c.set_line_width(w*m.th*m.k); c.set_line_join(cairo.LINE_JOIN_ROUND); grad(m,p0,p1); c.stroke()
def pill(p,q,w): return LineString([p,q]).buffer(w/2,24)
def rope(m,strands,w,halo,step=5):      # strands that go over and under each other
    P=[]
    for pts,z,c in strands:
        n=len(pts)-1
        for i in range(0,n,step): j=min(n,i+step); P.append((sum(z[i:j+1])/(j+1-i),pts,i,j,c((i+j)/2/n)))
    for z,pts,i,j,c in sorted(P,key=lambda p:p[0]): m.line(pts[i:j+1],halo,'K',cap='butt'); a,b=max(0,i-2),min(len(pts)-1,j+2); stroke(m,pts[a:b+1],w,c,1,'round' if a==0 or b==len(pts)-1 else 'butt')
def flat(m,r): return lambda t:m.p[r]
H5=(9,14,6,12,8)

# ==== close to the ones he liked
@logo("The bars melt into one ring")
def _(m): w=4.2*m.th; n=20; R=Point(0,0).buffer(15,64).difference(Point(0,0).buffer(11.4,64)); body(m,melt([R]+[pill(po(13,TAU*i/n-PI/2),po(15+(15 if i in (0,10) else H5[i%5]),TAU*i/n-PI/2),w) for i in range(n)],1.5),(-13,0),(13,0))
@logo("Two sounds share the ring")
def _(m):
    n=36
    for i in range(n): a=TAU*(i+.5)/n-PI/2; q=.5-.5*cos(a) if i%2 else .5+.5*cos(a); m.line([po(12.5,a),po(13.4+15.6*q**1.25,a)],3.5,'A' if i%2 else 'B')
@logo("The ring runs out into a wave")
def _(m):
    x0=-6
    for i in range(9): a=PI/2+.10+(PI-.20)*i/8; m.line([po(11,a,x0),po(11+(15,8,13,7,12.5,8,13,9,15)[i],a,x0)],4.2,'A')
    m.fn(lambda x:-17*exp(-(x-x0)/24)*sin(TAU*(x-x0)/15),x0,31.5,5.2,'B'); m.dot(x0,0,4.8)
@logo("The hit melts into the tail")
def _(m): T=Polygon([(-7,20)]+curve(lambda x:20-34*exp(-(x+7)/13),-7,31)+[(31,20)]); shell(m,melt([Polygon([(-30,20),(-17.5,-26),(-4,20)]),T],4.5,.4),(-20,0),(12,0),5)
@logo("The hit rings out")
def _(m): glass(m,[(-30,0),(-21.5,-27),(-13,0)],'A',4.6); m.look(lambda x:19*exp(-(x+13)/33)*sin(TAU*(x+13)/21.7),-13,30.4,'B',4.4); m.line([(-30,0),(-13,0)],3.2,'A'); m.dot(-13,0,4.4)
@logo("A fast and a slow wave run into one")
def _(m):
    g=lambda x:sm((x+27)/25); s=lambda x:15*exp(-max(0,x)/70)*sin(TAU*(x+4)/33.6)
    run(m,curve(lambda x:g(x)*s(x)+(1-g(x))*15,-30,30,260),5.2,1,.5); run(m,curve(lambda x:g(x)*s(x)-(1-g(x))*(14.5+9.5*sin(TAU*(x+30)/7.6)),-30,30,300),5.2,0,.5)
@logo("Two small waves add up to a big one")
def _(m):
    def f(s): return lambda x:s*12.5*(1-sm((x+16)/13))-mix(6.2,24*exp(-max(0,x)/60),sm((x+12)/13))*sin(TAU*(x+30)/17.2)
    run(m,curve(f(1),-30,30,240),5,1,.5); run(m,curve(f(-1),-30,30,240),5,0,.5)
@logo("The S melts together")
def _(m): body(m,melt([pill((x0,-24+12*i),(x1,-24+12*i),7.6) for i,(x0,x1) in enumerate(((-8,14),(-15,-6),(-11,11),(6,15),(-14,8)))],3.6),(0,-24),(0,24))
@logo("A finer S out of bars")
def _(m):
    P=list(reversed(arc(0,-12.4,12.4,-1.5*PI,-.12*PI,90)))+arc(0,12.4,12.4,-.5*PI,.88*PI,90)[1:]; S=LineString([(1.28*x,y) for x,y in P]).buffer(5.6,32); n=11
    for i in range(n):
        y=-26.5+53*i/(n-1); q=S.intersection(LineString([(-40,y),(40,y)]))
        for g in (q.geoms if hasattr(q,'geoms') else [q]):
            if g.length>1: a,b=g.bounds[0]+1.2,g.bounds[2]-1.2; stroke(m,[(a,y),(max(a+.1,b),y)],4.1,col(m,i/(n-1)))
@logo("One opens, twists and closes")
def _(m):
    f=lambda x:-19*sin(PI*(x+17)/17); X=[mix(-17,17,i/100) for i in range(101)]; m.line([(-31,0),(-17,0)],5.6,'C'); m.line([(17,0),(31,0)],5.6,'C'); rope(m,[([(x,-f(x)) for x in X],[0]*101,flat(m,'B')),([(x,f(x)) for x in X],[1 if abs(x)<8 else 0 for x in X],flat(m,'A'))],5.8,9); m.dot(-17,0,5.4); m.dot(17,0,5.4)
@logo("Three strands twist into one")
def _(m):
    X=[mix(-30,13,i/240) for i in range(241)]; e=lambda x:21.5*(1-((x+30)/43)**2.0); th=lambda x,k:TAU*(x+30)/50+TAU*k/3-.35
    rope(m,[([(x,e(x)*cos(th(x,k))) for x in X],[sin(th(x,k)) for x in X],flat(m,r)) for k,r in enumerate('ACB')],5,6.6,4); m.line([(13,0),(31,0)],5.8,'C'); m.dot(13,0,6)
@logo("Two arms melt into one")
def _(m):
    q=[LineString(bez((-28,s*20.5),(-8,s*20.5),(-9,0),(8,0))).buffer(4.4,24) for s in (-1,1)]+[LineString([(6,0),(26,0)]).buffer(6.2,24)]; g=melt(q,9); body(m,g,(0,-15),(0,15)); trace(m,g); z=cairo.LinearGradient(*m.pt(-14,0),*m.pt(12,0)); z.add_color_stop_rgba(0,*m.p['C'],0); z.add_color_stop_rgba(1,*m.p['C'],1); m.g.set_source(z); m.g.fill()
@logo("Two sounds in every bar")
def _(m):
    for i,h in enumerate((7,15,23,14,28,18,25,12,6)): x=-28+7*i; m.rr(x-2,-h,4,2*h,2,'A'); X=m.pt(0,0); m.path([(x-2,-h),(x+2,-h),(x+2,h),(x-2,h)],True); m.rr(x-2.1,-h,4.2,2*h,2.1,'A',0); g=m.g; c=(x-2.1,-h,4.2,2*h); x0,y0=m.pt(c[0],c[1]); W,HH,R=c[2]*m.k,c[3]*m.k,2.1*m.k; g.new_path(); g.arc(x0+R,y0+R,R,PI,TAU); g.arc(x0+R,y0+HH-R,R,0,PI); g.close_path(); grad(m,(0,-13),(0,13)); g.fill()
@logo("Two kinds of bars become one")
def _(m):
    n=12
    for i in range(n): t=i/(n-1); h=mix(28,13,t**.8) if i%2==0 else mix(4,13,t**.8); x=-29.5+59*t; stroke(m,[(x,-h),(x,h)],4.1,col(m,mix(0,.5,t**1.3) if i%2==0 else mix(1,.5,t**1.3)))
@logo("The kick sits inside the 808")
def _(m): s=lambda x:-24*sin(TAU*(x+30)/60)*(1 if x<0 else .8); m.look(s,-30,30,'B',4.4); m.fn(lambda x:s(x)*(.5-.42*cos(TAU*(x+30)/7.5)),-28.6,-1.4,3.8,'A',n=240); m.dot(0,0,4.4)
@logo("A ring of bars that twists")
def _(m):
    n=44
    for i in range(n):
        a=TAU*i/n-PI/2; d=8.6*cos(3*(a+PI/2)); m.line([po(20-d,a),po(20+d+(.01 if d>=0 else -.01),a)],2.9,'A' if d>=0 else 'B')
@logo("Bars hold the twist")
def _(m):
    f=lambda x:-21*(1-.2*(x+30)/42)*cos((x+30)/56*TAU); X=[mix(-30,12,i/120) for i in range(121)]
    for i in range(9): x=-27+4.6*i; y=abs(f(x))-3.4; (m.line([(x,-y),(x,y)],2.8,'C') if y>1 else None)
    rope(m,[([(x,-f(x)) for x in X],[0]*121,flat(m,'B')),([(x,f(x)) for x in X],[1 if -21<x<-11 else 0 for x in X],flat(m,'A'))],5,7.4); m.line([(12,0),(30,0)],5.6,'C'); m.dot(12,0,5.8)
@logo("Bars grow in from one ring")
def _(m): w=4.2*m.th; n=20; R=Point(0,0).buffer(29,64).difference(Point(0,0).buffer(25.6,64)); body(m,melt([R]+[pill(po(27,TAU*i/n-PI/2),po(27-(19 if i in (0,10) else 1.25*H5[i%5]),TAU*i/n-PI/2),w) for i in range(n)],1.4),(-13,0),(13,0))
@logo("Two waves with bars between")
def _(m):
    a=lambda x:-20*exp(-(x+30)/75)*sin(TAU*(x+30)/40); b=lambda x:-a(x); n=17
    for i in range(n): x=-30+60*i/(n-1); y=a(x); m.line([(x,y),(x,-y+(.01 if y>=0 else -.01))],3.0,'A' if y<=0 else 'B')
    m.fn(a,-30,30,2.2,'C'); m.fn(b,-30,30,2.2,'C')
@logo("The sound made of rings")
def _(m):
    n=10
    for i in reversed(range(n)): r=20.5*exp(-.27*i)+.6; x=-9.5+4.35*i; stroke(m,arc(x,0,r,0,TAU,80),3.0,col(m,i/(n-1)))

# ==== things that melt, cut or twist into each other
@logo("Nine lines twist into one")
def _(m):
    f=lambda x,s:-23*s*(1-.15*(x+30)/42)*cos((x+30)/56*TAU)
    for i in range(9): s=1-i/4; stroke(m,curve(lambda x:f(x,s),-30,12,90),2.6,col(m,i/8))
    m.line([(12,0),(31,0)],5.4,'C'); m.dot(12,0,5.4)
@logo("Two circles cut into each other")
def _(m):
    A,B=Point(-9,0).buffer(21,64),Point(9,0).buffer(21,64); n=8; h=42/n
    for i in range(n): s=box(-40,-21+h*i+.75,40,-21+h*(i+1)-.75).intersection(B if i%2 else A).buffer(-.9).buffer(.9,12); trace(m,s); m.src('B' if i%2 else 'A'); m.g.fill()
@logo("Two drops pull into each other")
def _(m): body(m,melt([Point(-11,7).buffer(17,64),Point(16.5,-11.5).buffer(10.5,64)],13),(-20,13),(18,-13))
@logo("The small ones flow into the big one")
def _(m): body(m,melt([Point(6,5).buffer(17.5,64),Point(-18.5,-11).buffer(7.4,48),Point(-20.5,15).buffer(4.6,48),Point(11,-22.5).buffer(5.4,48)],6.5),(-22,-13),(16,12)); m.dot(-28,-20,2.6,'A'); m.dot(-1.5,-28.4,2.1,'A'); m.dot(-29,22,2,'A')
@logo("The bars melt together in the middle")
def _(m):
    w=5.6*m.th; q=[pill((-27+9*i,-h),(-27+9*i,h),w) for i,h in enumerate((8,17,25,14,22,12,5))]; body(m,melt(q+[box(-27,-3.4,27,3.4)],2.6),(-19,0),(19,0))
@logo("A square and a circle share a corner")
def _(m):
    A=box(-26,-26,6,6).buffer(2.4,24); B=Point(9.5,9.5).buffer(19.5,64); I=A.intersection(B)
    for g,r in ((A,'A'),(B,'B')): glass(m,list(g.exterior.coords),r,4.6)
    trace(m,I); m.src('C'); m.g.fill(); trace(m,I); m.src('C'); m.g.set_line_width(4.6*m.th*m.k); m.g.stroke()
@logo("A square turns into a circle")
def _(m):
    for i,(R,p) in enumerate(((27.5,9),(21.6,5),(15.8,3.2),(10,2.2))): stroke(m,[(R*math.copysign(abs(cos(a))**(2/p),cos(a)),R*math.copysign(abs(sin(a))**(2/p),sin(a))) for a in [TAU*k/200 for k in range(202)]],4.2,col(m,i/3))
    m.dot(0,0,4.4,'B')
@logo("One wave turns into the other")
def _(m):
    for i in range(7): t=i/6; P=mix(7.5,60,t**1.7); stroke(m,curve(lambda x:-24+8*i-3.1*sin(TAU*(x+30)/P),-30,30,220),3.5,col(m,t))
@logo("Two points push into each other")
def _(m):
    A=Polygon([(-30,-23),(-30,23),(13,0)]); B=Polygon([(30,-23),(30,23),(-13,0)]); glass(m,list(A.exterior.coords)[:-1],'A',4.6); glass(m,list(B.exterior.coords)[:-1],'B',4.6); trace(m,A.intersection(B)); m.src('C'); m.g.fill(); trace(m,A.intersection(B)); m.src('C'); m.g.set_line_width(4.6*m.th*m.k); m.g.stroke()
@logo("The top drips, the bottom rises")
def _(m): body(m,melt([pill((-24,-24),(24,-24),8),pill((-24,24),(24,24),8),pill((0,-24),(0,24),8),pill((-17,-24),(-17,-9),8),pill((-17,24),(-17,9.5),8),pill((17,-24),(17,-1),8),pill((17,24),(17,17),8)],4.2),(0,-20),(0,20)); m.dot(-17,.3,2.2); m.dot(17,8.4,1.7)
@logo("Half rings slide and make one line")
def _(m):
    for r in (5,13,21): m.line(arc(0,-4,r,PI/2,1.5*PI),5.8,'A',cap='butt')
    for r in (9,17,25): m.line(arc(0,0,r,-PI/2,PI/2),5.8,'B',cap='butt')
    m.dot(0,1,4.6); m.dot(0,25,2.15,'B')
@logo("One band, two sides")
def _(m):
    f=.86; n=480; T=[2*TAU*i/n for i in range(n+10)]
    for s in (1,.75,.5,.25):
        P=[((19.5+10.5*s*cos(t/2))*cos(t+.5),1.18*((19.5+10.5*s*cos(t/2))*sin(t+.5)*cos(f)-10.5*s*sin(t/2)*sin(f))) for t in T]
        for i in range(0,n,8): stroke(m,P[i:i+10],2.4,col(m,.5-.5*cos(T[i]/2)),1,'butt')
@logo("Eight rings meet in one point")
def _(m):
    for i in range(8): a=TAU*(i+.5)/8-PI/2; stroke(m,arc(*po(14.4,a),14.4,0,TAU,80),3.0,side(m,cos(a),.95))
    m.dot(0,0,4.6)
@logo("Dots gather into one")
def _(m):
    q=[]; d=8.4
    for j in range(-4,5):
        for i in range(-5,6):
            x=(i+(j%2)*.5)*d; y=j*d*.866; r=math.hypot(x,y*1.05)
            if r<29: q.append(Point(x,y).buffer(6.1-.195*r,24))
    body(m,melt(q,1.5),(-18,0),(18,0))
@logo("The bars close into one")
def _(m):
    C=Point(0,0).buffer(29,64); x=0; q=[(-6.2,6.2)]; x=6.2
    for gap,w in ((1.7,5.0),(2.5,3.6),(3.2,2.4),(3.6,1.4)): q+= [(x+gap,x+gap+w),(-x-gap-w,-x-gap)]; x+=gap+w
    body(m,unary_union([box(a,-40,b,40).intersection(C).buffer(-.55).buffer(.55,12) for a,b in q]),(-20,0),(20,0))
@logo("One line, one loop")
def _(m):
    T=[mix(-3.75,3.75,i/200) for i in range(201)]; P=[(.72*(9.4*t-21*sin(t))*1.12,.95*(-19.5*cos(t))+1) for t in T]; k=30/max(p[0] for p in P); rope(m,[([(x*k,-y) for x,y in P],[t for t in T],lambda t:col(m,t))],6.4,10.2,6)
@logo("Six lines fall into step")
def _(m):
    for i in range(3):
        for s0,e,c in ((-26+7.4*i,-14.5+11.6*i,0),(26-7.4*(2-i),-8.7+11.6*i,1)): P=[(x,mix(s0,e,sm((x+24)/36))) for x in [mix(-30,30,k/100) for k in range(101)]]; run(m,P,3.7,c,c)
@logo("One fades out, one fades in")
def _(m):
    d=9.2
    for j in range(6):
        for i in range(7):
            x=(i-3)*d; y=(j-2.5)*d; t=(x+27.6)/55.2
            if (i+j)%2==0: m.dot(x,y,mix(5.0,.7,t),'A')
            else: m.dot(x,y,mix(.7,5.0,t),'B')
@logo("Two drops pull into an S")
def _(m):
    P=list(reversed(arc(0,-12.5,12.5,-1.5*PI,-.08*PI,80)))+arc(0,12.5,12.5,-.5*PI,.92*PI,80)[1:]; n=len(P)-1; body(m,unary_union([Point(1.12*x,y).buffer(2.5+5.2*abs(2*i/n-1)**2.1,24) for i,(x,y) in enumerate(P)]),(0,-22),(0,22))
@logo("Two beams cross and light up")
def _(m):
    sec=lambda s:Polygon([(s*30,0)]+[(s*(30-44*cos(a)),44*sin(a)) for a in [mix(-.46,.46,i/40) for i in range(41)]]); A,B=sec(-1),sec(1)
    for g,s,r in ((A,-1,'A'),(B,1,'B')): trace(m,g); z=cairo.LinearGradient(*m.pt(s*30,0),*m.pt(-s*12,0)); z.add_color_stop_rgba(0,*m.p[r],1); z.add_color_stop_rgba(1,*m.p[r],.22); m.g.set_source(z); m.g.fill()
    trace(m,A.intersection(B)); m.src('C'); m.g.fill()
@logo("Three bars melt into one")
def _(m): body(m,melt([pill((-23,-15),(3,-15),11.4),pill((-12,0),(12,0),11.4),pill((-3,15),(23,15),11.4)],3.2),(-20,-9),(20,9))
@logo("Threads cross, points light up")
def _(m):
    for y,w in ((-14.5,23),(0,29),(14.5,23)): m.line([(-w,y),(w,y)],4,'A')
    for x,w in ((-14.5,23),(0,29),(14.5,23)): m.line([(x,-w),(x,w)],4,'B')
    for x in (-14.5,0,14.5):
        for y in (-14.5,0,14.5): m.dot(x,y,6.2 if x==y==0 else 4.4)
@logo("Lines part round a point and close")
def _(m):
    R=12.5
    def yy(x,c):
        lo,hi=0,60
        for _ in range(40):
            y=(lo+hi)/2; r2=x*x+y*y
            if r2>R*R and y*(1-R*R/r2)>c: hi=y
            else: lo=y
        return hi
    for c in (1.6,7.4,13.4,19.6):
        for s in (-1,1): aline(m,[(x,s*yy(x,c)) for x in [mix(-30,30,i/160) for i in range(161)]],3.1,-22,22)
    m.dot(0,0,7.6)
@logo("Two sounds meet")
def _(m):
    X=22
    for r in (12,22,32): m.line(arc(-X,0,r,-.88,.88),3.6,'A'); m.line(arc(X,0,r,PI-.88,PI+.88),3.6,'B')
    for x,y in ((0,0),(0,23.2),(0,-23.2),(6.1,15.2),(-6.1,15.2),(6.1,-15.2),(-6.1,-15.2),(10,0),(-10,0)): m.dot(x,y,3.4)
    m.dot(-X-2,0,4.2,'A'); m.dot(X+2,0,4.2,'B')
@logo("Two strands, one ring")
def _(m):
    n=5; T=[TAU*i/400 for i in range(401)]; rope(m,[([po(21.5+s*5.8*cos(n*t),t-PI/2) for t in T],[s*sin(n*t) for t in T],flat(m,r)) for s,r in ((1,'A'),(-1,'B'))],4.8,7.6,8)
@logo("Squares turn into one point")
def _(m):
    s,d,q=27.0,0,.235
    for i in range(9): stroke(m,[po(s*math.sqrt(2),d+PI/4+PI/2*k) for k in range(6)],2.9,col(m,i/8)); s/=cos(q)+sin(q); d+=q
    m.dot(0,0,2.6,'B')
@logo("Two rings lock into each other")
def _(m):
    n=10; w=4.0*m.th; pc=lambda r:Point(0,0).buffer(r,64); A=pc(10.6).difference(pc(7.4)); B=pc(29.6).difference(pc(26.2)); T=[TAU*i/n-PI/2 for i in range(n)]
    trace(m,melt([A]+[pill(po(9,a),po(21.8,a),w) for a in T],1.3)); m.src('A'); m.g.fill(); trace(m,melt([B]+[pill(po(28,a+PI/n),po(15.6,a+PI/n),w) for a in T],1.3)); m.src('B'); m.g.fill(); m.g.set_fill_rule(cairo.FILL_RULE_WINDING); m.dot(0,0,3.6)
@logo("Two rings melt where they touch")
def _(m): R=lambda x,y,r,w:Point(x,y).buffer(r+w/2,64).difference(Point(x,y).buffer(r-w/2,64)); body(m,melt([R(-10.5,7,16,4.8),R(15,-11.5,11,4.8)],3.4),(-20,13),(18,-13))
@logo("Two halves, one circle")
def _(m):
    C=Point(0,0).buffer(28.5,64); n=7; h=57/n; k=4; w=27.3/k
    for i in range(n): trace(m,box(-40,-28.5+h*i+1.3,-1.4,-28.5+h*(i+1)-1.3).intersection(C).buffer(-1.2).buffer(1.2,12)); m.src('A'); m.g.fill()
    for i in range(k): trace(m,box(1.4+w*i,-40,1.4+w*(i+1)-2.4,40).intersection(C).buffer(-1.2).buffer(1.2,12)); m.src('B'); m.g.fill()
@logo("One ring slides into the next")
def _(m):
    n=8
    for i in range(n): t=i/(n-1); stroke(m,arc(mix(-13.5,13.5,t),0,16.4,0,TAU,90),2.7,col(m,t))

if __name__=='__main__':
    logos2.L=L; O=sys.argv[1]
    for p,t in (('three','Red, blue and purple'),('purple','Only purple')): logos2.page(p,t,f'{O}/Logo round 3 {t.replace(",","").lower()}.png',first=1201,cut=20,heads=("New: close to those","New: two things melt into one"))
