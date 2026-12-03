# EMBERWOOD chapitre 2 - zone 3 : les ruines gelees + le boss FROST WYRM (serpent-dragon de glace, original)
# Planche : preview/T3_wyrm_sheet.png, T3_wyrm_arena.png (x4)
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cover'))
from icecave import *
from icecave import _ice_wall
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preview')

def _scales(s, m, cx, cy, rx, ry, base=Bl, seed=0):
    """corps sphere + rangees d'ecailles en arcs + crete"""
    for (x, y) in m:
        dx = (x - cx) / max(1, rx); dy = (y - cy) / max(1, ry)
        v = 2.7 - dx * 0.7 - dy * 1.2
        if ((x + (y // 3) * 2) % 5 == 0) and dy > -0.5: v -= 0.8       # bord des ecailles
        s.set(x, y, ix(base, dt(v, x, y, 1, 4)))
    for (x, y) in m:                                                    # ventre clair
        dy = (y - cy) / max(1, ry)
        if dy > 0.45 and (x + y) % 2 == 0: s.set(x, y, ix(St, H) if dy < 0.8 else ix(St, L))

def wyrm_seg(r=8, k=0, frost=True):
    """segment du corps (vu de dessus/3-4), avec pique de glace dorsale"""
    s = S(2 * r + 4, 2 * r + 8); cx, cy = r + 2, r + 6
    m = m_ell(2, 6, 2 * r + 2, 2 * r + 6)
    _scales(s, m, cx, cy, r, r)
    if frost:                                                           # pique dorsale
        h = 3 + r // 3
        for j in range(h):
            w = max(0, (h - j) // 3)
            for x in range(cx - w, cx + w + 1): s.set(x, cy - r + 1 - j, ix(Bl, H) if x <= cx else ix(Bl, L))
        s.set(cx, cy - r + 1 - h, WHITE)
    return outline(s)

def wyrm_head(mode='shut', k=0):
    """tete (regarde a droite) : museau long, cornes de glace, oeil qui luit, gueule qui s'ouvre (souffle)"""
    s = S(44, 34); oy = 6
    open_ = mode in ('open', 'breath')
    skull = m_ell(2, oy + 4, 26, oy + 24)
    snout = m_poly([(18, oy + 8), (41, oy + 12), (42, oy + 16), (20, oy + 18)])
    jaw = m_poly([(16, oy + 18), (40, oy + 20 + (7 if open_ else 0)), (38, oy + 23 + (8 if open_ else 0)), (14, oy + 24)])
    _scales(s, skull, 14, oy + 14, 12, 10)
    for (x, y) in snout:
        s.set(x, y, ix(Bl, dt(3.0 - (y - oy - 8) * 0.18, x, y, 1, 4)))
    for (x, y) in jaw:
        s.set(x, y, ix(Bl, dt(2.0 - (y - oy - 18) * 0.12, x, y, 0, 3)))
    if open_:                                                           # gueule : interieur sombre + crocs
        mouth = m_poly([(20, oy + 18), (40, oy + 16), (40, oy + 21), (20, oy + 20)])
        for p in mouth: s.set(*p, ix(Tc, S_) if p[1] < oy + 19 else BLACK)
        for x in range(23, 40, 4): s.set(x, oy + 17, WHITE); s.set(x + 1, oy + 22, WHITE)
    else:
        for x in range(22, 40, 4): s.set(x, oy + 18, WHITE)            # crocs qui depassent
    for x in range(19, 41): s.set(x, oy + 13, ix(Bl, H)) if x % 3 else None   # arete du museau
    s.set(40, oy + 12, ix(Bl, S_)); s.set(38, oy + 12, ix(Bl, S_))      # narines
    for p in m_ell(13, oy + 9, 18, oy + 13): s.set(*p, BLACK)            # oeil
    s.set(15, oy + 10, ix(Bl, H)); s.set(16, oy + 10, WHITE); s.set(16, oy + 11, ix(Bl, H))
    for x in range(12, 20): s.set(x, oy + 8, ix(Bl, O))                  # arcade sourciliere
    # cornes de glace
    for (bx, by, ln, dx) in ((8, oy + 6, 12, -0.55), (14, oy + 5, 10, -0.25)):
        for j in range(ln):
            x = int(bx + dx * j); y = by - j
            s.set(x, y, WHITE if j > ln - 3 else ix(Bl, H)); s.set(x + 1, y, ix(Bl, L) if j < ln - 2 else None) if j < ln - 2 else None
    # collerette de piques derriere la tete
    for j, (x, y) in enumerate(((3, oy + 8), (1, oy + 13), (2, oy + 18), (4, oy + 22))):
        for i in range(4): s.set(x - i, y - i // 2, ix(Bl, H) if i < 3 else WHITE)
    outline(s)
    if mode == 'breath':
        for i in range(6): s.set(41 + (i % 3), oy + 17 + i - 3, WHITE)
    if mode == 'hurt':
        for y in range(s.h):
            for x in range(s.w):
                v = s.get(x, y)
                if v is not None and v < 45 and tone_of(v) >= 2: s.set(x, y, WHITE)
    return s

def wyrm_tail():
    s = S(20, 14)
    m = m_poly([(0, 7), (12, 2), (19, 6), (12, 12)])
    _scales(s, m, 10, 7, 8, 5)
    for (x, y) in ((16, 3), (17, 2), (18, 1), (16, 11), (17, 12)): s.set(x, y, ix(Bl, H))
    return outline(s)

def ice_shard(k=0):
    s = S(9, 9)
    pts = [(4, 0), (6, 3), (8, 4), (6, 5), (4, 8), (2, 5), (0, 4), (2, 3)]
    m = m_poly(pts)
    for (x, y) in m: s.set(x, y, WHITE if (x + y + k) % 3 == 0 else ix(Bl, H))
    s.set(4, 4, WHITE)
    return outline(s)

def icicle_fall():
    s = S(8, 18)
    for y in range(17):
        w = max(0, 3 - y // 5)
        for x in range(4 - w, 4 + w + 1): s.set(x, y, WHITE if x < 4 else ix(Bl, H if y < 10 else L))
    return outline(s)

def rune_crystal(lit=False):
    """cristal-runique a frapper (eteint / allume)"""
    s = S(18, 28)
    m = m_poly([(9, 0), (15, 6), (14, 22), (4, 22), (3, 6)])
    for (x, y) in m:
        side = x < 9
        if lit: c = WHITE if (x == 9 or (side and y < 8)) else (ix(Bl, H) if side else ix(Bl, L))
        else: c = ix(Bl, L) if x == 9 else (ix(Bl, B) if side else ix(Bl, S_))
        s.set(x, y, c)
    for (x, y) in ((7, 10), (8, 11), (9, 12), (10, 13), (9, 14), (8, 15)): s.set(x, y, GOLD if lit else ix(Bl, O))   # rune
    for x in range(2, 17):
        for y in (23, 24, 25): s.set(x, y, ix(St, L if y == 23 else (B if y == 24 else S_)))
    return outline(s)

def ice_statue():
    s = recolor(statue(), _ice_wall)
    return s

def sheet():
    items = [wyrm_head('shut'), wyrm_head('open'), wyrm_head('breath'), wyrm_head('hurt'), wyrm_seg(9), wyrm_seg(7), wyrm_seg(5), wyrm_tail(),
             ice_shard(0), icicle_fall(), rune_crystal(False), rune_crystal(True), ice_statue()]
    s = S(7 * 52 + 4, 2 * 64 + 4)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, ix(St, S_) if (x // 4 + y // 4) % 2 else ix(St, O))
    for i, it in enumerate(items): s.paste(it, 2 + (i % 7) * 52 + (52 - it.w) // 2, 2 + (i // 7) * 64 + (64 - it.h) // 2)
    return s

def arena_preview():
    from scene import hud_s, HUD
    W_, H_ = 240, 135; sc = S(W_, H_)
    grid = [[1] * 15] + [[1] + [2] * 13 + [1]] + [[1] + [0] * 13 + [1] for _ in range(5)]
    def wl(r, c): return r < 0 or c < 0 or c >= 15 or (r < 7 and grid[r][c] > 0)
    for r in range(7):
        for c in range(15):
            g = grid[r][c]; x, y = c * 16, HUD + r * 16
            if g == 1:
                m = sum(b << i for i, b in enumerate((wl(r - 1, c), wl(r, c + 1), wl(r + 1, c) if r + 1 < 7 else 1, wl(r, c - 1))))
                sc.paste(ice_wall_top(m), x, y)
            elif g == 2: sc.paste(ice_wall_face(c % 4), x, y)
            else: sc.paste(ice_slab((r * 5 + c * 3) % 5), x, y)
    sc.paste(ice_pool(96, 30), 72, HUD + 64)
    # le wyrm qui serpente
    path = [(150 - i * 7, 70 + int(14 * math.sin(i * 0.55))) for i in range(12)]
    for i in range(len(path) - 1, 0, -1):
        x, y = path[i]; r = 9 if i < 4 else (7 if i < 8 else 5)
        sp = wyrm_seg(r) if i < len(path) - 1 else wyrm_tail().mirror()
        sc.paste(sp, x - sp.w // 2, HUD + y - sp.h // 2)
    hd = wyrm_head('open'); sc.paste(hd, 150, HUD + 52)
    for i in range(5): sc.paste(ice_shard(i), 196 + i * 4, HUD + 50 + (i - 2) * 9)
    sc.paste(icicle_fall(), 60, HUD + 30); sc.paste(human('right', 1, HERO), 40, HUD + 70)
    im = sc.image(MID); bg = Image.new('RGBA', (W_, H_), tuple(MID[BLACK]) + (255,)); bg.alpha_composite(im)
    lit = sc.image(LIT)
    from PIL import ImageDraw
    mask = Image.new('L', (W_, H_), 0); d = ImageDraw.Draw(mask)
    for (cx, cy, r) in ((48, HUD + 80, 40), (170, HUD + 66, 50), (120, HUD + 40, 30)): d.ellipse((cx - r, cy - r * 0.8, cx + r, cy + r * 0.8), fill=255)
    bg.paste(lit, (0, 0), mask)
    bg.alpha_composite(hud_s(2, (5, 6)).image(PAL), (0, 0))
    return bg

if __name__ == '__main__':
    s = sheet(); s.image(LIT).resize((s.w * 4, s.h * 4), Image.NEAREST).save(f'{OUT}/T3_wyrm_sheet.png')
    arena_preview().convert('RGB').resize((960, 540), Image.NEAREST).save(f'{OUT}/T3_wyrm_arena.png')
    print('ok')
