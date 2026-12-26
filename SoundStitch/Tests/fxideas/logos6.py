# Sound Stitch, round 6: 1303, wider. The ring stays; light runs through the two beams, through the ring and out along a long ray. f(m,p), the ring's middle is at 0,0
import sys, math, subprocess, logos2, logos4, logos5
from logos5 import *
L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
FAR,END=-38,68; WHITE=(1,1,1)
def heads(p): return [-58+((2*p+j/2)%1)*150 for j in (0,1)]        # where the light is: it runs from the left to the right all the time
def lit(x,p,f=3.6,b=13,sp=1): return min(1,sum(exp(-((x-h)/(f if x>h else b))**2) for h in heads(p)))
def shade(m,x0,x1,c,a,p,hot=.50,n=36,lift=.5,b=13,y=False):          # color along x: a(t) is how strong it is, and the light on top
    q=(lambda x:m.pt(0,x)) if y else (lambda x:m.pt(x,0)); z=cairo.LinearGradient(*q(x0),*q(x1))
    for i in range(n+1): t=i/n; x=mix(x0,x1,t); l=lit(x,p,b=b); z.add_color_stop_rgba(t,*lerp(c,WHITE,hot*l),min(1,a(t)+lift*l*(1 if a(t)>.01 else 0)))
    m.g.set_source(z)
def beams(m,p,tip=0,tw=1.5,y0=27,y1=11,base=.10,far=FAR,only=(-1,1)):
    for s in only:
        P=[(far,s*y0),(far,s*y1),(tip,-s*tw*0+(-tw if s>0 else tw)),(tip,(tw if s>0 else -tw))]; m.path(P,True); shade(m,far,tip,cc(m,'A' if s<0 else 'B'),lambda t:base+(.80-base)*t**1.15,p); m.g.fill()
def ray(m,p,x0=17.5,x1=END,w=5.2,c='C',a=lambda t:1-.62*t,cap=True,Y=0,hot=.7):
    h=w*m.th/2; g=m.g; X0,Y0=m.pt(x0-h,Y-h); W,H=(x1-x0+2*h)*m.k,2*h*m.k; R=H/2; g.new_path(); g.arc(X0+W-R,Y0+R,R,-PI/2,PI/2); g.arc(X0+R,Y0+R,R,PI/2,1.5*PI); g.close_path(); shade(m,x0-h,x1+h,cc(m,c),a,p,hot); g.fill()
def spear(m,p,x0,x1=END+3,h0=2.1,h1=.12,c='C',a=lambda t:1-.35*t): m.path([(x0,-h0),(x1,-h1),(x1,h1),(x0,h0)],True); shade(m,x0,x1,cc(m,c),a,p,.7); m.g.fill()
def cone(m,p,x0,x1=END,h0=1.6,h1=11,c='C',a=lambda t:.86*(1-t)**1.05+.05): m.path([(x0,-h0),(x1,-h1),(x1,h1),(x0,h0)],True); shade(m,x0,x1,cc(m,c),a,p,.6); m.g.fill()
def ring(m,p,r0=8.8,k=.58,n=20,w=3.6,h=None,skip=away(44),c=updown,jump=.10,part=None,al=1.0,X=0,Y=0):    # the bars of 1303; each one lights up when the light passes it
    for i in range(n):
        a=TAU*i/n-PI/2
        if skip and skip(a): continue
        if part and not part(a): continue
        l=lit(X+r0*cos(a)*1.4,p,5,15); H=(h(i,a) if h else (15 if i in (0,n//2) else H5[i%5])*k)*(1+jump*l+.05*sin(TAU*2*p-3*a)); seg(m,po(r0,a,X,Y),po(r0+H,a,X,Y),w,lerp(c(m,a),WHITE,.42*l),al)
def glow(m,x,y,r,c,a):
    z=cairo.RadialGradient(*m.pt(x,y),0,*m.pt(x,y),r*m.k)
    for t,q in ((0,1),(.25,.62),(.5,.26),(.75,.07),(1,0)): z.add_color_stop_rgba(t,*c,a*q)
    X,Y=m.pt(x,y); m.g.new_path(); m.g.arc(X,Y,r*m.k,0,TAU); m.g.set_source(z); m.g.fill()
def point(m,p,r=4.2,halo=10,X=0,core=.55): l=lit(X,p,5,20); C=cc(m,'C'); glow(m,X,0,halo*(1+.18*l),lerp(C,WHITE,.25),.50+.45*l); m.g.new_path(); x,y=m.pt(X,0); m.g.arc(x,y,r*(1+.10*l)*m.k,0,TAU); z=cairo.RadialGradient(x,y,0,x,y,r*1.1*m.k); q=core+(1-core)*l; z.add_color_stop_rgba(0,*lerp(C,WHITE,.35+.65*q),1); z.add_color_stop_rgba(.55,*lerp(C,WHITE,.12+.75*q*q),1); z.add_color_stop_rgba(1,*lerp(C,WHITE,.35*l),1); m.g.set_source(z); m.g.fill()
def spokes(m,p,A,r0,r1,w,al=.34,c=soft,X=0,Y=0,run_=1.0,fade=True,K=9,ph=lambda i:0):    # rays behind the ring; the light runs outwards along them
    for i,a in enumerate(A):
        R=r1(i,a) if callable(r1) else r1; C=c(m,a)
        for j in range(K):
            t=(j+.5)/K; r=mix(r0,R,t); l=min(1,sum(exp(-((r-(h*run_-2)-ph(i))/(3.5 if r>h*run_-2+ph(i) else 9))**2) for h in heads(p))); stroke(m,[po(mix(r0,R,j/K),a,X,Y),po(mix(r0,R,(j+1)/K),a,X,Y)],w,lerp(C,WHITE,.55*l),min(1,(al*((1-t)**.8 if fade else 1))+.75*l*(1-t*.6)),'round' if j in (0,) else 'butt')
S12=dict(n=12,w=6.0,h=lambda i,a:(10.4,6.2,8.6)[i%3],skip=away(46)); TWO=dict(n=32,w=2.8,skip=away(42),c=lambda m,a:cc(m,'A' if round((a+PI/2)/TAU*32)%2 else 'B'),h=lambda i,a:1.6+7.8*((.5-.5*sin(a)) if i%2 else (.5+.5*sin(a)))**1.15); FINE=dict(n=36,w=2.0,c=soft,h=lambda i,a:(8.4,4.6,6.8,5.2)[i%4],skip=away(42))
notright=lambda a:abs((a+PI)%TAU-PI)>.12

# ==== a glowing point in the ring
@logo("1303, longer, with a light point")
def _(m,p): beams(m,p); ring(m,p); ray(m,p); point(m,p)
@logo("One ray from the point to the end")
def _(m,p): beams(m,p); ring(m,p,part=notright); ray(m,p,0,END,4.6); point(m,p)
@logo("The ray ends in a tip")
def _(m,p): beams(m,p); ring(m,p,part=notright); spear(m,p,0); point(m,p)
@logo("The ray opens like a beam")
def _(m,p): beams(m,p); ring(m,p); cone(m,p,18.5); point(m,p)
@logo("A star of light in the ring")
def _(m,p): l=lit(0,p,5,20); beams(m,p); ring(m,p); ray(m,p,w=3.6); glow(m,0,0,10,lerp(cc(m,'C'),WHITE,.3),.45+.4*l); m.fill(spark(0,0,8.4*(1+.12*l),0,2.8),'C'); m.path(spark(0,0,6.2*(1+.25*l),0,3.1),True); m.g.set_source_rgba(1,1,1,.72+.28*l); m.g.fill()
@logo("The light fills the ring")
def _(m,p): beams(m,p,tip=-2); ring(m,p); ray(m,p); point(m,p,6.6,13,core=.35)
@logo("Twelve strong bars, a point")
def _(m,p): beams(m,p); ring(m,p,**S12); ray(m,p,25.6,w=6.0); point(m,p,4.6,10)
@logo("Two sounds in the ring, a point")
def _(m,p): beams(m,p); ring(m,p,**TWO); ray(m,p,21); point(m,p)

# ==== the ring is empty
@logo("1303, longer, empty")
def _(m,p): beams(m,p,tip=-2.5,tw=1.3); ring(m,p); ray(m,p)
@logo("The light goes straight through")
def _(m,p): beams(m,p,tip=.5,tw=1.4); ring(m,p,part=notright); ray(m,p,1,END,3.6,a=lambda t:.95-.55*t)
@logo("In at one side, out at the other")
def _(m,p): beams(m,p,tip=-8.4,tw=1.4); ring(m,p,part=notright); ray(m,p,10.4,END,5.2)
@logo("Empty, and out as a beam")
def _(m,p): beams(m,p,tip=-2.5,tw=1.3); ring(m,p); cone(m,p,18.5)
@logo("Empty, the ray ends in a tip")
def _(m,p): beams(m,p,tip=-2.5,tw=1.3); ring(m,p,part=notright); spear(m,p,9.4,h0=2.4)
@logo("Twelve strong bars, empty")
def _(m,p): beams(m,p,tip=-2.5,tw=1.3); ring(m,p,**S12); ray(m,p,25.6,w=6.0)
@logo("Two sounds in the ring, empty")
def _(m,p): beams(m,p,tip=-2.5,tw=1.3); ring(m,p,**TWO); ray(m,p,21)
@logo("A fine ring, a fine ray")
def _(m,p): beams(m,p,tip=-2.5,tw=1.1,y0=24,y1=14,base=.16); ring(m,p,**FINE); ray(m,p,19.5,w=3.0)

# ==== rays behind the ring
@logo("Rays all round behind it, a point")
def _(m,p): spokes(m,p,[TAU*(i+.5)/20-PI/2 for i in range(20) if not away(40)(TAU*(i+.5)/20-PI/2)],6,lambda i,a:(28.5,23,31,25)[i%4],2.2,.66); beams(m,p); ring(m,p); ray(m,p); point(m,p)
@logo("Rays all round behind it, empty")
def _(m,p): spokes(m,p,[TAU*(i+.5)/20-PI/2 for i in range(20) if not away(40)(TAU*(i+.5)/20-PI/2)],9.5,lambda i,a:(28.5,23,31,25)[i%4],2.2,.66); beams(m,p,tip=-2.5,tw=1.3); ring(m,p); ray(m,p)
@logo("The beams go on behind the ring")
def _(m,p):
    for s,r in ((-1,'A'),(1,'B')): P=[(2,-s*1.4),(2,s*.4),(50,-s*10.5),(50,-s*24)]; m.path(P,True); shade(m,2,50,cc(m,r),lambda t:.62*(1-t)**1.0+.02,p,.5); m.g.fill()
    beams(m,p); ring(m,p); ray(m,p,w=4.4); point(m,p,3.8,9)
@logo("A fan of rays behind the long one")
def _(m,p): spokes(m,p,[s*(.13+.125*i) for i in range(6) for s in (-1,1)],6,lambda i,a:mix(62,30,(i//2)/5),2.0,.55,K=14); beams(m,p); ring(m,p); ray(m,p); point(m,p)
@logo("Lines of light pass behind")
def _(m,p):
    for i,y in enumerate((-21,-14.5,-8,8,14.5,21)): ray(m,p+.03*(i%3),-20+(i%3)*5,(44,56,63,60,50,40)[i],1.8,'AAABBB'[i],a=lambda t:.06+.46*sin(PI*t),Y=y,hot=.6)
    beams(m,p,tip=-2.5,tw=1.3); ring(m,p); ray(m,p)
@logo("Thin rays run in with the beams")
def _(m,p):
    for s,r in ((-1,'A'),(1,'B')):
        for i in range(5): y=s*(2.2+1.75*i*1.0); m.path([(FAR,y-.42),(FAR,y+.42),(-1,.25),(-1,-.25)],True); shade(m,FAR,-1,lerp(cc(m,r),cc(m,'C'),(5-i)/6),lambda t:.10+.50*t,p,.7); m.g.fill()
    beams(m,p); ring(m,p,skip=away(38)); ray(m,p); point(m,p)
@logo("A tall star of light behind it")
def _(m,p):
    l=lit(0,p,5,20); 
    for a,R,w in ((-PI/2,27,2.6),(PI/2,27,2.6),(-PI/4,23,1.9),(PI/4,23,1.9),(-PI*.75,21,1.7),(PI*.75,21,1.7)): P=[po(w,a+PI/2),po(R*(1+.10*l),a),po(w,a-PI/2)]; m.path(P,True); z=cairo.RadialGradient(*m.pt(0,0),0,*m.pt(0,0),R*1.1*m.k); C=lerp(soft(m,a),WHITE,.35*l); z.add_color_stop_rgba(0,*C,.9); z.add_color_stop_rgba(.4,*C,.55+.3*l); z.add_color_stop_rgba(1,*C,.04+.25*l); m.g.set_source(z); m.g.fill()
    beams(m,p); ring(m,p,k=.50); ray(m,p); point(m,p)
@logo("The rays turn behind the ring")
def _(m,p): n=16; spokes(m,p,[TAU*(i+p*1.0)/n-PI/2 for i in range(n)],9.5,29,2.4,.62); beams(m,p,tip=-2.5,tw=1.3); ring(m,p); ray(m,p)

# ==== more depth
@logo("The light threads the ring")
def _(m,p):
    R=dict(r0=9.6,k=.58,skip=None); ray(m,p,-1,END,5.0); ring(m,p,part=lambda a:cos(a)>-.2,**R); ring(m,p,part=lambda a:cos(a)<=-.2,al=.55,**R); beams(m,p,tip=1.5,tw=1.9,base=.2)
@logo("The ring stands in front")
def _(m,p): ray(m,p,0,END,5.0); beams(m,p,tip=1,tw=2.0); ring(m,p,r0=9.6,skip=None); 
@logo("Through two rings")
def _(m,p): beams(m,p); ring(m,p); ray(m,p,17.5,33.0,4.8,a=lambda t:1-.2*t); ring(m,p,r0=5.4,k=.36,w=2.6,X=45,skip=away(30),n=16,h=lambda i,a:(5.2,3.2,4.4,3.0)[i%4]); ray(m,p,56.5,END+2,4.0,a=lambda t:.8-.4*t); point(m,p); point(m,p,2.6,6.5,X=45)
@logo("The ring has a second ring behind")
def _(m,p):
    for i,(dx,al) in enumerate(((7.0,.16),(3.6,.34))): ring(m,p,X=dx,al=al,part=notright,skip=away(60))
    beams(m,p); ring(m,p); ray(m,p); point(m,p)
@logo("The 808 rides on the ray")
def _(m,p):
    beams(m,p); ring(m,p); N=260; P=[]
    for i in range(N+1): x=mix(18.5,END,i/N); e=sum(exp(-((x-h+7)/9.5)**2) for h in heads(p)); P.append((x,-7.6*e*sin(TAU*(x/7.6-p*4))*sm(c01((x-18.5)/5))*sm(c01((END-x)/6))))
    m.path(P); m.g.set_line_width(4.4*m.th*m.k); m.g.set_line_cap(cairo.LINE_CAP_ROUND); m.g.set_line_join(cairo.LINE_JOIN_ROUND); shade(m,18.5,END,cc(m,'C'),lambda t:1-.5*t,p,.45); m.g.stroke(); point(m,p)
@logo("The ray breaks into sparks")
def _(m,p):
    beams(m,p); ring(m,p); ray(m,p,17.5,44,a=lambda t:1-.25*t)
    for i,(x,r) in enumerate(((49,2.0),(53.6,1.7),(57.8,1.45),(61.6,1.2),(65,1.0),(68,.8))): l=lit(x,p,3,9); X,Y=m.pt(x,0); m.g.new_path(); m.g.arc(X,Y,r*(1+.5*l)*m.k,0,TAU); m.g.set_source_rgba(*lerp(cc(m,'C'),WHITE,.6*l),min(1,.75-.07*i+.5*l)); m.g.fill()
    point(m,p)
@logo("Both colors run on in the ray")
def _(m,p): beams(m,p); ring(m,p,part=notright); [ray(m,p,9.8,END,3.0,r,a=lambda t:1-.55*t,Y=s*1.75) for s,r in ((-1,'A'),(1,'B'))]; point(m,p,3.8,9)
@logo("The bars jump when the light hits")
def _(m,p): beams(m,p,tip=-2.5,tw=1.3); ring(m,p,jump=.62,k=.50); ray(m,p,18.5)

HEADS=("A glowing point in the ring","The ring is empty","Rays behind the ring","More depth"); FIRST=1341; OFF=15
OLD5=dict(logos5.L); SENT=((1303,"The point stays inside the ring",OLD5["The point stays inside the ring"]),(1311,"In as two, out as one wide beam",OLD5["In as two, out as one wide beam"]))
T,FPS=4.8,25; NF=int(T*FPS)
def layout(parts,cols,TW,TH,y0=58,hh=36):
    out=[];hs=[]; y=y0; hs.append((16,y+8,globals().get("hd","The ones you sent"))); y+=hh
    for i,(k,n,f) in enumerate(SENT): out.append((6+i*TW,y,n,k,f,True))
    y+=TH
    for q in parts:
        hs.append((16,y+9,HEADS[q])); y+=hh
        for i in range(8): n,f=L[q*8+i]; out.append((6+(i%cols)*TW,y+(i//cols)*TH,n,FIRST+q*8+i,f,False))
        y+=TH*-(-8//cols)
    return out,hs,y+6
def draw(g,t,p,pal,TW,TH,K,Ks):
    x,y,n,k,f,old=t; cy=y+(TH-26)*.5
    for cx,q in ((x+12+53*K,K),(x+TW-14-53*Ks,Ks)):
        m=M(g,cx,cy,q,PAL[pal],.74 if q>1 else 1.05); g.save(); f(small(m,-8 if old else 0,0,1.0),1.0,p) if old else f(small(m,-OFF,0,1.0),p); g.restore()
def base(W,H,Z,title,tiles,hs,TW,TH):
    PW,PH=int(W*Z)//2*2,int(H*Z)//2*2; im=Image.new('RGB',(PW,PH),(3,3,4)); d=ImageDraw.Draw(im); D=logos.F; q=lambda f,z:ImageFont.truetype(D+f,round(z*Z)); fb=q('Inter-SemiBold.otf',14.5); fn=q('Inter-Regular.otf',11.5); fh=q('Inter-Regular.otf',17); d.text((16*Z,13*Z),title,font=q('Inter-Light.otf',26),fill=(240,240,242)); [d.text((x*Z,y*Z),t,font=fh,fill=(222,222,226)) for x,y,t in hs]
    for x,y,n,k,f,o in tiles: d.rounded_rectangle([v*Z for v in (x+3,y+3,x+TW-4,y+TH-4)],10*Z,fill=(8,8,9)); d.text(((x+13)*Z,(y+TH-29)*Z),str(k),font=fb,fill=(245,245,247)); d.text(((x+55)*Z,(y+TH-26)*Z),n,font=fn,fill=(150,150,156))
    return im
def movie(pal,title,parts,out,Z=1.25,TW=318,TH=148,K=2.02,Ks=.60):
    tiles,hs,H=layout(parts,4,TW,TH); W=4*TW+12; im=base(W,H,Z,title,tiles,hs,TW,TH); PW,PH=im.size; raw=im.convert('RGBA').tobytes('raw','BGRA'); mp=out[:-4]+'.mkv'; pr=subprocess.Popen(['ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','bgra','-s',f'{PW}x{PH}','-r',str(FPS),'-i','-','-c:v','ffv1',mp],stdin=subprocess.PIPE)
    for k in range(NF):
        buf=bytearray(raw); sf=cairo.ImageSurface.create_for_data(buf,cairo.FORMAT_RGB24,PW,PH,PW*4); g=cairo.Context(sf); g.scale(Z,Z); [draw(g,t,k/NF,pal,TW,TH,K,Ks) for t in tiles]; sf.flush(); pr.stdin.write(bytes(buf))
    pr.stdin.close(); pr.wait(); return mp
def still(pal,title,out,Z=2.6,TW=318,TH=148,p=.40):
    tiles,hs,H=layout((0,1,2,3),4,TW,TH); im=base(4*TW+12,H,Z,title,tiles,hs,TW,TH); PW,PH=im.size; buf=bytearray(im.convert('RGBA').tobytes('raw','BGRA')); sf=cairo.ImageSurface.create_for_data(buf,cairo.FORMAT_RGB24,PW,PH,PW*4); g=cairo.Context(sf); g.scale(Z,Z); [draw(g,t,p,pal,TW,TH,2.02,.60) for t in tiles]; sf.flush(); im=Image.frombuffer('RGBA',(PW,PH),bytes(buf),'raw','BGRA',0,1).convert('RGB'); im.save(out); print(out,im.size,len(L))
if __name__=='__main__':
    O,what=sys.argv[1:3]; TT={'three':'Red, blue and purple','purple':'Only purple'}
    if what=='still': [still(k,t,f'{O}/Logo round 6 {t.replace(",","").lower()}.png') for k,t in TT.items()]
    else: print(movie(sys.argv[3],TT[sys.argv[3]],((0,1),(2,3))[int(sys.argv[4])],sys.argv[5]))
