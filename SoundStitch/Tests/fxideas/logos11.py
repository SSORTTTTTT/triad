# Sound Stitch, round 10: only purple, only the big ring. A star that bursts out like an explosion and glows on; very many fine rays in the beam; the dust comes out of the beam itself and plumes past its end
import sys, math, random, logos6, logos7, logos10
from logos10 import *
L=[]
def logo(name):
    def d(f): L.append((name,f)); return f
    return d
random.seed(5); Q=[tuple(random.random() for _ in range(9)) for _ in range(1500)]
TAIL=150
def go11(): RUN[0]=AX[0]-14; RUN[1]=AX[1]+TAIL
def tau(p): return head(p)+5.0
def boom(m,p,n=300,w=.25,r1=36,nl=48,rl=53,wl=.40,left=36,right=11,glow_=46.0,flash=1.0,amt=.32,tall=.10):    # it shoots out, runs over a little, glows on, fades
    t=tau(p)
    if t<=0: return
    out=1-(1-c01(t/13.0))**3; over=1+.15*exp(-((t-13)/9.0)**2); fade=exp(-(max(0,t-14)/glow_)**1.7)
    if fade<.02: return
    s=swell(p,amt); fl=exp(-(t/11.0))*c01(t/2.0)*flash
    if fl>.02: glow(m,0,0,44*(.4+.6*out),lerp(cc(m,'C'),WHITE,.45),.62*fl)
    for N,W,R0,lens,k0 in ((n,w,r1,None,0),(nl,wl,rl,(1.0,.72,.90,.66,.96,.78,.86,.70),700)):
        for i in range(N):
            r=Q[(k0+i)%1500]; a=TAU*(i+.5+.6*(r[0]-.5))/N-PI/2; d1=abs((a-PI+PI)%TAU-PI)*180/PI; d2=abs((a+PI)%TAU-PI)*180/PI; k=lens[i%8] if lens else .52+.50*r[1]**1.3
            R=R0*(1+tall*abs(sin(a))**1.5)*k*out*over*(.80+.20*fade)*(1+.06*sin(TAU*(9*p+r[2])))
            if d1<left: R=min(R,8.4*s)
            if d2<right: R=min(R,9.8*s)
            e=c01(out*1.2)*fade; spike(m,a,R,W*(.7+.7*r[2])*(1 if m.k>1 else 1.4),soft(m,a),min(1,e*(.62+.38*r[3])),.62*(.35+.65*fade))
def heart(m,p,r=3.5,halo=14,glow_=46.0):
    t=tau(p)
    if t<=0: return
    e=(1-(1-c01(t/10.0))**2)*exp(-(max(0,t-14)/glow_)**1.7); C=cc(m,'C')
    if e<.02: return
    glow(m,0,0,halo*(.5+.5*e),lerp(C,WHITE,.35*e),.90*e); glow(m,0,0,r*2.2*(.5+.5*e),lerp(C,WHITE,e),.85*e); g=m.g; x,y=m.pt(0,0); g.new_path(); g.arc(x,y,r*(.3+.7*e)*m.k,0,TAU); g.set_source_rgba(*lerp(C,WHITE,.92*e),e); g.fill()
H1=12.5
def plume(m,p,n=700,size=.42,x0=24,wide=1.0,reach=38,al=1.0,life=1.0,late=0.0):      # dust that is in the beam, all over it; it drifts to the end and spreads out past it
    x=head(p); g=m.g; big=m.k>1
    for i in range(n):
        if not big and i%3: continue
        r=Q[i%1500]; s0=mix(x0,AX[1]+1,r[0]**.72); hb=s0+3+20*r[1]*r[1]+late; t=(x-hb)/((76+58*r[2])*life)
        if t<=0 or t>=1: continue
        go_=1-(1-t)**1.9; X=s0+(12+reach*1.35*r[3]**.85+.42*(AX[1]-s0))*go_; u=(r[4]+Q[(i*7+311)%1500][4]+.9*(r[4]-.5)-1)*1.02; past=(max(0,X-AX[1]*.80)/34.0)**1.25; H=cone_h(min(X,AX[1]+40),H1); Y=u*H*(.94+wide*.74*past*(1+.5*r[5]))+(1.5+3.8*min(1.4,past)*wide)*sin(TAU*(r[6]+.85*t))*min(1,t*2.4)
        A=min(1,t*7)*min(1,(1-t)/.70)**1.15*(.55+.45*r[7])*(.76+.24*sin(TAU*(r[6]+7*t)))*al*(1 if s0>30 else .8); R=size*(.40+1.15*r[8]**3)*(1-.2*t)*(1 if big else 1.6); c=lerp(lerp(cc(m,'C'),cc(m,'A'),.35+.65*r[5]),WHITE,.30)
        if R>size*1.05 and big: glow(m,X,Y,R*5.0,c,A*.42)
        px,py=m.pt(X,Y); g.new_path(); g.arc(px,py,R*m.k,0,TAU); g.set_source_rgba(*c,A); g.fill()
def billow(m,p,n=38,al=.150,wide=1.0,reach=40,late=0.0):               # soft clouds that roll out of the end of the beam
    x=head(p)
    for i in range(n):
        r=Q[1200+i]; s0=mix(34,AX[1],r[0]**.7); t=(x-(s0+6+22*r[1]+late))/(104+40*r[2])
        if 0<t<1: go_=1-(1-t)**1.8; X=s0+(12+reach*r[3])*go_; past=max(0,X-AX[1]*.84)/30.0; H=cone_h(min(X,AX[1]+34),H1); Y=(2*r[4]-1)*H*(.62+wide*.55*past); glow(m,X,Y,(5.5+9*t+6*past*wide)*(.75+.6*r[5]),lerp(cc(m,'C'),cc(m,'A'),.55*r[6]),al*min(1,t*5)*min(1,(1-t)/.75)**1.2)
def fine(m,p): inray(m,p,n=32,w=.34,al=.15,hit=.80)
def G(m,p,over=None,**b):
    go11(); S(m,p,lambda m:boom(m,p,**b),amt=.32,inner=lambda m:(fine(m,p),over(m) if over else None),mids=lambda m:heart(m,p,glow_=b.get('glow_',46.0)))

STARS=(("Long rays, many thin ones",dict()),("Very many, very thin rays",dict(n=640,w=.17,nl=34,rl=54,wl=.34)),("Taller",dict(n=340,nl=54,rl=54,tall=.30)),
 ("The largest explosion",dict(n=440,nl=74,rl=59,r1=42,flash=1.6,glow_=50.0)),("The star glows on longest",dict(n=320,nl=44,rl=54,glow_=80.0)))
DUST=(("Fine dust",lambda m,p:plume(m,p,760,wide=.62)),("Very much, very fine dust, wide",lambda m,p:plume(m,p,1450,size=.31,wide=1.05,reach=44)),("Dust and soft clouds",lambda m,p:(billow(m,p,wide=.7),plume(m,p,680,wide=.62))),
 ("The most dust, wide, with clouds",lambda m,p:(billow(m,p,44,wide=1.0),plume(m,p,1100,size=.38,wide=.95,reach=44))),("Dust only out of the end",lambda m,p:(billow(m,p,40,wide=1.2,reach=48,late=6),plume(m,p,950,size=.36,x0=60,wide=1.15,reach=50))))
for (sn,kw),(dn,du) in zip(STARS,DUST):
    L.append((sn,(lambda kw:lambda m,p:G(m,p,**kw))(kw))); L.append((dn,(lambda kw,du:lambda m,p:G(m,p,lambda m:du(m,p),**kw))(kw,du)))

FIRST=1469; T,FPS=5.6,25; NF=int(T*FPS); TW,TH=600,318; K=2.42; Ks=.58
def lay(cols=2,y0=58): return [(6+(i%cols)*TW,y0+(i//cols)*TH,n,FIRST+i,f) for i,(n,f) in enumerate(L)]
def one(g,f,cx,cy,q,p): g.save(); f(small(M(g,cx,cy,q,PAL['purple'],.74 if q>1 else 1.05),-30,0,1.0),p); g.restore()
def base_(W,H,Z,title,tiles,TH_=TH):
    PW,PH=int(W*Z)//2*2,int(H*Z)//2*2; im=Image.new('RGB',(PW,PH),(3,3,4)); d=ImageDraw.Draw(im); D=logos.F; q=lambda f,z:ImageFont.truetype(D+f,round(z*Z)); d.text((16*Z,13*Z),title,font=q('Inter-Light.otf',26),fill=(240,240,242))
    for x,y,n,k,f in tiles: d.rounded_rectangle([v*Z for v in (x+3,y+3,x+TW-4,y+TH_-4)],12*Z,fill=(8,8,9)); d.text(((x+16)*Z,(y+TH_-33)*Z),str(k),font=q('Inter-SemiBold.otf',17),fill=(245,245,247)); d.text(((x+66)*Z,(y+TH_-30)*Z),n,font=q('Inter-Regular.otf',14),fill=(150,150,156))
    return im
def surf(im): PW,PH=im.size; b=bytearray(im.convert('RGBA').tobytes('raw','BGRA')); return b,PW,PH
at11=lambda x:(x-(AX[0]-14))/(AX[1]+TAIL-AX[0]+14)
def film(out,Z=1.1):
    tiles=lay(); W,H=2*TW+12,58+5*TH+6; raw,PW,PH=surf(base_(W,H,Z,'Without dust on the left, with dust on the right',tiles)); raw=bytes(raw); mp=out[:-4]+'.mkv'; pr=subprocess.Popen(['ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','bgra','-s',f'{PW}x{PH}','-r',str(FPS),'-i','-','-c:v','ffv1',mp],stdin=subprocess.PIPE)
    for k in range(NF):
        b=bytearray(raw); sf=cairo.ImageSurface.create_for_data(b,cairo.FORMAT_RGB24,PW,PH,PW*4); g=cairo.Context(sf); g.scale(Z,Z)
        for x,y,n,_,f in tiles: one(g,f,x+232,y+(TH-26)*.5,K,k/NF); one(g,f,x+TW-68,y+(TH-26)*.5,Ks,k/NF)
        sf.flush(); pr.stdin.write(bytes(b))
    pr.stdin.close(); pr.wait(); print(mp)
def still11(out,Z=1.7):      # left: the star; right: the dust after it
    tiles=lay(); W,H=2*TW+12,58+5*TH+6; im=base_(W,H,Z,'Without dust on the left, with dust on the right',tiles); b,PW,PH=surf(im); sf=cairo.ImageSurface.create_for_data(b,cairo.FORMAT_RGB24,PW,PH,PW*4); g=cairo.Context(sf); g.scale(Z,Z)
    for i,(x,y,n,_,f) in enumerate(tiles):
        u=at11(9 if i%2==0 else 90); one(g,f,x+232,y+(TH-26)*.5,K,u); one(g,f,x+TW-68,y+(TH-26)*.5,Ks,u)
    sf.flush(); im=Image.frombuffer('RGBA',(PW,PH),bytes(b),'raw','BGRA',0,1).convert('RGB'); im.save(out); print(out,im.size)
if __name__=='__main__':
    go11()
    if sys.argv[1]=='still': still11(sys.argv[2])
    elif sys.argv[1]=='sheet':
        U=[at11(x) for x in (0,9,34,62,84,104,130)]; sf=cairo.ImageSurface(cairo.FORMAT_RGB24,7*330,3*200); g=cairo.Context(sf)
        for r,i in enumerate((3,5,7)):
            for j,u in enumerate(U): one(g,L[i][1],j*330+165,r*200+100,1.95,u)
        sf.write_to_png(sys.argv[2])
    else: film(sys.argv[2])
