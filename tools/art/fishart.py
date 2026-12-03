# Planche d'art : remaster 16 bits de Fish (recif corallien). Sortie : preview/S3_fish_*.png (x4) + S3_fish.gif
# Ecran 240x135 ; bandeau 0..15 ; eau 16..117 ; sable 118..134 (TOP / FLOOR de src/fish.cpp).
import os, math
from PIL import Image
from engine import *

OUT = os.path.join(os.path.dirname(__file__), 'preview')
W, Hh, TOP, FLOOR = 240, 135, 16, 118

# ---------------------------------------------------------------- eau, rayons, recif lointain
def water(img, cam, t):
    for y in range(TOP, Hh):
        k = (y - TOP) / (FLOOR - TOP)
        for x in range(W):
            d = (x + y) & 1
            if k < 0.18: v = ix(Bl, L) if d or k < 0.08 else ix(Bl, B)
            elif k < 0.40: v = ix(Bl, B) if d or k < 0.3 else ix(Bl, S_)
            elif k < 0.75: v = ix(Bl, S_) if d or k < 0.62 else ix(Bl, O)
            else: v = ix(Bl, O) if d or k > 0.88 else ix(Bl, S_)
            img.set(x, y, v)
    # rayons de lumiere obliques (trame claire qui ondule)
    for r in range(4):
        x0 = (30 + r * 62 + int(math.sin(t * 0.04 + r) * 6) - int(cam * 0.1)) % (W + 60) - 30
        for y in range(TOP, 100):
            w = 7 + r % 2 * 4; xs = x0 + (y - TOP) // 2
            fade = (y - TOP) / 84
            for x in range(xs, xs + w):
                if (x + y) % (2 if fade < 0.45 else 4) == 0 and 0 <= x < W:
                    v = img.get(x, y)
                    if v is not None and ramp_of(v) == Bl: img.set(x, y, ix(Bl, min(4, tone_of(v) + 1)))
    # surface ondulee sous le bandeau
    for x in range(W):
        h = TOP + (1 if math.sin(x * 0.2 + t * 0.15) > 0.3 else 0)
        img.set(x, TOP, ix(Bl, H)); img.set(x, h + 1, ix(Bl, H) if (x + t // 3) % 5 == 0 else img.get(x, h + 1))

def far_reef(img, cam):
    for x in range(W):
        wx = x + cam * 0.3
        h = 92 - 10 * max(0, math.sin(wx * 0.05)) - 6 * max(0, math.sin(wx * 0.13 + 1.0)) - 4 * abs(math.sin(wx * 0.31))
        for y in range(int(h), FLOOR):
            img.set(x, y, ix(Bl, S_) if (y - int(h)) < 1 else ix(Bl, O) if (x + y) % 3 else ix(Bl, S_))

# ---------------------------------------------------------------- coraux et decor
def brain_coral(w=22, h=13):
    s = S(w, h); m = m_ell(0, 0, w - 1, h + 6)
    m = {(x, y) for (x, y) in m if y < h}
    paint(s, m, Pl)
    for (x, y) in m:                                            # sillons
        if (x + int(math.sin(y * 1.3) * 2)) % 4 == 0 and tone_of(s.get(x, y)) >= 2: s.set(x, y, ix(Pl, S_))
        elif (x + int(math.sin(y * 1.3) * 2)) % 4 == 1 and tone_of(s.get(x, y)) >= 2: s.set(x, y, ix(Pl, H))
    s.set(4, 2, ix(Pl, H)); s.set(5, 2, ix(Pl, H))
    return outline(s)

def branch_coral(seed=0, col=Tc, h=24):
    s = S(20, h)
    def br(x, y, ang, ln, d):
        for i in range(ln):
            xx = int(round(x + math.sin(ang) * i)); yy = int(round(y - math.cos(ang) * i))
            for dx in (0, 1): s.set(xx + dx, yy, ix(col, B if dx else L))
        ex, ey = x + math.sin(ang) * ln, y - math.cos(ang) * ln
        s.set(int(ex), int(ey), ix(col, H)); s.set(int(ex) + 1, int(ey), ix(col, L))
        if d > 0:
            br(ex, ey, ang - 0.5 - (seed % 3) * 0.1, int(ln * 0.75), d - 1)
            br(ex, ey, ang + 0.45 + (seed % 2) * 0.1, int(ln * 0.7), d - 1)
    br(9, h - 1, 0.05, h // 3, 2)
    return outline(s)

def fan_coral(h=22):
    s = S(22, h)
    for y in range(h):
        for x in range(22):
            dx, dy = (x - 11) / 11, (h - 1 - y) / h
            if dx * dx + (dy - 0.55) ** 2 * 2.2 < 0.42 and y < h - 3:
                if (x + y) % 2 == 0 or (x * 3 + y) % 5 == 0: s.set(x, y, ix(Sk, L) if (x + y) % 4 else ix(Sk, H))
                elif (x - 11) % 3 == 0: s.set(x, y, ix(Tc, B))
    for y in range(h - 4, h): s.set(11, y, ix(Tc, S_)); s.set(10, y, ix(Tc, B))
    return s

def seaweed(t, ph, h=30, col=G):
    s = S(10, h)
    for y in range(h):
        k = 1 - y / h
        x = 4 + int(math.sin(y * 0.25 + t * 0.12 + ph) * 2.5 * k)
        s.set(x, y, ix(col, B)); s.set(x + 1, y, ix(col, L) if y % 4 else ix(col, H))
        if y % 7 == 3: s.set(x + 2, y, ix(col, B)); s.set(x + 3, y - 1, ix(col, L))
        if y % 7 == 0: s.set(x - 1, y, ix(col, S_)); s.set(x - 2, y - 1, ix(col, B))
    return outline(s)

def rock(w, h, sd):
    s = S(w, h); paint(s, m_ell(0, 0, w - 1, h + 4) & m_rect(0, 0, w - 1, h - 1), St, tex='noise', sd=sd)
    for x in range(2, w - 3): s.set(x, 1, ix(F, L) if (x + sd) % 3 else ix(Tc, L))   # algues / anemones
    return outline(s)

def sand(img, cam, t):
    for y in range(FLOOR, Hh):
        for x in range(W):
            wx = x + int(cam)
            h = hsh(wx, y, 21)
            v = ix(E, H) if y == FLOOR else ix(E, L)
            if y > FLOOR + 1: v = ix(E, L) if h % 5 else ix(E, B)
            if (wx + (y - FLOOR) * 3 + int(math.sin(wx * 0.15) * 3)) % 14 == 0 and y > FLOOR + 2: v = ix(E, B)     # rides
            if y > FLOOR + 10: v = ix(E, B) if h % 3 else ix(E, S_)
            img.set(x, y, v)
    for x in range(W):                                                          # transition eau / sable
        if (x + t // 4) % 3: img.set(x, FLOOR - 1, ix(E, B) if (x // 2) % 2 else img.get(x, FLOOR - 1))

def shell(img, x, y):
    for dx, dy, c in ((0, 0, ix(Sk, H)), (1, 0, ix(Sk, L)), (2, 0, ix(Sk, H)), (0, -1, ix(Sk, L)), (1, -1, ix(Pl, H)), (2, -1, ix(Sk, L)), (1, -2, ix(Sk, H))):
        img.set(x + dx, y + dy, c)
    img.set(1 + x, y + 1, ix(E, S_))

def starfish(img, x, y):
    for a in range(5):
        ang = a * 2 * math.pi / 5 - math.pi / 2
        for r in range(4):
            img.set(int(round(x + math.cos(ang) * r)), int(round(y + math.sin(ang) * r * 0.6)), ix(Tc, L) if r < 3 else ix(Tc, B))
    img.set(x, y, ix(Tc, H))

# ---------------------------------------------------------------- poissons (3 tons + contour + oeil)
# poissons v2 : silhouette fuselee (tete ronde, pedoncule fin, queue fourchue), nageoires a rayons, ouie, gros oeil, ecailles
# cfg : profondeur du corps (x longueur), queue, nageoire dorsale (debut, fin, hauteur), couleurs
OR_ = [ix(Tc, S_), ix(Tc, B), ix(Tc, L), ix(Tc, H), ix(Pl, H)]          # orange clown
KINDS = {
    #            prof  queue    dorsale            dos           flanc         ventre        nageoire
    'clown':    (0.42, 'round', (0.35, 0.80, 0.30), OR_[1],      OR_[3],       OR_[4],       OR_[2]),
    'tang':     (0.46, 'fork',  (0.30, 0.82, 0.22), ix(Bl, S_),  ix(Bl, B),    ix(Bl, L),    GOLD),
    'butter':   (0.60, 'trunc', (0.20, 0.80, 0.30), GOLD,        ix(Pl, H),    WHITE,        GOLD),
    'angel':    (0.70, 'trunc', (0.18, 0.85, 0.55), ix(Bl, S_),  ix(Wd, H),    ix(Pl, H),    ix(Bl, B)),
    'grouper':  (0.40, 'round', (0.25, 0.80, 0.22), ix(Tc, S_),  ix(Tc, B),    ix(Sk, L),    ix(Tc, S_)),
    'barracuda':(0.20, 'fork',  (0.30, 0.48, 0.30), ix(St, S_),  ix(St, L),    WHITE,        ix(St, B)),
    'minnow':   (0.32, 'fork',  (0.40, 0.62, 0.25), ix(G, S_),   ix(G, L),     ix(Pl, H),    ix(G, B)),
}
def _darker(c):
    if c in (WHITE,): return ix(St, H)
    if c == GOLD: return ix(Wd, B)
    return ix(ramp_of(c), max(0, tone_of(c) - 1)) if c < 45 else c

def fish_sprite(length, kind, t=0, danger=False):
    depth, tail, (d0, d1, dh), cBack, cSide, cBelly, cFin = KINDS[kind]
    L_ = max(9, length)
    tailL = max(3, int(L_ * (0.20 if tail != 'fork' else 0.24)))
    bodyL = L_ - tailL
    Hb = max(5, int(L_ * depth))                    # hauteur du corps
    half = Hb / 2
    fin_up = int(Hb * dh) + 1
    s = S(L_ + 3, Hb + 2 * fin_up + 6); cy = fin_up + 3 + int(half)
    def prof(u):                                    # demi-hauteur relative le long du corps (u : 0 queue -> 1 museau)
        if u < 0.72: return 0.26 + 0.74 * math.sin(math.pi * 0.5 * (u / 0.72)) ** 0.75
        k = (u - 0.72) / 0.28; return math.sqrt(max(0, 1 - k ** 2.2))
    body = {}
    for x in range(bodyL + 1):
        u = x / bodyL; p = prof(u) * half
        top = cy - p - (0.06 * half if u > 0.5 else 0); bot = cy + p * 1.05
        for y in range(int(math.floor(top + 0.5)), int(math.floor(bot + 0.5)) + 1):
            body[(x + tailL, y)] = ((y - top) / max(1, bot - top), u)
    # queue
    ped = 0.26 * half; TH = half * (0.95 if tail == 'fork' else 0.8); wag = math.sin(t * 0.45) * max(1, half * 0.25)
    tailpx = set()
    for dx in range(1, tailL + 1):
        k = dx / tailL; x = tailL - dx
        outer = ped + (TH - ped) * min(1, k * 1.15)
        inner = outer * (k ** 1.4) * 0.8 if tail == 'fork' else (-1 if tail != 'trunc' else -1)
        if tail == 'round' and k > 0.75: outer *= math.sqrt(max(0, 1 - ((k - 0.75) / 0.3) ** 2)) * 0.5 + 0.5
        off = wag * k
        for y in range(int(cy - outer + off - 0.5), int(cy + outer + off + 1.5)):
            if abs(y - cy - off) >= inner: tailpx.add((x, y))
    # nageoires : dorsale (haute devant), anale, pectorale
    finpx = set()
    xs0, xs1 = tailL + int(bodyL * d0), tailL + int(bodyL * d1)
    for x in range(xs0, xs1 + 1):
        v = (x - xs0) / max(1, xs1 - xs0)
        h = fin_up * (math.sin(math.pi * min(1, v * 1.25)) ** 0.7) * (1.15 - 0.35 * v)
        topb = min(y for (xx, y) in body if xx == x) if any(xx == x for (xx, _) in body) else cy
        for y in range(int(topb - h), topb): finpx.add((x, y))
    a0, a1 = tailL + int(bodyL * 0.18), tailL + int(bodyL * 0.42)
    for x in range(a0, a1 + 1):
        v = (x - a0) / max(1, a1 - a0); h = max(1, fin_up * 0.55 * math.sin(math.pi * v))
        botb = max(y for (xx, y) in body if xx == x) if any(xx == x for (xx, _) in body) else cy
        for y in range(botb + 1, int(botb + h) + 1): finpx.add((x, y))
    # dessin : nageoires (rayons) puis queue puis corps
    for (x, y) in finpx | tailpx:
        c = cFin if (x + (0 if (x, y) in finpx else y)) % 2 else _darker(cFin)
        if kind == 'clown': c = OR_[2] if ((x, y) in tailpx and abs(y - cy) < half * 0.5) or (x, y) in finpx and y % 3 else OR_[1]
        s.set(x, y, c)
    if kind == 'tang':
        for (x, y) in finpx: s.set(x, y, ix(Bl, B) if (x + y) % 2 else BLACK)
    for (x, y), (v, u) in body.items():
        c = cBack if v < 0.28 else (cSide if v < 0.7 else cBelly)
        if 0.24 <= v < 0.32 and (x + y) % 2: c = cSide                       # transitions tramees
        if 0.66 <= v < 0.74 and (x + y) % 2: c = cBelly
        if L_ >= 18 and kind != 'clown' and 0.3 < v < 0.7 and 0.2 < u < 0.7 and (x + 2 * ((y // 2) % 2)) % 4 == 0 and y % 2 == 0: c = _darker(cSide)   # ecailles
        s.set(x, y, c)
    bx = lambda u: tailL + int(bodyL * u)
    def band(u, w, col, edge=BLACK):
        for (x, y) in body:
            dd = abs(x - bx(u))
            if dd < w: s.set(x, y, col)
            elif dd == w and edge is not None: s.set(x, y, edge)
    # motifs d'espece
    if kind == 'clown':
        w = 1 if L_ < 24 else 2
        band(0.74, w, WHITE, OR_[0]); band(0.45, w, WHITE, OR_[0])
        if L_ >= 16: band(0.14, 1, WHITE, OR_[0])
    elif kind == 'tang':
        for (x, y), (v, u) in body.items():
            if 0.25 < v < 0.55 and 0.25 < u < 0.75 and abs((u - 0.5) * 3 - (v - 0.4) * 2) < 0.35: s.set(x, y, BLACK)
        for p in tailpx: s.set(*p, GOLD if p[0] % 2 else ix(Wd, H))
    elif kind == 'butter':
        band(0.86, max(1, L_ // 14), BLACK, None)                              # bande sur l'oeil
        ex_, ey_ = bx(0.25), cy - int(half * 0.15)
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1): s.set(ex_ + dx, ey_ + dy, BLACK if abs(dx) + abs(dy) < 2 else ix(Wd, B))
        s.set(ex_, ey_, WHITE)
    elif kind == 'angel':
        for (x, y), (v, u) in body.items():
            if (x - int(v * 4)) % max(4, L_ // 5) in (0, 1) and u < 0.85: s.set(x, y, ix(Bl, S_) if (x + y) % 3 else ix(Bl, B))
    elif kind == 'grouper':
        for (x, y), (v, u) in body.items():
            if hsh(x, y, 3) % 6 == 0 and 0.15 < v < 0.8: s.set(x, y, ix(Sk, H))
    elif kind == 'barracuda':
        for (x, y), (v, u) in body.items():
            if v < 0.45 and (x // 3) % 3 == 0 and 0.15 < u < 0.8: s.set(x, y, ix(St, S_))
        for x in range(bx(0.9), bx(1.0) + 2): s.set(x, cy + 1, ix(St, O))    # longue machoire
    elif kind == 'minnow':
        for x in range(bx(0.1), bx(0.85)): s.set(x, cy, ix(G, H) if x % 2 else WHITE)
    # pectorale (petit lobe sur le flanc)
    if L_ >= 14:
        px0, py0 = bx(0.60), cy + int(half * 0.25)
        for i in range(max(2, L_ // 8)):
            s.set(px0 - i, py0 + i // 2, _darker(cFin) if i % 2 else cFin); s.set(px0 - i, py0 + i // 2 + 1, _darker(cFin))
    # ouie (arc)
    if L_ >= 12:
        gx = bx(0.72)
        for dy in range(-int(half * 0.6), int(half * 0.6) + 1):
            x = gx - int(2 * (dy / max(1, half)) ** 2)
            if (x, cy + dy) in body: s.set(x, cy + dy, _darker(cSide if kind != 'clown' else WHITE) if kind != 'clown' else s.get(x, cy + dy))
    outline(s)
    if danger:                                                                # gros poissons : contour rouge
        pts = [(x, y) for y in range(s.h) for x in range(s.w) if s.get(x, y) is not None and any(s.get(x + a, y + b) is None for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
        for p in pts: s.set(*p, ix(Tc, B))
    # oeil + bouche
    ex, ey = bx(0.86), cy - max(1, int(half * 0.28))
    if L_ >= 22:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1): s.set(ex + dx, ey + dy, WHITE)
        s.set(ex, ey, BLACK); s.set(ex + 1, ey, BLACK); s.set(ex, ey + 1, BLACK); s.set(ex + 1, ey + 1, BLACK); s.set(ex, ey, WHITE)
        s.set(ex - 1, ey - 1, ix(St, H))
    elif L_ >= 14:
        s.set(ex - 1, ey, WHITE); s.set(ex, ey, BLACK); s.set(ex, ey + 1, BLACK); s.set(ex - 1, ey + 1, WHITE); s.set(ex, ey - 1, WHITE)
    else:
        s.set(ex, ey, BLACK); s.set(ex - 1, ey, WHITE)
    mx = tailL + bodyL; my = cy + max(1, int(half * 0.18))
    s.set(mx, my, BLACK if danger else _darker(_darker(cBack))); s.set(mx - 1, my, _darker(cSide))
    return s

def flip(s): return s.mirror()

# ---------------------------------------------------------------- bandeau
F35 = {'0': '111101101101111', '1': '010110010010111', '2': '111001111100111', '3': '111001111001111', '4': '101101111001001',
       '5': '111100111001111', '6': '111100111101111', '7': '111001010010010', '8': '111101111101111', '9': '111101111001111',
       'X': '101101010101101', 'L': '100100100100111', 'V': '101101101101010', ' ': '000000000000000'}
def digits(img, s, x, y, col, k=2):
    for ch in s:
        g = F35[ch]
        for j in range(5):
            for i in range(3):
                if g[j * 3 + i] == '1':
                    for a in range(k):
                        for b in range(k): img.set(x + i * k + a + 1, y + j * k + b + 1, BLACK); img.set(x + i * k + a, y + j * k + b, col)
        x += 4 * k

def hud(img, score, lives, size):
    for y in range(TOP):
        for x in range(W):
            img.set(x, y, ix(Bl, O) if (x + y) % 3 else BLACK)
        img.set(0, y, BLACK)
    for x in range(W): img.set(x, 0, ix(Bl, S_)); img.set(x, TOP - 1, BLACK)
    digits(img, score, 4, 3, WHITE)
    for i in range(lives): img.paste(fish_sprite(10, 'clown'), 196 + i * 14, 1)
    # jauge de croissance (bulles qui se remplissent)
    for i in range(6):
        cx = 92 + i * 9; on = i < size
        for dy in range(-3, 4):
            for dx in range(-3, 4):
                if dx * dx + dy * dy <= 9:
                    v = (ix(Bl, H) if dx + dy < -1 else ix(Bl, L)) if on else ix(Bl, S_)
                    if dx * dx + dy * dy > 5: v = ix(Bl, H) if on else ix(Bl, B)
                    img.set(cx + dx, 7 + dy, v)
        if on: img.set(cx - 1, 6, WHITE)

# ---------------------------------------------------------------- scene
def scene(t, cam=0, player=(118, 64, 26, 1), others=(), bubbles=()):
    img = S(W, Hh)
    water(img, cam, t)
    far_reef(img, cam)
    sand(img, cam, t)
    # decor du fond du recif
    deco = [(8, 'rock', 30, 12, 1), (40, 'brain', 0, 0, 0), (70, 'weed', 0, 0, 0.0), (92, 'branch', 0, 0, 0), (128, 'fan', 0, 0, 0),
            (158, 'weed', 0, 0, 1.7), (170, 'rock', 26, 10, 2), (200, 'branch2', 0, 0, 0), (222, 'weed', 0, 0, 3.1)]
    for (x, k, w, h, p) in deco:
        x = int(x - cam) % (W + 20) - 10
        if k == 'rock': r = rock(w, h, p); img.paste(r, x, FLOOR - h + 3)
        elif k == 'brain': c = brain_coral(); img.paste(c, x, FLOOR - c.h + 2)
        elif k == 'branch': c = branch_coral(1, Tc, 26); img.paste(c, x, FLOOR - c.h + 2)
        elif k == 'branch2': c = branch_coral(2, Sk, 22); img.paste(c, x, FLOOR - c.h + 2)
        elif k == 'fan': c = fan_coral(); img.paste(c, x, FLOOR - c.h + 2)
        elif k == 'weed': c = seaweed(t, p, 34 if p < 2 else 26, F if p > 1 else G); img.paste(c, x, FLOOR - c.h + 2)
    shell(img, 60, 124); shell(img, 186, 128); starfish(img, 116, 127); starfish(img, 230, 122)
    for (x, y, r) in bubbles:
        for dy in range(-r, r + 1):
            for dx in range(-r, r + 1):
                d = dx * dx + dy * dy
                if r * r - r < d <= r * r + r: img.set(x + dx, y + dy, ix(Bl, H))
        img.set(x - r // 2, y - r // 2, WHITE)
    for (x, y, ln, kind, face, danger) in others:
        f = fish_sprite(ln, kind, t + x, danger); f = f if face > 0 else flip(f)
        img.paste(f, x - f.w // 2, y - f.h // 2)
    px_, py_, pl, pf = player
    f = fish_sprite(pl, 'clown', t); f = f if pf > 0 else flip(f)
    img.paste(f, px_ - f.w // 2, py_ - f.h // 2)
    hud(img, '1840', 3, 4)
    return img

def big(s, k=4): return s.image().resize((s.w * k, s.h * k), Image.NEAREST)

def sheet():
    items = [fish_sprite(12, 'clown'), fish_sprite(20, 'clown'), fish_sprite(30, 'clown'), fish_sprite(16, 'minnow'), fish_sprite(22, 'tang'),
             fish_sprite(22, 'butter'), fish_sprite(24, 'angel'), fish_sprite(34, 'grouper', danger=True), fish_sprite(42, 'barracuda', danger=True)]
    s = S(5 * 50 + 4, 2 * 40 + 4)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, ix(Bl, S_) if (x // 4 + y // 4) % 2 else ix(Bl, O))
    for i, it in enumerate(items): s.paste(it, 2 + (i % 5) * 50 + (50 - it.w) // 2, 2 + (i // 5) * 40 + (40 - it.h) // 2)
    return s

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    others = [(40, 40, 14, 'minnow', 1, False), (62, 52, 12, 'minnow', 1, False), (190, 36, 18, 'tang', -1, False), (160, 92, 20, 'butter', -1, False),
              (52, 88, 40, 'barracuda', 1, True), (210, 76, 30, 'grouper', -1, True), (96, 28, 22, 'angel', 1, False)]
    bubbles = [(130, 50, 2), (134, 42, 1), (128, 34, 2), (24, 70, 1), (200, 60, 2)]
    big(scene(0, 0, (120, 64, 26, 1), others, bubbles)).save(os.path.join(OUT, 'S3_fish_scene.png'))
    big(sheet(), 4).save(os.path.join(OUT, 'S3_fish_sheet.png'))
    frames = []
    for t in range(40):
        oth = [(int(x + (t * 1.2 if f > 0 else -t * 1.2)) % 260 - 10, y + int(math.sin((t + x) * 0.1) * 2), ln, k, f, d) for (x, y, ln, k, f, d) in others]
        bub = [(x + int(math.sin((t + y) * 0.3)), (y - t * 2) % 100 + 18, r) for (x, y, r) in bubbles]
        frames.append(big(scene(t, t * 0.5, (120 + int(math.sin(t * 0.15) * 8), 64 + int(math.sin(t * 0.1) * 5), 26, 1), oth, bub), 3).convert('P', palette=Image.ADAPTIVE))
    frames[0].save(os.path.join(OUT, 'S3_fish.gif'), save_all=True, append_images=frames[1:], duration=70, loop=0)
    print('ok')
