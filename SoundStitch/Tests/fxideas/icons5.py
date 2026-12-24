# V11 icon round 5: Saturation (81-100, close to 66 and 67), Distortion (21-40, from its animation) and Flanger (61-80, from its animation); the approved sheet.
from icons4 import *
import icons as I, icons2 as I2, icons3 as I3, icons4 as I4
Z = {}
# ---------------------------------------------------------------- saturation: a fine dot plate with hot spots
def hot(bs, n=9, g=2.45, r0=.42, r1=.86, hexa_=False, shape=None, lo=14, k=1.15, sq=False, size=True, alpha=True):
    o = []; h = (n-1)/2
    for j in range(n):
        for i in range(n+(1 if hexa_ and j % 2 else 0)):
            x, y = 12+g*(i-h)-(g/2 if hexa_ and j % 2 else 0), 12+(g*.88 if hexa_ else g)*(j-h)
            if shape and not shape(x, y): continue
            v = min(1, k*sum(exp(-((x-A)**2+(y-B)**2)/(r*r)) for A, B, r in bs)); r_ = r0+r1*(v if size else .7)
            o.append(('e%d' % (max(lo, int(100*v**.85)) if alpha else 100), box(x-r_, y-r_, 2*r_, 2*r_, .25) if sq else c(x, y, r_)))
    return o
round_ = lambda x, y: (x-12)**2+(y-12)**2 < 112
F5 = [(5.4, 7.4, 2.9), (12.6, 15.6, 3), (18.6, 6, 2.7), (4.6, 18.4, 2.5), (19.4, 17.8, 2.8)]
Z['Saturation'] = [
 hot([(8, 8.2, 4.3), (16.2, 16, 4.7)]),
 hot(F5),
 hot([(6, 6.4, 3.4), (17.4, 9.4, 3.8), (9, 17.6, 3.8)]),
 hot([(7.4, 12, 4.2), (16.8, 12, 4.2)]),
 hot([(12, 6.4, 4), (12, 17.6, 4.2)]),
 hot([(8, 8.2, 4.4), (16.2, 15.8, 4.6)], 7, 3.15, .55, 1.05),
 hot([(6, 6, 3.4), (18, 8.4, 3.4), (9.4, 17.6, 3.8)], 7, 3.15, .55, 1.05),
 hot([(8, 8.4, 4.4), (16.4, 15.8, 4.6)], 9, 2.55, .42, .9, True),
 hot([(6.6, 7, 3.6), (17.6, 9.6, 3.6), (10.4, 17.4, 3.9)], 9, 2.55, .42, .9, True),
 hot([(8, 8.4, 4.2), (15.8, 15.8, 4.4)], 9, 2.45, shape=round_),
 hot([(12, 12, 6)], 9, 2.45),
 hot([(8.4, 14.4, 6.2), (18.4, 6, 3)], 9, 2.45),
 hot([(5.4, 5.4, 3), (18.6, 5.4, 3), (5.4, 18.6, 3), (18.6, 18.6, 3)]),
 hot([(4.6, 18.6, 3.4), (12, 12, 3.8), (19.4, 5.4, 3.4)]),
 hot([(8, 8.2, 4.3), (16.2, 16, 4.7)], alpha=False, r0=.24, r1=1.02),
 hot([(8, 8.2, 4.3), (16.2, 16, 4.7)], size=False),
 hot([(8, 8.2, 4.3), (16.2, 16, 4.7)], sq=True, r0=.5, r1=.55),
 hot([(7.6, 8, 4), (16.4, 16.2, 4.4)], 11, 2, .32, .72),
 hot([(4.6, 21, 5.4), (17.4, 8.4, 4)], 9, 2.45),
 hot([(12, 21.6, 7.4), (8, 8.6, 2.7), (16.4, 6, 2.3)], 9, 2.45)]
# ---------------------------------------------------------------- distortion: jagged ranges on the floor and the ceiling, coming at you
def jl(sd, n, x0, x1, y, A, s=1):           # a jagged line; s = which way the peaks point (1 = up)
    rnd = random.Random(sd); return [(x0+(x1-x0)*i/n, y-s*A*((.45+.55*rnd.random()) if i % 2 else .25*rnd.random())) for i in range(n+1)]
J = lambda *a_, **k: poly(jl(*a_, **k))
def fillj(pts, base): return poly([(pts[0][0], base)]+pts+[(pts[-1][0], base)], 1)
bars_j = lambda hs_, s, base, x0=2.6, dx=2.7: ''.join(L(x0+dx*i, base, x0+dx*i, base-s*h) for i, h in enumerate(hs_))
Z['Distortion'] = [
 [J(4, 8, 2, 22, 21, 6), J(9, 8, 2, 22, 3, 6, s=-1), a(45, J(7, 8, 4, 20, 15.4, 3.2), J(12, 8, 4, 20, 8.6, 3.2, s=-1))],
 [J(4, 8, 1.6, 22.4, 21.6, 5.4), a(62, J(5, 8, 3.4, 20.6, 16.8, 3.6)), a(32, J(6, 8, 5.4, 18.6, 13.6, 2)), J(9, 8, 1.6, 22.4, 2.4, 5.4, s=-1), a(62, J(10, 8, 3.4, 20.6, 7.2, 3.6, s=-1)), a(32, J(11, 8, 5.4, 18.6, 10.4, 2, s=-1))],
 [b(fillj(jl(4, 8, 2, 22, 18, 7), 22), fillj(jl(9, 8, 2, 22, 6, 7, s=-1), 2))],
 [L(2, 19, 5, 10, 8, 17, 12, 7.4, 15.4, 17.4, 18.6, 11, 22, 19) if False else L(2, 21, 5.4, 13.6, 8.6, 19, 12, 12.6, 15.4, 19.4, 18.8, 14.4, 22, 21), L(2, 3, 5.4, 9.4, 8.6, 5, 12, 10.6, 15.4, 4.6, 18.8, 9.8, 22, 3)],
 [e(34, fillj(jl(7, 8, 2, 22, 15.4, 5), 22), fillj(jl(12, 8, 2, 22, 8.6, 5, s=-1), 2)), b(fillj(jl(4, 6, 2, 22, 20.6, 6), 22), fillj(jl(9, 6, 2, 22, 3.4, 6, s=-1), 2))],
 [J(4, 8, 2, 22, 21, 7), a(62, J(5, 8, 2, 22, 15.4, 6)), a(32, J(6, 8, 2, 22, 9.6, 5))],
 [L(2, 12, 22, 12), J(4, 8, 3, 21, 20.6, 5.4), J(9, 8, 3, 21, 3.4, 5.4, s=-1)],
 [L(9.4, 12.8, 10.8, 11.6, 12, 12.8, 13.2, 11.6, 14.6, 12.8) if False else a(38, L(8.6, 14, 10.4, 12.6, 12, 14, 13.6, 12.6, 15.4, 14)+L(8.6, 10, 10.4, 11.4, 12, 10, 13.6, 11.4, 15.4, 10)), a(66, L(5.4, 17.4, 8.8, 14.6, 12, 17.4, 15.2, 14.6, 18.6, 17.4)+L(5.4, 6.6, 8.8, 9.4, 12, 6.6, 15.2, 9.4, 18.6, 6.6)), L(1.8, 21.8, 7, 17.4, 12, 21.8, 17, 17.4, 22.2, 21.8)+L(1.8, 2.2, 7, 6.6, 12, 2.2, 17, 6.6, 22.2, 2.2)],
 [b(poly([(2, 2), (7, 2), (4.5, 13)], 1)+poly([(8.6, 2), (15.4, 2), (12, 11)], 1)+poly([(17, 2), (22, 2), (19.5, 13)], 1)+poly([(5.4, 22), (11, 22), (8.2, 12)], 1)+poly([(13, 22), (18.6, 22), (15.8, 12)], 1))],
 [b(poly([(2, 2), (22, 2), (22, 9), (18.6, 12.4), (15.6, 6.6), (12.4, 13), (9, 7), (6, 11.4), (2, 7)], 1)+poly([(2, 22), (22, 22), (22, 12.4), (18.6, 16), (15.6, 10.4), (12.4, 17), (9, 11), (6, 15), (2, 10.6)], 1))],
 [box(2.4, 2.4, 19.2, 19.2, 2.4), L(4.6, 17.6, 7.6, 13.6, 10, 17, 13, 12.6, 16, 17.4, 19.4, 14), a(55, L(4.6, 6.4, 7.6, 10, 10, 7, 13, 10.4, 16, 6.4, 19.4, 9.4))],
 [bars_j((4, 7.6, 3, 6, 8.4, 3.4, 7, 5), 1, 21.4), a(55, bars_j((7, 3.4, 6.4, 3, 5, 8, 3.6, 6), -1, 2.6))],
 [P(lambda u: (2+20*u, 12-7*(sin(T*2*u) if u < .5 else tri(4*u+.25)*(.7+.5*sin(37*u))*-1)), 60)] if False else [W(lambda u: 12-6*sin(T*u), 2, 11, 30)+L(11, 12, 12.6, 3.4, 14.2, 18, 15.6, 6.4, 17.2, 21, 18.8, 8, 20.4, 16, 22, 11)],
 [poly([pol(10.4 if i % 2 else (4.6 if i % 4 else 6), 360*i/18) for i in range(18)], 1)],
 [b(poly([(3, 3), (11.4, 3), (8, 11), (3, 9.4)], 1)+poly([(14, 2.4), (21.6, 4), (20, 11), (11, 10)], 1)+poly([(2.4, 12), (9, 13.6), (11.4, 21.6), (3.4, 20.4)], 1)+poly([(12, 13), (20.4, 14), (21.4, 21), (14.6, 21.4)], 1))],
 [poly([pol((9.8 if i % 2 else 7.6), 360*i/16) for i in range(16)], 1), a(60, poly([pol((6.6 if i % 2 else 4.8), 360*i/12+9) for i in range(12)], 1)), a(32, poly([pol((3.6 if i % 2 else 2.2), 360*i/8) for i in range(8)], 1))],
 [L(2, 7, 7, 3, 12, 7, 17, 3, 22, 7), a(100, L(2, 13.4, 5, 8.4, 7.4, 13.4, 10.4, 8.6, 13.4, 13.4, 16.4, 8.4, 19.4, 13.4, 22, 9)), L(2, 20.6, 3.8, 14.4, 5.6, 21.6, 7.6, 15, 9.6, 21, 11.4, 14.4, 13.4, 21.6, 15.4, 15, 17.4, 21, 19.4, 14.4, 22, 20.6)],
 [a(40, W(S(1, 0, 6))), L(2, 12, 3.4, 5, 5, 9.4, 7, 3, 9, 9.6, 10.6, 6.6, 12, 13, 13.6, 16, 15.2, 13.6, 17, 21, 19, 14.6, 20.6, 18, 22, 11.4)],
 [b(''.join(box(x, y, w_, 2.6, .6) for x, y, w_ in ((3, 2.6, 13), (7.4, 6.6, 14), (2, 10.6, 11), (10, 14.6, 12), (4, 18.6, 13)))), e(36, box(17.4, 2.6, 4, 2.6, .6)+box(2, 6.6, 3.6, 2.6, .6)+box(15, 10.6, 6, 2.6, .6)+box(2.6, 14.6, 5.6, 2.6, .6)+box(18.6, 18.6, 3.4, 2.6, .6))],
 [w(L(2.6, 13, 5.4, 9, 8, 15.6, 11, 3.4, 14, 20.6, 16.8, 8.6, 19, 14, 21.4, 11.4))]]
# ---------------------------------------------------------------- flanger: bent ribbons with bands of light pouring down
bd = lambda v, A=2.6, k=.9, ph=.05: A*sin(T*(k*v+ph))
def rbn(x, wd, f=bd, y0=2, y1=22, n=30, v0=0, v1=1): L_ = [(x+f(v0+(v1-v0)*i/n), y0+(y1-y0)*(v0+(v1-v0)*i/n)) for i in range(n+1)]; return poly(L_+[(X+wd, Y) for X, Y in reversed(L_)], 1)
def lightr(xs, wd, f=bd, seg=10, sl=.12, k=1.1, pw=1.5, lo=20): return [('e%d' % int(lo+(100-lo)*(.5+.5*cos(T*((s+.5)/seg*k-sl*i)))**pw), rbn(x, wd, f, n=4, v0=s/seg, v1=(s+1.0)/seg)) for i, x in enumerate(xs) for s in range(seg)]
X4 = (3.4, 7.9, 12.4, 16.9); wst = lambda x0, q=.62: (lambda v: (x0-12)*(-q*bel(v, .5, .24)))
Z['Flanger'] = [
 lightr(X4, 3),
 lightr((3, 6.6, 10.2, 13.8, 17.4), 2.1, sl=.16),
 [b(''.join(rbn(x, 2.8) for x in X4))],
 [('e%d' % v, rbn(x, 2.8)) for x, v in zip(X4, (100, 42, 100, 42))],
 [('e%d' % v, rbn(x, 2.8)) for x, v in zip(X4, (100, 70, 44, 22))],
 lightr(X4, 3, seg=10, sl=0, k=.55, pw=1.2),
 lightr(X4, 3, lambda v: 2.6*sin(T*(.9*v+.05))-4*(v-.5), sl=.12),
 [e(100, ''.join(poly([(12+s*(x+2.4*sin(T*(.9*i/30-.25))+2.4), 2+20*i/30) for i in range(31)]+[(12+s*(x+wd+2.4*sin(T*(.9*i/30-.25))+2.4), 2+20*i/30) for i in range(30, -1, -1)], 1) for s in (1, -1) for x, wd in ((.4, 1.8),))), e(48, ''.join(poly([(12+s*(3.7+2.4*sin(T*(.9*i/30-.25))+2.4), 2+20*i/30) for i in range(31)]+[(12+s*(5.5+2.4*sin(T*(.9*i/30-.25))+2.4), 2+20*i/30) for i in range(30, -1, -1)], 1) for s in (1, -1)))],
 [('a%d' % v, P(lambda u, x=x: (x+wst(x)(u), 2.4+19.2*u), 40)) for x, v in ((3, 48), (7.5, 100), (12, 100), (16.5, 100), (21, 48))],
 [('e%d' % v, poly([(x+(x-12)*(-.62*bel(i/30, .5, .24))-1.1, 2+20*i/30) for i in range(31)]+[(x+(x-12)*(-.62*bel(i/30, .5, .24))+1.1, 2+20*i/30) for i in range(30, -1, -1)], 1)) for x, v in ((3.2, 42), (9, 100), (15, 100), (20.8, 42))],
 [('a%d' % v, P(lambda u, x=x: (x+bd(u, 2.4), 2.4+19.2*u), 40)) for x, v in ((4.4, 100), (8.2, 62), (12, 100), (15.8, 62), (19.6, 100))],
 [('a%d' % int(24+76*(.5+.5*cos(T*(s/8*1.1-.14*i)))**1.4), P(lambda u, x=x, s=s: (x+bd((s+u)/8, 2.4), 2.4+19.2*(s+u)/8), 6)) for i, x in enumerate((4.4, 8.2, 12, 15.8, 19.6)) for s in range(8)],
 [e(100, rbn(7.6, 6.4, lambda v: 3*sin(T*(.9*v+.05)))), e(48, rbn(3.4, 2.2, lambda v: 3*sin(T*(.9*v+.05)))+rbn(16, 2.2, lambda v: 3*sin(T*(.9*v+.05))))],
 [e(100, ''.join(rbn(x, 4.2, lambda v: bd(v, 2.2), v0=s/5, v1=(s+1)/5, n=6) for i, x in enumerate((2.6, 6.8, 11, 15.2)) for s in range(5) if (i+s) % 2 == 0)), e(26, ''.join(rbn(x, 4.2, lambda v: bd(v, 2.2), v0=s/5, v1=(s+1)/5, n=6) for i, x in enumerate((2.6, 6.8, 11, 15.2)) for s in range(5) if (i+s) % 2))],
 [('a%d' % v, ''.join(P(lambda u, x=x, s=s: (x+bd(s+.17*u, 2.4), 2.4+19.2*(s+.17*u)), 6) for x, o in ((4.4, 0), (8.2, .1), (12, .2), (15.8, .06), (19.6, .16)) for s in (o,))) for v in (100,)]+[a(55, ''.join(P(lambda u, x=x, s=s: (x+bd(s+.17*u, 2.4), 2.4+19.2*(s+.17*u)), 6) for x, o in ((4.4, .33), (8.2, .43), (12, .53), (15.8, .39), (19.6, .49)) for s in (o,))), a(28, ''.join(P(lambda u, x=x, s=s: (x+bd(s+.17*u, 2.4), 2.4+19.2*(s+.17*u)), 6) for x, o in ((4.4, .66), (8.2, .76), (12, .83), (15.8, .72), (19.6, .82)) for s in (o,)))],
 [('e%d' % int(24+76*(.5+.5*cos(T*(j/7*1.1-.14*i)))**1.4), c(x+bd(j/7, 2.4), 2.8+18.4*j/7, .7+.8*(.5+.5*cos(T*(j/7*1.1-.14*i))))) for i, x in enumerate((4.4, 8.2, 12, 15.8, 19.6)) for j in range(8)],
 [('e%d' % v, poly([(12+s*(k0+(k1-k0)*(i/30)**1.4)*(1+.28*sin(T*(1.1*i/30))), 2+20*i/30) for i in range(31)]+[(12+s*(k0+.62+(k1+2.4-k0-.62)*(i/30)**1.4)*(1+.28*sin(T*(1.1*i/30))), 2+20*i/30) for i in range(30, -1, -1)], 1)) for s in (1, -1) for k0, k1, v in ((.3, 1.2, 100), (1.6, 5.4, 48))],
 [('a%d' % v, W(lambda u, j=j, s=s: 12+s*(j*3.1)*(1-.62*bel(u, .5, .24)), 2, 22)) for j, v in ((1, 100), (3, 100), (2, 42)) for s in (1, -1)],
 [('a%d' % v, P(lambda u, x=x, A=A: (x+A*sin(T*(.9*u+.05)), 2.4+19.2*u), 40)) for x, A, v in ((3.6, .3, 36), (7.6, 1.1, 58), (12, 2, 78), (17.4, 3.2, 100))],
 lightr((2.6, 7.4, 12.2, 17), 3.7, sl=.13, pw=1.1, lo=12)]
# ---------------------------------------------------------------- multiband: the approved compressor, three in a row
def comp3(sp=1.82, gap=2.45, wd=1.12, body=(4.9, 4.5, 3.1, 1.7), tip=(9.8, 6.6, 0, 0)):
    n = len(body); x = 12-(3*(n-1)*sp+2*gap)/2; o = t_ = ''
    for g in range(3):
        for i in range(n):
            o += box(x-wd/2, 12-body[i], wd, 2*body[i], wd*.45)
            if tip[i]: t_ += box(x-wd/2, 12-tip[i], wd, tip[i]-body[i]+.5, wd*.45)+box(x-wd/2, 11.5+body[i], wd, tip[i]-body[i]+.5, wd*.45)
            x += sp if i < n-1 else gap
    return [e(38, t_), b(o)]
keep5 = {'Saturation': [66, 67], 'Distortion': [], 'Flanger': [51, 52]}
approved5 = [('Splitter L/H', I3.approved[0][1]), ('Splitter L/M/H', I3.approved[1][1]), ('Filter', I4.Q['Filter'][8]), ('EQ', I3.approved[2][1]), ('Compressor', I4.Q['Compressor'][19]), ('Multiband', comp3()),
             ('Saturation', Z['Saturation'][1]), ('Distortion', Z['Distortion'][1]), ('Clipper', I4.Q['Clipper'][0]), ('Waveshaper', I3.R['Waveshaper'][7]), ('Chorus', I4.Q['Chorus'][12]), ('Flanger', Z['Flanger'][1]), ('Phaser', I3.R['Phaser'][0]), ('Hyper / Dimension', I3.R['Hyper Dimension'][7]), ('Bode', I3.R['Bode'][0]),
             ('Delay', I3.R['Delay'][11]), ('Reverb', I4.Q['Reverb'][8]), ('Convolve', I4.Q['Convolve'][10]), ('Utility', I3.approved[3][1])]
if __name__ == '__main__':
    with open(sys.argv[1], 'w') as f:
        for n in ('Saturation', 'Distortion', 'Flanger'):
            assert len(Z[n]) == 20, (n, len(Z[n]))
            for k in keep5[n]: out(f, n, k, 1, I4.Q[n][k-61] if k > 60 else I3.R[n][k-41])
            for i, ic in enumerate(Z[n]): out(f, n, {'Saturation': 81, 'Distortion': 21, 'Flanger': 61}[n]+i, 0, ic)
        for nm, ic in approved5: out(f, 'Approved icons', nm, 0, ic)
    with open('/tmp/approved_icons.txt', 'w') as f:
        for nm, ic in approved5: f.write(nm+'\t'+';'.join(q_+'|'+p for q_, p in [(('s', l) if isinstance(l, str) else l) for l in ic] if p)+'\n')
    print('ok')
