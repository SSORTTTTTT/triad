# Sound Stitch, round 8: thin rays only out of the ring (1358, 1363), always out as a beam, one light at a time, the ring grows
import sys, math, logos6, logos7
OLD6=list(logos6.L)
from logos7 import *
L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
def rays(m,p,n=20,r0=9.4,r1=33.5,w=1.25,al=.12,hit=1.0,lens=(1,.80,1.06,.86),off=.5,rot=0,bend=0,amt=.27,left=40,right=11,grow=True,c=soft,fly=False,tips=False,start=None):
    s=swell(p,amt); e=lit(0,p,7,24); front=heads(p)[0]
    for i in range(n):
        a=TAU*(i+off)/n-PI/2+rot; d1=abs((a-PI+PI)%TAU-PI)*180/PI; d2=abs((a+PI)%TAU-PI)*180/PI; q=min(1,max(0,(d1-left)/6))*min(1,max(0,(d2-right)/5))
        if q<.03: continue
        R1=r1*lens[i%len(lens)]; base_=(start if start else r0)*s; R=mix(base_+7.5*s,R1,sm(c01(e*1.2)) if grow else 1); R=max(R,base_+2); C=c(m,a); N=10 if bend else 1
        P=[po(mix(base_,R,j/N),a+bend*(j/N)**1.2) for j in range(N+1)]; z=cairo.RadialGradient(*m.pt(0,0),0,*m.pt(0,0),R*m.k)
        for j in range(17):
            t=j/16; r=R*t; k=c01((r-base_)/max(1,R-base_)); hot=exp(-((r-(front+3))/(4 if r>front+3 else 13))**2); A=(al+hit*e*(.62+.38*hot))*min(1,(1-k)/.52)**1.15
            if fly: A=al*(1-k)+1.0*hot*(1-k*.7)*(1 if front<R+16 else 0)
            z.add_color_stop_rgba(t,*lerp(C,WHITE,.18*e+.50*hot*e),min(1,A*q))
        m.path(P); g=m.g; g.set_line_width(w*(1+.25*e)*m.th*m.k*(1 if m.k>1 else 1.35)); g.set_line_cap(cairo.LINE_CAP_ROUND); g.set_source(z); g.stroke()
        if tips and e>.05: x,y=po(R-1,a); X,Y=m.pt(x,y); g.new_path(); g.arc(X,Y,.85*m.k*(1 if m.k>1 else 1.2),0,TAU); g.set_source_rgba(*lerp(C,WHITE,.5),e*q); g.fill()
def spokes58(m,p,al=.55,only=False,amt=.27,left=40):          # the rays of 1358, as they were, but they grow with the ring
    s=swell(p,amt); e=lit(0,p,7,22)
    for i in range(20):
        a=TAU*(i+.5)/20-PI/2
        if away(left)(a) or abs((a+PI)%TAU-PI)<.2: continue
        R=(28,23,31,25)[i%4]*(.95+.13*e); r0=9.5*s; f=heads(p)[0]+3; z=cairo.RadialGradient(*m.pt(0,0),0,*m.pt(0,0),R*m.k); C=soft(m,a)
        for j in range(17): t=j/16; r=R*t; k=c01((r-r0)/(R-r0)); hot=exp(-((r-f)/(4 if r>f else 11))**2); z.add_color_stop_rgba(t,*lerp(C,WHITE,.55*hot),min(1,((al*(e if only else 1)*(1+.7*e))*min(1,(1-k)/.55)+.6*hot*(1-k*.6))*(1 if t<1 else 0)))
        m.path([po(r0,a),po(R,a)]); m.g.set_line_width(2.1*m.th*m.k); m.g.set_line_cap(cairo.LINE_CAP_BUTT); m.g.set_source(z); m.g.stroke()
def star(m,p,always=.55,big=1.0,six=True):                     # the tall star of 1363
    e=lit(0,p,6,22); q=always+(1-always)*e
    if q<.03: return
    for a,R,w in ((-PI/2,32,2.7),(PI/2,32,2.7),(-PI/4,27.5,2.0),(PI/4,27.5,2.0),(-PI*.75,25,1.8),(PI*.75,25,1.8))[:6 if six else 2]:
        R*=big*(.72+.34*q); P=[po(w,a+PI/2),po(R,a),po(w,a-PI/2)]; m.path(P,True); z=cairo.RadialGradient(*m.pt(0,0),0,*m.pt(0,0),R*m.k); C=lerp(soft(m,a),WHITE,.40*e); z.add_color_stop_rgba(0,*C,.95*q); z.add_color_stop_rgba(.4,*C,(.60+.3*e)*q); z.add_color_stop_rgba(1,*C,(.05+.25*e)*q); m.g.set_source(z); m.g.fill()
def pt(m,p,r=4.4,halo=11.5,star_=0):       # the ring is empty; the middle lights up only when the light is there
    e=sm(c01(lit(0,p,7,19)*1.18))
    if e<.02: return
    C=cc(m,'C'); s=swell(p,.27); glow(m,0,0,halo*(.55+.45*e)*(1+.35*(s-1)),lerp(C,WHITE,.30),.95*e); g=m.g; x,y=m.pt(0,0); R=r*(.35+.65*e)*(1+.5*(s-1))*m.k
    if star_: m.path(spark(0,0,star_*(.4+.6*e),0,2.9),True); g.set_source_rgba(*lerp(C,WHITE,.35+.6*e),e); g.fill()
    g.new_path(); g.arc(x,y,R,0,TAU); z=cairo.RadialGradient(x,y,0,x,y,R*1.08); z.add_color_stop_rgba(0,*lerp(C,WHITE,.45+.55*e),e); z.add_color_stop_rgba(.55,*lerp(C,WHITE,.25+.60*e*e),e); z.add_color_stop_rgba(1,*lerp(C,WHITE,.35*e),e); g.set_source(z); g.fill()
MID=noside(14)
AX=(-40,76)
def A_(m,p,back,amt=.27,mid=False,inner=None,touch=False,h1=12.5,x1=18.5,**kw):            # long beam at the right, like 1352
    m=small(m,-1.5,0,.905); go(*AX); back(m); s=swell(p,amt)
    if touch: inbeams(m,p,AX[0],tip=-18.8*s,tw=1.7,y0=27,y1=10); rg(m,p,amt,skip=None,**kw)
    else: inbeams(m,p,AX[0],y0=28.4,y1=11.6); rg(m,p,amt,**({**dict(part=noside(13)),**kw} if mid else kw))
    out(m,p,3 if mid else x1*s,AX[1],h1,1.3 if mid else 1.7); pt(m,p) if inner is None else inner(m)

