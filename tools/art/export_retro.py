# Export des remasters Invaders + Meteors : src/invaders_art.h, src/meteors_art.h ; verifie aussi palette et police de src/px16.cpp
import math, sys
import invaders as I, meteors as M
from engine import *
from exportlib import write
bg = S(240, 135); I.backdrop(bg, 0); I.ground(bg)
for y in range(14):
    for x in range(240): bg.set(x, y, ix(St, S_) if y == 12 else BLACK if y == 13 else ix(Bl, O) if (x + y) % 2 else ix(St, O))
def burst(k):
    s = S(33, 33); I.burst(s, 16, 16, k); return s
write('invaders_art.h', 'invart', 'export_retro.py', [('WASP0', I.WASP[0]), ('WASP1', I.WASP[1]), ('BEETLE0', I.BEETLE[0]), ('BEETLE1', I.BEETLE[1]), ('JELLY0', I.JELLY[0]), ('JELLY1', I.JELLY[1]),
      ('SAUCER0', I.saucer(0)), ('SAUCER1', I.saucer(5)), ('CANNON', I.cannon())] + [('BURST%d' % k, burst(k)) for k in range(5)], bg)
bm = S(240, 135); M.STARS = []; M.backdrop(bm, 0)
SEED = {5: 6, 6: 4, 7: 2, 8: 9, 9: 1, 10: 8, 11: 7, 12: 5, 13: 10, 14: 3}
rocks = [('ROCK%d_%d' % (R, a), M.meteor(R, SEED[R], a * math.pi / 6, St)) for R in range(5, 15) for a in range(12)]
write('meteors_art.h', 'metart', 'export_retro.py', [('SHIPL', M.ship(-1)), ('SHIP', M.ship(0)), ('SHIPR', M.ship(1))] + [('FLAME%d' % t, M.flame(t)) for t in range(4)] + rocks, bm)

# ---- Breakout, Slalom (Maze et Stack sont dessines par le code, sans sprites)
import arcade4 as A
bf = S(240, 135); A.forge_bg(bf, 0, False); A.bar(bf, 0, 14)
write('breakout_art.h', 'brkart', 'export_retro.py', [('GEM', A.brick(Tc)), ('STEEL', A.brick(0, True)), ('CRACK', A.brick(0, True, True)), ('PADDLE', A.paddle()), ('HEART', A.HEART)], bf)
write('ski_art.h', 'skiart', 'export_retro.py', [('SKIL', A.skier(-1)), ('SKI', A.skier(0)), ('SKIR', A.skier(1)), ('PINE', A.snow_pine()), ('PINE2', A.small_pine()), ('ROCK', A.boulder()), ('HEART', A.HEART)]
      + [('RED%d' % k, A.flag(Tc, 1, k * 4)) for k in range(5)] + [('BLUE%d' % k, A.flag(Bl, -1, k * 4)) for k in range(5)])
