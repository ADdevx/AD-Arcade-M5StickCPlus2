# Planche d'art : remaster 16 bits de Meteors. Sortie : preview/S6_meteors_*.png + S6_meteors.gif
# Memes regles que le jeu : meteores de rayon 5 a 14, vaisseau a y=116 (zone de choc rayon 5), 3 vies.
import os, math
from PIL import Image
from engine import *
from lander import txt5
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preview')
W, Hh = 240, 135
B4 = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
def dth(x, y): return (B4[y & 3][x & 3] + 0.5) / 16

def ship(bank):                                   # bank -1 gauche, 0 droit, 1 droite : une aile se raccourcit, l'autre s'allonge
    s = S(27, 25); cx = 13; lw = 10 - (3 if bank < 0 else 0); rw = 10 - (3 if bank > 0 else 0)
    paint(s, m_poly([(cx - 2, 10), (cx - lw, 18), (cx - lw, 21), (cx - 2, 19)]), Tc, tone=B)
    paint(s, m_poly([(cx + 2, 10), (cx + rw, 18), (cx + rw, 21), (cx + 2, 19)]), Tc, tone=S_)
    for sx_, w in ((-1, lw), (1, rw)):
        x = cx + sx_ * w
        for y in range(13, 21): s.set(x, y, ix(St, L if y < 16 else B))
        s.set(x, 12, GOLD)
    paint(s, m_poly([(cx, 1), (cx + 3, 9), (cx + 3, 20), (cx - 3, 20), (cx - 3, 9)]), St)
    for y in range(3, 21):
        for x in range(cx + 1, cx + 4):
            v = s.get(x, y)
            if v is not None and ramp_of(v) == St: s.set(x, y, ix(St, S_ if x > cx + 1 else B))
    for y in range(1, 5):
        for x in range(cx - 2, cx + 3):
            if s.get(x, y) is not None: s.set(x, y, ix(Tc, L if x <= cx else B))
    ox = cx + bank
    for y, row in enumerate(['.4.', '354', '243', '232', '.1.']):
        for x, c in enumerate(row):
            if c != '.': s.set(ox - 1 + x, 8 + y, ix(Bl, int(c) - 1))
    for x in range(cx - 2, cx + 3): s.set(x, 16, GOLD if x % 2 else ix(E, B))
    for x in (cx - 2, cx + 2): s.set(x, 21, ix(St, O))
    s.set(cx - 1, 21, ix(St, S_)); s.set(cx, 21, ix(St, S_)); s.set(cx + 1, 21, ix(St, S_))
    return outline(s)

def flame(t):
    s = S(7, 12); n = [9, 11, 8, 10][t % 4]
    for y in range(n):
        w = 2.6 * (1 - y / n) + 0.3
        for x in range(7):
            d = abs(x - 3 + (0.5 if (y + t) % 3 == 0 else 0))
            if d <= w: s.set(x, y, WHITE if d < w * 0.35 and y < n * 0.5 else GOLD if d < w * 0.7 and y < n * 0.75 else ix(Tc, L if y < n * 0.7 else B))
    return s

ROCK = {'fer': Tc, 'pierre': St, 'terre': E}
def meteor(R, seed, rot, r=E):                    # roche eclairee en haut a gauche, crateres qui tournent avec elle
    D = R + 3; s = S(D * 2 + 1, D * 2 + 1)
    ph = [hsh(seed, k, 7) % 628 / 100 for k in range(4)]
    cr = [(hsh(seed, k, 11) % 628 / 100, (0.25 + hsh(seed, k, 12) % 50 / 100) * R, max(1.3, R * (0.17 + hsh(seed, k, 13) % 14 / 100))) for k in range(2 + R // 4)]
    cr = [(math.cos(a + rot) * d, math.sin(a + rot) * d, q) for a, d, q in cr]
    def edge(a): a -= rot; return R * (0.88 + 0.07 * math.sin(3 * a + ph[0]) + 0.06 * math.sin(5 * a + ph[1]) + 0.03 * math.sin(9 * a + ph[2]))
    for y in range(-D, D + 1):
        for x in range(-D, D + 1):
            d = math.hypot(x, y)
            if d > edge(math.atan2(y, x)): continue
            q = min(1, d / R); nz = math.sqrt(1 - q * q); li = -0.6 * x / R - 0.62 * y / R + 0.55 * nz
            for (ux, uy, ur) in cr:
                e = math.hypot(x - ux, y - uy)
                if e < ur: li += (0.55 if (x - ux + y - uy) > ur * 0.35 else -0.5)
                elif e < ur + 0.9: li += 0.25 if (x - ux + y - uy) < 0 else -0.1
            ca, sa = math.cos(-rot), math.sin(-rot)
            li += (hsh(int(x * ca - y * sa + 40), int(x * sa + y * ca + 40), seed) % 7 - 3) * 0.035
            li += (dth(x + 64, y + 64) - 0.5) * 0.16
            s.set(D + x, D + y, ix(r, 4 if li > 0.98 else 3 if li > 0.66 else 2 if li > 0.3 else 1 if li > -0.12 else 0))
    n = s.copy()                                  # contour chaud cote chute (en bas), noir ailleurs
    for y in range(s.h):
        for x in range(s.w):
            if s.get(x, y) is None and any(s.get(x + a, y + b) is not None for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                n.set(x, y, (GOLD if abs(x - D) < R * 0.5 else ix(Tc, L)) if y > D + R * 0.35 else BLACK)
    return n

def tail(img, cx, cy, R, vx, vy, t):              # trainee de feu tramee, derriere la roche
    vl = math.hypot(vx, vy); dx, dy = -vx / vl, -vy / vl; Ln = R * 3.1
    for y in range(int(cy - Ln - R), int(cy + R) + 1):
        for x in range(int(cx - Ln), int(cx + Ln) + 1):
            u = (x - cx) * dx + (y - cy) * dy; v = -(x - cx) * dy + (y - cy) * dx
            if u < 0 or u > Ln: continue
            k = u / Ln; w = R * 0.95 * (1 - k) ** 0.75 + math.sin(u * 0.6 - t * 0.9) * 0.9 * k
            q = abs(v) / max(0.5, w)
            if q > 1: continue
            heat = (1 - k) * 1.25 - q * 0.55 + (dth(x, y) - 0.5) * 0.45
            if heat > 0.95: c = WHITE
            elif heat > 0.68: c = GOLD
            elif heat > 0.42: c = ix(Tc, L)
            elif heat > 0.2: c = ix(Tc, B)
            elif heat > 0.02: c = ix(Tc, S_)
            elif heat > -0.12: c = ix(Tc, O)
            else: continue
            img.set(x, y, c)

def giant(img, cx, cy, R, t):                     # geante gazeuse a anneaux, bas gauche
    tilt = -0.32; ca, sa = math.cos(tilt), math.sin(tilt)
    def ring(front):
        for y in range(-R, R + 1):
            for x in range(-2 * R - 6, 2 * R + 7):
                u = x * ca + y * sa; v = (-x * sa + y * ca) / 0.24; d = math.hypot(u, v) / R
                if not 1.28 < d < 2.05 or (v > 0) != front or 1.62 < d < 1.69: continue
                if u > 0 and not front and d < 1.75 and u < R * 1.2: c = ix(E, O)
                else: c = ix(E, [L, B, B, S_, B, S_, O][int((d - 1.28) / 0.111)])
                img.set(cx + x, cy + y, c)
    ring(False)
    for y in range(-R, R + 1):
        for x in range(-R, R + 1):
            if x * x + y * y > R * R: continue
            nx, ny = x / R, y / R; nz = math.sqrt(max(0, 1 - nx * nx - ny * ny))
            v = -nx * sa + ny * ca; b = math.sin(v * 13 + 0.5 * math.sin(nx * 5 + v * 9 + t * 0.03))
            li = -0.6 * nx - 0.55 * ny + 0.6 * nz + (dth(cx + x, cy + y) - 0.5) * 0.22
            r = Tc if b > 0.35 else Pl if b < -0.55 else E
            tn = 4 if li > 0.92 else 3 if li > 0.6 else 2 if li > 0.28 else 1 if li > -0.05 else 0
            if (nx * 1.0 - 0.15) ** 2 * 6 + (v - 0.36) ** 2 * 26 < 0.3 and tn > 0: r = Tc; tn = max(1, tn - 1)
            img.set(cx + x, cy + y, ix(r, tn) if li > -0.3 else BLACK)
    ring(True)

STARS = [(hsh(i, 3, 21) % W, hsh(i, 5, 22) % Hh, 1 + hsh(i, 7, 23) % 3) for i in range(60)]
def backdrop(img, t):
    for y in range(Hh):
        for x in range(W):
            n = math.sin(x * 0.021 + y * 0.034 + 0.6) + 0.7 * math.sin(x * 0.047 - y * 0.029 + 2.1) + 0.45 * math.sin(x * 0.09 + y * 0.075)
            m = math.sin(x * 0.017 - y * 0.05 + 4.0) + 0.6 * math.sin(x * 0.06 + y * 0.04)
            v = BLACK; d = dth(x, y)
            if n > 0.55 + d * 0.9: v = ix(Bl, O)
            if n > 1.35 + d * 0.8: v = ix(Bl, S_)
            if m > 0.75 + d * 0.9 and v == BLACK: v = ix(Tc, O)
            img.set(x, y, v)
    for (x, y0, z) in STARS:                      # 3 plans qui defilent
        y = (y0 + int(t * z * 0.7)) % Hh
        if z == 3:
            img.set(x, y, WHITE); img.set(x, y - 1, ix(Bl, L)); img.set(x, y - 2, ix(Bl, B)); img.set(x, y - 3, ix(Bl, S_))
        else: img.set(x, y, ix(St, L if z == 2 else S_))
    giant(img, 30, 112, 25, t)

def hud(img, score, lives):
    def box(x0, w):
        for y in range(13):
            for x in range(w):
                e = x in (0, w - 1) or y in (0, 12)
                img.set(x0 + x, 2 + y, BLACK if e else ix(St, S_) if y == 1 else ix(Bl, O) if (x + y) % 2 else ix(St, O))
    w = len(score) * 4 + 9; box(2, w); txt5(img, score, 7, 6, WHITE)
    w = lives * 11 + 6; box(W - 2 - w, w); m = ship(0)
    for i in range(lives):
        for y in range(0, 25, 3):
            for x in range(1, 27, 3):
                v = m.get(x, y)
                if v is not None: img.set(W - 14 - i * 11 + x // 3, 4 + y // 3, v)

def scene(t, mets, sx, bank, sparks=(), score='327', lives=3):
    img = S(W, Hh); backdrop(img, t)
    for (x, y, R, sd, vx, vy, sp, r) in mets: tail(img, x, y, R, vx, vy, t)
    for (x, y, R, sd, vx, vy, sp, r) in mets:
        img.paste(meteor(R, sd, sp * t, r), int(x) - R - 3, int(y) - R - 3)
    img.paste(flame(t), sx - 3, 116 + 9); img.paste(ship(bank), sx - 13, 116 - 13)
    for (x, y, c) in sparks: img.set(x, y, c); img.set(x + 1, y, c)
    hud(img, score, lives); return img

def big(s, k=4): return s.image().resize((s.w * k, s.h * k), Image.NEAREST)
def sheet():
    items = [ship(-1), ship(0), ship(1), flame(0), flame(1)] + [meteor(R, sd, 0.4, r) for R, sd, r in ((14, 3, E), (12, 5, St), (10, 8, Tc), (7, 2, E), (5, 6, St))] + [meteor(12, 5, a, St) for a in (1.2, 2.0)]
    s = S(len(items) * 36, 38)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, BLACK if (x // 4 + y // 4) % 2 else ix(St, O))
    for i, it in enumerate(items): s.paste(it, i * 36 + (36 - it.w) // 2, (38 - it.h) // 2)
    return s

M0 = [(168, 60, 14, 3, 0.25, 1.5, 0.05, E), (92, 44, 10, 8, -0.3, 1.9, -0.07, Tc), (216, 92, 7, 2, -0.2, 1.7, 0.09, E), (126, 84, 5, 6, 0.3, 2.0, 0.1, St), (56, 66, 12, 5, 0.1, 1.2, 0.04, St)]
if __name__ == '__main__':
    big(scene(4, M0, 140, 1)).save(os.path.join(OUT, 'S6_meteors_scene.png'))
    big(sheet(), 4).save(os.path.join(OUT, 'S6_meteors_sheet.png'))
    fr = []
    for t in range(40):
        ms = [(x + vx * 1.6 * t, (y + 40 + vy * 1.6 * t) % 200 - 40, R, sd, vx, vy, sp, r) for (x, y, R, sd, vx, vy, sp, r) in M0]
        a = math.sin(t * 0.157); sx = 140 + int(26 * a); c = math.cos(t * 0.157)
        fr.append(big(scene(t, ms, sx, 1 if c > 0.4 else -1 if c < -0.4 else 0, score=str(327 + t // 2)), 3).convert('P', palette=Image.ADAPTIVE))
    fr[0].save(os.path.join(OUT, 'S6_meteors.gif'), save_all=True, append_images=fr[1:], duration=70, loop=0)
    print('ok')
