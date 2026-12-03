# Export du remaster de Snake vers src/snake_art.h (sprites 4 bits / RLE, meme format que Pinball / Pocket Siege)
# La pelouse, la haie et le serpent (tube) sont dessines par le code (src/snake.cpp) avec les memes regles que snake.py.
import os
from snake import *
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))

def encode(s):
    flat = [v for row in s.p for v in row]; cols = sorted({v for v in flat if v is not None}); runs = []; i = 0
    while i < len(flat):
        j = i
        while j < len(flat) and flat[j] == flat[i] and j - i < 255: j += 1
        runs += [j - i, 255 if flat[i] is None else flat[i]]; i = j
    if len(cols) <= 15:
        m = {c: k + 1 for k, c in enumerate(cols)}; nib = [m[v] if v is not None else 0 for v in flat]
        if len(nib) % 2: nib.append(0)
        packed = list(cols) + [(nib[k] << 4) | nib[k + 1] for k in range(0, len(nib), 2)]
        if len(packed) <= len(runs): return 0, len(cols), packed
    return 1, 0, runs

def pal565(p): return [((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3) for (r, g, b) in p]

SP = [('HEAD0', rot(head_sprite(), 0)), ('HEAD1', rot(head_sprite(), 1)), ('HEAD2', rot(head_sprite(), 2)), ('HEAD3', rot(head_sprite(), 3)),
      ('HEADB0', rot(head_sprite(True), 0)), ('HEADB1', rot(head_sprite(True), 1)), ('HEADB2', rot(head_sprite(True), 2)), ('HEADB3', rot(head_sprite(True), 3)),
      ('APPLE', apple()), ('CHERRY', cherries()), ('PEAR', pear()), ('GOLDEN', golden()), ('ROCK', rock())]
blob = []; ent = []; names = []
for n, s in SP:
    fmt, nl, d = encode(s); ent.append((s.w, s.h, fmt, nl, len(blob))); blob += d; names.append(n)
L_ = ['// GENERE par tools/art/export_snake.py -- ne pas modifier a la main', '#pragma once', '#include <stdint.h>', 'namespace snkart {',
      'static const uint16_t PAL[48] = {%s};' % ','.join('0x%04X' % v for v in pal565(PAL)),
      'struct Spr { uint16_t w, h; uint8_t fmt, nlut; uint32_t off; };',
      'static const Spr SPR[%d] = {%s};' % (len(ent), ','.join('{%d,%d,%d,%d,%d}' % e for e in ent))]
for i, n in enumerate(names): L_.append('static const uint8_t S_%s = %d;' % (n, i))
L_.append('static const uint8_t BLOB[%d] = {' % len(blob))
for i in range(0, len(blob), 40): L_.append(','.join(map(str, blob[i:i + 40])) + ',')
L_.append('};')
L_.append('}  // namespace snkart')
open(os.path.join(ROOT, 'src', 'snake_art.h'), 'w', encoding='utf-8', newline='\n').write('\n'.join(L_) + '\n')
print('snake art %d octets' % len(blob))
