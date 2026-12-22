// ============================================================================
//  FISH - eat the smaller fish, flee from the bigger ones ! Tilt the M5 in every direction to swim.
//  TOP button (PWR) = pause
// ============================================================================
#include "common.h"
#include "fish_art.h"

namespace fish {

static const uint32_t STEP_US = 20000;
static const int TOP = 16, FLOOR = 118;
enum State { TITLE, PLAY, PAUSED, OVER };
static State state = TITLE;
static Preferences pr;
static uint32_t last = 0, acc = 0;

// --------------------------------------------------------------------------- especes
struct Sp { uint16_t back, mid, belly, fin; uint8_t ratio; uint8_t pat; uint16_t acc; };
//  pat : 0 uni, 1 rayures verticales, 2 taches, 3 ligne laterale, 4 "chirurgien" bleu, 5 poisson-clown
static const Sp SP[9] = {
  /* 0 vairon vert  */ {rgb(36, 118, 84),  rgb(84, 204, 132),  rgb(204, 246, 204), rgb(40, 150, 100),  44, 3, rgb(30, 90, 60)},
  /* 1 chirurgien   */ {rgb(22, 56, 168),  rgb(54, 124, 242),  rgb(130, 196, 252), rgb(252, 222, 44),  62, 4, rgb(8, 16, 80)},
  /* 2 papillon     */ {rgb(212, 150, 20), rgb(252, 216, 60),  rgb(255, 246, 172), rgb(250, 200, 50),  66, 1, rgb(36, 30, 40)},
  /* 3 ange violet  */ {rgb(88, 48, 160),  rgb(162, 112, 232), rgb(224, 194, 252), rgb(132, 82, 204),  60, 2, rgb(244, 232, 255)},
  /* 4 turquoise    */ {rgb(18, 108, 130), rgb(62, 192, 202),  rgb(192, 242, 242), rgb(30, 142, 162),  42, 3, rgb(250, 252, 130)},
  /* 5 rose         */ {rgb(190, 66, 120), rgb(246, 132, 172), rgb(255, 212, 228), rgb(222, 90, 142),  52, 2, rgb(255, 242, 242)},
  /* 6 barracuda    */ {rgb(56, 72, 100),  rgb(122, 142, 172), rgb(218, 228, 238), rgb(70, 86, 112),   34, 3, rgb(38, 48, 70)},
  /* 7 merou        */ {rgb(108, 38, 30),  rgb(192, 92, 60),   rgb(238, 172, 130), rgb(150, 60, 40),   60, 2, rgb(255, 222, 182)},
  /* 8 clown (joueur)*/{rgb(206, 80, 10),  rgb(252, 138, 28),  rgb(255, 196, 104), rgb(238, 112, 20),  56, 5, rgb(250, 250, 250)},
};

struct Fish { float x, by, vx, s, ph, amp; uint8_t kind; bool on; };
static Fish fs[12];
struct Bub { float x, y, r, v; }; static Bub bubs[16];
struct Pop { float x, y; int t; char s[10]; uint16_t col; }; static Pop pops[3];
struct Part { float x, y, vx, vy; int t; uint16_t col; uint8_t kind; }; static Part parts[48];
struct BgFish { float x, y, v, s; }; static BgFish bg[6];

static float fx = 120, fy = 70, fvx = 0, fvy = 0, ps = 8, psT = 8, face = 1;
static int dirP = 1, lives = 3, level = 1, invul = 0, endT = 0, animT = 0, spawnT = 0, graceT = 0;
static int mouthT = 0, combo = 0, comboT = 0, shakeT = 0, flashT = 0, ventT = 0;
static uint32_t score = 0, best = 0;

static void pop(float x, float y, const char* s, uint16_t col) { for (auto &p : pops) if (p.t <= 0) { p.x = x; p.y = y; p.t = 40; p.col = col; strncpy(p.s, s, 9); p.s[9] = 0; return; } }
static void emit(float x, float y, int n, uint8_t kind, uint16_t col) {
  for (int i = 0; i < n; i++) for (auto &p : parts) if (p.t <= 0) {
    float a = rnd(0, 628) / 100.f, v = 0.4f + rnd(0, 14) * 0.1f;
    if (kind == 1) p = {x + (int)rnd(0, 8) - 4, y + (int)rnd(0, 6) - 3, (float)((int)rnd(0, 6) - 3) * 0.06f, -(0.5f + rnd(0, 10) * 0.08f), (int)rnd(30, 60), col, 1};
    else p = {x, y, cosf(a) * v, sinf(a) * v - (kind == 0 ? 0.2f : 0.f), (int)rnd(14, 26), col, kind};
    break;
  }
}
static void bubble(float x, float y, int n) { emit(x, y, n, 1, rgb(196, 238, 255)); }

static void reset() {
  fx = 120; fy = 70; fvx = fvy = 0; ps = psT = 8; face = 1; dirP = 1; lives = difi(5, 3, 2); level = 1; invul = 0; endT = 0; spawnT = 20; score = 0;
  mouthT = combo = comboT = shakeT = flashT = 0; graceT = 90;
  for (auto &f : fs) f.on = false;
  for (auto &p : pops) p.t = 0;
  for (auto &p : parts) p.t = 0;
  for (auto &b : bubs) b = {(float)rnd(0, SCR_W), (float)rnd(0, SCR_H), (float)rnd(1, 3), 0.3f + rnd(0, 10) * 0.08f};
  for (auto &b : bg) b = {(float)rnd(0, SCR_W), (float)rnd(TOP + 8, FLOOR - 24), (rnd(0, 1) ? 1 : -1) * (0.15f + rnd(0, 10) * 0.02f), (float)rnd(3, 5)};
}
static void initArt();
void begin() {
  initArt();
  pr.begin(dns("fish"), false); best = pr.getInt("best", 0);
  tilt::load();
  reset(); state = TITLE; last = 0; acc = 0;
}
static void gameOver() {
  state = OVER; endT = 0;
  trophy::record(trophy::T_FISH, score); if (score > best) { best = score; pr.putInt("best", best); }
  sfx(300, 120); sfx(120, 320, false);
}

// --------------------------------------------------------------------------- apparition (jamais injuste)
static int countFish(bool danger) { int n = 0; for (auto &f : fs) if (f.on && ((f.s > ps * 0.98f) == danger)) n++; return n; }
static int freeSlots() { int n = 0; for (auto &f : fs) if (!f.on) n++; return n; }
static void put(float x, float y, float vx, float s, uint8_t kind, float ph, float amp) {
  for (auto &f : fs) if (!f.on) { f = {x, y, vx, s, ph, amp, kind, true}; return; }
}
static void spawn() {
  int edible = countFish(false), danger = countFish(true);
  int maxDanger = 2 + level / 2 + difi(-1, 0, 1); if (maxDanger < 1) maxDanger = 1; if (maxDanger > difi(3, 4, 5)) maxDanger = difi(3, 4, 5);
  int pPred = 26 + level * 3; if (pPred > 44) pPred = 44;
  bool pred = state == PLAY && graceT <= 0 && danger < maxDanger && edible >= 2 && (int)rnd(0, 99) < pPred;
  bool left = rnd(0, 1);
  float lvlK = (1.0f + level * 0.07f) * dif(0.9f, 1.0f, 1.12f);
  if (pred) {
    float s = ps * (1.15f + rnd(0, 70) * 0.01f); if (s > 44) s = 44; if (s < 9) s = 9;
    uint8_t kind = rnd(0, 1) ? 6 : 7;
    float sp = (kind == 6 ? 1.05f : 0.7f) * lvlK * (1.25f - s * 0.012f); if (sp < 0.45f) sp = 0.45f;
    float y = fy;
    for (int tries = 0; tries < 8; tries++) {                                // pas pile dans l'axe du joueur : on a le temps de voir venir
      y = (float)rnd(TOP + (int)(s * 0.6f) + 2, FLOOR - (int)(s * 0.6f) - 2);
      if (fabsf(y - fy) > ps * 0.56f + s * 0.6f + 12) break;
    }
    put(left ? -s * 2 : SCR_W + s * 2, y, left ? sp : -sp, s, kind, rnd(0, 628) / 100.f, kind == 6 ? 1.0f : 2.0f);
    return;
  }
  int n = 1 + (int)rnd(0, 2); if (n > freeSlots()) n = freeSlots();
  uint8_t kind = rnd(0, 5);
  float s0 = ps * (0.34f + rnd(0, 52) * 0.01f); if (s0 < 4) s0 = 4;
  float sp = (0.55f + rnd(0, 9) * 0.1f) * lvlK * (1.4f - s0 * 0.02f); if (sp < 0.4f) sp = 0.4f;
  float y = (float)rnd(TOP + (int)s0 + 2, FLOOR - (int)s0 - 4);
  for (int i = 0; i < n; i++) {                                             // petit banc
    float s = s0 * (0.88f + rnd(0, 24) * 0.01f); if (s < 4) s = 4;
    float ox = i * (s * 2.8f + 4);
    put(left ? -s * 2 - ox : SCR_W + s * 2 + ox, clampf(y + (int)rnd(0, 14) - 7, TOP + s + 2, FLOOR - s - 4), left ? sp : -sp, s, kind, rnd(0, 628) / 100.f, 2.5f + rnd(0, 20) * 0.1f);
  }
}

static void step() {
  animT++;
  for (auto &p : pops) if (p.t > 0) { p.t--; p.y -= 0.5f; }
  for (auto &p : parts) if (p.t > 0) { p.t--; p.x += p.vx; p.y += p.vy; if (p.kind == 1) { p.x += sinf(p.y * 0.2f) * 0.15f; if (p.y < 2) p.t = 0; } else { p.vx *= 0.94f; p.vy *= 0.94f; } }
  for (auto &b : bubs) { b.y -= b.v; b.x += sinf(b.y * 0.1f + b.r) * 0.25f; if (b.y < -4) { b.y = SCR_H + 4; b.x = rnd(0, SCR_W); b.r = (float)rnd(1, 3); b.v = 0.3f + b.r * 0.22f; } }
  for (auto &b : bg) { b.x += b.v; if (b.x < -20) b.x = SCR_W + 20; if (b.x > SCR_W + 20) b.x = -20; }
  if (--ventT <= 0) { emit(206, FLOOR + 3, 1, 1, rgb(196, 238, 255)); ventT = 8 + (int)rnd(0, 10); }
  if (state == PAUSED) return;
  if (state == OVER) endT++;
  if (shakeT > 0) shakeT--;
  if (flashT > 0) flashT--;
  if (mouthT > 0) mouthT--;
  if (comboT > 0 && --comboT == 0) combo = 0;
  // les poissons nagent aussi dans le titre / game over
  for (auto &f : fs) if (f.on) {
    f.x += f.vx; f.ph += 0.07f;
    if (state == PLAY && level >= 2 && f.s > ps * 0.98f && fabsf(f.x - fx) < 90) f.by += clampf(fy - f.by, -0.14f, 0.14f) * 0.6f;       // le predateur te devine un peu
    else if (state == PLAY && f.s <= ps * 0.98f && fabsf(f.x - fx) < 46 && fabsf(f.by - fy) < 30) f.by += (f.by > fy ? 0.22f : -0.22f);  // les proies fuient
    float yy = f.by + sinf(f.ph) * f.amp; float bb = f.s * 0.6f; f.by = clampf(f.by, TOP + bb + f.amp, FLOOR - bb - f.amp - 2); (void)yy;
    if (f.x < -f.s * 4 || f.x > SCR_W + f.s * 4) f.on = false;
  }
  if (graceT > 0) graceT--;
  if (state != PLAY) { if (--spawnT <= 0) { spawn(); spawnT = 40; } return; }
  tilt::update();
  float tx = tilt::x(), ty = -tilt::y();
  if (fabsf(tx) < 0.06f) tx = 0;
  if (fabsf(ty) < 0.06f) ty = 0;
  const float mx = 2.7f;
  fvx += (clampf(tx * mx * 1.15f, -mx, mx) - fvx) * 0.085f; fvy += (clampf(ty * mx * 1.15f, -mx, mx) - fvy) * 0.085f;
  if (tx == 0 && ty == 0) fvy += sinf(animT * 0.08f) * 0.012f;
  fx += fvx; fy += fvy;
  psT = clampf(psT, 6, 40); ps += (psT - ps) * 0.15f;
  float a = ps, b = ps * 0.56f;
  fx = clampf(fx, a, SCR_W - a); fy = clampf(fy, TOP + b, FLOOR - b);
  if (fvx > 0.2f) dirP = 1; else if (fvx < -0.2f) dirP = -1;
  face += (dirP - face) * 0.2f;
  if (invul > 0) invul--;
  if (--spawnT <= 0) { spawn(); int T = 30 - level * 2; spawnT = T < 13 ? 13 : T; }
  if (sqrtf(fvx * fvx + fvy * fvy) > 1.2f && (animT & 7) == 0) bubble(fx - dirP * ps, fy, 1);
  for (auto &f : fs) if (f.on) {
    float fy2 = f.by + sinf(f.ph) * f.amp;
    float fa = f.s, fb = f.s * SP[f.kind].ratio * 0.01f, dx = fabsf(f.x - fx), dy = fabsf(fy2 - fy);
    bool bigger = f.s > ps * 0.98f;
    float k = bigger ? 0.7f : 0.8f;                                                  // un peu indulgent
    if (dx < (a + fa) * k && dy < (b + fb) * (bigger ? 0.78f : 0.9f)) {
      if (!bigger) {                                                                // on le mange
        f.on = false; mouthT = 10;
        combo = comboT > 0 ? combo + 1 : 1; comboT = 70;
        int m = combo > 4 ? 4 : combo; int pts = (int)(f.s * 2) * m; score += pts;
        psT += f.s * 0.085f;
        bubble(f.x, fy2, 3); emit(f.x, fy2, 7, 0, rgb(255, 232, 120));
        sfx(700 + (int)f.s * 10 + combo * 60, 30); sfx(1000 + (int)f.s * 10 + combo * 60, 40, false);
        char t[16]; snprintf(t, sizeof t, "+%d", pts); pop(f.x, fy2 - f.s, t, rgb(255, 235, 120));
        if (combo >= 2) { char c[16]; snprintf(c, sizeof c, "x%d", m); pop(fx, fy - ps - 10, c, rgb(255, 160, 60)); }
        if (psT >= 26) {
          level++; psT = ps = 8; invul = 60; graceT = 70; combo = 0;
          pop(SCR_W / 2.f, 46, L("NEXT LEVEL", "NIVEAU SUIVANT"), rgb(120, 255, 190));
          emit(fx, fy, 16, 0, rgb(255, 240, 150)); bubble(fx, fy, 8);
          sfx(988, 80); sfx(1318, 80, false); sfx(1760, 140, false);
          for (auto &o : fs) if (o.on && o.s > ps) o.on = false;
        }
      } else if (!invul) {                                                          // il nous mange (on perd une vie)
        if (--lives <= 0) { gameOver(); return; }
        invul = 100; psT = psT * 0.85f; if (psT < 6) psT = 6; fvx = -dirP * 2.2f; shakeT = 10; flashT = 12; combo = 0;
        bubble(fx, fy, 6); emit(fx, fy, 8, 2, rgb(230, 70, 50));
        pop(fx, fy - 14, L("OUCH!", "AIE !"), rgb(255, 90, 60)); sfx(180, 100); sfx(100, 160, false);
      }
    }
  }
}

// --------------------------------------------------------------------------- dessin des poissons
// ----------------------------------------------------------------------------- dessin (remaster 16 bits, art : tools/art/fishart.py)
// Eau, recif, sable, decor et bandeau : indices de palette dans idxBuffer(). Poissons dessines colonne par colonne
// (meme silhouette que fish_sprite() de fishart.py : tete ronde, pedoncule, queue, dorsale a rayons, ouie, oeil).
using namespace fsart;
static constexpr uint8_t IG = 0, IF_ = 5, IE = 10, IW = 15, IP = 20, IT = 25, IB = 30, IS = 35, IK = 40;   // uint8_t (pas enum) comme CBK : evite le warning -Wextra "enumerated and non-enumerated type" (issue #30)
static const uint8_t CWH = 45, CBK = 46, CGD = 47;
static uint8_t* fb = nullptr; static bool swap16 = true;
static inline uint16_t sw(uint16_t c) { return swap16 ? (uint16_t)((c >> 8) | (c << 8)) : c; }
static inline uint32_t hsh(int x, int y, int sd) { return (((uint32_t)x * 73856093u) ^ ((uint32_t)y * 19349663u) ^ ((uint32_t)sd * 83492791u)) & 0xffff; }
static inline void pset(int x, int y, uint8_t c) { if ((unsigned)x < 240 && (unsigned)y < 135) fb[y * 240 + x] = c; }
template <typename Fn> static void forPix(uint8_t id, Fn fn) {
  const Spr& s = SPR[id]; const int w = s.w, h = s.h; const uint8_t* d = BLOB + s.off;
  if (s.fmt == 0) {
    const uint8_t* lut = d; const uint8_t* px = d + s.nlut; int n = 0;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++, n++) { uint8_t b = px[n >> 1]; uint8_t v = (n & 1) ? (b & 15) : (b >> 4); if (v) fn(i, j, lut[v - 1]); }
  } else {
    int n = 0, tot = w * h; const uint8_t* p = d;
    while (n < tot) { int run = p[0]; uint8_t c = p[1]; p += 2; if (c != 255) for (int k = 0; k < run; k++) { int m = n + k, j = m / w; fn(m - j * w, j, c); } n += run; }
  }
}
static void blit(uint8_t id, int x, int y) { forPix(id, [&](int i, int j, uint8_t c) { pset(x + i, y + j, c); }); }
static void convert() {
  uint16_t* out = (uint16_t*)canvas.getBuffer(); uint16_t lut[48];
  for (int i = 0; i < 48; i++) lut[i] = sw(PAL[i]);
  for (int i = 0; i < 240 * 135; i++) out[i] = lut[fb[i]];
}
static inline uint8_t darker(uint8_t c) { if (c == CWH) return IS + 4; if (c == CGD) return IW + 2; if (c >= 45) return c; return (c / 5) * 5 + (c % 5 ? c % 5 - 1 : 0); }
static inline uint8_t rampO(uint8_t c) { if (c == CGD) return IW; if (c >= 45) return IS + 1; return (c / 5) * 5; }

// ---- especes (ordre de SP[]) : profondeur = SP.ratio / 125 (collisions inchangees)
struct FK { uint8_t tail; float d0, d1, dh; uint8_t back, side, belly, fin, pat; };
enum { T_FORK, T_ROUND, T_TRUNC };
enum { P_NONE, P_CLOWN, P_TANG, P_BUTTER, P_ANGEL, P_DOTS, P_BARRA, P_LINE };
static const FK FKS[9] = {
  {T_FORK,  0.40f, 0.62f, 0.25f, IG + 1, IG + 3, IP + 4, IG + 2, P_LINE},     // vairon
  {T_FORK,  0.30f, 0.82f, 0.22f, IB + 1, IB + 2, IB + 3, CGD,    P_TANG},     // chirurgien
  {T_TRUNC, 0.20f, 0.80f, 0.30f, CGD,    IP + 4, CWH,    CGD,    P_BUTTER},   // papillon
  {T_TRUNC, 0.18f, 0.85f, 0.55f, IB + 1, IW + 4, IP + 4, IB + 2, P_ANGEL},    // ange
  {T_FORK,  0.35f, 0.70f, 0.25f, IB + 1, IB + 3, CWH,    IB + 2, P_LINE},     // turquoise
  {T_ROUND, 0.30f, 0.80f, 0.25f, IT + 1, IK + 3, IK + 4, IT + 2, P_DOTS},     // rose
  {T_FORK,  0.30f, 0.48f, 0.30f, IS + 1, IS + 3, CWH,    IS + 2, P_BARRA},    // barracuda
  {T_ROUND, 0.25f, 0.80f, 0.22f, IT + 1, IT + 2, IK + 3, IT + 1, P_DOTS},     // merou
  {T_ROUND, 0.35f, 0.80f, 0.30f, IT + 2, IT + 4, IP + 4, IT + 3, P_CLOWN},    // clown (joueur)
};

// plot : fb (indices) ou canvas (apparence du joueur)
struct Plot { bool rgb; const uint16_t* remap; inline void operator()(int x, int y, uint8_t c) const {
  if (!rgb) { pset(x, y, c); return; }
  uint16_t col = PAL[c];
  if (remap && c >= IT && c < IT + 5) col = remap[c - IT];
  canvas.drawPixel(x, y, col); } };

static void drawFishP(float fxw, float fyw, float s, float faceV, uint8_t kind, bool danger, float ph, int mouth, const Plot& P) {
  const FK& k = FKS[kind];
  int dir = faceV >= 0 ? 1 : -1; float sq = fabsf(faceV); if (sq < 0.3f) sq = 0.3f;
  int Lf = (int)(s * 2.5f + 0.5f); if (Lf < 9) Lf = 9;
  int L = (int)(Lf * sq + 0.5f); if (L < 6) L = 6;
  int tailL = (int)(L * (k.tail == T_FORK ? 0.24f : 0.20f)); if (tailL < 3) tailL = 3;
  int bodyL = L - tailL;
  float half = s * SP[kind].ratio * 0.01f; if (half < 2.5f) half = 2.5f;
  int cy = (int)lroundf(fyw);
  int X0 = (int)lroundf(fxw - dir * (tailL + bodyL * 0.5f));             // x local 0 = bout de la queue
  auto SX = [&](int lx) { return X0 + dir * lx; };
  int finUp = (int)(half * 2 * k.dh) + 1;
  static int8_t bt[130], bb[130];                                          // haut / bas du corps par colonne (relatif a cy)
  for (int x = 0; x <= bodyL && x < 128; x++) {
    float u = (float)x / bodyL, p;
    if (u < 0.72f) p = 0.26f + 0.74f * powf(sinf(1.5708f * u / 0.72f), 0.75f);
    else { float q = (u - 0.72f) / 0.28f; p = sqrtf(fmaxf(0.f, 1 - powf(q, 2.2f))); }
    float top = -p * half - (u > 0.5f ? 0.06f * half : 0), bot = p * half * 1.05f;
    bt[x] = (int8_t)floorf(top + 0.5f); bb[x] = (int8_t)floorf(bot + 0.5f);
  }
  float ped = 0.26f * half, TH = half * (k.tail == T_FORK ? 0.95f : 0.8f), wag = sinf(ph * 2.2f) * fmaxf(1.f, half * 0.25f);
  uint8_t OUT = danger ? (uint8_t)(IT + 1) : rampO(k.back);
  uint8_t fin = k.fin, finD = darker(k.fin);
  // ---- 1. contour (spans elargis d'1 px)
  auto outlineSpan = [&](int lx, int a, int b) { for (int d = -1; d <= 1; d++) { int X = SX(lx + d); for (int y = a - 1; y <= b + 1; y++) P(X, cy + y, OUT); } };
  for (int dx = 1; dx <= tailL; dx++) {
    float q = (float)dx / tailL; int lx = tailL - dx;
    float outer = ped + (TH - ped) * fminf(1.f, q * 1.15f);
    if (k.tail == T_ROUND && q > 0.75f) outer *= sqrtf(fmaxf(0.f, 1 - powf((q - 0.75f) / 0.3f, 2))) * 0.5f + 0.5f;
    int off = (int)lroundf(wag * q);
    outlineSpan(lx, (int)floorf(-outer + off + 0.5f), (int)floorf(outer + off + 0.5f));
  }
  int xs0 = (int)(bodyL * k.d0), xs1 = (int)(bodyL * k.d1);
  for (int x = 0; x <= bodyL; x++) {
    int a = bt[x], b = bb[x];
    if (x >= xs0 && x <= xs1) { float v = (float)(x - xs0) / fmaxf(1, xs1 - xs0); float h = finUp * powf(sinf(3.14159f * fminf(1.f, v * 1.25f)), 0.7f) * (1.15f - 0.35f * v); a -= (int)h; }
    int a0 = (int)(bodyL * 0.18f), a1 = (int)(bodyL * 0.42f);
    if (x >= a0 && x <= a1) { float v = (float)(x - a0) / fmaxf(1, a1 - a0); b += (int)fmaxf(1.f, finUp * 0.55f * sinf(3.14159f * v)); }
    outlineSpan(tailL + x, a, b);
  }
  // ---- 2. queue (rayons)
  for (int dx = 1; dx <= tailL; dx++) {
    float q = (float)dx / tailL; int lx = tailL - dx;
    float outer = ped + (TH - ped) * fminf(1.f, q * 1.15f);
    if (k.tail == T_ROUND && q > 0.75f) outer *= sqrtf(fmaxf(0.f, 1 - powf((q - 0.75f) / 0.3f, 2))) * 0.5f + 0.5f;
    float inner = k.tail == T_FORK ? outer * powf(q, 1.4f) * 0.8f : -1;
    int off = (int)lroundf(wag * q);
    for (int y = (int)floorf(-outer + off + 0.5f); y <= (int)floorf(outer + off + 0.5f); y++) {
      if (fabsf((float)(y - off)) < inner) continue;
      uint8_t c = (lx + y) & 1 ? fin : finD;
      if (kind == 1) c = (lx & 1) ? CGD : IW + 4;
      if (kind == 8) c = abs(y - off) < half * 0.5f ? IT + 3 : IT + 2;
      if (danger && fabsf((float)(y - off)) >= outer - 0.5f) c = IT + 1;
      P(SX(lx), cy + y, c);
    }
  }
  // ---- 3. nageoires dorsale + anale
  for (int x = xs0; x <= xs1; x++) {
    float v = (float)(x - xs0) / fmaxf(1, xs1 - xs0); int h = (int)(finUp * powf(sinf(3.14159f * fminf(1.f, v * 1.25f)), 0.7f) * (1.15f - 0.35f * v));
    for (int y = bt[x] - h; y < bt[x]; y++) { uint8_t c = (x & 1) ? fin : finD; if (kind == 1) c = (x + y) & 1 ? IB + 2 : CBK; if (kind == 8) c = y % 3 ? IT + 3 : IT + 2; P(SX(tailL + x), cy + y, c); }
  }
  { int a0 = (int)(bodyL * 0.18f), a1 = (int)(bodyL * 0.42f);
    for (int x = a0; x <= a1; x++) { float v = (float)(x - a0) / fmaxf(1, a1 - a0); int h = (int)fmaxf(1.f, finUp * 0.55f * sinf(3.14159f * v));
      for (int y = bb[x] + 1; y <= bb[x] + h; y++) P(SX(tailL + x), cy + y, (x & 1) ? fin : finD); } }
  // ---- 4. corps : dos sombre, flanc, ventre clair (transitions tramees), ecailles
  for (int x = 0; x <= bodyL; x++) {
    int a = bt[x], b = bb[x]; float u = (float)x / bodyL; int X = SX(tailL + x);
    for (int y = a; y <= b; y++) {
      float v = (float)(y - a) / fmaxf(1, b - a);
      uint8_t c = v < 0.28f ? k.back : (v < 0.7f ? k.side : k.belly);
      if (v >= 0.24f && v < 0.32f && ((x + y) & 1)) c = k.side;
      if (v >= 0.66f && v < 0.74f && ((x + y) & 1)) c = k.belly;
      if (L >= 18 && kind != 8 && v > 0.3f && v < 0.7f && u > 0.2f && u < 0.7f && ((x + 2 * ((y >> 1) & 1)) & 3) == 0 && !(y & 1)) c = darker(k.side);
      switch (k.pat) {
        case P_TANG: if (v > 0.25f && v < 0.55f && u > 0.25f && u < 0.75f && fabsf((u - 0.5f) * 3 - (v - 0.4f) * 2) < 0.35f) c = CBK; break;
        case P_ANGEL: if ((x - (int)(v * 4)) % (L / 5 > 4 ? L / 5 : 4) < 2 && u < 0.85f) c = ((x + y) % 3) ? IB + 1 : IB + 2; break;
        case P_DOTS: if (hsh(x, y, 3 + kind) % 6 == 0 && v > 0.15f && v < 0.8f) c = IK + 4; break;
        case P_BARRA: if (v < 0.45f && (x / 3) % 3 == 0 && u > 0.15f && u < 0.8f) c = IS + 1; break;
        default: break;
      }
      P(X, cy + y, c);
    }
  }
  auto bx = [&](float u) { return (int)(bodyL * u); };
  auto band = [&](float u, int w, uint8_t col, int edge) {
    int c0 = bx(u);
    for (int x = c0 - w; x <= c0 + w; x++) { if (x < 0 || x > bodyL) continue; bool e = abs(x - c0) == w; if (e && edge < 0) continue;
      for (int y = bt[x]; y <= bb[x]; y++) P(SX(tailL + x), cy + y, e ? (uint8_t)edge : col); }
  };
  if (k.pat == P_CLOWN) { int w = L < 24 ? 1 : 2; band(0.74f, w, CWH, IT); band(0.45f, w, CWH, IT); if (L >= 16) band(0.14f, 1, CWH, IT); }
  if (k.pat == P_BUTTER) { band(0.86f, L / 14 > 1 ? L / 14 : 1, CBK, -1); int ex_ = bx(0.25f), ey_ = -(int)(half * 0.15f);
    for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) P(SX(tailL + ex_ + dx), cy + ey_ + dy, abs(dx) + abs(dy) < 2 ? CBK : IW + 2); P(SX(tailL + ex_), cy + ey_, CWH); }
  if (k.pat == P_LINE) for (int x = bx(0.1f); x < bx(0.85f); x++) P(SX(tailL + x), cy, (x & 1) ? (kind == 0 ? IG + 4 : IB + 4) : CWH);
  if (k.pat == P_BARRA) for (int x = bx(0.9f); x <= bodyL + 1; x++) P(SX(tailL + x), cy + 1, IS);
  if (L >= 14) {                                                           // pectorale
    int px0 = bx(0.60f), py0 = (int)(half * 0.25f), n = L / 8 > 2 ? L / 8 : 2;
    for (int i = 0; i < n; i++) { P(SX(tailL + px0 - i), cy + py0 + i / 2, i & 1 ? finD : fin); P(SX(tailL + px0 - i), cy + py0 + i / 2 + 1, finD); }
  }
  if (L >= 12 && kind != 8) {                                              // ouie
    int gx = bx(0.72f), hh = (int)(half * 0.6f);
    for (int dy = -hh; dy <= hh; dy++) { int x = gx - (int)(2 * (dy / half) * (dy / half)); if (x >= 0 && dy >= bt[x] && dy <= bb[x]) P(SX(tailL + x), cy + dy, darker(k.side)); }
  }
  // ---- 5. bouche (ouverte quand il mange ; dents pour les predateurs) + oeil
  int mx = bodyL, my = (int)(half * 0.18f) > 1 ? (int)(half * 0.18f) : 1;
  if (mouth > 0 || danger) {
    int mo = mouth > 0 ? (mouth > 5 ? 10 - mouth : mouth) : 2, op = (int)(half * (2 + mo) / 10) + 1;
    for (int i = 0; i <= op + 1; i++) for (int y = my - (op - i / 2) / 2; y <= my + (op - i / 2) / 2; y++) P(SX(tailL + mx - i), cy + y, IT);
    if (danger && L >= 16) for (int t2 = 0; t2 < 3; t2++) P(SX(tailL + mx - 1 - t2 * 2), cy + my - op / 2, CWH);
  } else { P(SX(tailL + mx), cy + my, darker(darker(k.back))); P(SX(tailL + mx - 1), cy + my, darker(k.side)); }
  int ex = bx(0.86f), ey = -(int)(half * 0.28f); if (ey > -1) ey = -1;
  auto E = [&](int dx, int dy, uint8_t c) { P(SX(tailL + ex + dx), cy + ey + dy, c); };
  if (L >= 22) { for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) E(dx, dy, CWH); E(1, 0, CBK); E(0, 1, CBK); E(1, 1, CBK); E(0, 0, danger ? IT + 3 : CWH); E(-1, -1, IS + 4); }
  else if (L >= 14) { E(-1, 0, CWH); E(0, 0, CBK); E(0, 1, CBK); E(-1, 1, CWH); E(0, -1, CWH); }
  else { E(0, 0, CBK); E(-1, 0, CWH); }
  if (danger && L >= 14) for (int i = -2; i <= 1; i++) E(i, -2 - (i < 0 ? 0 : 1) + (i == 1 ? 0 : 0), CBK);   // sourcil mechant
}
static void drawFish(float x, float y, float s, float faceV, uint8_t kind, bool danger, float ph, int mouth) {
  if (kind == 8 && skin::c(0, 1) != 1) {                                   // joueur avec apparence : couleurs du skin (canvas)
    static uint16_t R[5]; uint16_t a = skin::c(0, 0), sh = skin::c(1, 0), h = skin::c(2, 0);
    R[0] = mixc(sh, 0, 150); R[1] = sh; R[2] = a; R[3] = mixc(a, h, 128); R[4] = h;
    Plot P{true, R}; drawFishP(x, y, s, faceV, kind, danger, ph, mouth, P); return;
  }
  if (!fb) { Plot P{true, nullptr}; drawFishP(x, y, s, faceV, kind, danger, ph, mouth, P); return; }
  Plot P{false, nullptr}; drawFishP(x, y, s, faceV, kind, danger, ph, mouth, P);
}

// --------------------------------------------------------------------------- decor
static float SINL[256];
static inline float fsin(float a) { return SINL[(int)(a * 40.743665f) & 255]; }
static void seaweed(int bx, int h, float ph, uint8_t r) {                  // algue qui ondule (2 px + feuilles)
  for (int y = 0; y < h; y++) {
    float q = 1 - (float)y / h; int x = bx + 4 + (int)(fsin(y * 0.25f + animT * 0.06f + ph) * 2.5f * q), Y = FLOOR + 2 - y;
    pset(x - 1, Y, r); pset(x, Y, r + 2); pset(x + 1, Y, (y & 3) ? r + 3 : r + 4); pset(x + 2, Y, r);
    if (y % 7 == 3) { pset(x + 2, Y, r + 2); pset(x + 3, Y - 1, r + 3); pset(x + 4, Y - 1, r); }
    if (y % 7 == 0) { pset(x - 1, Y, r + 1); pset(x - 2, Y - 1, r + 2); pset(x - 3, Y - 1, r); }
  }
}
static void renderScene(float camX) {
  for (int y = TOP; y < 135; y++) {                                        // eau : degrade trame
    float q = (float)(y - TOP) / (FLOOR - TOP); uint8_t* row = fb + y * 240;
    for (int x = 0; x < 240; x++) {
      bool d = (x + y) & 1; uint8_t v;
      if (q < 0.18f) v = (d || q < 0.08f) ? IB + 3 : IB + 2;
      else if (q < 0.40f) v = (d || q < 0.3f) ? IB + 2 : IB + 1;
      else if (q < 0.75f) v = (d || q < 0.62f) ? IB + 1 : IB;
      else v = (d || q > 0.88f) ? IB : IB + 1;
      row[x] = v;
    }
  }
  for (int r = 0; r < 4; r++) {                                            // rayons de lumiere obliques
    int x0 = ((30 + r * 62 + (int)(fsin(animT * 0.04f + r) * 6) - (int)(camX * 0.1f)) % 300 + 300) % 300 - 30, w = 7 + (r & 1) * 4;
    for (int y = TOP; y < 100; y++) { float fade = (y - TOP) / 84.f; int xs = x0 + (y - TOP) / 2, m = fade < 0.45f ? 2 : 4;
      for (int x = xs; x < xs + w; x++) if ((unsigned)x < 240 && (x + y) % m == 0) { uint8_t& v = fb[y * 240 + x]; if (v >= IB && v < IB + 4) v++; } }
  }
  for (int x = 0; x < 240; x++) {                                          // recif lointain (parallaxe)
    float wx = x + camX * 0.3f;
    int h = 92 - (int)(10 * fmaxf(0, fsin(wx * 0.05f)) + 6 * fmaxf(0, fsin(wx * 0.13f + 1.0f)) + 4 * fabsf(fsin(wx * 0.31f)));
    for (int y = h; y < FLOOR; y++) fb[y * 240 + x] = (y - h) < 1 ? IB + 1 : ((x + y) % 3 ? IB : IB + 1);
  }
  for (auto &b : bg) { int xi = (int)b.x, yi = (int)b.y, d = b.v > 0 ? 1 : -1, rx = (int)b.s, ry = (int)(b.s * 0.45f) + 1;   // silhouettes au loin
    for (int y = -ry; y <= ry; y++) for (int x = -rx; x <= rx; x++) if (x * x * ry * ry + y * y * rx * rx <= rx * rx * ry * ry) pset(xi + x, yi + y, IB);
    for (int t = 0; t < rx; t++) for (int y = -t / 2; y <= t / 2; y++) pset(xi - d * (rx + t * 2 / 3), yi + y, IB); }
  for (int x = 0; x < 240; x++) { pset(x, TOP, IB + 4); if (fsin(x * 0.2f + animT * 0.15f) > 0.3f) pset(x, TOP + 1, (x + animT / 3) % 5 == 0 ? IB + 4 : IB + 3); }
  for (int y = FLOOR; y < 135; y++) for (int x = 0; x < 240; x++) {       // sable a rides
    uint32_t h = hsh(x, y, 21); uint8_t v = y == FLOOR ? IE + 4 : IE + 3;
    if (y > FLOOR + 1) v = h % 5 ? IE + 3 : IE + 2;
    if (y > FLOOR + 2 && (x + (y - FLOOR) * 3 + (int)(fsin(x * 0.15f) * 3)) % 14 == 0) v = IE + 2;
    if (y > FLOOR + 10) v = h % 3 ? IE + 2 : IE + 1;
    fb[y * 240 + x] = v;
  }
  for (int x = 0; x < 240; x++) if ((x + animT / 4) % 3 && ((x / 2) & 1)) pset(x, FLOOR - 1, IE + 2);
  blit(S_ROCK1, 8, FLOOR - 9); blit(S_BRAIN, 40, FLOOR - SPR[S_BRAIN].h + 2); blit(S_BRANCH, 92, FLOOR - SPR[S_BRANCH].h + 2);
  blit(S_FAN, 128, FLOOR - SPR[S_FAN].h + 2); blit(S_ROCK2, 170, FLOOR - 7); blit(S_BRANCH2, 200, FLOOR - SPR[S_BRANCH2].h + 2);
  seaweed(66, 34, 0.0f, IG); seaweed(154, 34, 1.7f, IF_); seaweed(218, 26, 3.1f, IF_); seaweed(20, 22, 4.4f, IG);
  blit(S_SHELL, 58, 122); blit(S_SHELL, 184, 126); blit(S_STAR, 112, 124); blit(S_STAR, 226, 119);
}

static void initArt() {
  fb = idxBuffer();
  canvas.drawPixel(0, 0, 0x1234); swap16 = ((uint16_t*)canvas.getBuffer())[0] != 0x1234;
  for (int i = 0; i < 256; i++) SINL[i] = sinf(i * 6.2831853f / 256);
}

static void renderFront() {
  for (auto &b : bubs) { int r = (int)b.r; canvas.drawCircle((int)b.x, (int)b.y, r, PAL[IB + 4]); if (r >= 2) canvas.drawPixel((int)b.x - 1, (int)b.y - 1, TFT_WHITE); }
  for (auto &p : parts) if (p.t > 0) {
    if (p.kind == 1) { canvas.drawCircle((int)p.x, (int)p.y, 1 + (p.t > 40), p.col); }
    else if (p.kind == 0) { uint16_t c = (p.t & 2) ? p.col : TFT_WHITE; canvas.fillRect((int)p.x, (int)p.y, 2, 2, c); if (p.t > 10) { canvas.drawPixel((int)p.x - 1, (int)p.y, c); canvas.drawPixel((int)p.x + 2, (int)p.y, c); } }
    else canvas.fillCircle((int)p.x, (int)p.y, p.t > 12 ? 2 : 1, p.col);
  }
}

// bandeau : score en gros chiffres pixel, jauge de croissance en bulles, vies = petits poissons-clowns
static const uint16_t DIG[10] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7292, 0x7BEF, 0x7BCF};
static void digits(const char* s, int x, int y, uint8_t col) {
  for (; *s; s++, x += 8) { if (*s < '0' || *s > '9') continue; uint16_t g = DIG[*s - '0'];
    for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g & (1 << (14 - (j * 3 + i))))
      for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) pset(x + i * 2 + a + (pass ? 0 : 1), y + j * 2 + b + (pass ? 0 : 1), pass ? col : CBK); }
}
static void drawHud() {
  for (int y = 0; y < TOP; y++) for (int x = 0; x < 240; x++) fb[y * 240 + x] = (x + y) % 3 ? IB : CBK;
  for (int x = 0; x < 240; x++) { fb[x] = IB + 1; fb[(TOP - 1) * 240 + x] = CBK; }
  char b[16]; snprintf(b, sizeof b, "%lu", (unsigned long)score); digits(b, 4, 3, CWH);
  int lvl = (int)(6 * clampf((psT - 8) / 18.f, 0, 1) + 0.01f);
  for (int i = 0; i < 6; i++) { int cx = 92 + i * 9; bool on = i < lvl;
    for (int dy = -3; dy <= 3; dy++) for (int dx = -3; dx <= 3; dx++) { int d = dx * dx + dy * dy; if (d > 9) continue;
      uint8_t v = on ? (dx + dy < -1 ? IB + 4 : IB + 3) : IB + 1; if (d > 5) v = on ? IB + 4 : IB + 2; pset(cx + dx, 7 + dy, v); }
    if (on) pset(cx - 1, 6, CWH); }
  for (int i = 0; i < lives && i < 5; i++) { Plot P{false, nullptr}; drawFishP(228 - i * 15, 7, 4.2f, 1, 8, false, 0, 0, P); }
}

static void panel(int x, int y, int w, int h, uint16_t border) {
  canvas.fillRoundRect(x + 2, y + 3, w, h, 6, PAL[CBK]);
  canvas.fillRoundRect(x, y, w, h, 6, PAL[IB]); canvas.fillRoundRect(x + 2, y + 2, w - 4, h / 2 - 2, 5, PAL[IB + 1]);
  canvas.drawRoundRect(x, y, w, h, 6, border);
}

static void render() {
  if (fb) {
    renderScene(state == TITLE ? 0 : fx - 120);
    for (auto &f : fs) if (f.on) drawFish(f.x, f.by + sinf(f.ph) * f.amp, f.s, f.vx > 0 ? 1.f : -1.f, f.kind, state != TITLE && f.s > ps * 0.98f, f.ph, 0);
    bool showP = state != TITLE && (state != OVER || (animT & 8)) && (invul == 0 || (animT & 4));
    bool skinned = skin::c(0, 1) != 1;
    if (showP && !skinned) drawFish(fx, fy, ps * (1.0f + (mouthT > 0 ? 0.08f : 0.f)), face, 8, false, animT * 0.18f + fvx, mouthT);
    if (state != TITLE) drawHud();
    convert();
    if (showP && skinned) drawFish(fx, fy, ps * (1.0f + (mouthT > 0 ? 0.08f : 0.f)), face, 8, false, animT * 0.18f + fvx, mouthT);
  } else canvas.fillScreen(PAL[IB + 1]);
  renderFront();
  if (flashT > 0) { for (int i = 0; i < 3; i++) { uint16_t c = mixc(PAL[IT + 3], 0, 40 + i * 70 + (12 - flashT) * 6); canvas.drawRect(i, i, SCR_W - 2 * i, SCR_H - 2 * i, c); } }
  for (auto &p : pops) if (p.t > 0) ui::popText((int)p.x, (int)p.y, p.s, p.col);
  char b[24];
  if (state != TITLE) {
    if (combo >= 2) { snprintf(b, sizeof b, "x%d", combo > 4 ? 4 : combo); txtO(b, 5, 18, &fonts::Font2, PAL[CGD], PAL[CBK]); }
    snprintf(b, sizeof b, "LV %d", level); txt(b, 152, 4, &fonts::Font0, PAL[IB + 4]);
  }
  if (state == TITLE) {
    panel(40, 26, 160, 56, PAL[IB + 4]);
    txt(L("FISH", "POISSON"), SCR_W / 2 + 1, 33, &fonts::Font4, PAL[IT], textdatum_t::top_center, 1.2f);
    txt(L("FISH", "POISSON"), SCR_W / 2, 31, &fonts::Font4, PAL[IT + 4], textdatum_t::top_center, 1.2f);
    if (best > 0) { snprintf(b, sizeof b, L("best %lu", "record %lu"), (unsigned long)best); txt(b, SCR_W / 2, 62, &fonts::Font2, PAL[IB + 4], textdatum_t::top_center); }
    else if ((millis() / 500) & 1) txt(L("PRESS A", "APPUIE SUR A"), SCR_W / 2, 65, &fonts::Font0, PAL[CWH], textdatum_t::top_center);
  }
  if (state == PAUSED) ui::pause();
  if (state == OVER) ui::gameOver(L("EATEN!", "MANGE !"), score, best, (score) > 0 && (uint32_t)(score) >= (uint32_t)(best));
}

void loop() {
  uint32_t now = micros();
  if (last == 0) last = now;
  acc += now - last; last = now; if (acc > 100000) acc = 100000;
  bool a = M5.BtnA.wasPressed(), p = BTN_PWR.wasPressed();
  switch (state) {
    case TITLE: if (a) { reset(); state = PLAY; sfx(660, 40); } break;
    case PLAY: if (p) { state = PAUSED; sfx(440, 50); } break;
    case PAUSED: if (p || a) { state = PLAY; sfx(660, 50); } break;
    case OVER: if (a && endT > 40) { reset(); state = PLAY; sfx(660, 40); } break;
  }
  while (acc >= STEP_US) { step(); acc -= STEP_US; }
  render();
  bgm::run(4, state == PLAY);
  present(shakeT > 0 ? (int)rnd(0, 4) - 2 : 0, shakeT > 0 ? (int)rnd(0, 4) - 2 : 0);
}

void icon(int x, int y) {
  uint8_t* keep = fb; fb = nullptr;                              // icone du menu : poissons dessines directement sur le canvas
  canvas.setClipRect(x, y, 64, 64);
  for (int j = 0; j < 64; j += 2) canvas.fillRect(x, y + j, 64, 2, mixc(rgb(80, 196, 232), rgb(8, 36, 90), j * 4));
  canvas.fillTriangle(x + 8, y, x + 20, y, x + 40, y + 58, mixc(rgb(110, 210, 240), rgb(190, 240, 255), 60));
  canvas.fillTriangle(x + 34, y, x + 42, y, x + 62, y + 50, mixc(rgb(90, 200, 236), rgb(190, 240, 255), 50));
  canvas.fillRect(x, y + 55, 64, 9, rgb(226, 202, 140)); canvas.fillEllipse(x + 40, y + 56, 16, 3, rgb(238, 214, 154));
  for (int k = 0; k < 3; k++) { int bx = x + 6 + k * 5; canvas.drawLine(bx, y + 58, bx + (k - 1) * 2, y + 44 - k * 2, rgb(30, 140 + k * 20, 70)); canvas.drawLine(bx + 1, y + 58, bx + 1 + (k - 1) * 2, y + 44 - k * 2, rgb(30, 140 + k * 20, 70)); }
  canvas.fillEllipse(x + 54, y + 57, 7, 4, rgb(112, 118, 140)); canvas.fillEllipse(x + 52, y + 55, 3, 2, rgb(150, 156, 176));
  drawFish(x + 50, y + 15, 5, -1, 1, false, 1.0f, 0);
  drawFish(x + 20, y + 40, 11, 1, 8, false, 0.5f, 0);
  drawFish(x + 40, y + 28, 15, -1, 6, true, 2.0f, 0);
  canvas.drawCircle(x + 9, y + 18, 3, rgb(190, 235, 255)); canvas.drawCircle(x + 15, y + 9, 2, rgb(190, 235, 255)); canvas.drawCircle(x + 13, y + 26, 1, rgb(190, 235, 255));
  canvas.clearClipRect();
  fb = keep;
}

}  // namespace fish
