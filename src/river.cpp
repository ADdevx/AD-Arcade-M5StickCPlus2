// ============================================================================
//  RIVER - descends la riviere en kayak : penche le M5 pour pagayer a droite / a gauche.
//  Evite les rochers et les troncs, ramasse les pieces. HAUT = pause.
//  Les obstacles sont poses AUTOUR d'un "couloir" libre qui suit la riviere : on peut toujours passer.
// ============================================================================
#include "common.h"
#include "river_art.h"

namespace river {

static const uint32_t STEP_US = 20000;
static const int SEGH = 3, PRE = 8, NSEG = 48 + PRE + 2, BY = 100;   // PRE = segments caches au-dessus de l'ecran (la ou naissent les obstacles)
static const float HW = 17.0f;          // demi-largeur LIBRE du couloir (centre du kayak) : kayak ~12 px => couloir ~2,8x sa largeur
static const float SPAWN_Y = -22.0f;
enum State { TITLE, PLAY, PAUSED, OVER };
static State state = TITLE;
static Preferences pr;
static uint32_t last = 0, acc = 0;

struct Seg { float cx, w; uint8_t dl, dr, ol, orr; };         // decor gauche / droite : type + decalage
static Seg seg[NSEG];
static float curDir = 0, curW = 104, tgtW = 104;
struct Obj { float x, y, a, b; uint8_t type; bool on; };       // 0 rocher (a = rayon), 1 tronc (a = demi-longueur, b = angle), 2 piece
static Obj objs[16];
struct Row { float y, cx; };                                    // rangees d'obstacles : position + centre du couloir libre
static Row rows[6]; static int nRows = 0;
struct Pop { float x, y; int t; char s[10]; uint16_t col; }; static Pop pops[3];
struct Part { float x, y, vx, vy; int t; }; static Part parts[48];

static float bx = 120, bv = 0, tf = 0, spd = 1.8f, dist = 0, off = 0, spawnAcc = 0;
static float corrPrev = -1000;
static int lives = 3, invul = 0, endT = 0, animT = 0, steps = 0, shake = 0, rowN = 0, coins = 0;
static uint32_t score = 0, best = 0, bonus = 0;

static void pop(float x, float y, const char* s, uint16_t col) { for (auto &p : pops) if (p.t <= 0) { p.x = x; p.y = y; p.t = 36; p.col = col; strncpy(p.s, s, 9); p.s[9] = 0; return; } }
static void splash(float x, float y, int n = 6) {
  for (auto &p : parts) { if (n <= 0) break; if (p.t > 0) continue; p = {x + ((int)rnd(0, 6) - 3), y, ((int)rnd(0, 20) - 10) * 0.1f, -0.8f - (int)rnd(0, 14) * 0.1f, 14 + (int)rnd(0, 8)}; n--; }
}

static float cxPrev = 120;
static void makeSeg(Seg &s) {
  curDir += ((int)rnd(0, 100) - 50) * 0.0035f - (cxPrev - 120) * 0.0012f;
  curDir = clampf(curDir, -0.9f, 0.9f);
  cxPrev += curDir * 1.6f;
  float lim = curW / 2 + 22;
  cxPrev = clampf(cxPrev, lim, SCR_W - lim);
  curW += (tgtW - curW) * 0.02f;
  s.cx = cxPrev; s.w = curW;
  s.dl = rnd(0, 100) < 14 ? (uint8_t)rnd(1, 4) : 0; s.dr = rnd(0, 100) < 14 ? (uint8_t)rnd(1, 4) : 0;
  s.ol = rnd(6, 26); s.orr = rnd(6, 26);
}
static void reset() {
  bx = 120; bv = 0; tf = 0; spd = 1.8f * dif(0.9f, 1.0f, 1.1f); dist = 0; off = 0; spawnAcc = 30; lives = difi(5, 3, 2); invul = 0; endT = 0; steps = 0; score = 0; bonus = 0; shake = 0; rowN = 0; coins = 0; nRows = 0; corrPrev = -1000;
  curDir = 0; curW = tgtW = 104; cxPrev = 120;
  for (int i = NSEG - 1; i >= 0; i--) makeSeg(seg[i]);         // du bas vers le haut : les segments suivants (crees en haut) continuent la riviere sans decrochage
  for (auto &o : objs) o.on = false;
  for (auto &p : pops) p.t = 0;
  for (auto &p : parts) p.t = 0;
}
static void initArt();
void begin() {
  initArt();
  pr.begin(dns("river"), false); best = pr.getInt("best", 0);
  tilt::load();
  reset(); state = TITLE; last = 0; acc = 0;
}
static void gameOver() {
  state = OVER; endT = 0;
  trophy::record(trophy::T_RIVER, score); if (score > best) { best = score; pr.putInt("best", best); }
  sfx(260, 120); sfx(110, 320, false);
}

// bords de la riviere a la hauteur y (ecran)
static void edges(float y, float &l, float &r, float &c) {
  float f = (y + SEGH * (PRE + 1) - off) / SEGH; int i = (int)f; if (i < 0) i = 0; if (i > NSEG - 2) i = NSEG - 2; float t = f - i; if (t < 0) t = 0; if (t > 1) t = 1;
  c = seg[i].cx + (seg[i + 1].cx - seg[i].cx) * t; float w = seg[i].w + (seg[i + 1].w - seg[i].w) * t;
  l = c - w / 2; r = c + w / 2;
}

// ----------------------------------------------------------------------------- generation des obstacles
static void put(float x, float y, float a, float b, uint8_t type) { for (auto &o : objs) if (!o.on) { o = {x, y, a, b, type, true}; return; } }

static bool placeRock(int sgn, float cx, float l, float r) {
  float rad = (float)rnd(6, 10);
  float minX = cx + sgn * (HW + 3.5f + rad + 1.0f);                       // le bord du rocher touche presque le couloir
  float room = sgn > 0 ? (r - rad * 0.6f) - minX : minX - (l + rad * 0.6f);
  if (room < 0) return false;
  float ex = (float)rnd(0, 100) / 100.f * (room < 14 ? room : 14);
  put(minX + sgn * ex, SPAWN_Y, rad, 0, 0);
  return true;
}
static bool placeLog(int sgn, float cx, float l, float r) {
  float a = (float)rnd(13, 18), ang = ((int)rnd(0, 100) - 50) * 0.0105f;
  float x = cx + sgn * (HW + 7.5f + 2.0f + a * fabsf(cosf(ang)));       // l'extremite la plus proche reste hors du couloir
  if (x < l + 8 || x > r - 8) return false;
  put(x, SPAWN_Y, a, ang, 1);
  return true;
}
static void spawnRow() {
  float l, r, c; edges(SPAWN_Y, l, r, c);
  float lo = l + 8 + HW, hi = r - 8 - HW; if (hi < lo) lo = hi = (l + r) * 0.5f;
  // couloir libre : suit la riviere + decalage lent (slalom). Deplacement limite d'une rangee a l'autre : les couloirs successifs se recouvrent toujours.
  float want = c + sinf(rowN * 0.85f + 1.3f) * (hi - lo) * 0.45f + ((int)rnd(0, 60) - 30) * 0.1f;
  float cx = clampf(want, lo, hi);
  if (corrPrev > -500) { cx = clampf(cx, corrPrev - 26, corrPrev + 26); cx = clampf(cx, lo, hi); }
  corrPrev = cx; rowN++;
  for (int i = 5; i > 0; i--) rows[i] = rows[i - 1];
  rows[0] = {SPAWN_Y, cx}; if (nRows < 6) nRows++;
  int k = rnd(0, 99);
  static int side = 1; side = -side;                                      // cotes alternes
  if (rowN % 5 == 0) {                                                    // pieces dans le couloir
    for (int i = 0; i < 3; i++) put(cx + sinf(i * 1.3f) * 6.f, SPAWN_Y - i * 16.f, 5, 0, 2);
  } else if (k < 16) {
    // rangee vide : on respire
  } else if (k < 66) {
    bool a = placeRock(side, cx, l, r);
    if (rnd(0, 99) < 35) placeRock(-side, cx, l, r);
    if (!a) placeRock(-side, cx, l, r);
  } else {
    if (!placeLog(side, cx, l, r)) placeLog(-side, cx, l, r);
  }
}

static void step() {
  animT++;
  for (auto &p : pops) if (p.t > 0) { p.t--; p.y -= 0.5f; }
  if (shake > 0) shake--;
  if (state == PAUSED) return;
  float sp = state == PLAY ? spd : (state == TITLE ? 1.2f : spd * 0.97f);
  if (state == OVER) { endT++; spd *= 0.97f; sp = spd; }
  for (auto &p : parts) if (p.t > 0) { p.t--; p.x += p.vx; p.y += p.vy + sp * 0.8f; p.vy += 0.14f; }
  off += sp; dist += sp;
  while (off >= SEGH) { off -= SEGH; memmove(&seg[1], &seg[0], sizeof(Seg) * (NSEG - 1)); makeSeg(seg[0]); }
  for (auto &o : objs) if (o.on) { o.y += sp; if (o.y > SCR_H + 30) o.on = false; }
  for (int i = 0; i < nRows; i++) rows[i].y += sp;
  if (state != PLAY) { if (state == TITLE) { float l, r, c; edges(BY, l, r, c); bx += (c - bx) * 0.05f; } return; }
  steps++;
  tilt::update();
  float t = ctrl::x(); if (fabsf(t) < 0.06f) t = 0; else t = t > 0 ? t - 0.06f : t + 0.06f;
  tf += (t - tf) * 0.4f;                                                  // entree lissee
  bv += (tf * 4.0f - bv) * 0.18f; bx += bv;
  float l, r, c; edges(BY, l, r, c);
  if (bx < l + 8) { bx = l + 8; bv = fabsf(bv) * 0.3f; spd *= 0.995f; if ((animT & 3) == 0) splash(bx - 6, BY, 2); }
  if (bx > r - 8) { bx = r - 8; bv = -fabsf(bv) * 0.3f; spd *= 0.995f; if ((animT & 3) == 0) splash(bx + 6, BY, 2); }
  if (animT % 29 == 7) splash(bx - 12, BY - 2, 2);
  if (animT % 29 == 21) splash(bx + 12, BY - 2, 2);   // la pagaie plonge
  float dm_ = dif(0.9f, 1.0f, 1.1f); float base = (1.8f + steps * 0.0007f) * dm_; if (base > 3.9f * dm_) base = 3.9f * dm_;
  spd += (base - spd) * 0.03f;
  tgtW = 104 - fminf(32.f, steps / 70.f);
  score = (uint32_t)(dist / 10) + bonus;
  if (invul > 0) invul--;
  spawnAcc += spd;
  float gap = 56 + spd * 6;                                               // rangees plus espacees quand ca va vite
  if (spawnAcc >= gap) { spawnAcc -= gap; spawnRow(); }
  for (auto &o : objs) if (o.on) {
    bool hit = false;
    for (int k = -1; k <= 1; k++) {
      float py = BY + k * 8, dx, dy;
      if (o.type == 1) {                              // tronc = capsule
        float ca = cosf(o.b), sa = sinf(o.b), x1 = o.x - ca * o.a, y1 = o.y - sa * o.a, x2 = o.x + ca * o.a, y2 = o.y + sa * o.a;
        float vx = x2 - x1, vy = y2 - y1, u = ((bx - x1) * vx + (py - y1) * vy) / (vx * vx + vy * vy); u = clampf(u, 0, 1);
        dx = bx - (x1 + vx * u); dy = py - (y1 + vy * u);
        if (dx * dx + dy * dy < 7.5f * 7.5f) hit = true;
      } else {
        dx = bx - o.x; dy = py - o.y; float rr = o.a + (o.type == 2 ? 6.0f : 3.5f);
        if (dx * dx + dy * dy < rr * rr) hit = true;
      }
    }
    if (!hit) continue;
    if (o.type == 2) { o.on = false; bonus += 10; coins++; pop(bx, BY - 26, "+10", rgb(255, 230, 90)); sfx(1400, 30); sfx(1900, 50, false); continue; }
    if (invul) continue;
    o.on = false; splash(bx, BY - 8, 10);
    if (--lives <= 0) { gameOver(); return; }
    invul = 90; shake = 12; spd *= 0.6f; pop(bx, BY - 26, L("OUCH!","AIE !"), rgb(255, 90, 60)); sfx(160, 100); sfx(100, 160, false);
  }
}

// --------------------------------------------------------------------------- dessin

// ----------------------------------------------------------------------------- dessin (remaster 16 bits, art : tools/art/river_art.py)
// Berges, eau, rochers, troncs et pieces : indices de palette dans idxBuffer() ; kayak sur le canvas (couleurs du skin).
using namespace rvart;
enum { IG = 0, IF_ = 5, IE = 10, IW = 15, IP = 20, IT = 25, IB = 30, IS = 35, IK = 40 };
static const uint8_t CWH = 45, CBK = 46, CGD = 47;
static uint8_t* fb = nullptr; static bool swap16 = true;
static inline uint16_t sw(uint16_t c) { return swap16 ? (uint16_t)((c >> 8) | (c << 8)) : c; }
static inline void pset(int x, int y, uint8_t c) { if ((unsigned)x < 240 && (unsigned)y < 135) fb[y * 240 + x] = c; }
template <typename Fn> static void forPix(uint8_t id, Fn fn) {
  const Spr& s = SPR[id]; const int w = s.w, h = s.h; const uint8_t* d = BLOB + s.off;
  if (s.fmt == 0) { const uint8_t* lut = d; const uint8_t* px = d + s.nlut; int n = 0;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++, n++) { uint8_t b = px[n >> 1]; uint8_t v = (n & 1) ? (b & 15) : (b >> 4); if (v) fn(i, j, lut[v - 1]); } }
  else { int n = 0, tot = w * h; const uint8_t* p = d;
    while (n < tot) { int run = p[0]; uint8_t c = p[1]; p += 2; if (c != 255) for (int k = 0; k < run; k++) { int m = n + k, j = m / w; fn(m - j * w, j, c); } n += run; } }
}
static void blit(uint8_t id, int x, int y) { forPix(id, [&](int i, int j, uint8_t c) { pset(x + i, y + j, c); }); }
static void blit565(uint8_t id, int x, int y, const uint16_t* R) {             // R : rampe terre-cuite remplacee (skin du kayak), nullptr = palette
  forPix(id, [&](int i, int j, uint8_t c) { canvas.drawPixel(x + i, y + j, (R && c >= IT && c < IT + 5) ? R[c - IT] : PAL[c]); });
}
static void convert() {
  uint16_t* out = (uint16_t*)canvas.getBuffer(); uint16_t lut[48];
  for (int i = 0; i < 48; i++) lut[i] = sw(PAL[i]);
  for (int i = 0; i < 240 * 135; i++) out[i] = lut[fb[i]];
}
static void kayakRamp(uint16_t* R) {
  if (skin::c(0, 1) == 1) { for (int i = 0; i < 5; i++) R[i] = PAL[IT + i]; return; }
  uint16_t a = skin::c(0, 0), s = skin::c(1, 0), h = skin::c(2, 0); R[0] = mixc(s, 0, 150); R[1] = s; R[2] = a; R[3] = mixc(a, h, 128); R[4] = h;
}
static void drawKayak(int x, int y, float lean) {
  (void)lean;
  uint16_t R[5]; kayakRamp(R);
  for (int k = 1; k < 8; k++) { int w = 3 + k * 2, yy = y + 14 + k * 4; uint16_t c = k < 4 ? PAL[CWH] : PAL[IB + 4]; canvas.drawFastHLine(x - w - 1, yy, 2, c); canvas.drawFastHLine(x + w, yy, 2, c); }   // sillage en V
  canvas.fillEllipse(x + 1, y + 3, 6, 15, PAL[IB]);                                                     // ombre
  blit565(S_KAYAK + ((animT / 8) & 3), x - 17, y - 19, R);
}
static void foam(int x, int y, int r) {                    // ecume autour d'un rocher (2 anneaux qui respirent) + sillage
  int f = (animT / 6) & 1;
  for (int dy = -r - 6; dy <= r + 6; dy++) for (int dx = -r - 7; dx <= r + 7; dx++) {
    float e1 = (float)(dx * dx) / ((r + 5 + f) * (r + 5 + f)) + (float)(dy * dy) / ((r + 4) * (r + 4));
    float e2 = (float)(dx * dx) / ((r + 3 + f) * (r + 3 + f)) + (float)(dy * dy) / ((r + 2) * (r + 2));
    if (e2 <= 1) pset(x + dx, y + 1 + dy, ((dx + dy) & 1) ? CWH : IB + 4); else if (e1 <= 1) pset(x + dx, y + 1 + dy, IB + 3);
  }
  for (int k = 1; k <= 4; k++) { pset(x - r + (k & 1) * 2, y + r + 2 + k * 2, IB + 4); pset(x + r - (k & 1) * 2, y + r + 2 + k * 2, IB + 4); }
}
static void drawLog(const Obj &o) {
  float ca = cosf(o.b), sa = sinf(o.b);
  float x1 = o.x - ca * o.a, y1 = o.y - sa * o.a, x2 = o.x + ca * o.a, y2 = o.y + sa * o.a;
  int n = (int)(o.a * 2) + 1;
  for (int i = 0; i <= n; i++) { float t = (float)i / n; int x = (int)(x1 + (x2 - x1) * t), y = (int)(y1 + (y2 - y1) * t);
    pset(x - 3, y + 6, CWH); pset(x - 1, y + 5, IB);                                                    // ecume + ombre
    for (int k = -3; k <= 3; k++) { uint8_t c = (k == -3 || k == 3) ? IW : (k < 0 ? IW + 3 : (k == 0 ? IW + 4 : IW + 2)); if (i % 7 == 3 && k > -3 && k < 3) c = IW + 1; pset(x + k, y, c); } }
  for (int dy = -4; dy <= 4; dy++) for (int dx = -4; dx <= 4; dx++) { int d = dx * dx + dy * dy; if (d > 17) continue;
    pset((int)x2 + dx, (int)y2 + dy, d > 12 ? IW : (d > 5 && d < 9 ? IW + 3 : IP + 3)); pset((int)x1 + dx, (int)y1 + dy, d > 12 ? IW : IW + 1); }   // cernes du bois
  int mx = (int)o.x, my = (int)o.y; for (int k = 0; k < 5; k++) pset(mx + k, my - 3 - k, IW + 1);       // petite branche
  pset(mx + 4, my - 8, IG + 3); pset(mx + 5, my - 8, IG + 4);
}
static void initArt() { fb = idxBuffer(); canvas.drawPixel(0, 0, 0x1234); swap16 = ((uint16_t*)canvas.getBuffer())[0] != 0x1234; }
static inline uint32_t hsh(int x, int y, int sd) { return (((uint32_t)x * 73856093u) ^ ((uint32_t)y * 19349663u) ^ ((uint32_t)sd * 83492791u)) & 0xffff; }
// chiffres pixel 3x5 doubles
static const uint16_t DIG[10] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7292, 0x7BEF, 0x7BCF};
static void digits(const char* s, int x, int y, uint8_t col) {
  for (; *s; s++, x += 8) { if (*s < '0' || *s > '9') continue; uint16_t g = DIG[*s - '0'];
    for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g & (1 << (14 - (j * 3 + i))))
      for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) pset(x + i * 2 + a + (pass ? 0 : 1), y + j * 2 + b + (pass ? 0 : 1), pass ? col : CBK); }
}

static void render() {
  if (!fb) { canvas.fillScreen(PAL[IB + 2]); return; }
  int ox = shake > 0 ? (int)rnd(0, 2) - 1 : 0;
  for (int y = 0; y < SCR_H; y++) {
    float l, r, c; edges(y, l, r, c);
    int li = (int)l, ri = (int)r; uint8_t* row = fb + y * 240;
    int wy = (int)dist - y + 100000;
    for (int x = 0; x < 240; x++) {
      uint8_t v;
      if (x < li - 7 || x >= ri + 7) {                                                           // herbe (bandes de tonte + touffes + fleurs)
        uint32_t h = hsh(x, wy, 3); v = (((wy / 10) & 1) && ((x + wy) & 1)) ? IG + 1 : IG + 2;   // bandes de tonte douces (tramees)
        if (h % 23 == 0) v = IG + 3; else if (h % 29 == 0) v = IG; else if (h % 211 == 0) v = (h & 256) ? IP + 4 : IT + 4;
      } else if (x < li - 3 || x >= ri + 3) v = ((x + wy) & 1) ? IE + 4 : IE + 3;                 // sable
      else if (x < li || x >= ri) v = IE + 2;                                                     // sable mouille
      else if (x < li + 2 || x >= ri - 2) v = ((wy + animT / 4) & 7) < 2 ? CWH : IB + 4;          // vaguelettes du bord
      else if (x < li + 6 || x >= ri - 6) v = IB + 3;                                             // eau peu profonde
      else v = ((x + y) & 1) && ((wy / 16) & 1) ? IB + 1 : IB + 2;                                // eau, bandes tramees
      row[x] = v;
    }
    uint32_t h = hsh(wy, 7, 11); int wd = ri - li - 24 > 1 ? ri - li - 24 : 1;
    if ((h & 7) == 0) { int dx = li + 6 + (int)((h >> 3) % (uint32_t)wd), n = 6 + (int)((h >> 4) & 7); for (int k = 0; k < n; k++) pset(dx + k, y, IB + 3); }       // rides claires
    if (((h >> 3) & 15) == 1) { int dx = li + 6 + (int)((h >> 7) % (uint32_t)wd), n = 5 + (int)((h >> 5) & 3); for (int k = 0; k < n; k++) pset(dx + k, y, IB); } // creux
    if ((((h >> 9) + animT / 6) & 31) == 0) pset(li + 6 + (int)((h >> 2) % (uint32_t)wd), y, CWH);                                                               // reflets
  }
  // decor des berges (foret d'Emberwood)
  for (int i = 0; i < NSEG; i++) {
    int y = i * SEGH - SEGH * (PRE + 1) + (int)off + 1; if (y < -50 || y > SCR_H + 12) continue;
    float l, r, c; edges(y, l, r, c);
    for (int side = 0; side < 2; side++) {
      int t = side ? seg[i].dr : seg[i].dl; if (!t) continue; int o = side ? seg[i].orr : seg[i].ol;
      int x = side ? (int)r + 10 + o : (int)l - 10 - o;
      if (x < -24 || x > SCR_W + 24) continue;
      uint8_t id; switch (t) { case 1: id = (o & 1) ? S_PINE : S_OAK; break; case 2: id = (o % 3 == 0) ? S_FERN + ((animT / 16) & 1) : (o % 3 == 1 ? S_MUSH : S_BUSH); break; case 3: id = (o & 1) ? S_BOULDER : S_STUMP; break; default: id = S_REEDS + ((animT / 14 + o) & 1); }
      blit(id, x - SPR[id].w / 2, y + 8 - SPR[id].h);
    }
  }
  for (auto &o : objs) if (o.on) {
    if (o.type == 0) { int r = (int)o.a; if (r < 6) r = 6; if (r > 9) r = 9; foam((int)o.x, (int)o.y, r); blit(S_ROCK6 + (r - 6), (int)o.x - r - 2, (int)o.y - r - 2); }
    else if (o.type == 1) drawLog(o);
    else { int bob = (int)(sinf(animT * 0.2f + o.x) * 1.5f); blit(S_COIN + ((animT / 5 + (int)o.y) & 3), (int)o.x - 5, (int)o.y - 6 + bob); }
  }
  for (auto &p : parts) if (p.t > 0) { pset((int)p.x, (int)p.y, p.t > 8 ? CWH : IB + 4); if (p.t > 12) pset((int)p.x + 1, (int)p.y, CWH); }
  char b[24];
  if (state != TITLE) {
    snprintf(b, sizeof b, "%lu", (unsigned long)score); digits(b, 5, 4, CWH);
    for (int i = 0; i < lives && i < 5; i++) { int hx = SCR_W - 10 - i * 10;                              // vies : petits kayaks
      for (int dy = -6; dy <= 6; dy++) { int w = dy < -3 || dy > 3 ? 1 : 2; for (int dx = -w; dx <= w; dx++) pset(hx + dx, 10 + dy, dx < 0 ? IT + 4 : IT + 2); } pset(hx, 9, CGD); }
    if (coins > 0) { blit(S_COIN, 5, 18); snprintf(b, sizeof b, "%d", coins); digits(b, 18, 19, CGD); }
  }
  convert();
  if (state != OVER || (animT & 8)) if (invul == 0 || (animT & 4)) drawKayak((int)bx + ox, BY, bv / 4.0f);
  for (auto &p : pops) if (p.t > 0) ui::popText((int)p.x, (int)p.y, p.s, p.col);
  if (state == TITLE) {
    canvas.fillRoundRect(40, 30, 160, 50, 8, PAL[IB]); canvas.drawRoundRect(40, 30, 160, 50, 8, PAL[IB + 4]);
    txt(L("RIVER", "RIVIERE"), SCR_W / 2 + 1, 35, &fonts::Font4, PAL[CBK], textdatum_t::top_center, 1.2f);
    txt(L("RIVER", "RIVIERE"), SCR_W / 2, 34, &fonts::Font4, PAL[CGD], textdatum_t::top_center, 1.2f);
    if (best > 0) { snprintf(b, sizeof b, L("best %lu", "record %lu"), (unsigned long)best); txt(b, SCR_W / 2, 64, &fonts::Font2, PAL[IB + 4], textdatum_t::top_center); }
    else if ((millis() / 500) & 1) txt(L("PRESS A", "APPUIE SUR A"), SCR_W / 2, 67, &fonts::Font0, PAL[CWH], textdatum_t::top_center);
  }
  if (state == PAUSED) ui::pause();
  if (state == OVER) ui::gameOver(L("CAPSIZED!", "CHAVIRE !"), score, best, (score) > 0 && (uint32_t)(score) >= (uint32_t)(best));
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
  bgm::run(5, state == PLAY);
  present(0, 0);
}

void icon(int x, int y) {
  uint8_t* keep = fb; fb = nullptr; (void)keep;
  canvas.fillRoundRect(x, y, 64, 64, 6, PAL[IB + 2]);
  for (int j = 0; j < 64; j++) { int l = 10 + (int)(sinf(j * 0.12f) * 6), r = 54 + (int)(sinf(j * 0.12f) * 6); if (r > 63) r = 63;
    canvas.drawFastHLine(x, y + j, l, PAL[(j / 6) & 1 ? IG + 1 : IG + 2]); canvas.drawFastHLine(x + l, y + j, 3, PAL[IE + 4]); canvas.drawFastHLine(x + l + 3, y + j, 3, PAL[IB + 3]);
    canvas.drawFastHLine(x + r - 3, y + j, 3, PAL[IE + 4]); canvas.drawFastHLine(x + r, y + j, 64 - r, PAL[(j / 6) & 1 ? IG + 1 : IG + 2]); }
  for (int k = 0; k < 6; k++) canvas.drawFastHLine(x + 18 + (k * 13) % 24, y + 6 + k * 10, 8, PAL[IB + 3]);
  canvas.fillEllipse(x + 42, y + 15, 10, 8, PAL[CWH]); blit565(S_ROCK8, x + 32, y + 5, nullptr);
  blit565(S_COIN, x + 18, y + 16, nullptr);
  blit565(S_BUSH, x - 4, y + 44, nullptr);
  blit565(S_KAYAK + 1, x + 15, y + 26, nullptr);
  fb = keep;
}

void preview(int cx, int cy) { drawKayak(cx, cy, sinf(millis() * 0.003f)); }
}  // namespace river
