# Outils communs des exports (Invaders, Meteors, ...) : sprites 4 bits / RLE + fonds plein ecran 8 bits -> header C pour src/px16.h
import os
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
def arr(name, d):
    return ['static const uint8_t %s[%d] = {' % (name, len(d))] + [','.join(map(str, d[i:i + 60])) + ',' for i in range(0, len(d), 60)] + ['};']
def write(fname, ns, script, sprites, bg=None):
    blob = []; ent = []; out = ['// GENERE par tools/art/%s -- ne pas modifier a la main' % script, '#pragma once', '#include "px16.h"', 'namespace %s {' % ns]
    for n, s in sprites:
        fmt, nl, d = encode(s); ent.append('{%d,%d,%d,%d,%d}' % (s.w, s.h, fmt, nl, len(blob))); blob += d
    out.append('static const px16::Spr SPR[%d] = {%s};' % (len(ent), ','.join(ent)))
    for i, (n, _) in enumerate(sprites): out.append('static const uint8_t S_%s = %d;' % (n, i))
    out += arr('BLOB', blob)
    if bg is not None:
        flat = [v for row in bg.p for v in row]; assert len(flat) == 240 * 135 and None not in flat; out += arr('BG', flat)
    out.append('}  // namespace ' + ns)
    open(os.path.join(ROOT, 'src', fname), 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
    print(fname, 'sprites', len(blob), 'octets, fond', 32400 if bg is not None else 0)
