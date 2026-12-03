# Planche d'art : remaster 16 bits de Lunar Lander. Sortie : preview/S2_lander_*.png (x4) + S2_lander.gif
# Ecran 240x135 ; le monde defile (terrain H[x] periodique) ; zones d'atterrissage x1 / x2 / x5 ; module oriente (-0,4..0,4 rad).
import os, math
from PIL import Image
from engine import *

OUT = os.path.join(os.path.dirname(__file__), 'preview')
W, Hh = 240, 135

# ---------------------------------------------------------------- ciel
def sky(img, camx, t):
    for y in range(Hh):
        k = y / Hh
        for x in range(W):
            if k < 0.55: v = BLACK
            elif k < 0.68: v = ix(St, O) if (x + y) % 2 == 0 and (x // 2 + y) % 3 == 0 else BLACK
            elif k < 0.78: v = ix(St, O) if (x + y) % 2 == 0 else BLACK
            else: v = ix(St, O)
            img.set(x, y, v)
    # voie lactee discrete (trame en damier, une seule teinte)
    for y in range(4, 70):
        for x in range(W):
            n = math.sin((x + camx * 0.03) * 0.03 - y * 0.06 + 0.4) * 1.0 + math.sin(x * 0.011 + y * 0.03) * 0.6
            if n > 1.2 and (x + y) % 2 == 0: img.set(x, y, ix(Bl, O))
            if n > 1.45 and (x + y) % 4 == 0: img.set(x, y, ix(St, S_))
    # etoiles : 3 tailles, scintillement
    for i in range(70):
        h = hsh(i, 91, 5); sx = (h % W - int(camx * (0.04 + (h % 4) * 0.02))) % W; sy = (h >> 7) % 92
        kind = (h >> 3) % 9
        tw = ((t // 6) + i) % 13 == 0
        if kind == 0 or tw:
            img.set(sx, sy, WHITE)
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)): img.set(sx + dx, sy + dy, ix(Bl, L) if tw else ix(St, B))
        elif kind < 4: img.set(sx, sy, ix(St, H))
        else: img.set(sx, sy, ix(St, B))
    earth(img, 176 - int(camx * 0.02) % 240, 34, t)

def earth(img, cx, cy, t):
    R = 15
    for y in range(-R - 2, R + 3):
        for x in range(-R - 2, R + 3):
            d = math.hypot(x, y)
            if d <= R + 1.6 and d > R: img.set(cx + x, cy + y, ix(Bl, B) if (x + y) % 2 == 0 else None) if x + y < 4 else None   # halo d'atmosphere
            if d > R: continue
            # sphere eclairee en haut a gauche
            lx, ly = x / R, y / R; nz = math.sqrt(max(0, 1 - lx * lx - ly * ly))
            light = -0.55 * lx - 0.55 * ly + 0.62 * nz
            u = (math.atan2(lx, nz) + t * 0.004) * 2.2; vv = ly * 2.4
            land = math.sin(u * 2.1 + 0.6) + math.sin(vv * 2.7 + u) * 0.8 + math.sin(u * 4.3 - vv * 1.7) * 0.4
            cloud = math.sin(u * 3.1 + vv * 5.0 + 1.1) + math.sin(u * 6.0 - vv * 2.0) * 0.5
            if cloud > 1.05: r, base = Pl, 4
            elif land > 0.75: r, base = F, 3
            elif land > 0.55: r, base = E, 3
            else: r, base = Bl, 3
            tone = base if light > 0.45 else base - 1 if light > 0.15 else base - 2 if light > -0.15 else 0
            if r == Pl: tone = 4 if light > 0.3 else 3 if light > 0 else 1
            if light < -0.35: img.set(cx + x, cy + y, ix(Bl, O) if (x + y) % 2 else BLACK); continue
            img.set(cx + x, cy + y, ix(r, max(0, min(4, tone))))
    for x in range(-R + 3, R - 3):                                             # liseré lumineux
        y = -int(math.sqrt(R * R - x * x))
        if x < 4: img.set(cx + x, cy + y, ix(Bl, H))

# ---------------------------------------------------------------- terrain
def make_world(n=720, seed=3):
    import random as rd; rd.seed(seed)
    amp = [(15.0 if k < 6 else 5.0) / (k + 1) ** 0.8 * 0.8 for k in range(14)]; ph = [rd.random() * 6.28 for _ in range(14)]
    H = [int(max(74, min(124, 100 + sum(amp[k] * math.sin(6.2832 * (k + 1) * i / n + ph[k]) for k in range(14))))) for i in range(n)]
    pads = []
    for p, (c, w, m) in enumerate(((150, 40, 1), (230, 30, 2), (400, 24, 5))):
        s = sum(H[(c + i) % n] for i in range(-w // 2, w // 2 + 1)); lvl = int(max(92, min(116, s / (w + 1))))
        for i in range(-w // 2 - 10, w // 2 + 11):
            ad = abs(i) - w // 2; idx = (c + i) % n
            H[idx] = lvl if ad <= 0 else int(lvl + (H[idx] - lvl) * ad / 10)
        pads.append((c, w, m))
    return H, pads

def ridge(img, camx, par, base, ampl, col, sd):
    for x in range(W):
        wx = x + camx * par
        h = base + ampl * (math.sin(wx * 0.021 + sd) * 0.6 + math.sin(wx * 0.057 + sd * 2) * 0.3 + math.sin(wx * 0.13 + sd) * 0.1)
        for y in range(int(h), Hh): img.set(x, y, col(x, y, int(h)))

CRATERS = [(60, 9, 3), (128, 6, 2), (300, 11, 3), (355, 5, 2), (470, 8, 3), (560, 13, 4), (640, 6, 2), (700, 7, 2)]
def terrain(img, HT, pads, camx):
    n = len(HT); x0 = int(camx) - W // 2
    def on_pad(wx):
        for (c, w, m) in pads:
            if abs(((wx - c + n // 2) % n) - n // 2) <= w // 2: return (c, w, m)
        return None
    for sx in range(W):
        wx = (x0 + sx) % n; g = HT[wx]
        d = HT[(wx + 2) % n] - HT[(wx - 2) % n]
        pad = on_pad(wx)
        for y in range(g, Hh):
            dep = y - g
            if pad:
                if dep < 3: v = (ix(Pl, H) if dep == 0 else GOLD) if ((wx >> 2) & 1) else (ix(St, H) if dep == 0 else BLACK)
                elif dep < 5: v = ix(St, B) if dep == 3 else ix(St, S_)
                elif dep < 7: v = ix(St, O)
                else: v = None
                if v is not None: img.set(sx, y, v); continue
            # regolithe : bord eclaire selon la pente, strates, grain
            h = hsh(wx, y, 9)
            if dep == 0: v = ix(Pl, H) if d < -1 else ix(St, H) if d <= 1 else ix(St, L)
            elif dep < 3: v = ix(St, L) if d < 0 else ix(St, B)
            elif dep < 12: v = ix(St, B) if h % 6 else ix(St, L)
            elif dep < 24: v = ix(St, S_) if h % 5 else ix(St, B)
            else: v = ix(St, O) if h % 4 else ix(St, S_)
            if dep > 3 and (y + wx // 9) % 11 == 0 and h % 3: v = ix(St, max(0, tone_of(v) - 1))      # strates
            img.set(sx, y, v)
    # crateres : cuvette sombre sous la surface, levre eclairee a gauche, ombre a droite
    for (cwx, r, dpt) in CRATERS:
        sx = (cwx - x0) % n
        if sx > W + r: continue
        for x in range(-r, r + 1):
            X = sx + x; wx = (cwx + x) % n; g = HT[wx]
            depth = int(dpt * (1 - (x / (r + .5)) ** 2) + 0.5)
            for y in range(1, depth + 1):
                v = ix(St, O) if x > -r // 3 else ix(St, S_)
                if (X + y) % 2 and x > 0: v = BLACK if y > depth // 2 else ix(St, O)
                img.set(X, g + y, v)
            img.set(X, g, ix(St, H) if x < 0 else ix(St, S_))
            if depth >= 1: img.set(X, g + depth + 1, ix(St, L) if x > r // 3 else ix(St, B))
        for x in (-r - 1, r + 1):
            X = sx + x; img.set(X, HT[(cwx + x) % n] - 1, ix(St, H) if x < 0 else ix(St, L))
    # rochers
    for i in range(14):
        hwx = hsh(i, 3, 17) % n; sx = (hwx - x0) % n
        if sx >= W or on_pad(hwx): continue
        g = HT[hwx]; rk = 2 + hsh(i, 5, 2) % 3
        m = m_ell(0, 0, rk * 2, rk + 1)
        s = S(rk * 2 + 2, rk + 3); paint(s, m, St, tex='noise', sd=i); outline(s)
        img.paste(s, sx - rk, g - rk)

def pad_gear(img, HT, pads, camx, t):
    n = len(HT); x0 = int(camx) - W // 2
    for (c, w, m) in pads:
        sx = (c - x0) % n
        if sx > W + 40: continue
        g = HT[c]
        for e in (-1, 1):                                                       # pylones + feux
            bx = sx + e * (w // 2)
            for y in range(g - 7, g): img.set(bx, y, ix(St, L)); img.set(bx + e, y, ix(St, S_))
            on = ((t // 12) + (e > 0)) & 1
            for dx in (-1, 0, 1):
                img.set(bx + dx, g - 8, ix(Tc, H) if on else ix(Tc, S_))
            img.set(bx, g - 9, WHITE if on else ix(Tc, B))
        # plaque du multiplicateur
        col = {1: ix(G, H), 2: GOLD, 5: ix(Tc, H)}[m]
        px0 = sx - 9; py0 = g - 22
        for y in range(11):
            for x in range(19):
                b = x in (0, 18) or y in (0, 10)
                img.set(px0 + x, py0 + y, BLACK if b else ix(St, O))
        txt5(img, 'X%d' % m, px0 + 3, py0 + 3, col)
        for y in range(py0 + 11, g - 8): img.set(sx, y, ix(St, S_))

# petite police 3x5 (x, chiffres, lettres utiles)
F35 = {'0': '111101101101111', '1': '010110010010111', '2': '111001111100111', '3': '111001111001111', '4': '101101111001001',
       '5': '111100111001111', '6': '111100111101111', '7': '111001010010010', '8': '111101111101111', '9': '111101111001111',
       'X': '101101010101101', 'F': '111100110100100', 'U': '101101101101111', 'E': '111100110100111', 'L': '100100100100111',
       'A': '010101111101101', 'T': '111010010010010', 'V': '101101101101010', 'H': '101101111101101', 'S': '111100111001111',
       'C': '111100100100111', 'O': '111101101101111', 'R': '110101110101101', ' ': '000000000000000', '-': '000000111000000'}
def txt5(img, s, x, y, col, sh=BLACK):
    for ch in s:
        g = F35[ch]
        for j in range(5):
            for i in range(3):
                if g[j * 3 + i] == '1': img.set(x + i + 1, y + j + 1, sh); img.set(x + i, y + j, col)
        x += 4

# ---------------------------------------------------------------- module lunaire
def ship_sprite():
    s = S(23, 22)
    # etage de descente : feuille doree froissee
    m = m_rect(5, 11, 17, 15) | m_poly([(5, 11), (17, 11), (15, 9), (7, 9)])
    paint(s, m, Wd)
    for (x, y) in m:
        h = hsh(x, y, 4)
        s.set(x, y, [ix(Wd, S_), GOLD, ix(Wd, H), ix(Pl, H), ix(Wd, B)][h % 5] if y > 10 else GOLD)
    for x in range(5, 18): s.set(x, 15, ix(Wd, O)); s.set(x, 11, ix(Wd, L) if x % 3 else ix(Pl, H))
    # cabine (etage de remontee) argentee, facettes
    m2 = m_poly([(6, 9), (7, 4), (10, 2), (14, 2), (16, 5), (16, 9)])
    paint(s, m2, St)
    for (x, y) in m2:
        if x <= 9 and y >= 4: s.set(x, y, ix(St, H) if (x + y) % 3 else ix(St, L))
    for (x, y) in ((11, 4), (12, 4), (11, 5), (12, 5), (13, 5)): s.set(x, y, ix(Bl, S_))   # hublot
    s.set(11, 4, ix(Bl, H)); s.set(12, 5, ix(Bl, L))
    for x in range(7, 16): s.set(x, 8, ix(St, S_))                                     # joint
    s.set(9, 6, BLACK); s.set(14, 7, ix(Tc, L))                                        # rcs
    outline(s)
    # antenne
    for y in range(0, 2): s.set(14, y, ix(St, H))
    s.set(13, 0, ix(St, L)); s.set(15, 0, ix(St, L))
    # jambes + patins
    for (a, b) in (((6, 14), (2, 19)), ((16, 14), (20, 19))):
        for k in range(6):
            x = a[0] + (b[0] - a[0]) * k // 5; y = a[1] + (b[1] - a[1]) * k // 5
            s.set(x, y, ix(St, H)); s.set(x + (1 if a[0] < 11 else -1), y, ix(St, S_))
    for x in range(0, 5): s.set(x, 20, ix(St, L)); s.set(x, 21, ix(St, O))
    for x in range(18, 23): s.set(x, 20, ix(St, L)); s.set(x, 21, ix(St, O))
    # tuyere
    for (x, y) in ((9, 16), (10, 16), (11, 16), (12, 16), (13, 16), (10, 17), (11, 17), (12, 17)): s.set(x, y, ix(St, S_) if y == 17 else ix(St, B))
    return s

def flame(t, power=1.0):
    s = S(9, 16); L1 = int((7 + (t % 3) * 2) * power)
    for y in range(L1):
        k = y / max(1, L1); w = int(4 * (1 - k) + 0.5)
        for x in range(-w, w + 1):
            c = WHITE if abs(x) < w * 0.4 and k < 0.4 else ix(Pl, H) if abs(x) < w * 0.7 and k < 0.6 else GOLD if k < 0.75 else ix(Tc, L)
            if k > 0.8 and (x + y + t) % 2: continue
            s.set(4 + x, y, c)
    return s

def rotate(spr, ang, piv):
    """rotation au plus proche voisin autour de piv (rendu identique au code C++)"""
    n = S(spr.w + 10, spr.h + 10); ca, sa = math.cos(ang), math.sin(ang)
    for y in range(n.h):
        for x in range(n.w):
            dx, dy = x - 5 - piv[0], y - 5 - piv[1]
            sx = int(round(dx * ca + dy * sa + piv[0])); sy = int(round(-dx * sa + dy * ca + piv[1]))
            v = spr.get(sx, sy)
            if v is not None: n.set(x, y, v)
    return n

# ---------------------------------------------------------------- tableau de bord (metal + rivets)
def panel(img, x0, y0, w, h):
    for y in range(h):
        for x in range(w):
            b = x in (0, w - 1) or y in (0, h - 1)
            v = BLACK if b else ix(St, O) if (x + y) % 2 else ix(Bl, O)
            if y == 1 and 0 < x < w - 1: v = ix(St, S_)
            img.set(x0 + x, y0 + y, v)
    for (x, y) in ((2, 2), (w - 3, 2), (2, h - 3), (w - 3, h - 3)): img.set(x0 + x, y0 + y, ix(St, L))

def hud(img, fuel, score, lives, alt, v, hspd, t):
    panel(img, 0, 0, 86, 32)
    txt5(img, 'FUEL', 5, 5, ix(St, H))
    w = int(fuel * 54)
    for x in range(56):
        for y in range(5):
            fr = x in (0, 55) or y in (0, 4)
            c = ix(St, S_) if fr else (ix(G, H) if fuel > 0.5 else GOLD) if x - 1 < w else BLACK
            if not fr and x - 1 < w and y == 1: c = WHITE if fuel > 0.5 else ix(Pl, H)
            img.set(26 + x, 5 + y, c)
    txt5(img, 'SCORE', 5, 14, ix(St, H)); txt5(img, score, 81 - len(score) * 4, 14, WHITE)
    txt5(img, 'LV 3', 5, 23, GOLD)
    for i in range(lives):
        mini = ship_sprite()
        for y in range(0, mini.h, 3):
            for x in range(0, mini.w, 3):
                vv = mini.get(x, y)
                if vv is not None: img.set(60 + i * 9 + x // 3, 22 + y // 3, vv)
    panel(img, W - 64, 0, 64, 32)
    txt5(img, 'ALT', W - 59, 5, ix(St, H)); txt5(img, alt, W - 6 - len(alt) * 4, 5, WHITE)
    txt5(img, 'V', W - 59, 14, ix(St, H)); txt5(img, v, W - 6 - len(v) * 4, 14, ix(G, H))
    txt5(img, 'H', W - 59, 23, ix(St, H)); txt5(img, hspd, W - 6 - len(hspd) * 4, 23, GOLD)

# ---------------------------------------------------------------- scene
def scene(HT, pads, camx, t, sx, sy, ang, thrust, parts=(), lv=None):
    img = S(W, Hh)
    sky(img, camx, t)
    ridge(img, camx, 0.25, 80, 9, lambda x, y, h: ix(St, S_) if y == h else ix(St, O) if (y - h) > 2 or (x + y) % 2 else ix(St, S_), 1.7)       # montagnes lointaines
    terrain(img, HT, pads, camx)
    pad_gear(img, HT, pads, camx, t)
    for (px_, py_, c) in parts: img.set(px_, py_, c)
    piv = (11, 11)
    sh = rotate(ship_sprite(), ang, piv)
    if thrust:
        fl = rotate(flame(t), ang, (4, -6))
        img.paste(fl, int(sx) - 4 - 5 - int(math.sin(ang) * 6), int(sy) + 6 - 5 + 1)
    img.paste(sh, int(sx) - piv[0] - 5, int(sy) - piv[1] - 5)
    hud(img, 0.62, '2450', 3, '38', '6', '-2', t)
    return img

def big(s, k=4): return s.image().resize((s.w * k, s.h * k), Image.NEAREST)

def sheet():
    items = [ship_sprite(), rotate(ship_sprite(), -0.3, (11, 11)), rotate(ship_sprite(), 0.3, (11, 11)), flame(0), flame(1), flame(2)]
    s = S(6 * 36 + 4, 40)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, BLACK if (x // 4 + y // 4) % 2 else ix(St, O))
    for i, it in enumerate(items): s.paste(it, 2 + i * 36 + (36 - it.w) // 2, 2 + (36 - it.h) // 2)
    return s

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    HT, pads = make_world()
    camx = 205
    big(scene(HT, pads, camx, 0, 128, 64, 0.18, True)).save(os.path.join(OUT, 'S2_lander_scene.png'))
    big(sheet(), 5).save(os.path.join(OUT, 'S2_lander_sheet.png'))
    frames = []
    sx, sy, vx, vy = 112.0, 40.0, 0.25, 0.2
    for t in range(48):
        thr = 10 <= t < 30
        vy += 0.03 - (0.06 if thr else 0); sy += vy; sx += vx
        parts = []
        if thr:
            for k in range(6):
                parts.append((int(sx + (k - 3) * 2 + (t % 3)), int(sy + 20 + k % 3 + (t % 4)), [GOLD, ix(Tc, L), ix(St, H)][k % 3]))
        frames.append(big(scene(HT, pads, camx + t * 0.6, t, sx, sy, 0.12 * math.sin(t * 0.12), thr, parts), 3).convert('P', palette=Image.ADAPTIVE))
    frames[0].save(os.path.join(OUT, 'S2_lander.gif'), save_all=True, append_images=frames[1:], duration=70, loop=0)
    print('ok')
