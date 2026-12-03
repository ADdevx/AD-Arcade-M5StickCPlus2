# EMBERWOOD chapitre 2 "The Frozen Ruins" - zone 1 : le col enneige (Frostpeak Pass)
# Planche : preview/T1_frost_day.png, T1_frost_action.png, T1_frost_blizzard.png (x4) + T1_frost.gif
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cover'))
import mk
from forest import *
from scene import hud_s, shade_ell, W, Hh, HUD
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preview')
COLS, ROWS = 15, 7

# neige : rampe froide composee (ombre bleutee -> blanc)
SNOW = [ix(St, S_), ix(St, L), ix(Bl, H), ix(St, H), WHITE]
def snow_px(t): return SNOW[max(0, min(4, t))]

# ------------------------------------------------------------ sols
def snow_t(v):
    """neige tassee : ondulations douces, ombres bleutees, cristaux qui brillent"""
    s = S(16, 16); rng = random.Random(v * 13 + 5)
    for y in range(16):
        for x in range(16):
            n = fnoise(x, y, 140)          # meme bruit pour toutes les tuiles : pas de raccord visible
            t = 4 if n > -0.08 else 3 if n > -0.5 else 2         # neige surtout blanche, ombres bleutees legeres
            if t == 3 and (x + y) % 2 and n > -0.2: t = 4
            if t == 2 and (x + y) % 2: t = 3
            if hsh(x, y, v + 90) % 41 == 0: t = max(2, t - 1)
            s.set(x, y, snow_px(t))
    for _ in range(2 + v % 2):                                    # paillettes
        x, y = rng.randrange(1, 15), rng.randrange(1, 15); s.set(x, y, WHITE); s.set(x + 1, y, ix(Bl, H))
    if v == 2:                                                    # touffe d'herbe seche qui perce
        for i, (x, h) in enumerate(((5, 3), (6, 4), (7, 2), (9, 3))):
            for j in range(h): s.set(x, 12 - j, ix(E, B) if j < h - 1 else ix(E, L))
    if v == 3:                                                    # empreintes
        for (x, y) in ((3, 4), (6, 9), (10, 5), (12, 11)):
            s.set(x, y, ix(St, B)); s.set(x + 1, y, ix(St, L)); s.set(x, y + 1, ix(St, L))
    return s

def ice_c(mask, k):
    """lac gele (autotiling par coins) : berge de neige, glace claire, fissures, reflets qui glissent"""
    s = snow_t((mask + 1) % 4)
    I = lambda x, y: cfield(mask, x, y, 31) >= 0.5
    for y in range(16):
        for x in range(16):
            f = cfield(mask, x, y, 31)
            if f < 0.5:
                if f > 0.40: s.set(x, y, ix(St, L) if (x + y) % 2 else WHITE)      # bourrelet de neige
                continue
            if not I(x, y - 1): s.set(x, y, ix(Bl, B)); continue                   # bord ombre
            depth = min(1.0, (f - 0.5) / 0.5)
            t = dt(3.4 - depth * 0.9 + 0.25 * fnoise(x, y, 33), x, y, 2, 4)
            s.set(x, y, ix(Bl, t))
            if (x - y + k * 3 + hsh(0, (x + y) // 16, 2) % 7) % 31 in (0, 1) and depth > 0.3: s.set(x, y, ix(Bl, H) if (x - y + k * 3) % 2 else WHITE)   # reflet oblique
    # fissures
    for (x0, y0, dx) in ((3, 6, 1), (11, 3, -1)):
        x, y = x0, y0
        for i in range(6):
            if I(x, y): s.set(x, y, ix(Bl, S_))
            x += dx if i % 2 else 0; y += 1
    return s

def trail_c(mask):
    """sentier pietine dans la neige (gris bleute, traces de pas)"""
    s = snow_t(mask % 4)
    inn = lambda x, y: cfield(mask, x, y, 17) >= 0.5
    for y in range(16):
        for x in range(16):
            f = cfield(mask, x, y, 17)
            if f >= 0.5:
                t = 1 if fnoise(x, y, 55) > -0.1 or (x + y) % 2 else 0
                if not inn(x, y - 1) or not inn(x - 1, y): t = 0
                elif not inn(x, y + 1) or not inn(x + 1, y): t = 4
                s.set(x, y, ix(St, B) if t == 0 else ix(St, L) if t == 1 else WHITE)
                h = hsh(x, y, mask + 7)
                if f > 0.62 and h % 29 == 0: s.set(x, y, ix(St, B)); s.set(x, y + 1, ix(St, L)) if inn(x, y + 1) else None
            elif f > 0.44: s.set(x, y, WHITE if (x + y) % 2 else ix(St, H))
    return s

def cliff_snow(row, v):
    """falaise glacee : rocher froid, corniche de neige qui deborde, glacons (row 0) ; base avec congeres (row 1)"""
    s = cliff_t(row, v % 2)
    for y in range(16):
        for x in range(16):
            c = s.get(x, y)
            if c is not None and ramp_of(c) == G: s.set(x, y, WHITE)
            if c is not None and ramp_of(c) == St and tone_of(c) >= 3 and hsh(x, y, 70 + v) % 3 == 0: s.set(x, y, ix(Bl, H))
    if row == 0:
        for x in range(16):
            h = 3 + (hsh(x, 0, v + 9) % 3)
            for y in range(h): s.set(x, y, WHITE if y < h - 2 else ix(Bl, H) if y == h - 2 else ix(St, L))
            s.set(x, h, ix(St, S_))
        for ix_ in ((2, 9, 13) if v % 2 == 0 else (5, 11)):          # glacons
            ln = 3 + hsh(ix_, v, 3) % 5
            for j in range(ln):
                s.set(ix_, 5 + j, ix(Bl, H) if j < ln - 1 else WHITE)
                if j < ln // 2: s.set(ix_ + 1, 5 + j, ix(Bl, L))
    else:
        for x in range(16):                                          # congere au pied
            h = 3 + int(1.5 * math.sin(x * 0.5 + v))
            for y in range(16 - h, 16): s.set(x, y, WHITE if y == 16 - h else ix(St, H) if y < 15 else ix(Bl, H))
    return s

# ------------------------------------------------------------ decor
def snowcap(s, amount=1):
    """depose de la neige sur les bords hauts d'un sprite (pixels dont le dessus est vide)"""
    adds = []
    for y in range(s.h):
        for x in range(s.w):
            v = s.get(x, y)
            if v is None or s.get(x, y - 1) is not None: continue
            adds.append((x, y, WHITE))
            if amount > 1 and s.get(x, y + 1) is not None: adds.append((x, y + 1, ix(Bl, H) if (x + y) % 2 else WHITE))
    for x, y, c in adds: s.set(x, y, c)
    return s

def snow_pine():
    s = pine()
    for y in range(s.h):                                              # aiguilles plus froides
        for x in range(s.w):
            v = s.get(x, y)
            if v is not None and ramp_of(v) == F and tone_of(v) == 4: s.set(x, y, ix(F, 3))
    # chaque etage porte une couche de neige : pixels du haut de chaque etage (au-dessus = vide ou ombre)
    adds = []
    for y in range(1, s.h):
        for x in range(s.w):
            v = s.get(x, y); up = s.get(x, y - 1)
            if v is None or ramp_of(v) != F: continue
            if up is None or (ramp_of(up) == F and tone_of(up) == 0):
                adds.append((x, y, WHITE)); adds.append((x, y + 1, ix(Bl, H) if (x * 7 + y) % 3 else WHITE))
    for x, y, c in adds:
        if s.get(x, y) is not None and ramp_of(s.get(x, y)) in (F, -1) or c == WHITE: s.set(x, y, c) if s.get(x, y) is not None else None
    return s

def dead_tree():
    s = S(30, 44)
    m = m_poly([(13, 43), (12, 30), (13, 18), (15, 10), (17, 18), (18, 30), (19, 43)])
    for (a, b, c, d) in ((14, 24, 5, 14), (16, 20, 26, 10), (15, 14, 9, 6), (16, 13, 22, 4), (6, 15, 3, 10), (25, 12, 28, 8)):
        for i in range(12):
            t = i / 11; x = a + (c - a) * t; y = b + (d - b) * t
            m.add((int(x), int(y))); m.add((int(x) + 1, int(y)))
    bark(s, m, St, 5)
    for (x, y) in m:
        if s.get(x, y) is not None and tone_of(s.get(x, y)) <= 1: s.set(x, y, ix(Wd, S_))
    outline(s); return snowcap(s)

def drift(w=28, h=10):
    s = S(w, h); m = {(x, y) for (x, y) in m_ell(0, 0, w - 1, h * 2) if y < h}
    for (x, y) in m:
        k = (y) / h; dx = (x - w * 0.35) / w
        s.set(x, y, snow_px(dt(3.8 - k * 1.6 - dx * 0.8, x, y, 1, 4)))
    for x in range(w):
        if s.get(x, h - 1) is not None: s.set(x, h - 1, ix(St, L))
    return s

def ice_crystal(k=0):
    """formation de cristaux (luit doucement) : obstacle et source de lumiere"""
    s = S(22, 26)
    for (cx, top, w, h) in ((11, 0, 4, 24), (5, 8, 3, 16), (17, 6, 3, 18), (8, 13, 2, 11), (15, 14, 2, 10)):
        m = m_poly([(cx, top), (cx + w, top + 4), (cx + w, top + h), (cx - w, top + h), (cx - w, top + 4)])
        for (x, y) in m:
            side = x < cx
            t = (H if side else L) if y < top + 5 else (L if side else B)
            if x == cx: t = H
            s.set(x, y, ix(Bl, t))
        for y in range(top + 3, top + h, 4): s.set(cx - 1, y, WHITE)
    if k % 2: s.set(11, 2, WHITE); s.set(5, 10, WHITE)
    outline(s)
    for x in range(3, 20): s.set(x, 25, ix(St, L))
    return s

def ruin_pillar(broken=False):
    s = S(18, 40); top = 10 if broken else 4
    m = m_rect(3, top, 14, 37)
    for (x, y) in m:
        k = (x - 3) / 11
        t = dt(3.3 - k * 2.0, x, y)
        if (y - top) % 8 == 0: t = 0                                   # assises de pierre
        if x in (6, 11) and (y // 8) % 2: t = max(0, t - 1)
        s.set(x, y, ix(St, t))
    for y in range(top, top + 3):
        for x in range(1, 17): s.set(x, y, ix(St, L if y == top else B))
    for y in range(35, 40):
        for x in range(1, 17): s.set(x, y, ix(St, B if y == 35 else S_))
    for (x, y) in ((7, 18), (8, 18), (9, 19), (8, 20), (7, 21), (9, 22), (8, 24)):   # rune qui luit
        s.set(x, y, ix(Bl, H) if (x + y) % 2 else ix(Bl, L))
    if broken:
        for x in range(3, 15):
            if hsh(x, 0, 3) % 3 == 0: s.set(x, top, None); s.set(x, top + 1, None)
    outline(s); return snowcap(s)

def brazier(k):
    s = S(16, 22)
    for (x, y) in m_rect(4, 12, 11, 15) | m_poly([(3, 12), (12, 12), (10, 16), (5, 16)]):
        s.set(x, y, ix(Wd, B if x < 8 else S_))
    for y in range(16, 21): s.set(7, y, ix(Wd, S_)); s.set(8, y, ix(Wd, O))
    for x in range(4, 12): s.set(x, 21, ix(Wd, O))
    for y in range(1, 12):                                          # flamme en goutte, 3 couches, pointe qui ondule
        u = (y - 1) / 10
        hw = int(0.5 + 4.0 * math.sin(u * math.pi * 0.6))
        sway = (1 if (k + y // 3) % 2 else -1) if u < 0.4 else 0
        for x in range(8 - hw, 8 + hw + 1):
            d = abs(x - 8) / max(1, hw)
            c = ix(Tc, L) if d > 0.7 else GOLD if (d > 0.35 or u < 0.45) else ix(Pl, H)
            if u > 0.65 and d < 0.3: c = WHITE
            s.set(x + sway, y, c)
    s.set(8 + (1 if k % 2 else -1), 0, ix(Tc, L))
    for (x, y) in ((4, 12), (11, 11)): s.set(x, y, ix(Tc, L))
    outline(s); return s

def push_block():
    s = S(16, 16)
    for (x, y) in m_rect(1, 2, 14, 15):
        k = (x - 1) / 13; t = dt(3.2 - k * 1.6 - (y - 2) / 13 * 0.6, x, y)
        s.set(x, y, ix(St, t))
    for x in range(1, 15): s.set(x, 2, WHITE); s.set(x, 3, ix(Bl, H) if x % 2 else WHITE)
    for (x, y) in ((5, 8), (6, 9), (7, 8), (8, 9), (9, 8), (10, 9)): s.set(x, y, ix(St, S_))     # gravure
    outline(s); return s


def ice_wall():
    """mur de glace qui scelle le col (fond quand le golem est vaincu)"""
    s = S(16, 46)
    for (cx, top, w) in ((4, 2, 4), (11, 0, 5), (7, 10, 4), (3, 20, 4), (12, 18, 4), (8, 28, 5)):
        m = m_poly([(cx, top), (cx + w, top + 6), (cx + w, 45), (cx - w, 45), (cx - w, top + 6)])
        for (x, y) in m:
            if 0 <= x < 16:
                t = H if x < cx else (L if x == cx else B)
                if (y + x) % 9 == 0: t = H
                s.set(x, y, ix(Bl, t))
    for y in range(4, 44, 7): s.set(5, y, WHITE); s.set(11, y + 3, WHITE)
    outline(s)
    for x in range(16): s.set(x, 45, ix(St, L))
    return snowcap(s)

# ------------------------------------------------------------ ennemis
def ice_slime(k, mode='hop'):
    s = S(18, 16); sq = [0, 1, 2, 1][k % 4] if mode == 'hop' else 0
    m = m_ell(1, 3 + sq, 16, 15)
    for (x, y) in m:
        dx = (x - 7) / 8; dy = (y - 8) / 7
        t = dt(2.8 - dx * 0.8 - dy * 1.1, x, y, 1, 4)
        s.set(x, y, ix(Bl, t))
    for (x, y) in ((5, 6 + sq), (6, 6 + sq), (4, 7 + sq)): s.set(x, y, WHITE)       # reflet
    for p in m_rect(7, 9 + sq, 8, 11 + sq): s.set(*p, BLACK)
    for p in m_rect(11, 9 + sq, 12, 11 + sq): s.set(*p, BLACK)
    s.set(7, 9 + sq, WHITE); s.set(11, 9 + sq, WHITE)
    for x in range(8, 12): s.set(x, 13 + sq // 2, ix(Bl, S_))                       # bouche
    for (x, y) in ((9, 5 + sq), (13, 7 + sq)): s.set(x, y, ix(Bl, H))               # eclats de glace dedans
    if mode == 'attack':
        for x in range(2, 16, 3): s.set(x, 2 + sq, WHITE); s.set(x, 1 + sq, ix(Bl, H))
    return outline(s)

def frost_bat(k, mode='fly'):
    s = S(24, 14); up = [0, -3, -1, 2][k % 4]
    for side in (-1, 1):
        for i in range(9):
            x = 12 + side * (3 + i); y = 5 + up * (i / 8) + (i // 3)
            for j in range(4 - i // 3):
                s.set(int(x), int(y + j), ix(Bl, S_ if j else B))
            if i % 3 == 2: s.set(int(x), int(y + 4 - i // 3), ix(Bl, H))                # pointes de givre
    for p in m_ell(9, 3, 15, 11):
        s.set(*p, ix(St, S_) if p[0] > 12 else ix(St, B))
    s.set(10, 2, ix(St, B)); s.set(14, 2, ix(St, S_))                                   # oreilles
    s.set(11, 6, ix(Bl, H)); s.set(13, 6, ix(Bl, H))                                    # yeux glaces
    if mode == 'dive': s.set(12, 10, WHITE)
    return outline(s)

# ------------------------------------------------------------ carte
def vgrid(): return [[0] * (COLS + 1) for _ in range(ROWS + 1)]
IV = vgrid(); TV = vgrid()
for r in range(3, ROWS + 1):
    for c in range(8, 14): IV[r][c] = 1
for c in (9, 10, 11, 12): IV[2][c] = 1
for c in list(range(0, 8)): TV[4][c] = 1
for (r, c) in ((5, 3), (6, 3), (7, 3), (5, 4), (6, 4), (7, 4)): TV[r][c] = 1
for (r, c) in ((3, 14), (4, 14), (3, 15), (4, 15), (2, 14), (2, 15)): TV[r][c] = 1
def tmask(V, r, c): return V[r][c] | (V[r][c + 1] << 1) | (V[r + 1][c] << 2) | (V[r + 1][c + 1] << 3)
FV = {(r, c): (r * 5 + c * 7 + r * c) % 4 for r in range(ROWS) for c in range(COLS)}

def ground(t):
    sc = S(W, Hh); k = t % 4
    for r in range(ROWS):
        for c in range(COLS):
            x, y = c * 16, HUD + r * 16
            if r < 2: sc.paste(cliff_snow(r, (c * 3 + 1) % 4), x, y); continue
            im = tmask(IV, r, c); tm = tmask(TV, r, c)
            if im: sc.paste(ice_c(im, k), x, y)
            elif tm: sc.paste(trail_c(tm), x, y)
            else: sc.paste(snow_t(FV[(r, c)]), x, y)
    return sc

def compose(t=0, mode='day', action=False, hero=None):
    sc = ground(t); Y = HUD; items = []
    def add(x, y, sp, sh=True, front=0): items.append((y + sp.h + front, x, y, sp, sh))
    # arriere-plan : arche en ruine dans la falaise (vers les ruines)
    add(196, Y - 14, ruin_pillar()); add(224, Y - 8, ruin_pillar(True))
    add(-6, Y - 18, snow_pine()); add(22, Y - 12, snow_pine()); add(98, Y - 16, dead_tree())
    add(60, Y - 20, snow_pine())
    add(-4, Y + 58, snow_pine()); add(206, Y + 70, dead_tree())
    add(150, Y + 22, ice_crystal(t // 3), True); add(30, Y + 86, drift()); add(168, Y + 96, drift(24, 8))
    add(120, Y + 36, brazier(t % 2)); add(214, Y + 44, brazier((t + 1) % 2))
    add(160, Y + 64, push_block()); add(176, Y + 48, push_block())                     # blocs a pousser sur la glace
    if not action:
        hx = hero if hero is not None else 56 + t * 2
        add(hx, Y + 44, human('right', t % 4, HERO))
        add(140 + int(6 * math.sin(t * 0.7)), Y + 86, ice_slime(t))
        add(84, Y + 18 + int(3 * math.sin(t * 0.9)), frost_bat(t), False, 60)
    else:
        add(108, Y + 62, attack('right', 1))
        add(128, Y + 66, ice_slime(1, 'attack'))
        add(70, Y + 20, burst(frost_bat(0), 1), False, 60)
        add(188, Y + 90, ice_slime(2))
    items.sort(key=lambda a: (a[0], a[1]))
    for b, x, y, sp, sh in items:
        if sh: shade_ell(sc, x + sp.w // 2, y + sp.h - 1, max(3, sp.w // 2 - 2), 2)
        sc.paste(sp, x, y)
    # flocons
    n = 26 if mode == 'blizzard' else 14
    for i in range(n):
        drift_x = (t * (4 if mode == 'blizzard' else 1)) + int(6 * math.sin((t + i * 7) * 0.3))
        fx = (i * 37 + drift_x) % W; fy = Y + ((t * (3 if mode == 'blizzard' else 2) + i * 23) % (Hh - Y))
        sc.set(fx, fy, WHITE)
        if i % 3 == 0: sc.set(fx + 1, fy, ix(Bl, H)); sc.set(fx, fy + 1, ix(Bl, H))
        if mode == 'blizzard' and i % 2: sc.set(fx - 1, fy - 1, ix(St, H)); sc.set(fx - 2, fy - 1, ix(St, L))
    if mode == 'day': pal = PAL
    elif mode == 'blizzard': pal = tint(PAL, (0.78, 0.86, 1.0), 0.18, (120, 140, 190))
    else: pal = tint(PAL, (0.4, 0.5, 0.82), 0.2, (10, 24, 60))
    im = sc.image(pal); bg = Image.new('RGBA', (W, Hh), tuple(pal[BLACK]) + (255,)); bg.alpha_composite(im)
    if mode == 'night':                                                                 # braseros et cristal eclairent
        glow_at(bg, 128, Y + 44, 26, (200, 110, 30), 0.9); glow_at(bg, 222, Y + 52, 24, (200, 110, 30), 0.8)
        glow_at(bg, 161, Y + 36, 22, (60, 140, 220), 0.7)
    bg.alpha_composite(hud_s(t, (4, 5) if not action else (3, 5)).image(PAL), (0, 0))
    mk.text(bg, "x31", 17, 17, 1, (255, 248, 232)); mk.text(bg, "x2", 63, 17, 1, (255, 248, 232))
    return bg

from forest_scene import glow_at
def up(im, sc=4): return im.convert('RGB').resize((im.width * sc, im.height * sc), Image.NEAREST)

def sheet():
    items = [snow_pine(), dead_tree(), ice_crystal(), ruin_pillar(), ruin_pillar(True), brazier(0), push_block(), drift(),
             ice_slime(0), ice_slime(2), ice_slime(1, 'attack'), frost_bat(0), frost_bat(1), frost_bat(0, 'dive')]
    s = S(7 * 40 + 4, 2 * 54 + 4)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, ix(St, L) if (x // 4 + y // 4) % 2 else ix(St, H))
    for i, it in enumerate(items): s.paste(it, 2 + (i % 7) * 40 + (40 - it.w) // 2, 2 + (i // 7) * 54 + (54 - it.h) // 2)
    return s

if __name__ == '__main__':
    up(compose(2, 'day')).save(f'{OUT}/T1_frost_day.png')
    up(compose(3, 'day', action=True)).save(f'{OUT}/T1_frost_action.png')
    up(compose(5, 'blizzard', hero=90)).save(f'{OUT}/T1_frost_blizzard.png')
    up(compose(6, 'night', hero=96)).save(f'{OUT}/T1_frost_night.png')
    s = sheet(); s.image().resize((s.w * 4, s.h * 4), Image.NEAREST).save(f'{OUT}/T1_frost_sheet.png')
    fr = [up(compose(t, 'day'), 3) for t in range(16)]
    fr[0].save(f'{OUT}/T1_frost.gif', save_all=True, append_images=fr[1:], duration=110, loop=0)
    print('ok')
