# Planche d'art : remaster 16 bits de Snake (jardin). Sortie : preview/S1_snake_*.png (x4) + S1_snake.gif
# Grille du jeu (src/snake.cpp) : GW 26 x GH 13 cases de 9 px, origine (3, 17) ; bandeau 0..15.
import os, math, random
from PIL import Image
from engine import *

OUT = os.path.join(os.path.dirname(__file__), 'preview')
GW, GH, CS, X0, Y0 = 26, 13, 9, 3, 17
W, Hh = 240, 135

# ---------------------------------------------------------------- tuiles
def lawn_tile(x, y):
    """case de pelouse 9x9 : bandes de tonte + touffes + rares fleurs"""
    t = S(CS, CS)
    stripe = (x + y) & 1                            # damier doux : la grille reste lisible
    base = ix(G, B) if stripe else ix(G, S_)
    for j in range(CS):
        for i in range(CS):
            h = hsh(x * CS + i, y * CS + j, 7)
            v = base
            if h % 29 == 0: v = ix(G, L) if stripe else ix(G, B)
            elif h % 31 == 0: v = ix(G, S_) if stripe else ix(G, O)
            t.set(i, j, v)
    k = hsh(x, y, 3)
    if k % 7 == 0:                                   # touffe d'herbe
        bx, by = 2 + k % 4, 3 + (k >> 3) % 3
        for dx, dy in ((0, 0), (1, -1), (2, 0), (1, 1)):
            t.set(bx + dx, by + dy, ix(G, H) if dy < 0 else ix(G, L))
    elif k % 11 == 1:                                # petite fleur
        bx, by = 3 + k % 3, 3 + (k >> 4) % 3
        petal = [ix(Pl, H), ix(Tc, H), ix(Bl, H)][(k >> 6) % 3]
        for dx, dy in ((0, -1), (-1, 0), (1, 0), (0, 1)): t.set(bx + dx, by + dy, petal)
        t.set(bx, by, GOLD)
    return t

def hedge_border(field):
    """haie taillee autour du terrain (3 px) avec baies"""
    x0, y0, x1, y1 = X0 - 3, Y0 - 3, X0 + GW * CS + 2, Y0 + GH * CS + 2
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            inner = X0 <= x < X0 + GW * CS and Y0 <= y < Y0 + GH * CS
            if inner: continue
            d = min(x - x0, y - y0, x1 - x, y1 - y)
            h = hsh(x, y, 11)
            v = [ix(F, O), ix(F, S_), ix(F, B)][d] if d < 3 else ix(F, B)
            if d == 2 and h % 5 == 0: v = ix(F, L)
            if d == 1 and h % 7 == 0: v = ix(F, B)
            if d == 2 and h % 41 == 0: v = ix(Tc, L)
            field.set(x, y, v)
    # ombre portee de la haie sur la pelouse
    for x in range(X0, X0 + GW * CS):
        v = field.get(x, Y0); field.set(x, Y0, ix(G, O) if v in (ix(G, S_), ix(G, B)) else v)
    for y in range(Y0, Y0 + GH * CS):
        v = field.get(X0, y); field.set(X0, y, ix(G, O) if v in (ix(G, S_), ix(G, B)) else v)

# ---------------------------------------------------------------- serpent (bleu canard + losanges dores)
SN = Bl
def seg_sprite(k, r=4):
    s = S(11, 11); c = 5
    m = {(x, y) for y in range(11) for x in range(11) if (x - c) ** 2 + (y - c) ** 2 <= r * r + r * .6}
    paint(s, m, SN, tex=None)
    # motif dorsal : losange dore une ecaille sur deux, ecailles claires sinon
    if k % 2 == 0:
        for dx, dy in ((0, -1), (-1, 0), (1, 0), (0, 1), (0, 0)): s.set(c + dx, c + dy, GOLD if (dx, dy) != (0, 0) else ix(Wd, H))
    else:
        s.set(c - 1, c - 1, ix(SN, H)); s.set(c, c - 1, ix(SN, L)); s.set(c + 1, c + 1, ix(SN, S_))
    return outline(s)

def head_sprite(blink=False, tongue=0):
    """tete vers la droite, plus large que le corps : crane, joues, museau arrondi, gros yeux sur les cotes"""
    s = S(19, 15); cy = 7
    m = m_ell(0, 1, 12, 13) | m_ell(6, 3, 16, 11)
    paint(s, m, SN)
    for (x, y) in m:                                   # dessus du crane clair, joues sombres
        if 4 <= y <= 10 and 2 <= x <= 13 and tone_of(s.get(x, y)) == B: s.set(x, y, ix(SN, L) if y in (5, 6) else ix(SN, B))
    for (x, y) in m:
        if y in (2, 12) and 3 <= x <= 10: s.set(x, y, ix(SN, S_))
    for (dx, dy) in ((3, 7), (4, 6), (4, 8), (5, 5), (5, 9), (6, 7), (5, 7), (4, 7)): s.set(dx, dy, GOLD)   # couronne doree en V
    s.set(5, 7, ix(Pl, H))
    for ey, d in ((3, 1), (11, -1)):                   # yeux 3x3 en relief sur les cotes
        if blink:
            for x in (8, 9, 10, 11): s.set(x, ey, ix(SN, O))
        else:
            for x in (8, 9, 10):
                for y in (ey - d, ey, ey + d): s.set(x, y, WHITE)
            s.set(10, ey, BLACK); s.set(10, ey + d, BLACK); s.set(9, ey + d, BLACK)
            s.set(8, ey - d, ix(Pl, H))
    s.set(15, 6, ix(SN, O)); s.set(15, 8, ix(SN, O))    # narines
    for x in range(12, 16): s.set(x, 10, ix(SN, S_))    # bouche
    outline(s)
    if tongue:
        s.set(17, cy, ix(Tc, L)); s.set(18, cy - 1, ix(Tc, L)); s.set(18, cy + 1, ix(Tc, L))
    return s

def tail_sprite():
    s = S(9, 9)
    paint(s, m_ell(1, 2, 7, 6), SN); s.set(3, 4, GOLD)
    return outline(s)

def rot(s, d):
    """d : 0 droite, 1 bas, 2 gauche, 3 haut"""
    if d == 0: return s
    n = S(s.h, s.w) if d in (1, 3) else S(s.w, s.h)
    for y in range(s.h):
        for x in range(s.w):
            v = s.p[y][x]
            if v is None: continue
            if d == 1: n.set(s.h - 1 - y, x, v)
            elif d == 2: n.set(s.w - 1 - x, y, v)    # miroir (garde les yeux en haut / bas symetriques)
            else: n.set(y, s.w - 1 - x, v)
    return n

# ---------------------------------------------------------------- fruits et obstacles
def apple():
    s = S(9, 10)
    paint(s, m_ell(0, 2, 8, 9), Tc, tex='dither')
    s.set(2, 4, ix(Pl, H)); s.set(2, 5, ix(Tc, H)); s.set(3, 3, ix(Tc, H))
    s.set(4, 1, ix(Wd, B)); s.set(4, 2, ix(Wd, S_))
    s.set(5, 0, ix(F, L)); s.set(6, 0, ix(F, H)); s.set(5, 1, ix(F, B))
    return outline(s)

def golden(t=0):
    s = S(9, 10)
    paint(s, m_ell(0, 2, 8, 9), Wd if False else Pl)
    for (x, y) in m_ell(0, 2, 8, 9):
        v = s.get(x, y); tn = tone_of(v)
        s.set(x, y, [ix(Wd, S_), ix(Wd, B), GOLD, ix(Pl, H), WHITE][tn])
    s.set(4, 1, ix(Wd, S_)); s.set(5, 0, ix(F, L)); s.set(6, 0, ix(F, H))
    outline(s)
    return s

def cherries():
    s = S(10, 10)
    paint(s, m_ell(0, 4, 4, 9), Tc); paint(s, m_ell(5, 5, 9, 9) , Tc)
    s.set(1, 5, ix(Tc, H)); s.set(6, 6, ix(Tc, H))
    for (x, y) in ((2, 3), (3, 2), (4, 1), (5, 0), (6, 1), (7, 2), (7, 3), (7, 4)): s.set(x, y, ix(F, B))
    s.set(6, 0, ix(F, H))
    return outline(s)

def pear():
    s = S(9, 10)
    m = m_ell(1, 1, 6, 6) | m_ell(0, 4, 8, 9)
    paint(s, m, G)
    for (x, y) in m:
        v = s.get(x, y); s.set(x, y, [ix(G, S_), ix(G, B), ix(G, L), ix(G, H), ix(Pl, H)][tone_of(v)] if y < 6 else [ix(Wd, S_), ix(G, L), ix(G, H), ix(G, H), ix(Pl, H)][tone_of(v)])
    s.set(4, 0, ix(Wd, B))
    return outline(s)

def rock():
    s = S(10, 9)
    m = m_ell(0, 1, 9, 8)
    paint(s, m, St, tex='noise', sd=3)
    for x in range(2, 8): s.set(x, 2, ix(F, L) if x % 3 else ix(F, H))      # mousse sur le dessus
    for x in range(3, 7): s.set(x, 3, ix(F, B) if x % 2 else ix(St, L))
    s.set(6, 5, ix(St, O)); s.set(7, 6, ix(St, O)); s.set(5, 6, ix(St, S_))   # fissure
    return outline(s)

def sparkle(t):
    s = S(7, 7); k = t % 8
    if k < 5:
        r = [1, 2, 3, 2, 1][k]
        for i in range(-r, r + 1): s.set(3 + i, 3, WHITE if abs(i) < 2 else GOLD); s.set(3, 3 + i, WHITE if abs(i) < 2 else GOLD)
    return s

# ---------------------------------------------------------------- bandeau du haut (bois, comme Emberwood)
DIG = {'0': '111101101101111', '1': '010110010010111', '2': '111001111100111', '3': '111001111001111', '4': '101101111001001',
       '5': '111100111001111', '6': '111100111101111', '7': '111001010010010', '8': '111101111101111', '9': '111101111001111',
       'X': '101101010101101'}
def digits(img, txt, x, y, col, sh):
    for ch in txt:
        g = DIG[ch]
        for j in range(5):
            for i in range(3):
                if g[j * 3 + i] == '1':
                    for dx, dy, c in ((1, 1, sh), (0, 0, col)):
                        for a in range(2):
                            for b in range(2): img.set(x + i * 2 + a + dx, y + j * 2 + b + dy, c)
        x += 8

def hud(img, score, best, t):
    for y in range(0, 14):
        for x in range(W):
            v = ix(Wd, S_) if (x + y * 2) % 7 else ix(Wd, O)
            if y == 0: v = ix(Wd, L)
            if y == 13: v = ix(Wd, O)
            img.set(x, y, v)
    img.paste(apple(), 4, 2)
    digits(img, score, 16, 2, WHITE, BLACK)
    # meilleur score avec petite couronne
    cx = 168
    for (dx, dy) in ((0, 4), (1, 3), (2, 4), (3, 2), (4, 4), (5, 3), (6, 4)): img.set(cx + dx, 2 + dy, GOLD)
    for dx in range(7): img.set(cx + dx, 7, GOLD); img.set(cx + dx, 8, ix(Wd, H))
    digits(img, best, cx + 10, 2, GOLD, BLACK)
    # jauge de niveau (pommes mangees)
    for i in range(8):
        on = i < 5
        img.set(100 + i * 6, 5, None)
        for a in range(4):
            for b in range(4): img.set(100 + i * 6 + a, 4 + b, ix(G, H) if on else ix(Wd, O))
    for y in (14, 15, 16):
        for x in range(W): img.set(x, y, ix(F, O))

# ---------------------------------------------------------------- scene
def cell_xy(cx, cy): return int(round(X0 + cx * CS + 4)), int(round(Y0 + cy * CS + 4))

def path_points(cells, frac):
    """positions lissees (comme le jeu : interpolation entre cases)"""
    pts = []
    for i in range(len(cells) - 1):
        a, b = cells[i], cells[i + 1]
        for k in range(3):
            f = k / 3
            pts.append(((a[0] + (b[0] - a[0]) * f), (a[1] + (b[1] - a[1]) * f)))
    pts.append(cells[-1])
    # decalage d'avance (frac) : on avance la tete
    return pts

def disc(img, x, y, r, v, cond=None):
    for dy in range(-r - 1, r + 2):
        for dx in range(-r - 1, r + 2):
            if dx * dx + dy * dy <= r * r + r * .7:
                if cond is None or cond(img.get(x + dx, y + dy)): img.set(x + dx, y + dy, v)

def draw_snake(img, cells, t, blink=False, dead=False):
    # cells[0] = tete ; points tous les 1/3 de case (le jeu interpole aussi)
    pts = []
    for i in range(len(cells) - 1):
        a, b = cells[i], cells[i + 1]
        for k in range(3):
            f = k / 3
            pts.append((a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f))
    pts.append(cells[-1])
    n = len(pts)
    rad = [4 if i < n - 9 else max(1, 4 - (i - (n - 9) + 1) // 3) for i in range(n)]
    P = [cell_xy(gx, gy) for gx, gy in pts]
    isg = lambda v: v is not None and ramp_of(v) == G
    for i in range(1, n):                               # ombre portee sur la pelouse
        x, y = P[i]; disc(img, x + 1, y + 2, rad[i], ix(G, O), isg)
    for i in range(1, n): disc(img, *P[i], rad[i] + 1, ix(SN, O))        # contour
    for i in range(1, n): disc(img, *P[i], rad[i], ix(SN, S_))           # flancs
    for i in range(1, n): disc(img, P[i][0], P[i][1] - 1, max(1, rad[i] - 1), ix(SN, B))   # dos
    for i in range(1, n):                                                 # arete lumineuse
        x, y = P[i]
        img.set(x - 1, y - 2, ix(SN, L)); img.set(x, y - 2, ix(SN, L))
        if i % 3 == 1: img.set(x - 1, y - 3 if rad[i] >= 4 else y - 2, ix(SN, H))
    for i in range(3, n - 4, 3):                                          # ecailles : losanges dores une case sur deux
        x, y = P[i]
        if (i // 3) % 2 == 0:
            for dx, dy in ((0, -2), (-1, -1), (1, -1), (-2, 0), (2, 0), (-1, 1), (1, 1), (0, 2)): img.set(x + dx, y + dy, ix(Wd, S_))
            for dx, dy in ((0, -1), (-1, 0), (1, 0), (0, 1)): img.set(x + dx, y + dy, GOLD)
            img.set(x, y, ix(Pl, H))
        else:
            img.set(x - 1, y + 1, ix(SN, O)); img.set(x + 1, y + 1, ix(SN, O))
    hx, hy = cells[0]; nx, ny = cells[1]
    d = 0 if hx > nx else 2 if hx < nx else 1 if hy > ny else 3
    hs = rot(head_sprite(blink, tongue=2 if (t // 6) % 3 == 0 else 0), d)
    x, y = cell_xy(hx, hy)
    if d in (0, 2): img.paste(hs, x - 7 if d == 0 else x - 11, y - 7)
    else: img.paste(hs, x - 7, y - 7 if d == 1 else y - 11)

def scene(snake_cells, t, fruits, rocks, score='120', best='480', parts=()):
    img = S(W, Hh)
    for cy in range(GH):
        for cx in range(GW): img.paste(lawn_tile(cx, cy), X0 + cx * CS, Y0 + cy * CS)
    hedge_border(img)
    for (rx, ry) in rocks:
        x, y = cell_xy(rx, ry); img.paste(rock(), x - 4, y - 4)
    for (kind, fx, fy) in fruits:
        x, y = cell_xy(fx, fy)
        bob = 1 if (t // 8) % 2 else 0
        for dx in range(-3, 4): img.set(x + dx, y + 5, ix(G, O))
        spr = {'apple': apple, 'cherry': cherries, 'pear': pear}.get(kind)
        if kind == 'gold':
            img.paste(golden(t), x - 4, y - 5 - bob); img.paste(sparkle(t), x + 1, y - 9)
        else: img.paste(spr(), x - 4, y - 5 - bob)
    draw_snake(img, snake_cells, t)
    for (px_, py_, c) in parts: img.set(px_, py_, c)
    hud(img, score, best, t)
    return img

def big(s, k=4):
    return s.image().resize((s.w * k, s.h * k), Image.NEAREST)

def sheet():
    """planche des elements a 6x"""
    bgc = ix(G, B)
    items = [head_sprite(), rot(head_sprite(), 1), rot(head_sprite(), 2), rot(head_sprite(), 3), head_sprite(True, 3),
             seg_sprite(0), seg_sprite(1), tail_sprite(), apple(), cherries(), pear(), golden(), rock(), lawn_tile(0, 0), lawn_tile(2, 0), lawn_tile(4, 1)]
    cw = 22; s = S(cw * len(items) // 2 + 4, 2 * cw + 4)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, bgc if (x // 4 + y // 4) % 2 else ix(G, S_))
    for i, it in enumerate(items):
        s.paste(it, 2 + (i % 8) * cw + (cw - it.w) // 2, 2 + (i // 8) * cw + (cw - it.h) // 2)
    return s

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    snake = [(12, 6), (11, 6), (10, 6), (9, 6), (9, 7), (9, 8), (8, 8), (7, 8), (6, 8), (5, 8), (5, 7), (5, 6), (4, 6)]
    fruits = [('apple', 16, 6), ('cherry', 20, 3), ('gold', 4, 2), ('pear', 21, 10)]
    rocks = [(14, 2), (15, 2), (2, 11), (18, 9), (23, 6)]
    s1 = scene(snake, 0, fruits, rocks)
    big(s1).save(os.path.join(OUT, 'S1_snake_scene.png'))
    big(sheet(), 6).save(os.path.join(OUT, 'S1_snake_sheet.png'))
    # GIF : le serpent avance vers la pomme et la mange
    frames = []
    cells = snake[:]
    for t in range(40):
        if t % 4 == 0 and t > 0:
            hx, hy = cells[0]
            nxt = (hx + 1, hy) if hx < 16 else (hx, hy - 1 if hy > 3 else hy) if hx == 16 and hy > 3 else (hx + 1, hy)
            grow = nxt == (16, 6)
            cells = [nxt] + (cells if grow else cells[:-1])
            if grow: fruits = [f for f in fruits if f[0] != 'apple'] + [('apple', 8, 3)]
        parts = []
        if 16 <= t < 26:
            k = t - 16; cx, cy = cell_xy(16, 6)
            for a in range(8):
                ang = a * math.pi / 4
                parts.append((int(cx + math.cos(ang) * k * 1.4), int(cy + math.sin(ang) * k * 1.4), [ix(Tc, H), GOLD, WHITE][a % 3]))
        sc = '120' if t < 16 else '130'
        frames.append(big(scene(cells, t, fruits, rocks, sc, '480', parts), 3).convert('P', palette=Image.ADAPTIVE))
    frames[0].save(os.path.join(OUT, 'S1_snake.gif'), save_all=True, append_images=frames[1:], duration=70, loop=0)
    print('ok')
