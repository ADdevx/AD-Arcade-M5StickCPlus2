# Planches d'art : remasters 16 bits de Maze, Breakout, Stack et Slalom. Sortie : preview/S7..S10_*.png + .gif
# Tailles et zones de choc du jeu actuel conservees (cases 15 px et murs 2 px, briques 18x7, etages 9 px, skieur y=40).
import os, math, random, sys
from PIL import Image
from engine import *
from lander import txt5, F35
from frost import snow_pine
F35.update({'W': '101101111111101', 'M': '101111111101101', 'P': '110101110100100', ':': '000010000010000', 'K': '101101110101101'})
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preview')
W, Hh = 240, 135
B4 = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
def dth(x, y): return (B4[y & 3][x & 3] + 0.5) / 16
def big(s, k=4): return s.image().resize((s.w * k, s.h * k), Image.NEAREST)
def gif(name, frames, ms=70): frames[0].save(os.path.join(OUT, name), save_all=True, append_images=frames[1:], duration=ms, loop=0)
def P(im): return im.convert('P', palette=Image.ADAPTIVE)
def ball(img, cx, cy, r, ramp):                   # bille eclairee
    for y in range(-r - 1, r + 2):
        for x in range(-r - 1, r + 2):
            d = math.hypot(x, y)
            if d > r + 1.1: continue
            if d > r + 0.35: img.set(cx + x, cy + y, BLACK); continue
            li = -0.6 * x / r - 0.65 * y / r + 0.45
            img.set(cx + x, cy + y, ix(ramp, 4 if li > 1.0 else 3 if li > 0.6 else 2 if li > 0.1 else 1 if li > -0.35 else 0))
    img.set(cx - r // 2, cy - r // 2, WHITE); img.set(cx - r // 2 - 1, cy - r // 2, WHITE)
def spr(rows, m):
    s = S(max(map(len, rows)), len(rows))
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c in m: s.set(x, y, m[c])
    return s
HEART = spr(['.11.11.', '1431431', '1344331', '1333331', '.13331.', '..131..', '...1...'], {'1': ix(Tc, O), '3': ix(Tc, B), '4': ix(Tc, H)})
def bar(img, y0, h, r=Wd):                        # bandeau bois comme Snake / Emberwood
    for y in range(h):
        for x in range(W):
            v = ix(r, B) if y == 0 else ix(r, O) if y >= h - 1 else ix(r, S_)
            if 0 < y < h - 1 and (x + y * 3 + hsh(x // 9, y, 2) % 3) % 9 == 0: v = ix(r, O)
            img.set(x, y0 + y, v)

# ================================================================ MAZE : crypte a ciel ouvert, mosaique, murs avec face, torches
CELL, COLS, ROWS = 15, 16, 8
def maze_gen(seed):
    rd = random.Random(seed); R = [[1] * COLS for _ in range(ROWS)]; Bm = [[1] * COLS for _ in range(ROWS)]
    vis = {(0, 0)}; st = [(0, 0)]
    while st:
        x, y = st[-1]; n = [(a, b) for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)) if 0 <= a < COLS and 0 <= b < ROWS and (a, b) not in vis]
        if not n: st.pop(); continue
        a, b = rd.choice(n)
        if a != x: R[y][min(a, x)] = 0
        else: Bm[min(b, y)][x] = 0
        vis.add((a, b)); st.append((a, b))
    for _ in range(8):
        x, y = rd.randrange(COLS - 1), rd.randrange(ROWS - 1)
        if rd.random() < .5: R[y][x] = 0
        else: Bm[y][x] = 0
    return R, Bm
def maze_scene(t, bx, by, R, Bm, holes, lvl='3', tm='00:27', best='7'):
    img = S(W, Hh)
    for y in range(120):                          # dalles de gres, une couleur par case, usure et mousse
        for x in range(W):
            cx, cy = x // CELL, y // CELL; fx, fy = x % CELL, y % CELL; h = hsh(cx, cy, 7); n = hsh(x, y, 3)
            base = 1
            v = ix(St, base)
            if h % 5 < 2: v = ix(St, 1) if (x + y) % 2 or h % 5 else ix(St, 0)
            if fx == 14 or fy == 14: v = ix(St, 0) if (x + y) % 2 else ix(St, 1)
            elif h % 9 == 0 and abs(fx - 7) + abs(fy - 7) in (3, 4): v = ix(Bl, 1)      # rosace bleue
            elif h % 9 == 0 and abs(fx - 7) + abs(fy - 7) < 1: v = ix(E, 1)
            elif n % 23 == 0: v = ix(St, base - 1)
            elif n % 61 == 0: v = ix(St, 2)
            if h % 7 == 3 and (fx + fy < 6 + n % 4) and fx and fy: v = ix(F, 1 + n % 2)
            img.set(x, y, v)
    WL = set()
    for i in range(W):
        for k in range(2): WL |= {(i, k), (i, 118 + k)}
    for i in range(120):
        for k in range(2): WL |= {(k, i), (238 + k, i)}
    for cy in range(ROWS):
        for cx in range(COLS):
            if cx < COLS - 1 and R[cy][cx]: WL |= {((cx + 1) * CELL - 1 + k, cy * CELL + j) for k in range(2) for j in range(CELL + 1)}
            if cy < ROWS - 1 and Bm[cy][cx]: WL |= {(cx * CELL + j, (cy + 1) * CELL - 1 + k) for k in range(2) for j in range(CELL + 1)}
    for (hx, hy) in holes:                        # puits sombres : rebord eclaire, eau noire
        cx, cy = hx * CELL + 7, hy * CELL + 7
        for y in range(-6, 7):
            for x in range(-6, 7):
                d = math.hypot(x, y)
                if d > 6.3: continue
                v = (ix(St, 3) if y > 1 else ix(St, 0)) if d > 5 else BLACK if d < 3.8 or y < 0 else ix(Bl, 0)
                img.set(cx + x, cy + y, v)
        if (t // 8 + hx) % 3 == 0: img.set(cx - 1, cy + 3, ix(Bl, 2)); img.set(cx, cy + 3, ix(Bl, 2))
    gx, gy = 15 * CELL + 7, 7 * CELL + 7          # portail : spirale qui tourne
    for y in range(-6, 7):
        for x in range(-6, 7):
            d = math.hypot(x, y)
            if d > 6.4: continue
            a = math.atan2(y, x) + d * 0.9 - t * 0.22; k = math.sin(a * 2)
            img.set(gx + x, gy + y, ix(F, 0) if d > 5.6 else WHITE if d < 1.3 else ix(G, 4) if k > 0.55 else ix(G, 3) if k > 0 else ix(F, 3) if k > -0.5 else ix(F, 1))
    for (x, y) in WL:                             # ombre portee des murs
        for k in (2, 3, 4):
            if (x, y + k) not in WL and y + k < 120:
                v = img.get(x, y + k)
                if v is not None and v < 45 and tone_of(v) > 0 and (k < 4 or (x + y) % 2): img.set(x, y + k, v - 1)
    for (x, y) in WL:                             # dessus clair + face sombre de 2 px (vers le bas)
        img.set(x, y, ix(E, 4) if (x, y - 1) not in WL else ix(E, 3) if hsh(x, y, 5) % 4 else ix(E, 2))
        if (x, y + 1) not in WL:
            for k in (1, 2):
                if y + k < 120: img.set(x, y + k, ix(Wd, 1) if k == 1 and (x % 5) else ix(Wd, 0))
    for (tx, ty) in ((60, 0), (180, 0), (120, 60)):   # torches : halo chaud tramé
        for y in range(-13, 16):
            for x in range(-15, 16):
                d = math.hypot(x, y) / (13.5 + math.sin(t * 0.5 + tx))
                if d < 1 and (1 - d) * 0.9 > dth(tx + x, y + 20):
                    v = img.get(tx + x, ty + y)
                    if v is not None and ramp_of(v) == St: img.set(tx + x, ty + y, ix(E, max(0, tone_of(v))))
        for j, w in enumerate([0, 1, 1, 2, 1]):
            for x in range(-w, w + 1): img.set(tx + x + (1 if (t // 3 + j) % 4 == 0 and j < 2 else 0), ty + j, WHITE if j == 3 and x == 0 else GOLD if abs(x) < w or j == 1 else ix(Tc, 3))
    for y in range(-3, 5):
        for x in range(-3, 6):
            if math.hypot(x - 1, y - 1) < 4.3:
                v = img.get(int(bx) + x + 1, int(by) + y + 1)
                if v is not None and v < 45 and tone_of(v) > 0: img.set(int(bx) + x + 1, int(by) + y + 1, v - 1)
    ball(img, int(bx), int(by), 4, Tc)
    bar(img, 120, 15)
    txt5(img, 'LEVEL ' + lvl, 6, 125, WHITE); txt5(img, tm, 110, 125, GOLD); txt5(img, 'MAX ' + best, 208, 125, ix(G, 4))
    return img
def maze_path(R, Bm):
    q = [(0, 0)]; pr = {(0, 0): None}
    for c in q:
        x, y = c
        for a, b, w in ((x + 1, y, x < 15 and R[y][x]), (x - 1, y, x > 0 and R[y][x - 1]), (x, y + 1, y < 7 and Bm[y][x]), (x, y - 1, y > 0 and Bm[y - 1][x])):
            if 0 <= a < 16 and 0 <= b < 8 and not w and (a, b) not in pr: pr[(a, b)] = c; q.append((a, b))
    p = []; c = (15, 7)
    while c: p.append(c); c = pr[c]
    return p[::-1]
def do_maze():
    R, Bm = maze_gen(5); path = maze_path(R, Bm); holes = [c for c in ((4, 5), (9, 2), (12, 6), (6, 1), (2, 6), (13, 1), (8, 6)) if c not in path][:4]
    i = len(path) // 3
    big(maze_scene(5, path[i][0] * 15 + 7, path[i][1] * 15 + 7, R, Bm, holes)).save(os.path.join(OUT, 'S7_maze_scene.png'))
    fr = []
    for t in range(48):
        u = t / 5; k = min(len(path) - 2, int(u)); f = u - k; a, b = path[k], path[k + 1]
        fr.append(P(big(maze_scene(t, (a[0] + (b[0] - a[0]) * f) * 15 + 7, (a[1] + (b[1] - a[1]) * f) * 15 + 7, R, Bm, holes), 3)))
    gif('S7_maze.gif', fr)

# ================================================================ BREAKOUT : la forge ; lingots et gemmes, balle de braise
BROWS = [Tc, E, G, Bl, F]
def brick(r, hp2=False, cracked=False):
    s = S(18, 7)
    if hp2:
        paint(s, m_rect(0, 0, 17, 6), St)
        for x in (2, 15): s.set(x, 2, ix(St, 0)); s.set(x, 4, ix(St, 0))
        for x in range(5, 13): s.set(x, 3, GOLD if x % 2 else ix(E, 1))
        if cracked:
            for x, y in ((8, 0), (8, 1), (9, 2), (7, 2), (9, 3), (10, 4), (6, 3), (10, 5), (5, 4), (11, 6)): s.set(x, y, BLACK)
    else:                                         # gemme taillee : biseau clair en haut, facette au milieu
        for y in range(7):
            for x in range(18):
                v = ix(r, 2)
                if y == 0 or x == 0: v = ix(r, 3)
                if y == 6 or x == 17: v = ix(r, 0)
                elif y == 5 or x == 16: v = ix(r, 1)
                if 1 <= y <= 4 and 3 <= x <= 14: v = ix(r, 3) if x + y < 9 else ix(r, 2)
                if y == 1 and 2 <= x <= 5: v = ix(r, 4)
                if (x, y) in ((2, 1), (3, 1)): v = WHITE
                if x - y in (9, 10) and 1 <= y <= 4: v = ix(r, 4)
                s.set(x, y, v)
        for c in ((0, 0), (17, 0), (0, 6), (17, 6)): s.p[c[1]][c[0]] = None
    return s
def forge_bg(img, t, dyn=True):
    for y in range(Hh):                           # paroi de caverne en gros blocs, chaude vers le bas
        for x in range(W):
            by = y // 12; bx = (x + (by % 2) * 11) // 22; fx = (x + (by % 2) * 11) % 22; fy = y % 12; h = hsh(bx, by, 9)
            warm = max(0, (y - 62) / 73) + 0.10 * math.sin(x * 0.05)
            t0 = 1 if h % 3 else 0
            v = BLACK if fx == 0 or fy == 0 else ix(St, 0) if t0 == 0 or (x + y) % 2 else BLACK if h % 4 == 0 else ix(St, 0)
            if (fx == 1 or fy == 1) and h % 2 and v != BLACK: v = ix(St, 1) if (x + y) % 2 else ix(St, 0)
            if warm > dth(x, y) * 1.05 and v != BLACK: v = ix(Tc, 0) if warm < 0.75 or (x + y) % 2 else ix(Tc, 1)
            img.set(x, y, v)
    for sx_ in (28, 212):                         # deux grandes chaines
        for y in range(15, 92):
            k = y % 8
            for x in ((-1, 2) if 1 <= k <= 5 else (0, 1)): img.set(sx_ + x, y, ix(St, 1 if x < 1 else 0))
    for cx in (28, 212):                          # creusets suspendus
        for y in range(12):
            w = 11 - max(0, y - 5)
            for x in range(-w, w + 1): img.set(cx + x, 92 + y, GOLD if y == 1 and abs(x) < w - 1 else ix(Tc, 3) if y == 2 and abs(x) < w - 1 else ix(St, 2 if y == 0 else 1 if x < 0 else 0))
    if not dyn: return
    for y in range(127, Hh):                      # lave au fond
        for x in range(W):
            k = y - 128 - 1.2 * math.sin(x * 0.11 + t * 0.12) - 0.8 * math.sin(x * 0.23 - t * 0.09)
            if k < 0: continue
            img.set(x, y, GOLD if k < 1 else ix(Tc, 3) if k < 2.4 else ix(Tc, 2) if k < 5 else ix(Tc, 1))
    for i in range(16):                           # etincelles qui montent
        h = hsh(i, 4, 4); y = 126 - (t * (1 + h % 3) // 2 + (h >> 4)) % 100; x = (h >> 2) % W + int(3 * math.sin(y * 0.12 + i))
        img.set(x, y, GOLD if y > 90 else ix(Tc, 3) if y > 60 else ix(Tc, 1))
def paddle():
    s = S(52, 8)
    paint(s, m_rect(2, 1, 49, 6), St)
    for x in range(7, 45):
        if x % 6 == 0: s.set(x, 3, ix(St, 0)); s.set(x + 1, 3, ix(St, 4))
    for a in (0, 43):
        paint(s, m_rect(a, 0, a + 8, 7), Tc); s.set(a + 4, 3, GOLD); s.set(a + 4, 4, GOLD); s.set(a + 3, 3, WHITE); s.set(a + 5, 4, ix(E, 1))
    paint(s, m_rect(22, 1, 29, 6), E); s.set(25, 3, WHITE); s.set(26, 3, ix(Bl, 3)); s.set(25, 4, ix(Bl, 3)); s.set(26, 4, ix(Bl, 1))
    return outline(s)
def brk_scene(t, bx, by, px_, dead, parts=(), trail=(), score='1240', lives=3):
    img = S(W, Hh); forge_bg(img, t); bar(img, 0, 14)
    for r in range(6):
        for c in range(12):
            if (r, c) in dead: continue
            x, y = 1 + c * 20, 20 + r * 9
            for j in range(7):
                for i in range(18): img.set(x + i + 1, y + j + 2, BLACK)
            img.paste(brick(0, True, (r, c) in ((0, 3), (0, 8))) if r == 0 else brick(BROWS[r - 1]), x, y)
    for i, (x, y) in enumerate(trail):
        for (mx, my) in m_ell(0, 0, max(1, 4 - i), max(1, 4 - i)): img.set(int(x) - 2 + mx, int(y) - 2 + my, [GOLD, ix(Tc, 3), ix(Tc, 2), ix(Tc, 1)][min(3, i)])
    img.paste(paddle(), int(px_) - 26, 122)
    ball(img, int(bx), int(by), 3, E)
    for (x, y, c) in parts: img.set(int(x), int(y), c); img.set(int(x) + 1, int(y), c)
    txt5(img, score, 6, 4, WHITE); txt5(img, 'LEVEL 3', 106, 4, GOLD)
    for i in range(lives): img.paste(HEART, W - 12 - i * 10, 3)
    return img
def do_breakout():
    dead = {(5, 4), (5, 5), (5, 6), (4, 5), (4, 6), (3, 5), (5, 10), (2, 9), (4, 2)}
    pt = [(118 + 7 * math.cos(a) * k, 58 + 5 * math.sin(a) * k, c) for a, k, c in ((0.3, 1, GOLD), (1.4, 1.3, ix(G, 4)), (2.6, .9, ix(G, 3)), (3.7, 1.4, WHITE), (5.0, 1.1, ix(G, 4)), (5.8, 1.5, GOLD))]
    big(brk_scene(6, 116, 74, 128, dead, pt, ((114, 79), (112, 84), (110, 89), (108, 94)))).save(os.path.join(OUT, 'S8_breakout_scene.png'))
    fr = []; x, y, vx, vy = 116., 96., 1.7, -3.2; tr = []; dead = set(dead); parts = []; sc = 1240
    for t in range(56):
        tr = [(x, y)] + tr[:3]; x += vx; y += vy
        if x < 4 or x > 236: vx = -vx
        c, r = int((x - 1) // 20), int((y - 20) // 9)
        if 0 <= r < 6 and 0 <= c < 12 and (r, c) not in dead:
            dead.add((r, c)); vy = -vy; sc += 20; rc = St if r == 0 else BROWS[r - 1]
            parts += [[x, y, math.cos(a) * 1.6, math.sin(a) * 1.6 - 1, 10, ix(rc, 4 if a % 2 < 1 else 3)] for a in range(7)]
        if y > 119 and vy > 0: vy = -vy
        for p in parts: p[0] += p[2]; p[1] += p[3]; p[3] += .2; p[4] -= 1
        parts = [p for p in parts if p[4] > 0]
        fr.append(P(big(brk_scene(t, x, y, max(27, min(213, x)), dead, [(p[0], p[1], p[5]) for p in parts], tr, str(sc)), 3)))
    gif('S8_breakout.gif', fr)

# ================================================================ STACK : un donjon qui monte au-dessus des nuages, du matin a la nuit
SKYT = [([ix(Bl, 2), ix(Bl, 3), ix(Bl, 4), ix(Pl, 4)], (0, 30, 72, 112)), ([ix(Bl, 1), ix(Bl, 2), ix(Tc, 3), GOLD], (0, 34, 74, 108)), ([BLACK, ix(Bl, 0), ix(Bl, 1), ix(Tc, 1)], (0, 40, 84, 122))]
def floor_block(w, kind, lit=True):               # bloc simple : une seule couleur, biseau clair en haut / sombre en bas
    r = [Tc, E, G, Bl, F][kind % 5]; s = S(max(1, w), 9)
    for y in range(9):
        for x in range(w):
            t = 4 if y == 0 else 3 if y == 1 or x == 0 else 0 if y == 8 else 1 if y == 7 or x == w - 1 else 2
            s.set(x, y, ix(r, t))
    return s
def stack_sky(img, stage, t, cam):
    cols, st = SKYT[stage]
    for y in range(Hh):
        k = max(i for i in range(4) if y >= st[i]); f = 0 if k == 3 else (y - st[k]) / (st[k + 1] - st[k])
        for x in range(W): img.set(x, y, cols[min(3, k + 1)] if f > dth(x, y) else cols[k])
    if stage == 2:
        for i in range(60):
            h = hsh(i, 5, 31); x, y = h % W, (h >> 5) % 95; tw = (t // 6 + i) % 12 == 0; img.set(x, y, WHITE if i % 4 == 0 or tw else ix(St, 2))
            if tw: [img.set(x + a, y + b, ix(Bl, 3)) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))]
        for (x, y) in m_ell(0, 0, 22, 22):
            if math.hypot(x - 16, y - 7) > 10: img.set(194 + x, 16 + y, WHITE if x < 7 else ix(Pl, 3))
    else:
        cx, cy = (196, 30) if stage == 0 else (190, 88)
        for y in range(-20, 21):
            for x in range(-20, 21):
                d = math.hypot(x, y)
                if d < 11: img.set(cx + x, cy + y, WHITE if d < 8 else ix(Pl, 4) if stage == 0 else GOLD)
                elif d < 19 and (19 - d) / 10 > dth(cx + x, cy + y): img.set(cx + x, cy + y, ix(Pl, 4) if stage == 0 else ix(Tc, 4))
def cloud(img, cx, cy, w, sd, hi, lo):
    for i in range(5):
        u = (i - 2) / 2; r = int(w * (0.30 - 0.09 * abs(u)) + hsh(i, sd, 1) % 3)
        for y in range(-r, r // 2 + 1):
            for x in range(-r, r + 1):
                if x * x + y * y * 1.5 <= r * r and y < 4: img.set(int(cx + u * w * 0.36) + x, cy + y, hi if y < r * 0.05 - (x + y) % 2 else lo)
def stack_scene(t, blocks, mv, stage, score, perfect=0, chunk=None, ground=False):
    img = S(W, Hh); stack_sky(img, stage, t, 0)
    hi, lo = [(WHITE, ix(Bl, 4)), (ix(Tc, 4), ix(Tc, 3)), (ix(Bl, 1), ix(Bl, 0))][stage]
    for i, (x, y, w) in enumerate(((40, 46, 46), (150, 66, 60), (226, 100, 50), (20, 108, 60))): cloud(img, (x + t * (0.3 + i * 0.12)) % 300 - 30, y, w, i, hi, lo)
    if ground:
        for x in range(W):                        # collines, foret, rempart
            h1 = int(104 + 6 * math.sin(x * 0.03) + 3 * math.sin(x * 0.09))
            for y in range(h1, Hh): img.set(x, y, ix(F, 2) if y > h1 else ix(F, 3))
            h2 = int(117 + 4 * math.sin(x * 0.04 + 2) + (hsh(x // 3, 1, 1) % 4))
            for y in range(h2, Hh): img.set(x, y, ix(F, 1) if y > h2 + 1 or x % 2 else ix(F, 2))
        for x in range(W):
            for y in range(128, Hh): img.set(x, y, ix(G, 3) if y == 128 else ix(G, 2) if hsh(x, y, 2) % 5 else ix(G, 1))
    for (x, y, w, k) in blocks:
        img.paste(floor_block(w, k, True), x, y)
        for i in range(x, x + w):                 # ombre sous la corniche
            v = img.get(i, y + 9)
            if v is not None and v < 45 and tone_of(v) > 0 and (i, y) and any(b[1] == y + 9 and b[0] <= i < b[0] + b[2] for b in blocks): img.set(i, y + 9, v - 1)
    if mv:
        x, y, w, k = mv; img.paste(outline(floor_block(w, k)), x, y)
    if chunk: x, y, w, k = chunk; img.paste(floor_block(w, k, False), x, y)
    if perfect:
        x, y, w = blocks[-1][0], blocks[-1][1], blocks[-1][2]
        for i in range(x - perfect, x + w + perfect): img.set(i, y - perfect, WHITE); img.set(i, y + 8 + perfect, WHITE)
        for i in range(y - perfect, y + 9 + perfect): img.set(x - perfect, i, WHITE); img.set(x + w + perfect - 1, i, WHITE)
        txt5(img, 'PERFECT X3', 100, 24, GOLD)
    w = len(score) * 8; g = S(w // 2 + 2, 7); txt5(g, score, 0, 0, WHITE)
    for y in range(7):
        for x in range(g.w):
            v = g.get(x, y)
            if v is not None: [img.set(120 - w // 2 + x * 2 + a, 4 + y * 2 + b, v) for a in (0, 1) for b in (0, 1)]
    return img
def tower(n, seed, x0=78, w0=84, y0=119):
    rd = random.Random(seed); out = []; x, w = x0, w0
    for i in range(n):
        out.append((x, y0 - i * 9, w, (i // 3) % 5))
        if rd.random() < .4 and w > 34: c = rd.randint(2, 6); x += c * rd.randint(0, 1); w -= c
    return out
def do_stack():
    ims = [stack_scene(0, tower(6, 2), (120, 56, 78, 2), 0, '6', ground=True), stack_scene(9, tower(9, 4, 82, 70, 126), (40, 45, 48, 3), 1, '21', perfect=3), stack_scene(20, tower(9, 7, 88, 58, 126), (110, 45, 40, 1), 2, '47', chunk=(150, 80, 8, 1))]
    im = Image.new('RGB', (W * 3 + 8, Hh))
    for i, s in enumerate(ims): im.paste(s.image().convert('RGB'), (i * 244, 0))
    im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(os.path.join(OUT, 'S9_stack_3ciels.png')); big(ims[1]).save(os.path.join(OUT, 'S9_stack_scene.png'))
    fr = []; b = tower(5, 2)
    for t in range(48):
        x = int(20 + abs((t * 4.2) % 220 - 110)); fr.append(P(big(stack_scene(t * 2, b, (x, 65, b[-1][2], 1), 0, '5', ground=True), 3)))
    gif('S9_stack.gif', fr)

# ================================================================ SLALOM : foret enneigee d'Emberwood
SK = ['.......www.......', '......3444b......', '.....334444b.....', '.....ggggggg.....', '.....egwwgge.....', '......33333......', '....rrRRRRrd.....', '...rRRRRRRRrd....',
      '..rRrRRyyRRdrd...', '..rR.rRyyRd.rd...', '..kk.rRyyRd.kk...', '..p..rRRRRd..p...', '..p..kkkkkk..p...', '..p..22..22..p...', '..p..22..21..p...', '.....kk..kk......']
def skier(lean):                                  # -1 gauche, 0 droit, 1 droite ; il descend vers nous, buste penche dans le virage
    s = S(27, 27); m = {'w': WHITE, '3': ix(Bl, 2), '4': ix(Bl, 3), 'b': ix(Bl, 1), 'g': GOLD, 'e': ix(E, 1), 'r': ix(Tc, 2), 'R': ix(Tc, 3), 'd': ix(Tc, 1), 'y': ix(Pl, 4), 'k': BLACK, 'p': ix(St, 1), '2': ix(Bl, 1), '1': ix(Bl, 0)}
    for sd_ in (-1, 1):                           # skis, tournes dans le virage
        for i in range(-3, 9):
            x = 13 + sd_ * 2 + round(lean * i * 0.7); y = 17 + i
            for k in range(2): s.set(x + k, y, ix(Tc, 4) if i > 6 else ix(Bl, 2) if k else ix(Bl, 4))
    for y, row in enumerate(SK):
        o = round(-lean * (15 - y) * 0.22)        # le haut du corps se penche
        for x, c in enumerate(row):
            if c != '.': s.set(x + 5 + o, y + 1, m[c])
    return outline(s)
def boulder():
    s = S(24, 17); mk = m_poly([(3, 15), (1, 10), (4, 6), (9, 4), (15, 3), (20, 7), (22, 12), (20, 15)]); paint(s, mk, St, tex='noise', sd=5)
    for (x, y) in mk:
        if x > 15 and y > 7: s.set(x, y, ix(St, 1))
        if (x - y) in (4, 5) and y > 8: s.set(x, y, ix(St, 0))
    for x in range(24):
        col = [y for y in range(17) if (x, y) in mk]
        if col:
            for k in range(2 + hsh(x, 2, 2) % 3 + (2 if 6 < x < 17 else 0)): s.set(x, col[0] + k, WHITE if x < 15 or k == 0 else ix(St, 4))
    return outline(s)
def flag(col, d, t):                              # fanion rectangulaire qui ondule, bande blanche
    s = S(15, 24)
    for y in range(1, 24): s.set(1 if d > 0 else 13, y, ix(Wd, 3) if y % 6 else WHITE); s.set(2 if d > 0 else 12, y, ix(Wd, 1))
    for x in range(10):
        o = [0, 0, 1, 1, 1, 0, 0, -1, -1, 0][(x + t // 2) % 10] if x > 1 else 0
        for y in range(9):
            v = WHITE if 3 <= y <= 5 else ix(col, 3 if y < 3 else 2)
            if o == 1 and v != WHITE: v -= 1
            s.set((3 + x) if d > 0 else (11 - x), 3 + y + o, v)
    return outline(s)
def small_pine():
    b = snow_pine(); s = S((b.w * 7) // 10, (b.h * 7) // 10)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, b.get(x * 10 // 7, y * 10 // 7))
    return s
def ski_scene(t, sx, lean, objs, trk, score='312', lives=3, plus=None, off=0):
    img = S(W, Hh)
    for y in range(Hh):                           # neige : congeres douces tramees, cristaux
        wy = y + off
        for x in range(W):
            n = math.sin(x * 0.045 + wy * 0.05) + math.sin(wy * 0.11 - x * 0.018) * 0.8 + 0.5 * math.sin(x * 0.12)
            v = WHITE if n > -0.4 or (n > -1.0 and dth(x, wy) < (n + 1.0) / 0.6) else ix(St, 4)
            if n < -1.75 + dth(x, wy) * 0.5: v = ix(St, 3) if (x + wy) % 2 else ix(St, 4)
            if hsh(x, wy, 6) % 260 == 0: v = ix(Bl, 3)
            img.set(x, y, v)
    for (x, y) in trk:
        for d_ in (-4, 3): img.set(int(x) + d_, y, ix(St, 3)); img.set(int(x) + d_ + 1, y, ix(Bl, 4))
    pine, sp, rock = snow_pine(), small_pine(), boulder()
    def shade(cx, cy, w):
        for y in range(-3, 4):
            for x in range(-w, w + 6):
                if (x / (w + 3)) ** 2 + (y / 3.4) ** 2 < 1: img.set(cx + 3 + x, cy + y, ix(St, 3) if (x + y) % 2 else ix(Bl, 4))
    todo = [(y, k, x) for k, x, y in objs] + [(49, 9, sx)]
    for (y, k, x) in sorted(todo):
        if k in (0, 1): q = sp if k else pine; shade(x, y, q.w // 3); img.paste(q, x - q.w // 2, y - q.h + 3)
        elif k == 2: shade(x, y, 10); img.paste(rock, x - 12, y - 13)
        elif k == 3:
            for i in range(x - 21, x + 22, 5): img.set(i, y, ix(Tc, 3)); img.set(i + 1, y, ix(Tc, 3))
            img.paste(flag(Tc, 1, t), x - 25, y - 21); img.paste(flag(Bl, -1, t), x + 12, y - 21)
        else:
            shade(sx, 50, 5); img.paste(skier(lean), sx - 13, 29)
            for i in range(10): h = hsh(i, t // 2, 8); img.set(sx - lean * (6 + h % 9) + h % 5 - 2, 34 - (h >> 4) % 10, ix(Bl, 4) if i % 2 else ix(St, 3))
    for i in range(22):                           # flocons
        h = hsh(i, 3, 41); img.set((h % W + int(6 * math.sin(t * 0.08 + i))) % W, ((h >> 4) + t * (1 + i % 2)) % Hh, ix(Bl, 3) if i % 2 else ix(Bl, 4))
    def plate(x0, w):
        for y in range(13):
            for x in range(w): e = x in (0, w - 1) or y in (0, 12); img.set(x0 + x, 2 + y, BLACK if e else ix(St, S_) if y == 1 else ix(Bl, O) if (x + y) % 2 else ix(St, O))
    w = len(score) * 4 + 9; plate(2, w); txt5(img, score, 7, 6, WHITE)
    w = lives * 10 + 5; plate(W - 2 - w, w)
    for i in range(lives): img.paste(HEART, W - 13 - i * 10, 5)
    if plus: txt5(img, plus, sx - 4, 20, ix(Tc, 2), ix(Pl, 3))
    return img
def do_ski():
    F35['+'] = '000010111010000'
    side = [(0, 6, 40), (0, 236, 62), (1, 228, 28), (0, 10, 92), (1, 20, 122), (0, 232, 116)]
    trk = [(150 + 18 * math.sin(y * 0.09 + 1.2), y) for y in range(0, 44)]
    big(ski_scene(3, int(trk[-1][0]) - 2, -1, side + [(3, 96, 92), (0, 176, 88), (2, 60, 60), (1, 146, 126), (2, 200, 130)], trk, plus='+25')).save(os.path.join(OUT, 'S10_slalom_scene.png'))
    fr = []; obs = [(3, 104, 150), (0, 176, 120), (2, 60, 90), (1, 150, 200), (0, 50, 190), (3, 150, 250), (2, 200, 215)]
    X = lambda o: 128 + 26 * math.sin(o * 0.022)
    for t in range(52):
        o = t * 4; ob = [(k, x, (y - o + 30) % 290 - 30) for k, x, y in obs] + [(k, x, (y - o + 30) % 174 - 30) for k, x, y in side]
        d = X(o + 6) - X(o - 6); fr.append(P(big(ski_scene(t, int(X(o)), 1 if d > 3 else -1 if d < -3 else 0, ob, [(X(o - 44 + y), y) for y in range(44)], score=str(312 + t), off=o), 3)))
    gif('S10_slalom.gif', fr)

def sheet():
    items = [brick(0, True), brick(0, True, True)] + [brick(r) for r in BROWS] + [paddle()] + [floor_block(34, k) for k in range(5)] + [skier(-1), skier(0), skier(1), snow_pine(), small_pine(), boulder(), flag(Tc, 1, 2), flag(Bl, -1, 2), HEART]
    s = S(sum(i.w + 8 for i in items), 46)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, BLACK if (x // 4 + y // 4) % 2 else ix(St, O))
    x = 4
    for i in items: s.paste(i, x, (46 - i.h) // 2); x += i.w + 8
    big(s, 3).save(os.path.join(OUT, 'S7_S10_sprites.png'))
JOBS = {'maze': do_maze, 'breakout': do_breakout, 'stack': do_stack, 'ski': do_ski, 'sheet': sheet}
if __name__ == '__main__':
    for a in sys.argv[1:] or JOBS: JOBS[a](); print(a, 'ok')
