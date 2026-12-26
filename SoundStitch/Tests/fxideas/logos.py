# Sound Stitch: 50 marks, four palettes. Each is drawn in a box of 64 x 64, its middle at 0
import math, sys
import cairocffi as cairo
from PIL import Image, ImageDraw, ImageFont
PI, TAU = math.pi, 2*math.pi
BG = (0x07/255, 0x07/255, 0x08/255)
def hx(s): s=s.lstrip('#'); return tuple(int(s[i:i+2],16)/255 for i in (0,2,4))
PAL = { 'redblue': dict(A=hx('ef665d'), B=hx('5fb8e2'), C=None), 'three': dict(A=hx('ef665d'), B=hx('5fb8e2'), C=hx('bd73ea')),
        'mono': dict(A=hx('f4f4f5'), B=hx('84848a'), C=hx('ffffff')), 'purple': dict(A=hx('dcb2fb'), B=hx('8240c2'), C=hx('bd73ea')) }
def sm(x): x=min(1,max(0,x)); return x*x*(3-2*x)
def mix(a,b,t): return a+(b-a)*t
class M:
    def __init__(s, g, cx, cy, k, pal, th=.74): s.g, s.cx, s.cy, s.k, s.p, s.th = g, cx, cy, k, pal, th
    def pt(s, x, y): return s.cx+x*s.k, s.cy+y*s.k
    def src(s, r, a=1.0):
        if r=='K': s.g.set_source_rgb(*BG); return
        c = s.p[r] if r in s.p else None
        if c is None:   # red and blue only: what is joined is half red, half blue
            x0,_ = s.pt(-1,0); x1,_ = s.pt(1,0); z = cairo.LinearGradient(x0,0,x1,0); A,B = s.p['A'], s.p['B']; e = .5 - .5e-3
            z.add_color_stop_rgba(0,*A,a); z.add_color_stop_rgba(.499,*A,a); z.add_color_stop_rgba(.501,*B,a); z.add_color_stop_rgba(1,*B,a); s.g.set_source(z); return
        s.g.set_source_rgba(*c, a)
    def path(s, pts, close=False):
        g=s.g; g.new_path(); 
        for i,(x,y) in enumerate(pts): (g.line_to if i else g.move_to)(*s.pt(x,y))
        if close: g.close_path()
    def line(s, pts, w=5, r='A', a=1.0, cap='round', join='round', dash=None):
        s.path(pts); g=s.g; g.set_line_width((w if r=='K' else w*s.th)*s.k); g.set_line_cap(getattr(cairo,'LINE_CAP_'+cap.upper())); g.set_line_join(getattr(cairo,'LINE_JOIN_'+join.upper())); g.set_dash([d*s.k for d in dash] if dash else []); s.src(r,a); g.stroke(); g.set_dash([])
    def fill(s, pts, r='A', a=1.0): s.path(pts,True); s.src(r,a); s.g.fill()
    def pane(s, pts, r='A', w=4.4, lo=.10, hi=.52):   # like glass: a thin outline, light in it that gets less towards the middle
        ys=[p[1] for p in pts]; y0,y1=min(ys),max(ys); s.path(pts,True); c=s.p[r] if s.p[r] else s.p['A']; z=cairo.LinearGradient(0,s.pt(0,y0)[1],0,s.pt(0,y1)[1]); z.add_color_stop_rgba(0,*c,hi); z.add_color_stop_rgba(.5,*c,lo+.12); z.add_color_stop_rgba(1,*c,hi); s.g.set_source(z); s.g.fill(); s.line(pts+[pts[0],pts[1]],w,r)
    def dot(s, x, y, rad, r='C', a=1.0): X,Y=s.pt(x,y); s.g.new_path(); s.g.arc(X,Y,rad*s.k,0,TAU); s.src(r,a); s.g.fill()
    def ring(s, x, y, rad, w, r='A', a0=0, a1=TAU, a=1.0, cap='round'): s.line([(x+rad*math.cos(mix(a0,a1,i/72)), y+rad*math.sin(mix(a0,a1,i/72))) for i in range(73)], w, r, a, cap)
    def fn(s, f, x0, x1, w=5, r='A', a=1.0, n=120, cap='round'): s.line([(mix(x0,x1,i/n), f(mix(x0,x1,i/n))) for i in range(n+1)], w, r, a, cap)
    def look(s, f, x0, x1, r='A', w=3.6, light=1.0, base=0, mid=True, n=140):   # his look: a thin outline, some light under it, a line through the middle
        pts=[(mix(x0,x1,i/n), f(mix(x0,x1,i/n))) for i in range(n+1)]; s.path([(x0,base)]+pts+[(x1,base)],True); s.src(r,.34*light); s.g.fill()
        if mid: s.line([(x0,base),(x1,base)], w*.72, r, .95)
        s.line(pts, w, r)
    def rr(s, x, y, w, h, rad, r='A', a=1.0, lw=None):
        g=s.g; X,Y=s.pt(x,y); W,H,R=w*s.k,h*s.k,min(rad,w/2,h/2)*s.k; g.new_path(); g.arc(X+W-R,Y+R,R,-PI/2,0); g.arc(X+W-R,Y+H-R,R,0,PI/2); g.arc(X+R,Y+H-R,R,PI/2,PI); g.arc(X+R,Y+R,R,PI,1.5*PI); g.close_path(); s.src(r,a)
        if lw: g.set_line_width((lw if r=='K' else lw*s.th)*s.k); g.stroke()
        else: g.fill()
    def bar(s, x, h, w, r, y=0, a=1.0): s.rr(x-w/2, y-h, w, 2*h, w/2, r, a)
    def wedge(s, pts, r, a0=.10):   # brighter towards the point (its last corner)
        s.path(pts,True); x0,_=s.pt(pts[0][0],0); x1,_=s.pt(pts[-1][0],0); c=s.p[r]; z=cairo.LinearGradient(x0,0,x1,0); z.add_color_stop_rgba(0,*c,a0); z.add_color_stop_rgba(1,*c,1); s.g.set_source(z); s.g.fill()
def bez(p0,p1,p2,p3,n=48): return [tuple((1-t)**3*a+3*(1-t)**2*t*b+3*(1-t)*t*t*c+t**3*d for a,b,c,d in zip(p0,p1,p2,p3)) for t in (i/n for i in range(n+1))]
def arc(x,y,r,a0,a1,n=48,ry=None): return [(x+r*math.cos(mix(a0,a1,i/n)), y+(ry or r)*math.sin(mix(a0,a1,i/n))) for i in range(n+1)]
def hit(x): u=x+1 if x<0 else x; return (1-.12*u)*math.sin(TAU*2.0*max(0,u)**.72) if x<0 else .92*math.exp(-.55*x)*math.sin(TAU*.98*x)
L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
# ---- beams and strands
@logo("Two beams, one line")
def _(m): m.wedge([(-31,-27),(-31,-11),(3,1.6),(3,-1.6)],'A'); m.wedge([(-31,27),(-31,11),(3,-1.6),(3,1.6)],'B'); m.line([(2,0),(29,0)],6,'C'); m.dot(2,0,6.6)
@logo("Two strands become one")
def _(m):
    m.line(bez((-28,-20),(-6,-20),(-10,-3.1),(8,-3.1))+[(12,-3.1)],6.2,'A'); m.line(bez((-28,20),(-6,20),(-10,3.1),(8,3.1))+[(12,3.1)],6.2,'B'); m.line([(12,0),(24,0)],12.4,'C')
@logo("They twist into one")
def _(m):
    f=lambda x:-20*(1-.22*(x+30)/42)*math.cos((x+30)/56*TAU); h=lambda x:-f(x); c=-16; m.fn(h,-30,12,6.4,'B'); m.fn(f,-30,12,6.4,'A'); m.fn(f,c-4.4,c+4.4,11.5,'K',cap='butt'); m.fn(f,c-6,c+6,6.4,'A',cap='butt'); m.line([(12,0),(30,0)],6.4,'C'); m.dot(12,0,6)
@logo("Many lines, one point")
def _(m):
    for i in range(4): y=-26+6.6*i; m.line([(-29,y),(6,0)],2.6,'A',1-.0*i); m.line([(-29,-y),(6,0)],2.6,'B')
    m.line([(6,0),(28,0)],5,'C'); m.dot(6,0,7.4)
# ---- waves
@logo("Kick into an 808")
def _(m): f=lambda x:-21*hit(x/30); m.look(f,-30,0,'A'); m.look(f,0,30,'B'); m.dot(0,0,4)
@logo("One wave, two halves")
def _(m): f=lambda x:-20*math.sin(PI*x/28); m.fn(f,-28,0,7,'A'); m.fn(f,0,28,7,'B'); m.dot(0,0,8,'K'); m.dot(0,0,4.6)
@logo("Bars meet in the middle")
def _(m):
    for i,h in enumerate((7,13,20)): m.bar(-27+9*i,h,5,'A'); m.bar(27-9*i,h,5,'B')
    m.bar(0,28,5.6,'C')
@logo("Bars turn into the wave")
def _(m):
    for i,h in enumerate((22,13,18,9)): m.bar(-28.6+7.4*i,h,3.8,'A')
    m.fn(lambda x:-17*math.exp(-.012*x)*math.sin(PI*(x-1.5)/14.4),1.5,30.3,5.8,'B')
@logo("The whole sound, one seam")
def _(m):
    e=lambda x:23*(.30+.70*math.exp(-(x+30)/11))*(.80+.20*abs(math.cos((x+30)*.38))) if x<0 else 14.5*math.exp(-x/17)
    for r,a,b in (('A',-30,-3),('B',3,30)):
        up=[(mix(a,b,i/60),-e(mix(a,b,i/60))) for i in range(61)]; dn=[(x,-y) for x,y in reversed(up)]; m.fill(up+dn,r,.34); m.line(up+dn+[up[0]],3,r)
    m.line([(0,-24),(0,24)],3.6,'C')
@logo("The hit and the tail")
def _(m):
    m.fill([(-29,20),(-17,-25),(-7,20)],'A',.34); m.line([(-29,20),(-17,-25),(-7,20)],5,'A'); f=lambda x:20-33*math.exp(-(x+7)/13); m.path([(-7,20)]+[(mix(-7,30,i/60),f(mix(-7,30,i/60))) for i in range(61)]+[(30,20)],True); m.src('B',.34); m.g.fill(); m.line([(-7,20),(-7,-13)]+[(mix(-7,30,i/60),f(mix(-7,30,i/60))) for i in range(61)],5,'B')
@logo("A cliff and a slope")
def _(m): m.pane([(-29,20),(-29,-20),(-4,-20),(-4,20)],'A'); f=lambda x:20-40*math.exp(-(x-4)/11); m.pane([(4,20)]+[(mix(4,31,i/60),f(mix(4,31,i/60))) for i in range(61)]+[(31,20)],'B')
@logo("Two hills, one shadow")
def _(m):
    a=lambda x:18-36*math.exp(-((x+9)/11)**2); b=lambda x:18-27*math.exp(-((x-10)/12)**2)
    for f,r in ((a,'A'),(b,'B')): m.path([(-31,18)]+[(mix(-31,31,i/90),f(mix(-31,31,i/90))) for i in range(91)]+[(31,18)],True); m.src(r,.30); m.g.fill()
    u=lambda x:max(a(x),b(x)); m.path([(-31,18)]+[(mix(-31,31,i/90),u(mix(-31,31,i/90))) for i in range(91)]+[(31,18)],True); m.src('C',.9); m.g.fill(); m.fn(b,-31,31,3.8,'B'); m.fn(a,-31,31,3.8,'A')
# ---- the letter S
@logo("S out of two arcs")
def _(m): m.ring(0,-13,13,7.4,'A',-.22*PI,-1.5*PI); m.ring(0,13,13,7.4,'B',.78*PI,-.5*PI); m.dot(0,0,7.6,'K'); m.dot(0,0,5)
@logo("S as a standing wave")
def _(m):
    f=lambda y:-17*math.sin(PI*y/27); up=[(f(mix(-27,0,i/50)),mix(-27,0,i/50)) for i in range(51)]; dn=[(f(mix(0,27,i/50)),mix(0,27,i/50)) for i in range(51)]
    for p,r in ((up,'A'),(dn,'B')): m.fill(p,r,.34); m.line(p,5.4,r)
    m.line([(0,-27),(0,0)],3,'A'); m.line([(0,0),(0,27)],3,'B')
@logo("S in a running stitch")
def _(m):
    P=list(reversed(arc(0,-13,13,-1.5*PI,-.16*PI,120)))+arc(0,13,13,-.5*PI,.84*PI,120)[1:]; d=[0]
    for a,b in zip(P,P[1:]): d.append(d[-1]+math.hypot(b[0]-a[0],b[1]-a[1]))
    n=9; t=d[-1]/(n+(n-1)*.72)
    for i in range(n): a=i*t*1.72; m.line([p for p,q in zip(P,d) if a-.01<=q<=a+t+.01],6.6,'A' if i<4 else 'C' if i==4 else 'B')
@logo("S out of two threads")
def _(m):
    def s(o): f=lambda t:(-(15+o)*math.sin(t) if False else 0,0); return 0
    for o,r in ((-3.7,'A'),(3.7,'B')): R1,R2=12.5-o,12.5+o; m.line(list(reversed(arc(0,-12.5,R1,-1.5*PI,-.14*PI)))+arc(0,12.5,R2,-.5*PI,.86*PI),4.4,r)
@logo("S out of bars")
def _(m):
    for i,(x0,x1) in enumerate(((-9,15),(-17,-5),(-11,11),(5,17),(-15,9))): y=-24+12*i; r='A' if i<2 else 'C' if i==2 else 'B'; m.line([(x0,y),(x1,y)],8.4,r)
@logo("The seam is an S")
def _(m):
    for sx,r in ((-1,'A'),(1,'B')):
        c=[(7.5*math.sin(PI*y/18)+sx*2.9,y) for y in [mix(-26,26,i/80) for i in range(81)]]; R=12; o=arc(sx*(26-R),26-R,R,PI/2,PI/2-sx*PI/2,20)+arc(sx*(26-R),-26+R,R,(0 if sx>0 else PI),-PI/2 if sx>0 else 1.5*PI,20); m.pane(c+o,r)
@logo("The crossfade")
def _(m):
    a=lambda x:-20+40*sm((x+17)/34); b=lambda x:20-40*sm((x+17)/34); P=lambda f,x0,x1:[(mix(x0,x1,i/60),f(mix(x0,x1,i/60))) for i in range(61)]
    m.fill([(-30,20)]+P(a,-30,20)+[(20,20)],'A',.36); m.fill([(30,20)]+list(reversed(P(b,-20,30)))+[(-20,20)],'B',.36); m.fill([(-17,20)]+P(lambda x:max(a(x),b(x)),-17,17)+[(17,20)],'C',.95); m.fn(b,-19,30,5,'B'); m.fn(a,-30,19,5,'A')
@logo("Two notes and a slide")
def _(m): m.line([(-27,15),(-10,15)],10,'A'); m.line(bez((-10,15),(4,15),(-4,-15),(10,-15)),10,'C'); m.line([(10,-15),(27,-15)],10,'B')
# ---- thread and cloth
@logo("A cross stitch")
def _(m): m.line([(20,-20),(-20,20)],9.4,'B'); m.line([(-20,-20),(20,20)],15,'K',cap='butt'); m.line([(-20,-20),(20,20)],9.4,'A')
@logo("Three stitches over a seam")
def _(m):
    m.rr(-28,-25,25,50,7,'A',.34); m.rr(-28,-25,25,50,7,'A',1,3.2); m.rr(3,-25,25,50,7,'B',.34); m.rr(3,-25,25,50,7,'B',1,3.2)
    for i in (-1,0,1): m.line([(-9,15*i+3.4),(9,15*i-3.4)],9,'K'); m.line([(-9,15*i+3.4),(9,15*i-3.4)],4.6,'C')
@logo("Laced up")
def _(m):
    for i in range(4): y=-21+13*i; m.line([(-15,y-4),(0,y+7)],5,'A'); m.line([(15,y-4),(0,y+7)],5,'B')
    for i in range(4): m.dot(0,-14+13*i,3.6)
@logo("A needle, a wave for a thread")
def _(m):
    q=(-24,23); t=(29,-26); dx,dy=t[0]-q[0],t[1]-q[1]; n=math.hypot(dx,dy); ux,uy=dx/n,dy/n; nx,ny=-uy,ux; b=lambda u,o:(q[0]+dx*u+nx*o,q[1]+dy*u+ny*o)
    m.dot(*b(.045,0),3.1,'A'); m.fill([b(.045,3.1),b(.2,3.2),b(.5,2.3),b(1,0),b(.5,-2.3),b(.2,-3.2),b(.045,-3.1)],'A'); m.line([b(.07,0),b(.20,0)],2.5,'K'); e=b(.135,0)
    m.line(bez(e,(-8,26),(3,30),(4,15))+bez((4,15),(5,0),(14,1),(17,10))+bez((17,10),(20,19),(27,17),(31,9)),4.8,'B')
@logo("A stitch along the wave")
def _(m):
    f=lambda x:-17*math.sin(PI*x/20); n=8
    for i in range(n): a=-30+60*i/n; m.fn(f,a+1.6,a+60/n-3.2,6.2,'A' if i%2==0 else 'B',n=20)
@logo("A zip closing")
def _(m):
    e=lambda y:2.2+15*max(0,(2-y)/30)**1.5
    for sx,r in ((-1,'A'),(1,'B')):
        m.line([(sx*(e(y)+7.4),y) for y in [mix(-28,28,i/60) for i in range(61)]],4.4,r)
        for i in range(6): y=-24+9.2*i+(4.6 if sx>0 else 0); m.line([(sx*(e(y)+6),y),(sx*(e(y)-3.4),y)],5,r)
@logo("Two links")
def _(m):
    m.g.save(); X,Y=m.pt(0,0); m.g.translate(X,Y); m.g.rotate(-.62); m.g.translate(-X,-Y); m.rr(-28,-9.5,34,19,9.5,'A',1,5.4); m.g.save(); m.path([(-40,-40),(40,-40),(40,0),(-40,0)],True); m.g.clip(); m.rr(-6,-9.5,34,19,9.5,'K',1,10.4); m.rr(-6,-9.5,34,19,9.5,'B',1,5.4); m.g.restore()
    m.g.save(); m.path([(-40,0),(40,0),(40,40),(-40,40)],True); m.g.clip(); m.rr(-6,-9.5,34,19,9.5,'B',1,5.4); m.rr(-28,-9.5,34,19,9.5,'K',1,10.4); m.rr(-28,-9.5,34,19,9.5,'A',1,5.4); m.g.restore(); m.g.restore()
@logo("A clasp")
def _(m):
    a=[(24,-20),(-22,-20),(-22,8),(8,8),(8,-5)]; b=[(-24,20),(22,20),(22,-8),(-8,-8),(-8,5)]; m.line(b,6.4,'B'); m.line([(-14,8),(-2,8)],0.1,'K'); m.line(a,6.4,'A')
@logo("A button and its thread")
def _(m): m.ring(0,0,25,5.6,'A',PI/2,1.5*PI,cap='butt'); m.ring(0,0,25,5.6,'B',-PI/2,PI/2,cap='butt'); m.line(bez((-10,0),(-4,-17),(4,17),(10,0)),5,'C'); m.dot(-10,0,4.4,'A'); m.dot(10,0,4.4,'B')
@logo("A patch with a wave")
def _(m):
    m.g.save(); m.g.set_dash([6.2*m.k,4.7*m.k]); X,Y=m.pt(-27,-22); m.g.set_line_cap(cairo.LINE_CAP_ROUND); m.rr(-27,-22,54,44,11,'C',.85,3); m.g.restore(); m.g.set_dash([]); f=lambda x:-12*math.sin(PI*x/16); m.fn(f,-16,0,5,'A'); m.fn(f,0,16,5,'B')
# ---- joints
@logo("A tape splice")
def _(m): m.pane([(-30,-12),(1,-12),(-12,12),(-30,12)],'A'); m.pane([(12,-12),(30,-12),(30,12),(-1,12)],'B'); m.line([(11.4,-20.5),(-11.4,20.5)],5.4,'C')
@logo("The zap")
def _(m):
    f=lambda x:-20*math.sin(PI*(x+7)/12.5); m.fn(f,-32,-7,5,'A'); m.fn(lambda x:-20*math.sin(PI*(x-7)/12.5),7,32,5,'B'); m.line([(-7,0),(-2,-7),(1.6,5.5),(7,0)],3.6,'C',join='miter')
@logo("A dot and its ripples")
def _(m):
    for i,a in enumerate((1,.72,.44)): r=12+8.6*i; m.ring(0,0,r,4.4,'A',PI-.95,PI+.95,a); m.ring(0,0,r,4.4,'B',-.95,.95,a)
    m.dot(0,0,5.4)
@logo("Two halves, slid together")
def _(m): m.pane(arc(-3,-6.5,21,PI/2,1.5*PI),'A'); m.pane(arc(3,6.5,21,-PI/2,PI/2),'B')
@logo("Two drops melt together")
def _(m):
    for sx,r in ((-1,'A'),(1,'B')):
        neck=[(sx*x,y) for x,y in bez((0,-4.6),(2.7,-4.6),(3.5,-7.7),(5.67,-9.83),24)]; P=neck+[(sx*(15.5+13.9*math.cos(a)),13.9*math.sin(a)) for a in [mix(-.75*PI,.75*PI,i/70) for i in range(1,70)]]+[(x,-y) for x,y in reversed(neck)]
        m.path(P,True); c=m.p[r]; x0,_=m.pt(0,0); x1,_=m.pt(sx*29,0); z=cairo.LinearGradient(x0,0,x1,0); z.add_color_stop_rgba(0,*c,.62); z.add_color_stop_rgba(1,*c,.16); m.g.set_source(z); m.g.fill(); m.line(P,4.6,r,cap='butt')
    m.dot(0,0,2.9)
@logo("The tips touch")
def _(m):
    for sx,r in ((-1,'A'),(1,'B')): p=bez((sx*29,-21),(sx*16,-19),(sx*10,-3),(0,0))+bez((0,0),(sx*10,3),(sx*16,19),(sx*29,21)); m.fill(p,r,.34); m.line(p+[p[0]],4.2,r)
    m.dot(0,0,5)
@logo("One piece fits the other")
def _(m):
    def tongue(g): R=7.2+g; a=2.35; return [(-3+g*1.0,-9-0*g),]+[(6.2+R*math.cos(t),R*math.sin(t)) for t in [mix(-a,a,i/40) for i in range(41)]]+[(-3+g,9)]
    t=[(-3,-22)]+[(-3,-5.2)]+[(6.2+7.2*math.cos(q),7.2*math.sin(q)) for q in [mix(-2.38,2.38,i/40) for i in range(41)]]+[(-3,5.2),(-3,22)]; m.pane([(-28,-22)]+t+[(-28,22)],'A')
    o=[(3,-22),(3,-10.6)]+[(6.2+12.3*math.cos(q),12.3*math.sin(q)) for q in [mix(-1.83,1.83,i/40) for i in range(41)]]+[(3,10.6),(3,22)]; m.pane([(29,-22)]+o+[(29,22)],'B')
@logo("A broken tile, healed")
def _(m):
    z=[(3,-30),(-5,-9),(6,3),(-4,30)]
    for sx,r in ((-1,'A'),(1,'B')): m.g.save(); m.path([(x+sx*2.4,y) for x,y in z]+[(sx*40,30),(sx*40,-30)],True); m.g.clip(); m.rr(-25,-25,50,50,13,r,.34); m.rr(-25,-25,50,50,13,r,1,5); m.g.restore()
    m.line([(3,-24),(-5,-9),(6,3),(-3,24)],2.6,'C',join='round')
@logo("The plug goes in")
def _(m):
    m.pane([(-30,-9),(-14,-9),(-14,-6),(-6,-6),(-6,6),(-14,6),(-14,9),(-30,9)],'A'); m.line([(-5,0),(9,0)],6.4,'A'); m.pane([(30,-16),(10,-16),(2,-9),(2,-5.4),(16,-5.4),(16,5.4),(2,5.4),(2,9),(10,16),(30,16)],'B')
# ---- round
@logo("A ring of bars")
def _(m):
    n=20
    for i in range(n): a=TAU*i/n-PI/2; h=(9,14,6,12,8)[i%5]; r='C' if i in (0,n//2) else 'B' if i<n/2 else 'A'; h=15 if r=='C' else h; m.line([(13*math.cos(a),13*math.sin(a)),((13+h)*math.cos(a),(13+h)*math.sin(a))],4,r)
@logo("Arcs find each other")
def _(m):
    for i,r in enumerate((9,17.5,26)): m.ring(0,0,r,5,'A',PI/2+.22,1.5*PI-.22-.25*i); m.ring(0,0,r,5,'B',-PI/2+.22+.25*(2-i)*0,PI/2-.22-.25*(2-i))
    m.line([(0,-28),(0,28)],3.4,'C')
@logo("A wave in a ring")
def _(m): m.ring(0,0,26,5.2,'A',PI/2,1.5*PI,cap='butt'); m.ring(0,0,26,5.2,'B',-PI/2,PI/2,cap='butt'); m.look(lambda x:-15*math.sin(TAU*1.5*(x+18)/18)*(.75+.25*(x+18)/18),-18,0,'A',4.8); m.look(lambda x:13*math.exp(-.03*x)*math.sin(TAU*x/18),0,18,'B',4.8)
@logo("Two arms, one turn")
def _(m):
    for r,o in (('A',PI),('B',0)): m.line([((3+24*t)*math.cos(o+3.6*t),(3+24*t)*math.sin(o+3.6*t)) for t in [i/60 for i in range(61)]],7,r)
    m.dot(0,0,6.4)
# ---- points and lines, like Thomas's own figure
@logo("Three points, like your logo")
def _(m):
    m.line(bez((-29,-14),(-22,-17),(-20,-17),(-15,-16))+bez((-15,-16),(-4,-14),(-4,0),(12,0)),3.6,'A'); m.line(bez((-29,20),(-22,14),(-19,14),(-15,16))+bez((-15,16),(-4,14),(-4,0),(12,0)),3.6,'B'); m.line([(12,0),(30,0)],3.6,'C'); m.dot(-15,-16,6,'A'); m.dot(-15,16,6,'B'); m.dot(12,0,7.4)
@logo("Points on a wave")
def _(m):
    P=[(-28,2),(-19,-19),(-9,15),(0,0),(10,-14),(19,12),(28,-2)]
    m.line(P[:4],3.6,'A'); m.line(P[3:],3.6,'B')
    for i,(x,y) in enumerate(P): m.dot(x,y,6 if i==3 else 4.3,'A' if i<3 else 'C' if i==3 else 'B')
@logo("Points that draw an S")
def _(m):
    P=[(17,-22),(-13,-20),(-12,-3),(12,4),(14,20),(-16,23)]; m.line(P[:3],4,'A'); m.line(P[2:4],4,'C'); m.line(P[3:],4,'B')
    for i,(x,y) in enumerate(P): m.dot(x,y,5.6,'A' if i<3 else 'B')
@logo("A seam with a heartbeat")
def _(m): m.line([(-31,0),(-15,0),(-9,-23),(0,0)],5.4,'A'); m.line([(0,0),(9,23),(15,0),(31,0)],5.4,'B'); m.dot(0,0,5.6)
@logo("A knot")
def _(m):
    w=6; q=6.4; R=14.5
    def loop(sx): return [(-sx*32,-q),(-sx*7,-q)]+bez((-sx*7,-q),(0,-q),(0,-R),(sx*7,-R),20)+[(sx*(8+13*math.sin(t)),-R*math.cos(t)) for t in [mix(0,PI,i/40) for i in range(41)]]+bez((sx*7,R),(0,R),(0,q),(-sx*7,q),20)+[(-sx*32,q)]
    a,b=loop(1),loop(-1); m.line(a,w,'A'); m.line(b,8.4,'K',cap='butt'); m.dot(20.6,0,5,'K'); m.line(b,w,'B')
    for y in (-1,1): p=bez((-7,y*q),(0,y*q),(0,y*R),(7,y*R),20); m.line(p[4:17],8.8,'K',cap='butt'); m.line(p[1:20],w,'A',cap='butt')
@logo("Fingers into each other")
def _(m):
    for i in range(3): m.line([(-24,-18+15*i),(9,-18+15*i)],5.4,'A')
    for i in range(3): m.line([(-9,-10.5+15*i),(24,-10.5+15*i)],5.4,'B')
    m.line([(-24,-18),(-24,12)],5.4,'A'); m.line([(24,-10.5),(24,19.5)],5.4,'B')
@logo("Two waves, one knot")
def _(m):
    f=lambda x:-17*math.sin(PI*x/29)*1.0; h=lambda x:-f(x); 
    for a,b in ((-29,0),(0,29)): m.path([(mix(a,b,i/50),f(mix(a,b,i/50))) for i in range(51)]+[(mix(b,a,i/50),h(mix(b,a,i/50))) for i in range(51)],True); m.src('C',.22); m.g.fill()
    m.fn(h,-29,29,5,'B'); m.fn(f,-29,29,10.5,'K',cap='butt'); m.fn(h,-29,-7,5,'B'); m.fn(h,7,29,5,'B'); m.fn(f,-29,29,5,'A')
F='/home/claude/triad/SoundStitch/Resources/Fonts/'
def page(pal, title, out, first=1101, cols=5, tw=330, th=236, S=2):
    n=len(L); rows=(n+cols-1)//cols; W,H=cols*tw+20,rows*th+92; sf=cairo.ImageSurface(cairo.FORMAT_ARGB32,W*S,H*S); g=cairo.Context(sf); g.scale(S,S); g.set_source_rgb(*hx('030304')); g.paint()
    for i,(name,f) in enumerate(L):
        x=10+(i%cols)*tw+6; y=82+(i//cols)*th+6; w,h=tw-12,th-12; m=M(g,0,0,1,PAL[pal]); g.set_source_rgb(*BG); g.new_path(); R=14; g.arc(x+w-R,y+R,R,-PI/2,0); g.arc(x+w-R,y+h-R,R,0,PI/2); g.arc(x+R,y+h-R,R,PI/2,PI); g.arc(x+R,y+R,R,PI,1.5*PI); g.close_path(); g.fill()
        for cx,cy,k in ((x+w*.40,y+h*.42,2.25),(x+w*.84,y+h*.42,.60)): g.save(); f(M(g,cx,cy,k,PAL[pal], .74 if k>1 else 1.08)); g.restore()
    sf.flush(); im=Image.frombuffer('RGBA',(W*S,H*S),bytes(sf.get_data()),'raw','BGRA',0,1).convert('RGB'); d=ImageDraw.Draw(im); fb=ImageFont.truetype(F+'Inter-SemiBold.otf',17*S); fn=ImageFont.truetype(F+'Inter-Regular.otf',int(12.5*S)); ft=ImageFont.truetype(F+'Inter-Light.otf',34*S); d.text((26*S,24*S),title,font=ft,fill=(240,240,242))
    for i,(name,_) in enumerate(L): x=10+(i%cols)*tw+6; y=82+(i//cols)*th+6; d.text(((x+14)*S,(y+th-12-31)*S),str(first+i),font=fb,fill=(245,245,247)); d.text(((x+64)*S,(y+th-12-27.5)*S),name,font=fn,fill=(150,150,156))
    im.save(out); print(out, im.size, n)
if __name__=='__main__':
    O=sys.argv[1]
    for k,(p,t) in enumerate((('redblue','Red and blue'),('three','Red, blue and purple'),('mono','One color, white and gray'),('purple','Only purple'))): page(p,t,f'{O}/Logo page {k+1} {t.replace(",","").lower()}.png')
