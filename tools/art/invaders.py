# Planche d'art : remaster 16 bits d'Invaders. Sortie : preview/S5_invaders_*.png + S5_invaders.gif
# Memes tailles que le jeu actuel (ennemis 16x14, pas 22x15, canon a y=117, boucliers 24x10 a y=99) : le gameplay ne bouge pas.
import os, math
from PIL import Image
from engine import *
from lander import txt5, F35
F35['W'] = '101101111111101'
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preview')
W, Hh = 240, 135
APX, APY = 22, 15

def half(rows, r, r2=None):                       # demi-sprite (8 colonnes) mis en miroir -> 16 de large ; 1-5 = rampe r, a-e = rampe r2
    s = S(16, len(rows))
    for y, row in enumerate(rows):
        assert len(row) == 8, (y, row)
        for x, c in enumerate(row):
            if c == '.': continue
            v = {'w': WHITE, 'k': BLACK, 'g': GOLD}.get(c)
            if v is None: v = ix(r, int(c) - 1) if c.isdigit() else ix(r2, ord(c) - 97)
            s.set(x, y, v); s.set(15 - x, y, v)
    # lumiere venant de la gauche : le flanc droit perd un ton
    for y in range(s.h):
        for x in range(10, 16):
            v = s.get(x, y)
            if v is not None and v < 45 and tone_of(v) >= 2: s.set(x, y, v - 1)
    return s

WASP = [half(['.....1..', 'aa....1.', 'aeda..23', 'aeddca34', '.aedc234', '..aab345', '....2wk4', '....2kk4', '.....234', '....1ggg', '....1222', '.....1gg', '.....122', '......1g'], Tc, Bl),
        half(['.....1..', '......1.', '......23', '.....234', '..aab234', '.aedc345', 'aedd2wk4', 'aeda2kk4', 'aa...234', '....1ggg', '....1222', '.....1gg', '.....122', '......1g'], Tc, Bl)]
BEETLE = [half(['..3.....', '...3....', '....1ggg', '...1gwkg', '3...1ggg', '.3.11111', '..123444', '.1234541', '312kk431', '.12kk431', '.1233431', '3.123331', '.3.12221', '3...1111'], G),
          half(['...3....', '...3....', '....1ggg', '...1gwkg', '....1ggg', '33.11111', '..123444', '.1234541', '.12kk431', '312kk431', '31233431', '..123331', '.3.12221', '.3..1111'], G)]
JELLY = [half(['....1111', '..112344', '.1234555', '.1244544', '12344444', '123wk444', '123kk443', '12334433', '.1223332', '..1d1d1d', '..d.d..d', '.d..c.d.', '.c...c..', '..c...c.'], Bl, Tc),
         half(['....1111', '..112344', '.1234555', '.1244544', '12344444', '123wk444', '123kk443', '12334433', '.1223332', '..1d1d1d', '...d.d.d', '...d..c.', '..c..c..', '...d..c.'], Bl, Tc)]
KIND = [WASP, BEETLE, BEETLE, JELLY]

def cannon():                                     # canon de siege : laiton + acier, chenilles
    s = S(21, 15)
    paint(s, m_poly([(1, 9), (4, 6), (16, 6), (19, 9), (19, 11), (1, 11)]), St)
    paint(s, m_rect(0, 11, 20, 13), Wd)
    for x in range(1, 20, 3): s.set(x, 12, ix(Wd, L)); s.set(x + 1, 12, ix(Wd, O))
    paint(s, m_rect(6, 4, 14, 8), Tc)
    paint(s, m_rect(9, 0, 11, 5), E); s.set(9, 0, GOLD); s.set(10, 0, WHITE); s.set(11, 0, GOLD)
    s.set(10, 6, ix(Bl, H)); s.set(9, 6, ix(Bl, B)); s.set(11, 6, ix(Bl, S_))
    return outline(s)

def saucer(t):
    s = S(20, 11)
    paint(s, m_ell(5, 0, 14, 7), Bl)
    s.set(8, 2, WHITE); s.set(9, 2, ix(Bl, H))
    paint(s, m_ell(1, 4, 18, 9), Tc)
    for i in range(5): s.set(4 + i * 3, 7, GOLD if (i + t // 5) % 2 else ix(Wd, O))
    return outline(s)

SHAPE = ['011111111110', '111111111111', '111111111111', '111100001111', '111000000111']
def bunker(holes=()):                             # muret en pierre moussue ; ronge par blocs de 2x2 comme aujourd'hui
    s = S(24, 10)
    for r in range(5):
        for c in range(12):
            if SHAPE[r][c] == '0' or (c, r) in holes: continue
            for dy in range(2):
                for dx in range(2):
                    x, y = c * 2 + dx, r * 2 + dy
                    joint = y % 4 == 3 or (x + (y // 4) * 3) % 7 == 6
                    v = ix(St, S_) if joint else ix(St, L if hsh(x, y, 4) % 5 == 0 else B)
                    if y == 0: v = ix(F, L) if hsh(x, 1, 2) % 3 else ix(St, H)
                    if y == 1 and hsh(x, 1, 2) % 3 == 1: v = ix(F, B)
                    s.set(x, y, v)
    for y in range(10):                           # bord casse = ombre
        for x in range(24):
            if s.get(x, y) is not None and y > 0 and (s.get(x + 1, y) is None or s.get(x, y + 1) is None): s.set(x, y, ix(St, O))
    return s

def backdrop(img, t):                             # crepuscule : nuit bleue -> braise, bandes tramees
    bands = [BLACK, ix(Bl, O), ix(Tc, O), ix(Tc, S_), ix(Tc, B)]
    stops = [0, 40, 80, 104, 122]
    B4 = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
    for y in range(Hh):
        k = max(i for i in range(5) if y >= stops[i])
        f = 0 if k == 4 else (y - stops[k]) / (stops[k + 1] - stops[k])
        f = max(0, (f - 0.35) / 0.65)
        for x in range(W): img.set(x, y, bands[min(4, k + 1)] if f * 16 > B4[y & 3][x & 3] + 0.5 else bands[k])
    for i in range(46):
        h = hsh(i, 17, 9); x, y = h % W, 15 + (h >> 6) % 62; tw = (t // 7 + i) % 11 == 0
        img.set(x, y, WHITE if tw or i % 7 == 0 else ix(St, S_ if i % 2 else B))
        if tw and i % 3 == 0:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)): img.set(x + dx, y + dy, ix(Bl, B))
    cx, cy, R = 200, 46, 17                       # lune brisee : la patrie des envahisseurs
    for y in range(-R, R + 1):
        for x in range(-R, R + 1):
            d = math.hypot(x, y)
            if d > R: continue
            crack = abs(x - 3 - 2.5 * math.sin(y * 0.55)) 
            if crack < 0.9: continue
            sh = 2 if x > 3 else 0
            li = (-x * 0.6 - y * 0.6) / R + 0.5 + (hsh(cx + x, cy + y, 3) % 5 - 2) * 0.03
            tone = L if li > 0.75 else B if li > 0.35 else S_ if li > 0 else O
            for ax, ay, ar in ((-7, -3, 4), (-2, 8, 3), (9, 5, 3), (-9, 7, 2)):
                da = math.hypot(x - ax, y - ay)
                if da < ar: tone = max(0, tone - 1)
                elif da < ar + 0.9 and x - ax + y - ay > 0: tone = min(4, tone + 1)
            img.set(cx + x + sh, cy + y + (sh // 2), ix(St, tone))
    for i in range(9): img.set(207 + hsh(i, 1, 1) % 22, 28 + hsh(i, 2, 1) % 34, ix(St, B if i % 2 else S_))
    for x in range(W):                            # montagnes puis village assiege (memes toits qu'Emberwood)
        h1 = int(98 + 6 * math.sin(x * 0.045 + 1) + 4 * math.sin(x * 0.11))
        for y in range(h1, 131): img.set(x, y, ix(Tc, O) if y > h1 + 1 or x % 3 else ix(Tc, S_))
        h2 = int(116 + 3 * math.sin(x * 0.03 + 2) + 1.5 * math.sin(x * 0.17))
        for y in range(h2, 131): img.set(x, y, BLACK)
    for i in range(11):
        bx = 6 + i * 22 + hsh(i, 5, 5) % 7; bh = 6 + hsh(i, 6, 5) % 6; w = 9 + hsh(i, 7, 5) % 4; by = 118 - bh
        for y in range(by, 124):
            for x in range(bx, bx + w): img.set(x, y, BLACK)
        for k in range(5):
            for x in range(bx - 1 + k, bx + w + 1 - k): img.set(x, by - 1 - k, BLACK)
        if (i + t // 40) % 4: img.set(bx + 3, by + 3, GOLD); img.set(bx + 4, by + 3, ix(E, B)); img.set(bx + 3, by + 4, ix(E, B)); img.set(bx + 4, by + 4, ix(Tc, B))

def ground(img):
    for x in range(W):
        for y in range(131, Hh): img.set(x, y, ix(St, O))
        img.set(x, 130, BLACK); img.set(x, 131, ix(St, L if (x // 12) % 2 else B)); img.set(x, 132, ix(St, S_ if x % 12 else O))

def hud(img, score, wave, lives):
    for y in range(14):
        for x in range(W): img.set(x, y, ix(St, S_) if y == 12 else BLACK if y == 13 else ix(Bl, O) if (x + y) % 2 else ix(St, O))
    txt5(img, score, 5, 3, WHITE); txt5(img, 'WAVE ' + str(wave), 100, 3, GOLD)
    c = cannon()
    for i in range(lives):
        for y in range(0, 15, 1):
            for x in range(0, 21):
                if x % 2 == 0 and y % 2 == 0:
                    v = c.get(x, y)
                    if v is not None: img.set(W - 14 - i * 14 + x // 2, 3 + y // 2, v)

def burst(img, x, y, k):                          # explosion en 5 temps : eclair, boule, anneau, braises
    x, y = int(x), int(y); R = [5, 7, 8, 9, 9][min(4, k)]
    for dy in range(-R, R + 1):
        for dx in range(-R, R + 1):
            a = math.atan2(dy, dx); d = math.hypot(dx, dy) + 1.3 * math.sin(a * 5 + 1) ; q = d / R
            if q > 1: continue
            if k == 0: v = WHITE if q < 0.75 else GOLD
            elif k == 1: v = WHITE if q < 0.35 else GOLD if q < 0.65 else ix(Tc, L) if q < 0.85 else ix(Tc, S_)
            elif k == 2: v = None if q < 0.35 else GOLD if q < 0.55 else ix(Tc, L) if q < 0.8 else ix(Tc, S_)
            else: v = (ix(Tc, B) if k == 3 else ix(St, S_)) if q > 0.6 and hsh(dx, dy, k) % 3 == 0 else None
            if v is not None: img.set(x + dx, y + dy, v)
    for i in range(8):                            # eclats
        an = i * math.pi / 4 + 0.3; d = 6 + k * 2; img.set(x + int(math.cos(an) * d), y + int(math.sin(an) * d), GOLD if k < 3 else ix(Tc, B))

def bolt(img, x, y):
    for j in range(8):
        img.set(x, y + j, WHITE if j < 5 else ix(Bl, H)); img.set(x + 1, y + j, ix(Bl, H) if j < 6 else ix(Bl, B))
    for j in (1, 3, 6): img.set(x - 1, y + j, ix(Bl, B)); img.set(x + 2, y + j, ix(Bl, B))
def acid(img, x, y, t):
    for j in range(8):
        o = 1 if ((j + t // 2) // 2) % 2 else 0
        img.set(x + o, y + j, ix(G, H) if j > 4 else ix(G, B)); img.set(x + 1 + o, y + j, ix(G, L) if j > 4 else ix(G, S_))

def scene(t, gx, gy, frame, dead, shipx, shot=None, bombs=(), ufo=None, booms=(), score='1240', wave=3, lives=2):
    img = S(W, Hh); backdrop(img, t); ground(img)
    H1 = {(3, 1), (4, 1), (4, 2), (3, 0), (4, 0), (8, 2)}; H2 = {(9, 0), (10, 0), (10, 1), (11, 1)}
    for i, h in enumerate((H1, (), H2)): img.paste(bunker(h), (36, 108, 180)[i], 99)
    for r in range(4):
        for c in range(8):
            if (r, c) not in dead: img.paste(KIND[r][frame], gx + c * APX, gy + r * APY)
    if ufo is not None: img.paste(saucer(t), ufo, 14)
    if shot: bolt(img, *shot)
    for b in bombs: acid(img, b[0], b[1], t)
    img.paste(cannon(), shipx - 10, 115)
    for (x, y, k) in booms: burst(img, x, y, k)
    hud(img, score, wave, lives); return img

def big(s, k=4): return s.image().resize((s.w * k, s.h * k), Image.NEAREST)
def sheet():
    items = WASP + BEETLE + JELLY + [saucer(0), cannon(), bunker(), bunker({(3, 1), (4, 1), (4, 2), (3, 0), (4, 0)})]
    s = S(len(items) * 28, 24)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, BLACK if (x // 4 + y // 4) % 2 else ix(St, O))
    for i, it in enumerate(items): s.paste(it, i * 28 + (28 - it.w) // 2, (24 - it.h) // 2)
    return s

if __name__ == '__main__':
    dead = {(3, 1), (3, 2), (2, 2), (3, 6), (0, 7)}
    big(scene(12, 24, 32, 0, dead, 132, (131, 88), ((66, 96), (176, 110)), 150, ((24 + 2 * 22 + 8, 32 + 45 + 6, 1),))).save(os.path.join(OUT, 'S5_invaders_scene.png'))
    big(sheet(), 5).save(os.path.join(OUT, 'S5_invaders_sheet.png'))
    fr = []; dead = {(3, 1), (3, 2), (2, 2)}; gx = 24; f = 0; sx = 132; sy = 108; booms = []
    for t in range(48):
        if t % 6 == 5: gx += 3; f ^= 1
        sy -= 8; hit = None
        col, row = 5, 3
        if t == 5: dead = dead | {(row, col)}; booms.append([gx + col * 22 + 8, 32 + row * 15 + 7, t])
        if t == 30: dead = dead | {(2, 5)}; booms.append([gx + 5 * 22 + 8, 32 + 2 * 15 + 7, t])
        shot = (140, 108 - (t % 25) * 8) if (t < 5 or 25 <= t < 30) else None
        bs = [(b[0], b[1], (t - b[2]) // 2) for b in booms if (t - b[2]) // 2 < 5]
        fr.append(big(scene(t * 2, gx, 32, f, dead, 132 + int(8 * math.sin(t * 0.13)), shot, ((66, 60 + t),), t * 3 - 20 if t > 6 else None, bs, str(1240 + 20 * len(booms))), 3).convert('P', palette=Image.ADAPTIVE))
    fr[0].save(os.path.join(OUT, 'S5_invaders.gif'), save_all=True, append_images=fr[1:], duration=70, loop=0)
    print('ok')
