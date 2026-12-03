# Export du remaster de Lunar Lander vers src/lander_art.h (sprites ; ciel, sol et tableau de bord sont dessines par le code)
import os
from lander import *
from export_snake import encode, pal565
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))

def earth_sprite():
    s = S(36, 36); tmp = S(W, Hh)
    earth(tmp, 18, 18, 0)
    for y in range(36):
        for x in range(36): s.set(x, y, tmp.get(x, y))
    return s

def mini_ship():
    big_ = ship_sprite(); m = S(8, 8)
    for y in range(0, big_.h, 3):
        for x in range(0, big_.w, 3):
            v = big_.get(x, y)
            if v is not None: m.set(x // 3, y // 3, v)
    return m

def rock_spr(rk, i):
    s = S(rk * 2 + 2, rk + 3); paint(s, m_ell(0, 0, rk * 2, rk + 1), St, tex='noise', sd=i); return outline(s)

SP = [('SHIP', ship_sprite()), ('FLAME0', flame(0)), ('FLAME1', flame(1)), ('FLAME2', flame(2)), ('EARTH', earth_sprite()), ('MINI', mini_ship()),
      ('ROCK2', rock_spr(2, 1)), ('ROCK3', rock_spr(3, 2)), ('ROCK4', rock_spr(4, 3))]
blob = []; ent = []; names = []
for n, s in SP:
    fmt, nl, d = encode(s); ent.append((s.w, s.h, fmt, nl, len(blob))); blob += d; names.append(n)
L_ = ['// GENERE par tools/art/export_lander.py -- ne pas modifier a la main', '#pragma once', '#include <stdint.h>', 'namespace lnart {',
      'static const uint16_t PAL[48] = {%s};' % ','.join('0x%04X' % v for v in pal565(PAL)),
      'struct Spr { uint16_t w, h; uint8_t fmt, nlut; uint32_t off; };',
      'static const Spr SPR[%d] = {%s};' % (len(ent), ','.join('{%d,%d,%d,%d,%d}' % e for e in ent))]
for i, n in enumerate(names): L_.append('static const uint8_t S_%s = %d;' % (n, i))
L_.append('static const uint8_t BLOB[%d] = {' % len(blob))
for i in range(0, len(blob), 40): L_.append(','.join(map(str, blob[i:i + 40])) + ',')
L_.append('};'); L_.append('}  // namespace lnart')
open(os.path.join(ROOT, 'src', 'lander_art.h'), 'w', encoding='utf-8', newline='\n').write('\n'.join(L_) + '\n')
print('lander art %d octets' % len(blob))
