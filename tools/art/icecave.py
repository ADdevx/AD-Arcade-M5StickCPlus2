# EMBERWOOD chapitre 2 - zone 2 : les grottes de glace (Ice Caves)
# Tuiles reprises de la crypte et passees "a la glace", decor glace, lanterne, chevalier givre.
# Planche : preview/T2_icecave_room.png, T2_icecave_sheet.png (x4)
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cover'))
from crypt import *
import frost as FR
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preview')

def recolor(s, fn):
    n = s.copy()
    for y in range(n.h):
        for x in range(n.w):
            v = n.p[y][x]
            if v is not None: n.p[y][x] = fn(v, x, y)
    return n

# pierre -> glace bleue (murs), joints en pierre sombre, givre en reflets
def _ice_wall(v, x, y):
    r, t = ramp_of(v), tone_of(v)
    if r == St: return ix(Bl, t) if t >= 1 else ix(St, O)
    if r in (Wd, E, Tc): return ix(St, max(0, t - 1))
    if v == GOLD: return ix(Bl, H)
    return v
def ice_wall_top(mask): return recolor(wall_top(mask), _ice_wall)
def ice_wall_face(v=0):
    s = recolor(wall_face(v), _ice_wall)
    for x in range(16):                                         # givre qui coule du haut
        h = 1 + hsh(x, v, 12) % 3
        for y in range(h): s.set(x, y, WHITE if y == 0 else ix(Bl, H))
    return s
# dalles -> roche gelee (gris bleute) avec plaques de givre
def ice_slab(v):
    s = slab_floor(v)
    def f(c, x, y):
        r, t = ramp_of(c), tone_of(c)
        if r == St: return ix(St, t)
        if r in (Wd, E, G, F): return ix(Bl, max(0, min(3, t)))
        return c
    s = recolor(s, f)
    for y in range(16):
        for x in range(16):
            if fnoise(x, y, 160 + v) > 0.35 and (x + y) % 2 == 0: s.set(x, y, ix(Bl, L) if fnoise(x, y, 161) > 0 else ix(St, H))
    if v == 2:
        for (x, y) in ((4, 5), (11, 9), (7, 12)): s.set(x, y, WHITE)
    return s

def icicles(w=32, seed=0):
    """rangee de glacons pendus (decor colle sous le mur)"""
    s = S(w, 14)
    for x in range(0, w, 3):
        ln = 3 + hsh(x, seed, 7) % 10
        for j in range(ln):
            c = WHITE if j < 2 else (ix(Bl, H) if j < ln - 2 else ix(Bl, L))
            s.set(x, j, c)
            if j < ln // 2: s.set(x + 1, j, ix(Bl, L) if j > 1 else ix(Bl, H))
    return s

def ice_pool(w=48, h=22):
    """flaque gelee sur le sol (on y glisse)"""
    s = S(w, h)
    m = m_ell(0, 0, w - 1, h - 1)
    for (x, y) in m:
        dx = (x - w / 2) / (w / 2); dy = (y - h / 2) / (h / 2)
        t = dt(3.3 - dy * 0.8 - dx * 0.3, x, y, 2, 4)
        s.set(x, y, ix(Bl, t))
        if (x - y * 2) % 17 in (0, 1) and dx * dx + dy * dy < 0.6: s.set(x, y, WHITE)
    for (x, y) in m:
        if (x, y - 1) not in m: s.set(x, y, WHITE)
        elif (x, y + 1) not in m: s.set(x, y, ix(Bl, S_))
    return s

def frozen_fall(k):
    """cascade gelee qui descend du mur (decor)"""
    s = S(24, 34)
    for x in range(2, 22):
        h = 26 + int(4 * math.sin(x * 0.7)) + (hsh(x, 0, 3) % 4)
        for y in range(h):
            t = H if (x + k) % 6 < 2 else (L if x % 3 else B)
            if y > h - 4: t = B
            s.set(x, y, ix(Bl, t))
        s.set(x, h, ix(Bl, S_))
    for y in range(0, 30, 5): s.set(6 + (y + k) % 12, y, WHITE)
    for x in range(0, 24): s.set(x, 33, ix(St, L)) if x % 2 else None
    return outline(s)

def lantern_item(k=0):
    s = S(12, 16)
    for (x, y) in m_rect(3, 4, 8, 12): s.set(x, y, ix(Wd, S_) if x in (3, 8) or y in (4, 12) else (GOLD if (k + y) % 3 else ix(Pl, H)))
    for (x, y) in m_rect(4, 6, 7, 10): s.set(x, y, WHITE if (x + y + k) % 3 == 0 else GOLD)
    for x in range(4, 8): s.set(x, 3, ix(Wd, B)); s.set(x, 13, ix(Wd, B))
    for p in ((5, 1), (6, 1), (4, 2), (7, 2)): s.set(*p, ix(St, L))
    return outline(s)

def frost_knight(k, mode='walk'):
    """chevalier fantome pris dans la glace (vu de 3/4, regarde a droite) : heaume a visiere en T et yeux qui luisent,
    bouclier rond au flocon, cuirasse givree, cape dechiree derriere, grande epee de glace"""
    s = S(30, 34)
    bob = [0, -1, 0, -1][k % 4] if mode == 'walk' else 0
    step = [(-2, 2), (0, 0), (2, -2), (0, 0)][k % 4] if mode == 'walk' else (-1, 2)
    # cape (derriere, a gauche), dechiree
    for y in range(11 + bob, 27):
        w = 3 + (y - 11) // 4
        for x in range(9 - w, 10):
            if y > 23 and (x + y + k) % 3 == 0: continue
            s.set(x, y, ix(Bl, 1 if x < 9 - w + 2 else 2))
    # jambes (greves) + solerets
    for i, lx in enumerate((11, 15)):
        o = step[i]
        for y in range(21, 28):
            xx = lx + (o * (y - 21) // 6)
            s.set(xx, y + bob // 2, ix(St, 3)); s.set(xx + 1, y + bob // 2, ix(St, 2)); s.set(xx + 2, y + bob // 2, ix(St, 1))
        for d in range(-1, 4): s.set(lx + o + d, 28, ix(St, 1) if d < 3 else ix(St, 0))
    # cuirasse
    torso = m_poly([(10, 11 + bob), (19, 11 + bob), (18, 21 + bob), (11, 21 + bob)])
    for (x, y) in torso:
        dx = (x - 14.5) / 5; dy = (y - 16 - bob) / 5
        s.set(x, y, ix(St, dt(2.9 - dx * 1.1 - dy * 0.4, x, y, 1, 4)))
    for x in range(11, 19): s.set(x, 17 + bob, ix(St, 1))                     # plastron / faulde
    for x in range(11, 19): s.set(x, 21 + bob, ix(Wd, 1)) if x % 2 else s.set(x, 21 + bob, ix(Wd, 2))   # ceinture
    s.set(15, 21 + bob, GOLD)
    for (x, y) in ((12, 13), (16, 12), (13, 19), (17, 18)): s.set(x, y + bob, ix(Bl, H))            # givre
    # epauliere avant
    for p in m_ell(16, 9 + bob, 22, 14 + bob): s.set(*p, ix(St, 3) if p[1] < 11 + bob else ix(St, 2))
    s.set(18, 10 + bob, WHITE)
    # heaume (grand heaume) + visiere en T + yeux
    helm = m_rect(10, 1 + bob, 18, 10 + bob)
    for (x, y) in helm:
        dx = (x - 14) / 4.5
        s.set(x, y, ix(St, dt(3.2 - dx * 1.2, x, y, 1, 4)))
    for x in range(10, 19): s.set(x, 1 + bob, ix(St, 4) if x < 15 else ix(St, 3))
    for x in range(13, 19): s.set(x, 5 + bob, BLACK)                            # fente horizontale
    for y in range(5 + bob, 9 + bob): s.set(16, y, BLACK)                        # fente verticale
    s.set(15, 5 + bob, ix(Bl, H)); s.set(18, 5 + bob, ix(Bl, H))               # yeux de glace
    for y in range(-3, 1): s.set(12, y + bob + 1, ix(Bl, H) if y % 2 else WHITE)   # cimier de glace
    s.set(11, bob, ix(Bl, L)); s.set(13, bob - 1, ix(Bl, L))
    # bouclier rond (devant, a gauche) avec flocon
    sh = m_ell(4, 12 + bob, 12, 22 + bob)
    for (x, y) in sh:
        e = (x - 8) ** 2 / 16 + (y - 17 - bob) ** 2 / 25
        s.set(x, y, ix(Bl, 1) if e > 0.7 else ix(Bl, dt(2.8 - (x - 8) * 0.15 - (y - 17 - bob) * 0.15, x, y, 2, 4)))
    for d in range(-2, 3): s.set(8 + d, 17 + bob, WHITE); s.set(8, 17 + bob + d, WHITE)
    s.set(7, 16 + bob, WHITE); s.set(9, 18 + bob, WHITE); s.set(9, 16 + bob, WHITE); s.set(7, 18 + bob, WHITE)
    # epee de glace (main droite)
    def blade(pts):
        for i, (x, y) in enumerate(pts):
            s.set(x, y, ix(Wd, 1) if i < 2 else (WHITE if i % 4 == 0 else ix(Bl, H)))
            if i >= 2 and i < len(pts) - 1: s.set(x + 1, y, ix(Bl, L))
    if mode == 'walk':
        hx, hy = 21, 18 + bob
        blade([(hx, hy - i) for i in range(16)])
        for d in (-2, -1, 1, 2): s.set(hx + d, hy - 2, ix(Wd, 2))                 # garde
    elif k == 0:                                                                  # epee levee au-dessus du heaume
        blade([(20 - i // 3, 10 + bob - i) for i in range(13)])
    else:                                                                          # coup en avant + arc de givre
        blade([(19 + i, 15 + bob + i // 5) for i in range(11)])
        for (x, y) in ((28, 9), (29, 13), (29, 17), (28, 21), (26, 24)): s.set(x, y, WHITE); s.set(x - 1, y, ix(Bl, H))
    outline(s)
    return s

# ------------------------------------------------------------ planche
def cave_preview():
    from scene import hud_s, HUD
    W_, H_ = 240, 135
    sc = S(W_, H_)
    grid = [[1] * 15] + [[1] + [2] * 13 + [1]] + [[1] + [0] * 13 + [1] for _ in range(5)]
    for r in (0, 1): grid[r][7] = 0
    for r in (3, 4): grid[r][14] = 0
    def wl(r, c): return r < 0 or c < 0 or c >= 15 or (r < 7 and grid[r][c] > 0)
    for r in range(7):
        for c in range(15):
            g = grid[r][c]; x, y = c * 16, HUD + r * 16
            if g == 1:
                m = sum(b << i for i, b in enumerate((wl(r - 1, c), wl(r, c + 1), wl(r + 1, c) if r + 1 < 7 else 1, wl(r, c - 1))))
                sc.paste(ice_wall_top(m), x, y)
            elif g == 2: sc.paste(ice_wall_face(c % 4), x, y)
            else: sc.paste(ice_slab((r * 7 + c * 3) % 5), x, y)
    sc.paste(icicles(40, 1), 20, HUD + 30); sc.paste(icicles(48, 2), 150, HUD + 30)
    sc.paste(frozen_fall(0), 40, HUD + 6)
    sc.paste(ice_pool(64, 24), 90, HUD + 70); sc.paste(FR.push_block(), 110, HUD + 58)
    sc.paste(FR.ice_crystal(0), 190, HUD + 40); sc.paste(FR.ice_crystal(1), 20, HUD + 76)
    sc.paste(chest(), 196, HUD + 86); sc.paste(lantern_item(0), 70, HUD + 52)
    sc.paste(frost_knight(1), 150, HUD + 58); sc.paste(frost_knight(0, 'attack'), 40, HUD + 40)
    sc.paste(FR.ice_slime(1), 120, HUD + 96); sc.paste(FR.frost_bat(1), 100, HUD + 36)
    sc.paste(human('up', 0, HERO), 112, HUD + 80)
    im = sc.image(MID); bg = Image.new('RGBA', (W_, H_), tuple(MID[BLACK]) + (255,)); bg.alpha_composite(im)
    lit = sc.image(LIT)
    from PIL import ImageDraw
    mask = Image.new('L', (W_, H_), 0); d = ImageDraw.Draw(mask)
    for (cx, cy, r) in ((120, HUD + 88, 40), (199, HUD + 54, 26), (29, HUD + 88, 24), (76, HUD + 60, 22)): d.ellipse((cx - r, cy - r * 0.8, cx + r, cy + r * 0.8), fill=255)
    bg.paste(lit, (0, 0), mask)
    bg.alpha_composite(hud_s(2, (4, 6)).image(PAL), (0, 0))
    return bg

def sheet():
    items = [ice_wall_face(0), ice_wall_face(1), ice_slab(0), ice_slab(2), icicles(32), ice_pool(), frozen_fall(0), lantern_item(0),
             frost_knight(0), frost_knight(1), frost_knight(2), frost_knight(0, 'attack'), frost_knight(1, 'attack')]
    s = S(7 * 52 + 4, 2 * 44 + 4)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, ix(St, S_) if (x // 4 + y // 4) % 2 else ix(St, O))
    for i, it in enumerate(items): s.paste(it, 2 + (i % 7) * 52 + (52 - it.w) // 2, 2 + (i // 7) * 44 + (44 - it.h) // 2)
    return s

if __name__ == '__main__':
    im = cave_preview(); im.convert('RGB').resize((960, 540), Image.NEAREST).save(f'{OUT}/T2_icecave_room.png')
    s = sheet(); s.image(LIT).resize((s.w * 4, s.h * 4), Image.NEAREST).save(f'{OUT}/T2_icecave_sheet.png')
    print('ok')
