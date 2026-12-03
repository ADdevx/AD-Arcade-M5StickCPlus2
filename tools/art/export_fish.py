# Export du decor du remaster de Fish vers src/fish_art.h (les poissons, l'eau, le sable et les algues sont dessines par le code)
import os
from fishart import *
from export_snake import encode, pal565
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
def small(fn):
    s = S(8, 6); tmp = S(20, 20); fn(tmp, 4, 4)
    for y in range(6):
        for x in range(8): s.set(x, y, tmp.get(x + 2, y + 1))
    return s
SP = [('BRAIN', brain_coral()), ('BRANCH', branch_coral(1, Tc, 26)), ('BRANCH2', branch_coral(2, Sk, 22)), ('FAN', fan_coral()),
      ('ROCK1', rock(30, 12, 1)), ('ROCK2', rock(26, 10, 2)), ('SHELL', small(shell)), ('STAR', small(starfish))]
blob = []; ent = []; names = []
for n, s in SP:
    fmt, nl, d = encode(s); ent.append((s.w, s.h, fmt, nl, len(blob))); blob += d; names.append(n)
L_ = ['// GENERE par tools/art/export_fish.py -- ne pas modifier a la main', '#pragma once', '#include <stdint.h>', 'namespace fsart {',
      'static const uint16_t PAL[48] = {%s};' % ','.join('0x%04X' % v for v in pal565(PAL)),
      'struct Spr { uint16_t w, h; uint8_t fmt, nlut; uint32_t off; };',
      'static const Spr SPR[%d] = {%s};' % (len(ent), ','.join('{%d,%d,%d,%d,%d}' % e for e in ent))]
for i, n in enumerate(names): L_.append('static const uint8_t S_%s = %d;' % (n, i))
L_.append('static const uint8_t BLOB[%d] = {' % len(blob))
for i in range(0, len(blob), 40): L_.append(','.join(map(str, blob[i:i + 40])) + ',')
L_.append('};'); L_.append('}  // namespace fsart')
open(os.path.join(ROOT, 'src', 'fish_art.h'), 'w', encoding='utf-8', newline='\n').write('\n'.join(L_) + '\n')
print('fish art %d octets' % len(blob))
