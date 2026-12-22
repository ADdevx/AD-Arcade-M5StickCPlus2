# Icones du menu v3 : UN gros sujet, dessine en 32x32 puis double (gros pixels nets), fond simple.
# Lisible aussi en petit sur les cotes du menu. Remplace dans icons2.all_icons() les icones trop chargees.
import math, os
from PIL import Image
from engine import *
import arcade4 as A, lander, td, fishart, invaders as iv, pinball as pb
def x2(s, pal=None): return (s.image(pal) if pal else s.image()).convert('RGB').resize((64, 64), Image.NEAREST)
def fill(f):
    s = S(32, 32)
    for y in range(32):
        for x in range(32): s.set(x, y, f(x, y))
    return s
def sky(cols, stops):                             # aplats + une seule rangee tramee entre deux couleurs
    def f(x, y):
        k = max(i for i in range(len(stops)) if y >= stops[i]); n = min(k + 1, len(stops) - 1)
        return cols[n] if n > k and y == stops[n] - 1 and x % 2 else cols[k]
    return f
def rect(s, x0, y0, x1, y1, r):                   # bloc a biseau, contour noir
    for y in range(y0 - 1, y1 + 2):
        for x in range(x0 - 1, x1 + 2): s.set(x, y, BLACK)
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1): s.set(x, y, ix(r, 4 if y == y0 else 1 if y == y1 or x == x1 else 3 if x == x0 else 2))
def maze():
    s = fill(lambda x, y: ix(St, 0) if x % 8 == 0 or y % 8 == 0 else ix(St, 1))
    for (x0, y0, x1, y1) in ((0, 0, 31, 1), (0, 0, 1, 31), (30, 0, 31, 31), (0, 30, 31, 31), (11, 2, 12, 20), (20, 11, 21, 29)):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): s.set(x, y, ix(E, 4) if y == y0 or x == x0 else ix(E, 2))
        if y1 < 30:
            for x in range(x0, x1 + 1):
                if 1 < x < 30: s.set(x, y1 + 1, BLACK)
    for y in range(-4, 5):
        for x in range(-4, 5):
            d = math.hypot(x, y)
            if d < 4.6: s.set(26 + x - (1 if x > 3 else 0), 25 + y, WHITE if d < 1.2 else ix(G, 4) if d < 2.6 else ix(G, 3) if d < 3.7 else ix(F, 1))
    A.ball(s, 6, 7, 3, Tc)
    for x, y in ((6, 13), (6, 17), (6, 21), (6, 25), (10, 25), (14, 25), (16, 21), (16, 17), (16, 13), (16, 9), (16, 5), (20, 5), (24, 5), (26, 9), (26, 13), (26, 17)): s.set(x, y, GOLD); s.set(x + 1, y, GOLD)
    return s
def breakout():
    s = fill(lambda x, y: BLACK if y % 8 == 7 or (x + (y // 8 % 2) * 6) % 12 == 0 else ix(St, 0))
    for j, r in enumerate((Tc, E, G)):
        for i in range(3):
            if (j, i) != (2, 1): rect(s, 1 + i * 11 - (0 if j != 1 else 0), 2 + j * 5, 8 + i * 11, 4 + j * 5, r)
    for i, c in enumerate((GOLD, ix(Tc, 3), ix(Tc, 2))): [s.set(17 - i - 1 + a, 22 + i * 2 + b, c) for a in (0, 1) for b in (0, 1)]
    A.ball(s, 18, 19, 2, E); rect(s, 6, 27, 25, 29, St)
    for a in (6, 22):
        for y in range(27, 30):
            for x in range(a, a + 4): s.set(x, y, ix(Tc, 4 if y == 27 else 3 if y == 28 else 1))
    return s
def invaders():
    s = fill(sky([BLACK, ix(Bl, 0), ix(Tc, 0)], [0, 15, 27]))
    for x, y in ((3, 4), (28, 7), (3, 17), (27, 19), (25, 2)): s.set(x, y, WHITE)
    s.paste(iv.JELLY[0], 8, 1)
    for y in range(16, 19): s.set(15, y, WHITE); s.set(16, y, GOLD)
    c = iv.cannon(); s.paste(c, 16 - c.w // 2, 32 - c.h + 2); return s
def slalom():
    s = fill(lambda x, y: WHITE if x + y < 36 or (x + y < 39 and (x + y) % 2) else ix(Bl, 4))
    for i in range(12):
        for d in (0, 6): s.set(19 + d - i // 3, i, ix(Bl, 3))
    p = A.small_pine(); s.paste(p, -9, -8); k = A.skier(-1); s.paste(k, 5, 4); return s
def stack():
    s = fill(sky([ix(Bl, 2), ix(Bl, 3), ix(Bl, 4)], [0, 10, 21]))
    for y in range(29, 32):
        for x in range(32): s.set(x, y, ix(G, 3 if y == 29 else 2))
    for x0, y0, x1, r in ((5, 23, 26, Tc), (7, 17, 26, E), (7, 11, 23, G), (12, 3, 27, Bl)): rect(s, x0, y0, x1, y0 + 4, r)
    return s
def racing():
    im = Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'icon_src', 'g08_2.ppm')).convert('RGB').crop((104, 87, 136, 119))
    road = (64, 68, 80); px = im.load(); road = px[1, 1]
    for y in range(32):
        for x in range(32):
            if x < 7 or x > 25: px[x, y] = road
            if x in (2, 3, 28, 29): px[x, y] = (230, 230, 230) if y % 12 < 7 else road
    return im.resize((64, 64), Image.NEAREST)
def fish():
    s = fill(sky([ix(Bl, 3), ix(Bl, 2), ix(Bl, 1)], [0, 7, 19]))
    for y in range(28, 32):
        for x in range(32): s.set(x, y, ix(E, 4) if y == 28 else ix(E, 3))
    for x in (3, 7, 27): [s.set(x + (y // 2) % 2, y, ix(G, 2 + y % 2)) for y in range(21, 29)]
    f = fishart.fish_sprite(26, 'clown'); s.paste(f, (32 - f.w) // 2, 3)
    for x, y in ((28, 3), (25, 1), (29, 7)): s.set(x, y, WHITE)
    return s
def tetris():
    s = fill(lambda x, y: ix(Bl, 0) if x % 7 == 1 or y % 7 == 1 else BLACK)
    def cell(x, y, r): rect(s, 2 + x * 7, 2 + y * 7, 7 + x * 7, 7 + y * 7, r)
    for x, y, r in ((0, 3, Bl), (0, 2, Bl), (1, 3, Bl), (2, 3, G), (3, 3, G), (3, 2, G), (1, 0, Tc), (2, 0, Tc), (2, 1, Tc)): cell(x, y, r)
    return s
def landing():
    s = fill(lambda x, y: BLACK)
    for x, y in ((3, 3), (8, 9), (27, 14), (2, 16), (29, 21), (23, 2)): s.set(x, y, WHITE)
    for (x, y) in m_ell(22, 1, 30, 9): s.set(x, y, ix(Bl, 3) if x + y < 30 else ix(Bl, 1))
    for x, y in ((24, 3), (25, 3), (25, 4), (27, 5), (26, 7)): s.set(x, y, ix(G, 3))
    for x in range(32):
        for y in range(28 - (1 if x < 5 or x > 27 else 0), 32): s.set(x, y, ix(St, 4) if y < 29 else ix(St, 2) if (x * 7 + y * 5) % 11 else ix(St, 1))
    p = lander.ship_sprite(); p = p[0] if isinstance(p, tuple) else p; s.paste(p, 4, 5); return s
def tower():
    s = fill(lambda x, y: ix(G, 2) if hsh(x, y, 3) % 9 else ix(G, 3))
    for y in range(24, 31):
        for x in range(32): s.set(x, y, ix(E, 4) if y == 24 else ix(E, 1) if y == 30 else ix(E, 3))
    t = td.tower_archer(2); s.paste(t, 4, 0); return s
def flipper():
    s = fill(lambda x, y: ix(Bl, 1) if (x + y) % 8 else ix(Bl, 0))
    b = pb.bumper(True); s.paste(b, 0, 0)
    for x, y in ((23, 3), (28, 3), (28, 8)): s.set(x, y, GOLD); s.set(x + 1, y, GOLD); s.set(x, y + 1, GOLD); s.set(x + 1, y + 1, GOLD)
    for ox, sg in ((3, 1), (28, -1)):              # deux gros battes
        for t in range(12):
            for k in range(-2, 3):
                if abs(k) <= 2 - t // 7: s.set(ox + sg * t, 24 + t // 3 + k, ix(Tc, 4) if k < 0 else ix(Tc, 3) if k == 0 else ix(Tc, 1))
        s.set(ox, 24, GOLD); s.set(ox + sg, 24, GOLD)
    A.ball(s, 23, 17, 4, St); return s
def music():
    s = fill(lambda x, y: ix(Tc, 1) if y < 16 else ix(Tc, 0)); N = set()
    for cx, cy in ((8, 25), (21, 22)): N |= {(x, y) for x, y in m_ell(cx - 4, cy - 3, cx + 4, cy + 3)} | {(cx + 3 + k, y) for k in (0, 1) for y in range(cy - 18, cy)}
    N |= {(x, y + 7 - (x - 11) // 4 + k) for x in range(11, 26) for k in range(4) for y in (0,)}
    for x, y in N:
        for a in (-1, 0, 1):
            for b in (-1, 0, 1): s.set(x + a, y + b, BLACK)
    for x, y in N: s.set(x, y, WHITE if (x - 1, y) not in N or (x, y - 1) not in N else GOLD)
    return s

ALL = {3: maze, 4: breakout, 5: invaders, 6: slalom, 7: stack, 8: racing, 11: fish, 12: tetris, 14: landing, 16: tower, 17: flipper, 22: music}
def big_icons(): return {k: (r if isinstance(r, Image.Image) else x2(r)) for k, r in ((k, f()) for k, f in ALL.items())}
if __name__ == '__main__':
    I = big_icons(); im = Image.new('RGB', (7 * 264, 4 * 264 + 10), (40, 40, 60))
    for n, k in enumerate(I): im.paste(I[k].resize((256, 256), 0), (n % 7 * 264, n // 7 * 264)); im.paste(I[k], (n * 74, 540))
    im.crop((0, 0, 7 * 264, 610)).save('preview/icons3.png')
