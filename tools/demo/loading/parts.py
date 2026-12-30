# Python 3 + numpy, OpenCV, Pillow, tools/demo/loading/parts.py, dipanggil oleh ../demo_loading.py.
# Bahagian gambar yang dilukis sendiri: cahaya lampu motor, dinding, tulisan papan LED, papan litar. Semua ditulis ke folder a/.
import math, pathlib, random
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont
W, H = 2532, 1170
FT = str(pathlib.Path(__file__).resolve().parents[3] / 'source/ui/mcui/f/tektur900y.ttf')


def beam():
    """light of the headlight: haze in the air + the round pool it throws on the wall"""
    q = 4; w, h = W//q, H//q; y, x = np.mgrid[0:h, 0:w].astype(np.float32); ox, oy = 1104/q, 286/q
    dx, dy = x-ox, y-oy; r = np.hypot(dx, dy); a = np.arctan2(dy, dx)
    core = np.exp(-((a-.150)/.20)**2)*np.exp(-r/(1500/q))*(1/(1+np.exp(-(r-18)/5)))*(dx > 0)
    thin = np.exp(-((a-.135)/.075)**2)*np.exp(-r/(700/q))*(dx > 0)
    lamp = np.exp(-(r/(46/q))**2)+.42*np.exp(-(r/(130/q))**1.3); flare = .5*np.exp(-np.abs(dy)/(5/q))*np.exp(-np.abs(dx)/(210/q))
    i = np.clip(.30*core+.22*thin+lamp+flare, 0, 1); i = cv2.GaussianBlur(i, (0, 0), 1.2)
    im = np.zeros((h, w, 4), np.uint8); im[..., :3] = (255, 236, 236); im[..., 3] = (i*255).astype(np.uint8)
    Image.fromarray(im).resize((W, H), Image.BICUBIC).save('a/beam.png')
    g = np.random.default_rng(3); n = sum(cv2.resize(g.random((H//s+2, W//s+2)).astype(np.float32), (W, H), interpolation=cv2.INTER_CUBIC)*k for s, k in ((220, .5), (70, .25), (18, .15), (4, .10)))
    n = cv2.resize(n, (W, H)); wall = .55+.9*(n-.5)
    for sx in range(1550, W, 310): wall[:, sx:sx+5] *= .25; wall[:, sx+5:sx+8] *= 1.35
    for sy in (212, 742): wall[sy:sy+5] *= .25; wall[sy+5:sy+8] *= 1.35
    for sx in range(1550, W, 310):
        for sy in (242, 712, 772): cv2.circle(wall, (sx+34, sy), 7, .3, -1); cv2.circle(wall, (sx+276, sy), 7, .3, -1)
    Y, X = np.mgrid[0:H, 0:W].astype(np.float32); pool = np.exp(-(((X-1940)/760)**2+((Y-515)/430)**2)**1.25); pool *= 1/(1+np.exp((Y-880)/10))*np.clip((X-1470)/330, 0, 1)**1.5
    im = np.zeros((H, W, 4), np.uint8); v = np.clip(wall, 0, 1.6)*pool; im[..., 0] = im[..., 1] = im[..., 2] = 255; im[..., 1] = im[..., 2] = 214; im[..., 3] = np.clip(v*46, 0, 255)
    Image.fromarray(im).save('a/wall.png')


F5 = {'A': '01110 10001 10001 11111 10001 10001 10001', 'D': '11110 10001 10001 10001 10001 10001 11110', 'G': '01110 10001 10000 10111 10001 10001 01110', 'I': '01110 00100 00100 00100 00100 00100 01110', 'L': '10000 10000 10000 10000 10000 10000 11111',
      'M': '10001 11011 10101 10101 10001 10001 10001', 'N': '10001 11001 10101 10011 10001 10001 10001', 'O': '01110 10001 10001 10001 10001 10001 01110', 'P': '11110 10001 10001 11110 10000 10000 10000', '6': '01110 10000 10000 11110 10001 10001 01110', '4': '00010 00110 01010 10010 11111 00010 00010', '%': '11001 11010 00010 00100 01000 01011 10011', ' ': '00000 '*7}


def led(cols=164, rows=64, px=6, p=.64):
    """the LED board: every dot is one lamp"""
    m = np.zeros((rows, cols, 3), np.float32); white, red = np.array((1., .93, .93)), np.array((1., .10, .20))
    f = ImageFont.truetype(FT, 25); t = Image.new('L', (cols*4, rows*4)); d = ImageDraw.Draw(t); f4 = ImageFont.truetype(FT, 100)
    a, b = 'MALAY', 'CITY'; bb = d.textbbox((0, 0), 'MALAYCITY', font=f4); cap = (bb[3]-bb[1])/4; wa, wb = d.textlength(a, font=f4)/4, d.textlength(b, font=f4)/4; gap = 5; pad = 5; x0 = (cols-(wa+gap+wb+2*pad))/2; y0 = 9; oy = y0*4-bb[1]
    d.text((x0*4, oy), a, font=f4, fill=255); la = np.asarray(t.resize((cols, rows), Image.BOX), np.float32)/255
    t2 = Image.new('L', (cols*4, rows*4)); d2 = ImageDraw.Draw(t2); xb = x0+wa+gap; pt_, pb_ = (y0-4)*4, (y0+cap+4)*4; d2.polygon([((xb+4)*4, pt_), ((xb+wb+2*pad)*4, pt_), ((xb+wb+2*pad-4)*4, pb_), (xb*4, pb_)], fill=255); d2.text(((xb+pad)*4, oy), b, font=f4, fill=0); print('cap', cap)
    lb = np.asarray(t2.resize((cols, rows), Image.BOX), np.float32)/255
    m += np.clip((la-.3)*2.2, 0, 1)[..., None]*white; m += np.clip((lb-.3)*2.2, 0, 1)[..., None]*red
    def tx(s, x, y, c):
        for ch in s:
            for j, r in enumerate(F5[ch].split()):
                for i, v in enumerate(r):
                    if v == '1': m[y+j, x+i] = c
            x += 6
    tx('LOADING MAP', 7, 39, white*.9); tx('64%', cols-7-17, 39, white)
    bx0, bx1, by = 7, cols-7, 52; n = bx1-bx0
    for i in range(n):
        if i % 6 == 5: continue
        on = i < n*p; m[by:by+8, bx0+i] = red if on else (.10, .035, .05)
    dot = np.zeros((rows*px*2, cols*px*2), np.float32); one = np.zeros((px*2, px*2), np.float32); yy, xx = np.mgrid[0:px*2, 0:px*2]; one = np.clip(px*.80-np.hypot(yy-px+.5, xx-px+.5)+.5, 0, 1); dot = np.tile(one, (rows, cols))
    big = cv2.resize(m, (cols*px*2, rows*px*2), interpolation=cv2.INTER_NEAREST); im = big*dot[..., None]+dot[..., None]*.020*(big.max(2, keepdims=True) < .01)
    im = cv2.resize(im, (cols*px, rows*px), interpolation=cv2.INTER_AREA); gl = cv2.GaussianBlur(im, (0, 0), 9); im = np.clip(im*1.12+gl*.42, 0, 1); Image.fromarray((im*255).astype(np.uint8)).save('a/led.png')


def board(p=.64):
    """circuit board around the M chip; tracks light up clockwise"""
    R = random.Random(12); cx, cy, s = 1266, 492, 222; N, pt, pl = 13, 27, 24; tr = []
    k = lambda i: abs(i-6)
    def side(i, c, d): return c+(i-6)*pt
    for i in range(N):                                            # right
        y = cy+(i-6)*pt; x = cx+s+pl; ty = cy+(i-6)*77; b = x+26+13*(6-k(i)); q = [(x, y), (b, y), (b+abs(ty-y), ty), (W+20 if i in (0, 1, 3, 6, 9, 11) else R.choice((W+20, R.randrange(2050, 2420))), ty)]; tr.append(('r', i, q))
    L = [('l', N-1-i, [(2*cx-x, y) for x, y in q]) for sd, i, q in tr]; r_ = tr; tr = []
    for i in range(N):                                            # top
        x = cx+(i-6)*pt; y = cy-s-pl; sg = (i > 6)-(i < 6); b = y-10-9*(6-k(i)); q = [(x, y), (x, b), (x+sg*(b+30), -30)] if sg else [(x, y), (x, -30)]; tr.append(('t', i, q))
    tp = tr; bt = []
    for i in range(N):                                            # bottom, middle ones stay short
        x = cx+(i-6)*pt; y = cy+s+pl; sg = (i > 6)-(i < 6)
        if k(i) < 4: q = [(x, y), (x, y+(22 if i % 2 else 56))]
        else: b = y+8+9*(6-k(i)); fx = cx+sg*(430+(k(i)-4)*104); q = [(x, y), (x, b), (fx, b+abs(fx-x)), (fx, H+20)]
        bt.append(('b', i, q))
    order = [t for t in tp if t[1] >= 6]+r_+bt[::-1]+sorted(L, key=lambda t: t[1])+[t for t in tp if t[1] < 6]
    lens = lambda q: sum(math.dist(a, b) for a, b in zip(q, q[1:])); cut = p*len(order); o = []; lit = []; dim = []; via = []; pads = []
    path = lambda q: 'M'+' L'.join(f'{x:.1f} {y:.1f}' for x, y in q)
    for n, (sd, i, q) in enumerate(order):
        on = n < cut; (lit if on else dim).append(path(q)); e = q[-1]
        if 0 < e[0] < W and 0 < e[1] < H: via.append((*e, on))
        a = q[0]; dx, dy = {'r': (-1, 0), 'l': (1, 0), 't': (0, 1), 'b': (0, -1)}[sd]; w_, h_ = (pl, 12) if dx else (12, pl); pads.append((min(a[0], a[0]+dx*pl) if dx else a[0]-6, min(a[1], a[1]+dy*pl) if dy else a[1]-6, w_, h_, on))
    # second layer: background tracks, parts and print
    bg = []
    for _ in range(46):
        x, y = R.randrange(0, W, 26), R.randrange(0, H, 26); q = [(x, y)]
        for _ in range(R.randrange(2, 5)):
            d = R.choice(((1, 0), (0, 1), (1, 1), (1, -1), (-1, 0), (0, -1))); l_ = R.randrange(3, 12)*26; x += d[0]*l_; y += d[1]*l_; q.append((x, y))
        bg.append(path(q))
    sv = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="100%" height="100%"><defs><pattern id="g" width="26" height="26" patternUnits="userSpaceOnUse"><circle cx="13" cy="13" r="1.7" fill="#fff" opacity=".055"/></pattern><radialGradient id="v" cx="50%" cy="42%" r="62%"><stop offset="0" stop-color="#3a0a16"/><stop offset=".45" stop-color="#17060b"/><stop offset="1" stop-color="#070305"/></radialGradient><filter id="b" x="-5%" y="-5%" width="110%" height="110%"><feGaussianBlur stdDeviation="11"/></filter><radialGradient id="p"><stop offset="0" stop-color="#fff" stop-opacity=".75"/><stop offset=".35" stop-color="#ffb3be" stop-opacity=".35"/><stop offset="1" stop-color="#FF2E4D" stop-opacity="0"/></radialGradient><linearGradient id="c" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#2b2529"/><stop offset=".5" stop-color="#121013"/><stop offset="1" stop-color="#1d181b"/></linearGradient></defs>',
          f'<rect width="{W}" height="{H}" fill="url(#v)"/><rect width="{W}" height="{H}" fill="url(#g)"/><path d="{" ".join(bg)}" fill="none" stroke="#fff" stroke-opacity=".035" stroke-width="7" stroke-linejoin="round"/>']
    segs = [(a, b) for _, _, q in order for a, b in zip(q, q[1:])]; used = []
    def far(x, y):
        for a, b in segs:
            l2 = (b[0]-a[0])**2+(b[1]-a[1])**2 or 1; t_ = max(0, min(1, ((x-a[0])*(b[0]-a[0])+(y-a[1])*(b[1]-a[1]))/l2)); 
            if math.dist((x, y), (a[0]+(b[0]-a[0])*t_, a[1]+(b[1]-a[1])*t_)) < 30: return False
        return True
    for _ in range(3000):
        x, y = R.randrange(60, W-160), R.randrange(60, H-90); w_, h_ = R.choice(((74, 34), (34, 74), (104, 44), (52, 30))); hz = w_ > h_
        pts = [(x+w_*u, y+h_*v_) for u in (0, .33, .66, 1) for v_ in (0, .5, 1)]+[(x+w_+50, y+h_/2)]
        if len(used) > 22 or any(math.dist((x, y), u) < 190 for u in used) or (abs(x-cx) < 420 and y > 820) or (x > 2180 and y < 280) or not all(far(*q) for q in pts): continue
        used.append((x, y))
        sv.append(f'<g opacity=".62"><rect x="{x}" y="{y}" width="{w_}" height="{h_}" rx="4" fill="#0c0a0c" stroke="#4a4146" stroke-width="2"/>'+(f'<rect x="{x-9}" y="{y+5}" width="13" height="{h_-10}" fill="#8d8489"/><rect x="{x+w_-4}" y="{y+5}" width="13" height="{h_-10}" fill="#8d8489"/>' if hz else f'<rect x="{x+5}" y="{y-9}" width="{w_-10}" height="13" fill="#8d8489"/><rect x="{x+5}" y="{y+h_-4}" width="{w_-10}" height="13" fill="#8d8489"/>')+f'<text x="{x+w_+16 if hz else x+w_+10}" y="{y+h_/2+7}" font-family="Mono" font-size="19" fill="#fff" opacity=".34">{R.choice("RCLU")}{R.randrange(1, 99)}</text></g>')
    sv.append(f'<path d="{" ".join(dim)}" fill="none" stroke="#5a2a36" stroke-width="7" stroke-linejoin="round" stroke-linecap="round"/><path d="{" ".join(lit)}" fill="none" stroke="#FF2E4D" stroke-width="22" stroke-linejoin="round" opacity=".62" filter="url(#b)"/><path d="{" ".join(lit)}" fill="none" stroke="#FF2E4D" stroke-width="7.5" stroke-linejoin="round" stroke-linecap="round"/><path d="{" ".join(lit)}" fill="none" stroke="#ffd5db" stroke-width="2.2" stroke-linejoin="round" opacity=".85"/>')
    for x, y, on in via: sv.append(f'<circle cx="{x}" cy="{y}" r="{10 if abs(x-cx) < 90 and y > cy else 13}" fill="#0a0507" stroke="{"#FF2E4D" if on else "#5a2a36"}" stroke-width="7"/>')
    for n, (sd, i, q) in enumerate(order):                       # pulses on the lit tracks
        if n < cut and k(i) != 6 and len(q) > 2:
            l_ = lens(q)*R.uniform(.25, .8); a = q[0]
            for b in q[1:]:
                d = math.dist(a, b)
                if l_ <= d: x, y = a[0]+(b[0]-a[0])*l_/d, a[1]+(b[1]-a[1])*l_/d; sv.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="34" fill="url(#p)"/><circle cx="{x:.0f}" cy="{y:.0f}" r="6.5" fill="#fff"/>'); break
                l_ -= d; a = b
    for x, y, w_, h_, on in pads: sv.append(f'<rect x="{x:.0f}" y="{y:.0f}" width="{w_}" height="{h_}" rx="2" fill="{"#ff8a9a" if on else "#6d6468"}"/>')
    c = 46; x0, y0, x1, y1 = cx-s, cy-s, cx+s, cy+s; sh = f'{x0+c} {y0} L{x1} {y0} L{x1} {y1-c} L{x1-c} {y1} L{x0} {y1} L{x0} {y0+c} Z'; i_ = 20; x0, y0, x1, y1 = x0+i_, y0+i_, x1-i_, y1-i_; c = 38; sh2 = f'{x0+c} {y0} L{x1} {y0} L{x1} {y1-c} L{x1-c} {y1} L{x0} {y1} L{x0} {y0+c} Z'
    sv.append(f'<path d="M{sh}" fill="#FF2E4D" opacity=".34" filter="url(#b)"/><path d="M{sh}" fill="url(#c)" stroke="#6b5f65" stroke-width="3"/><path d="M{sh2}" fill="#0a0709" stroke="#FF2E4D" stroke-opacity=".55" stroke-width="2.5"/></svg>')
    open('a/board.svg', 'w').write(''.join(sv)); print('parts', len(used), 'tracks', len(order), 'lit', len(lit))


if __name__ == '__main__':
    beam(); led(); board()
