# Remaster 16 bits de RIVER (kayak) : sprites + export vers src/river_art.h
# Le decor des berges reprend la foret d'Emberwood (arbres, buissons, fougeres, champignons).
# Planche : preview/S4_river_sheet.png
import os, math
from forest import *
from export_snake import encode, pal565
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preview')

def kayak(k):
    """kayak vu de dessus (proue en haut), pagayeur casque, pagaie qui alterne (k = 0..3)"""
    s = S(34, 38); cx = 17
    hull = m_poly([(cx, 1), (cx + 4, 8), (cx + 5, 18), (cx + 4, 29), (cx, 36), (cx - 4, 29), (cx - 5, 18), (cx - 4, 8)])
    for (x, y) in hull:
        dx = (x - cx) / 5
        t = 4 if dx < -0.5 else (3 if dx < 0 else (2 if dx < 0.6 else 1))
        s.set(x, y, ix(Tc, t))
    for y in range(2, 36): s.set(cx, y, ix(Pl, H) if y % 3 else ix(Tc, H))            # liston
    for (x, y) in m_ell(cx - 3, 12, cx + 3, 23): s.set(x, y, ix(St, O) if (x, y - 1) in hull else ix(St, S_))   # cockpit
    # pagayeur : gilet rouge, casque jaune
    for (x, y) in m_ell(cx - 3, 14, cx + 3, 20): s.set(x, y, ix(Tc, B) if x < cx + 1 else ix(Tc, S_))
    for (x, y) in m_ell(cx - 2, 11, cx + 2, 15): s.set(x, y, GOLD if (x + y) % 3 else ix(Wd, H))
    s.set(cx - 1, 12, ix(Pl, H))
    # pagaie : angle selon la phase
    ang = [-0.45, -0.15, 0.45, 0.15][k % 4]
    ca, sa = math.cos(ang), math.sin(ang)
    for i in range(-14, 15):
        x = int(round(cx + i * ca)); y = int(round(17 + i * sa))
        s.set(x, y, ix(St, H) if abs(i) < 11 else ix(Wd, B))
        if abs(i) >= 11: s.set(x, y + 1, ix(Wd, S_)); s.set(x, y - 1, ix(Wd, L))
    for d in (-1, 1):                                                                       # mains
        x = int(round(cx + d * 5 * ca)); y = int(round(17 + d * 5 * sa)); s.set(x, y, ix(Sk, L))
    outline(s)
    # pale qui plonge : petite gerbe
    side = 1 if ang > 0 else -1
    if abs(ang) > 0.3:
        x = int(round(cx + side * 14 * ca)); y = int(round(17 + side * 14 * sa))
        for (dx, dy) in ((0, 3), (-2, 3), (2, 3), (-1, 4), (1, 4)): s.set(x + dx, y + dy, WHITE)
    return s

def water_rock(r):
    s = S(2 * r + 4, 2 * r + 4); c = r + 2
    m = m_ell(2, 2, 2 * r + 1, 2 * r + 1)
    paint(s, m, St, tex='noise', sd=r)
    for (x, y) in m:
        if y < c - r // 3 and (x + y) % 3 == 0 and hsh(x, y, r) % 2: s.set(x, y, ix(F, L) if (x + y) % 2 else ix(F, B))   # mousse
    outline(s)
    return s

def coin(k):
    s = S(10, 12); w = [4, 3, 1, 3][k % 4]
    for (x, y) in m_ell(5 - w, 1, 5 + w, 10):
        s.set(x, y, GOLD if x < 5 + w - 1 else ix(Wd, B))
    if w > 2:
        for y in range(3, 9): s.set(5, y, ix(Wd, H))
        s.set(5 - w + 1, 3, WHITE)
    return outline(s)

def reeds(k):
    s = S(14, 18)
    for i, (x0, h) in enumerate(((2, 12), (5, 15), (8, 13), (11, 11))):
        lean = (1 if (k + i) % 2 else 0)
        for j in range(h):
            s.set(x0 + (lean if j > h * 0.6 else 0), 17 - j, ix(G, B if j < h * 0.6 else L))
        if i in (1, 2):
            for j in range(3): s.set(x0 + lean, 17 - h + j, ix(Wd, S_ if j else B))   # massettes
    return outline(s)

SP = [('KAYAK', [kayak(k) for k in range(4)]), ('ROCK6', [water_rock(6)]), ('ROCK7', [water_rock(7)]), ('ROCK8', [water_rock(8)]), ('ROCK9', [water_rock(9)]),
      ('COIN', [coin(k) for k in range(4)]), ('OAK', [oak()]), ('PINE', [pine()]), ('BUSH', [bush()]), ('BOULDER', [rock_s()]), ('FERN', [fern(0), fern(1)]),
      ('MUSH', [mush_red()]), ('STUMP', [stump()]), ('REEDS', [reeds(0), reeds(1)]), ('LIFE', [kayak(1)])]

def export():
    blob = []; ent = []; names = []
    for n, frames in SP:
        names.append((n, len(ent)))
        for s in frames:
            fmt, nl, d = encode(s); ent.append((s.w, s.h, fmt, nl, len(blob))); blob += d
    L_ = ['// GENERE par tools/art/river_art.py -- ne pas modifier a la main', '#pragma once', '#include <stdint.h>', 'namespace rvart {',
          'static const uint16_t PAL[48] = {%s};' % ','.join('0x%04X' % v for v in pal565(PAL)),
          'struct Spr { uint16_t w, h; uint8_t fmt, nlut; uint32_t off; };',
          'static const Spr SPR[%d] = {%s};' % (len(ent), ','.join('{%d,%d,%d,%d,%d}' % e for e in ent))]
    for n, i in names: L_.append('static const uint8_t S_%s = %d;' % (n, i))
    L_.append('static const uint8_t BLOB[%d] = {' % len(blob))
    for i in range(0, len(blob), 40): L_.append(','.join(map(str, blob[i:i + 40])) + ',')
    L_.append('};'); L_.append('}  // namespace rvart')
    open(os.path.join(ROOT, 'src', 'river_art.h'), 'w', encoding='utf-8', newline='\n').write('\n'.join(L_) + '\n')
    print('river art %d octets' % len(blob))

def sheet():
    items = [kayak(k) for k in range(4)] + [water_rock(r) for r in (6, 7, 8, 9)] + [coin(k) for k in range(4)] + [reeds(0), bush(), rock_s(), fern(0), mush_red(), stump()]
    s = S(10 * 40 + 4, 2 * 52 + 4)
    for y in range(s.h):
        for x in range(s.w): s.set(x, y, ix(Bl, B) if (x // 4 + y // 4) % 2 else ix(Bl, S_))
    for i, it in enumerate(items): s.paste(it, 2 + (i % 10) * 40 + (40 - it.w) // 2, 2 + (i // 10) * 52 + (52 - it.h) // 2)
    return s

if __name__ == '__main__':
    export()
    s = sheet(); s.image().resize((s.w * 3, s.h * 3), Image.NEAREST).save(os.path.join(OUT, 'S4_river_sheet.png'))
