// ============================================================================
//  LUNAR LANDER - gravite, poussee (A ou B maintenu), orientation par inclinaison, carburant.
//  Terrain aleatoire sans fin (il defile), zones d'atterrissage a multiplicateur x1 / x2 / x5,
//  conditions d'atterrissage (vitesse verticale + horizontale + angle), niveaux de plus en plus durs.
//  HAUT (PWR) = pause
// ============================================================================
#include "common.h"
#include "lander_art.h"

namespace lander {

static const uint32_t STEP_US = 20000;
static const int WW = 720;                       // largeur du monde (periodique)
enum State { TITLE, READY, FLY, LANDED, CRASH, PAUSED, OVER };
static State state = TITLE;
static Preferences pr;
static uint32_t last = 0, acc = 0;

static int16_t H[WW];
static int padC[3], padW[3], padM[3];
static float x, y, vx, vy, ang, fuel, camx;
static float grav, thrustPow, vyMax = 1.0f, vxMax = 0.55f, angMax = 0.21f;
static int level = 1, lives = 3, stateT = 0, animT = 0, shake = 0, flameT = 0, lastPad = 0, gain = 0;
static uint32_t score = 0, best = 0;
static float fuel0 = 120, startVx = 0.4f;
static bool thrusting = false;
static const char* crashWhy = "";

struct Part { float x, y, vx, vy; int life, max; uint16_t c; uint8_t kind; };   // kind 0 = point, 1 = debris
static Part parts[80];
static uint8_t* fb = nullptr; static bool swap16 = true;          // tampon d'indices partage (remaster 16 bits)
static void genDecor(); static void decodeShip(); static float SINL[256];

static inline int wrap(int v) { v %= WW; return v < 0 ? v + WW : v; }
static inline int gh(float wx) { return H[wrap((int)floorf(wx))]; }

static void spawn(float px, float py, float pvx, float pvy, int life, uint16_t c, uint8_t kind = 0) {
  for (auto &p : parts) if (p.life <= 0) { p = {px, py, pvx, pvy, life, life, c, kind}; return; }
}

// ----------------------------------------------------------------------------- terrain
static void genTerrain() {
  int d = level - 1; if (d > 8) d = 8;
  float amp[14], ph[14];
  for (int k = 0; k < 14; k++) { amp[k] = (k < 6 ? 15.0f : 5.0f) / powf(k + 1, 0.8f) * (0.7f + 0.11f * d); ph[k] = rnd(0, 628) / 100.f; }
  for (int i = 0; i < WW; i++) {
    float h = 100;
    for (int k = 0; k < 14; k++) h += amp[k] * sinf(6.2832f * (k + 1) * i / WW + ph[k]);
    H[i] = (int16_t)clampf(h, 74, 124);
  }
  int baseW[3] = {46, 34, 26}, mult[3] = {1, 2, 5};
  int sep = WW / 3, off = rnd(0, WW - 1);
  for (int p = 0; p < 3; p++) {
    int w = baseW[p] - 2 * d; if (w < 18 + p * 2) w = 18 + p * 2;
    int c = wrap(off + p * sep + (int)rnd(0, 60) - 30);
    float s = 0; for (int i = -w / 2; i <= w / 2; i++) s += H[wrap(c + i)];
    int lvl = (int)clampf(s / (w + 1), 92, 116);
    for (int i = -w / 2 - 10; i <= w / 2 + 10; i++) {          // plateau + rampes douces
      int idx = wrap(c + i), ad = abs(i) - w / 2;
      if (ad <= 0) H[idx] = lvl; else H[idx] = (int16_t)(lvl + (H[idx] - lvl) * ad / 10);
    }
    padC[p] = c; padW[p] = w; padM[p] = mult[p];
  }
  genDecor();
}

static int padAt(float wx) {                      // numero de zone sous wx (ou -1)
  for (int p = 0; p < 3; p++) { int dx = wrap((int)floorf(wx) - padC[p] + WW / 2) - WW / 2; if (abs(dx) <= padW[p] / 2) return p; }
  return -1;
}

// ----------------------------------------------------------------------------- partie
static void levelParams() {
  int d = level - 1; if (d > 8) d = 8;
  grav = (0.0100f + 0.0007f * d) * dif(0.85f, 1.0f, 1.15f);
  thrustPow = 0.026f;
  fuel0 = (135 - 8 * d); if (fuel0 < 72) fuel0 = 72; fuel0 *= dif(1.25f, 1.0f, 0.85f);
  startVx = 0.30f + 0.07f * d;
}
static void startRun() {                          // (re)pose le module en haut du terrain
  levelParams();
  x = padC[1] + (rnd(0, 1) ? -1 : 1) * 190.0f + (float)rnd(0, 60) - 30; y = 18; vx = (padC[1] - x) > 0 ? startVx : -startVx; vy = 0.1f; ang = 0; fuel = fuel0;
  camx = x; stateT = 0; shake = 0; thrusting = false;
  for (auto &p : parts) p.life = 0;
  state = READY;
}
static void newGame() { level = 1; lives = difi(5, 3, 2); score = 0; genTerrain(); startRun(); }

void begin() {
  fb = idxBuffer();
  canvas.drawPixel(0, 0, 0x1234); swap16 = ((uint16_t*)canvas.getBuffer())[0] != 0x1234;
  for (int i = 0; i < 256; i++) SINL[i] = sinf(i * 6.2831853f / 256);
  decodeShip();
  pr.begin(dns("lander"), false); best = pr.getInt("best", 0);
  tilt::load();
  level = 1; genTerrain(); levelParams();
  x = 0; y = 40; vx = 0.3f; vy = 0; ang = 0; camx = 0; fuel = 100;
  state = TITLE; last = 0; acc = 0; animT = 0;
}

static void explode() {
  state = CRASH; stateT = 0; shake = 18;
  for (int i = 0; i < 34; i++) { float a = rnd(0, 628) / 100.f, v = rnd(5, 28) / 10.f; spawn(x, y, cosf(a) * v + vx * 0.5f, sinf(a) * v - 0.8f, rnd(20, 45), i % 3 == 0 ? rgb(255, 250, 200) : (i % 3 == 1 ? rgb(255, 170, 40) : rgb(230, 70, 30))); }
  for (int i = 0; i < 9; i++) { float a = rnd(0, 628) / 100.f, v = rnd(6, 20) / 10.f; spawn(x, y, cosf(a) * v, sinf(a) * v - 1.2f, rnd(40, 70), rgb(200, 200, 212), 1); }
  lives--;
  sfx(300, 60); sfx(200, 90, false); sfx(120, 140, false); sfx(70, 300, false);
}

static void landed(int pad) {
  state = LANDED; stateT = 0; lastPad = pad; ang = 0; vx = vy = 0;
  gain = (100 + (int)fuel * 2) * padM[pad] + level * 20;
  score += gain; trophy::record(trophy::T_LANDER, score); if (score > best) { best = score; pr.putInt("best", best); }
  sfx(660, 70); sfx(880, 70, false); sfx(1100, 70, false); sfx(1320, 160, false);
  for (int i = 0; i < 20; i++) spawn(x + (float)rnd(0, 20) - 10, y + 8, (float)((int)rnd(0, 20) - 10) / 10.f, -(float)rnd(5, 22) / 10.f, rnd(25, 45), rgb(255, 230, 100));
}

static void step() {
  animT++;
  for (auto &p : parts) if (p.life > 0) { p.x += p.vx; p.y += p.vy; if (p.kind == 1) p.vy += 0.03f; else p.vy += 0.01f; p.life--; }
  if (shake > 0) shake--;
  if (state == TITLE) { camx += 0.35f; return; }
  if (state == OVER) { stateT++; return; }   // sans ca stateT restait a 0 et A/B ne relancait jamais la partie
  if (state == PAUSED) return;
  stateT++;
  if (state == READY) { if (stateT > 60) { state = FLY; stateT = 0; } camx += (x + vx * 25 - camx) * 0.08f; x += vx * 0.0f; return; }
  if (state == CRASH) { if (stateT > 90) { if (lives > 0) startRun(); else { state = OVER; stateT = 0; session::onOver(trophy::T_LANDER, score); } } return; }
  if (state == LANDED) return;

  // ----- vol
  tilt::update();
  if (g_btnCtrl) {                                   // boutons : A / B pivotent, A+B = poussee
    bool ba = M5.BtnA.isPressed(), bb = M5.BtnB.isPressed();
    if (ba && !bb) ang += 0.035f; else if (bb && !ba) ang -= 0.035f;
    ang = clampf(ang, -0.75f, 0.75f);
    thrusting = ba && bb && fuel > 0;
  } else {
  float t = tilt::x(); if (fabsf(t) < 0.05f) t = 0; else t = t > 0 ? t - 0.05f : t + 0.05f;
  float target = clampf(t * 1.5f, -1, 1) * 0.75f;
  float da = clampf((target - ang) * 0.18f, -0.06f, 0.06f); ang += da;
  thrusting = (M5.BtnA.isPressed() || M5.BtnB.isPressed()) && fuel > 0;
  }
  float ax_ = 0, ay_ = grav;
  if (thrusting) {
    ax_ += sinf(ang) * thrustPow; ay_ -= cosf(ang) * thrustPow; fuel -= 0.1f; if (fuel < 0) fuel = 0; flameT++;
    if (flameT % 4 == 0) sfx(150 + rnd(0, 40), 40, false);
    float nx = x - sinf(ang) * 9, ny = y + cosf(ang) * 9;
    spawn(nx, ny, -sinf(ang) * 1.6f + vx * 0.5f + (float)((int)rnd(0, 10) - 5) / 20.f, cosf(ang) * 1.6f + vy * 0.3f, rnd(8, 16), rgb(255, 170 + rnd(0, 60), 60));
    float g = (float)gh(x) - y;
    if (g < 30 && g > 0) spawn(x + (float)((int)rnd(0, 40) - 20) / 4, gh(x) - 1, ((float)((int)rnd(0, 40)) - 20) / 14.f, -(float)rnd(0, 8) / 12.f, rnd(14, 26), rgb(150, 150, 160));
  }
  vx += ax_; vy += ay_; x += vx; y += vy;
  if (y < -30) { y = -30; if (vy < 0) vy = 0; }
  camx += (x + vx * 25 - camx) * 0.08f;

  // ----- contact : pieds (+ bas du corps)
  float ca = cosf(ang), sa = sinf(ang);
  static const float PT[5][2] = {{-9, 9}, {9, 9}, {0, 7}, {-6, 3}, {6, 3}};
  bool hit = false; float lfx = 0, rfx = 0;
  for (int i = 0; i < 5; i++) {
    float px = x + PT[i][0] * ca - PT[i][1] * sa, py = y + PT[i][0] * sa + PT[i][1] * ca;
    if (i == 0) lfx = px;
    if (i == 1) rfx = px;
    if (py >= gh(px)) hit = true;
  }
  if (!hit) return;
  int p1 = padAt(lfx), p2 = padAt(rfx);
  bool onPad = p1 >= 0 && p1 == p2;
  bool okV = vy <= vyMax, okH = fabsf(vx) <= vxMax, okA = fabsf(ang) <= angMax;
  if (onPad && okV && okH && okA) { y = (float)gh(x) - 9; landed(p1); }
  else {
    if (!onPad) crashWhy = L("NOT ON A PAD", "HORS ZONE");
    else if (!okV) crashWhy = L("TOO FAST", "TROP RAPIDE");
    else if (!okH) crashWhy = L("TOO MUCH DRIFT", "TROP DE DERIVE");
    else crashWhy = L("TOO TILTED", "TROP INCLINE");
    explode();
  }
}

// ----------------------------------------------------------------------------- dessin (remaster 16 bits, art : tools/art/lander.py)
// Ciel, sol, zones et tableau de bord : indices de palette dans idxBuffer() puis conversion RGB565.
// Module (tourne au plus proche voisin), particules et textes : sur le canvas ensuite.
using namespace lnart;
static constexpr uint8_t IG = 0, IF_ = 5, IE = 10, IW = 15, IP = 20, IT = 25, IB = 30, IS = 35;   // uint8_t (pas enum) comme CBK : evite le warning -Wextra (issue #30)
static const uint8_t CWH = 45, CBK = 46, CGD = 47;
static inline uint32_t hash(uint32_t v) { v ^= v >> 15; v *= 0x2c1b3c6dU; v ^= v >> 12; v *= 0x297a2d39U; v ^= v >> 15; return v; }
static inline uint32_t hsh(int x, int y, int sd) { return (((uint32_t)x * 73856093u) ^ ((uint32_t)y * 19349663u) ^ ((uint32_t)sd * 83492791u)) & 0xffff; }
static inline uint16_t sw(uint16_t c) { return swap16 ? (uint16_t)((c >> 8) | (c << 8)) : c; }
static inline void pset(int x, int y, uint8_t c) { if ((unsigned)x < 240 && (unsigned)y < 135) fb[y * 240 + x] = c; }
static inline float fsin(float a) { int i = (int)(a * 40.743665f) & 255; return SINL[i]; }   // 256 / 2pi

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
// sprites du module decodes une fois (rotation rapide)
static const int SW_ = 23, SH_ = 22, FW = 9, FH = 16;
static uint8_t shipPx[SW_ * SH_], flamePx[3][FW * FH];
static void decodeShip() {
  memset(shipPx, 255, sizeof shipPx); memset(flamePx, 255, sizeof flamePx);
  forPix(S_SHIP, [&](int i, int j, uint8_t c) { shipPx[j * SW_ + i] = c; });
  for (int k = 0; k < 3; k++) forPix(S_FLAME0 + k, [&](int i, int j, uint8_t c) { flamePx[k][j * FW + i] = c; });
}

// police 3x5 (bandeau, plaques des zones)
static const char* F35K = "0123456789XFUELATVHSCOR -";
static const uint16_t F35V[] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7292, 0x7BEF, 0x7BCF,
  0x5AAD, 0x79A4, 0x5B6F, 0x79A7, 0x4927, 0x2BED, 0x7492, 0x5B6A, 0x5BED, 0x79CF, 0x7927, 0x7B6F, 0x6BAD, 0x0000, 0x01C0};
static void txt5(const char* s, int x, int y, uint8_t col) {
  for (; *s; s++, x += 4) {
    const char* k = strchr(F35K, *s); if (!k) continue;
    uint16_t g = F35V[k - F35K];
    for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g & (1 << (14 - (j * 3 + i)))) { pset(x + i + 1, y + j + 1, CBK); }
    for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g & (1 << (14 - (j * 3 + i)))) pset(x + i, y + j, col);
  }
}

static void drawSky(int ox) {
  for (int y = 0; y < 135; y++) {                                          // degrade tres sombre trame vers l'horizon
    uint8_t* row = fb + y * 240; float k = y / 135.f;
    for (int x = 0; x < 240; x++) {
      uint8_t v = CBK;
      if (k >= 0.78f) v = IS;
      else if (k >= 0.68f) v = ((x + y) & 1) == 0 ? IS : CBK;
      else if (k >= 0.55f) v = (((x + y) & 1) == 0 && ((x / 2 + y) % 3) == 0) ? IS : CBK;
      row[x] = v;
    }
  }
  for (int y = 4; y < 70; y++) for (int x = (y & 1); x < 240; x += 2) {      // voie lactee
    float n = fsin((x + camx * 0.03f) * 0.03f - y * 0.06f + 0.4f) + 0.6f * fsin(x * 0.011f + y * 0.03f);
    if (n > 1.2f) fb[y * 240 + x] = IB;
    if (n > 1.45f && ((x + y) & 3) == 0) fb[y * 240 + x] = IS + 1;
  }
  for (int i = 0; i < 70; i++) {                                           // etoiles : 3 tailles, scintillement
    uint32_t h = hsh(i, 91, 5);
    int sx_ = ((int)(h % 240) - (int)(camx * (0.04f + (h % 4) * 0.02f))) % 240; if (sx_ < 0) sx_ += 240; sx_ += ox;
    int sy_ = (h >> 7) % 92, kind = (h >> 3) % 9; bool tw = ((animT / 6) + i) % 13 == 0;
    if (kind == 0 || tw) { pset(sx_, sy_, CWH); uint8_t c = tw ? IB + 3 : IS + 2; pset(sx_ + 1, sy_, c); pset(sx_ - 1, sy_, c); pset(sx_, sy_ + 1, c); pset(sx_, sy_ - 1, c); }
    else pset(sx_, sy_, kind < 4 ? IS + 4 : IS + 2);
  }
  int ex = 176 - (int)(camx * 0.02f) % 240; if (ex < -20) ex += 280;
  blit(S_EARTH, ex - 18 + ox, 34 - 18);
  for (int x = 0; x < 240; x++) {                                          // montagnes lointaines
    float wx = x + camx * 0.25f;
    int h = 80 + (int)(9 * (fsin(wx * 0.021f + 1.7f) * 0.6f + fsin(wx * 0.057f + 3.4f) * 0.3f + fsin(wx * 0.13f + 1.7f) * 0.1f));
    for (int y = h; y < 135; y++) fb[y * 240 + x] = (y == h) ? IS + 1 : ((y - h) > 2 || ((x + y) & 1)) ? IS : IS + 1;
  }
}

static int crX[8], crR[8], crD[8], rkX[14], rkS[14];
static bool onPadW(int wx) {
  for (int p = 0; p < 3; p++) if (abs(wrap(wx - padC[p] + WW / 2) - WW / 2) <= padW[p] / 2) return true;
  return false;
}
static void genDecor() {                                                   // crateres + rochers, jamais sur une zone
  for (int i = 0; i < 8; i++) { int t = 0; do { crX[i] = rnd(0, WW - 1); } while ((onPadW(crX[i] - 16) || onPadW(crX[i] + 16) || onPadW(crX[i])) && ++t < 40); crR[i] = rnd(5, 13); crD[i] = 2 + crR[i] / 5; }
  for (int i = 0; i < 14; i++) { int t = 0; do { rkX[i] = rnd(0, WW - 1); } while (onPadW(rkX[i]) && ++t < 40); rkS[i] = rnd(0, 2); }
}

static void drawTerrain(int ox) {
  int x0 = (int)floorf(camx) - SCR_W / 2;
  for (int sx_ = 0; sx_ < SCR_W; sx_++) {
    int wx = wrap(x0 + sx_), g = H[wx], X = sx_ + ox;
    if ((unsigned)X >= 240) continue;
    int d = H[wrap(wx + 2)] - H[wrap(wx - 2)];
    bool pad = onPadW(wx);
    for (int y = g; y < 135; y++) {
      int dep = y - g; uint8_t v;
      if (pad && dep < 7) {
        if (dep < 3) v = ((wx >> 2) & 1) ? (dep == 0 ? IP + 4 : CGD) : (dep == 0 ? IS + 4 : CBK);
        else if (dep < 5) v = dep == 3 ? IS + 2 : IS + 1;
        else v = IS;
        fb[y * 240 + X] = v; continue;
      }
      uint32_t h = hsh(wx, y, 9);
      if (dep == 0) v = d < -1 ? IP + 4 : (d <= 1 ? IS + 4 : IS + 3);
      else if (dep < 3) v = d < 0 ? IS + 3 : IS + 2;
      else if (dep < 12) v = h % 6 ? IS + 2 : IS + 3;
      else if (dep < 24) v = h % 5 ? IS + 1 : IS + 2;
      else v = h % 4 ? IS : IS + 1;
      if (dep > 3 && (y + wx / 9) % 11 == 0 && h % 3 && v > IS) v--;      // strates
      fb[y * 240 + X] = v;
    }
  }
  for (int i = 0; i < 8; i++) {                                            // crateres
    int sx_ = wrap(crX[i] - x0) , r = crR[i]; if (sx_ > 240 + r) sx_ -= WW;
    if (sx_ < -r - 2 || sx_ > 240 + r) continue;
    for (int x = -r; x <= r; x++) {
      int X = sx_ + x + ox, g = H[wrap(crX[i] + x)];
      float q = (float)x / (r + 0.5f); int depth = (int)(crD[i] * (1 - q * q) + 0.5f);
      for (int y = 1; y <= depth; y++) { uint8_t v = x > -r / 3 ? IS : IS + 1; if (((X + y) & 1) && x > 0) v = y > depth / 2 ? CBK : IS; pset(X, g + y, v); }
      pset(X, g, x < 0 ? IS + 4 : IS + 1);
      if (depth >= 1) pset(X, g + depth + 1, x > r / 3 ? IS + 3 : IS + 2);
    }
    pset(sx_ - r - 1 + ox, H[wrap(crX[i] - r - 1)] - 1, IS + 4); pset(sx_ + r + 1 + ox, H[wrap(crX[i] + r + 1)] - 1, IS + 3);
  }
  for (int i = 0; i < 14; i++) {                                           // rochers
    int sx_ = wrap(rkX[i] - x0); if (sx_ >= 240 + 8) continue;
    int rk = 2 + rkS[i]; blit(S_ROCK2 + rkS[i], sx_ - rk + ox, H[rkX[i]] - rk);
  }
  for (int p = 0; p < 3; p++) {                                            // pylones, feux, plaque du multiplicateur
    int dx = wrap((int)camx - padC[p] + WW / 2) - WW / 2, sx_ = SCR_W / 2 - dx + ox;
    if (sx_ < -40 || sx_ > SCR_W + 40) continue;
    int g = H[padC[p]];
    for (int e = -1; e <= 1; e += 2) {
      int bx = sx_ + e * (padW[p] / 2);
      for (int y = g - 7; y < g; y++) { pset(bx, y, IS + 3); pset(bx + e, y, IS + 1); }
      bool on = ((animT / 12) + (e > 0)) & 1;
      for (int k = -1; k <= 1; k++) pset(bx + k, g - 8, on ? IT + 4 : IT + 1);
      pset(bx, g - 9, on ? CWH : IT + 2);
    }
    int px0 = sx_ - 9, py0 = g - 22;
    for (int y = 0; y < 11; y++) for (int x = 0; x < 19; x++) pset(px0 + x, py0 + y, (x == 0 || x == 18 || y == 0 || y == 10) ? CBK : IS);
    char b[4]; snprintf(b, sizeof b, "X%d", padM[p]);
    txt5(b, px0 + 4, py0 + 3, padM[p] == 1 ? IG + 4 : padM[p] == 2 ? CGD : IT + 4);
    for (int y = py0 + 11; y < g - 8; y++) pset(sx_, y, IS + 1);
  }
}

// module : rotation au plus proche voisin autour du centre (11,11) ; la flamme part de la tuyere (0,+7)
static void drawShip(float sx_, float sy_, float a, bool flame, int ft) {
  float c = cosf(a), s = sinf(a);
  bool skinned = skin::c(0, 1) != 1;
  uint16_t sk0 = skin::c(0, 0), sk1 = skin::c(1, 0), sk2 = skin::c(2, 0);
  int fk = (ft / 2) % 3, cx = (int)lroundf(sx_), cy = (int)lroundf(sy_);
  for (int oy = -18; oy <= 26; oy++) for (int ox_ = -18; ox_ <= 18; ox_++) {
    float lx = ox_ * c + oy * s, ly = -ox_ * s + oy * c;
    int ix_ = (int)lroundf(lx) + 11, iy = (int)lroundf(ly) + 11;
    uint8_t v = 255;
    if ((unsigned)ix_ < (unsigned)SW_ && (unsigned)iy < (unsigned)SH_) v = shipPx[iy * SW_ + ix_];
    if (v == 255 && flame) { int fx_ = (int)lroundf(lx) + 4, fy_ = (int)lroundf(ly) - 7; if ((unsigned)fx_ < (unsigned)FW && (unsigned)fy_ < (unsigned)FH) v = flamePx[fk][fy_ * FW + fx_]; }
    if (v == 255) continue;
    uint16_t col = PAL[v];
    if (skinned && iy >= 9 && iy <= 15 && (v == CGD || (v >= IW && v < IW + 5) || v == IP + 4)) col = v == IW || v == IW + 1 ? sk1 : (v == IP + 4 || v == IW + 4) ? sk2 : sk0;   // feuille doree aux couleurs du skin
    canvas.drawPixel(cx + ox_, cy + oy, col);
  }
}

static void panel(int x0, int y0, int w, int h) {
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    uint8_t v = (x == 0 || x == w - 1 || y == 0 || y == h - 1) ? CBK : (((x + y) & 1) ? IS : IB);
    if (y == 1 && x > 0 && x < w - 1) v = IS + 1;
    pset(x0 + x, y0 + y, v);
  }
  pset(x0 + 2, y0 + 2, IS + 3); pset(x0 + w - 3, y0 + 2, IS + 3); pset(x0 + 2, y0 + h - 3, IS + 3); pset(x0 + w - 3, y0 + h - 3, IS + 3);
}
static uint8_t okCol(float v, float mx) { return v > mx ? IT + 4 : (v > mx * 0.8f ? CGD : IG + 4); }
static void drawHUD() {
  char b[24];
  panel(0, 0, 90, 32);
  txt5("FUEL", 5, 5, IS + 4);
  float fr = fuel / fuel0; int w = (int)(fr * 54); if (w < 0) w = 0; if (w > 54) w = 54;
  uint8_t fc = fr > 0.5f ? IG + 4 : (fr > 0.22f ? CGD : (((animT / 8) & 1) ? IT + 4 : IT + 1));
  for (int x = 0; x < 58; x++) for (int y = 0; y < 5; y++) {
    bool f = x == 0 || x == 57 || y == 0 || y == 4;
    uint8_t c = f ? IS + 1 : (x - 1 < w ? (y == 1 ? (fr > 0.5f ? CWH : IP + 4) : fc) : CBK);
    pset(27 + x, 5 + y, c);
  }
  txt5("SCORE", 5, 14, IS + 4); snprintf(b, sizeof b, "%lu", (unsigned long)score); txt5(b, 85 - (int)strlen(b) * 4, 14, CWH);
  snprintf(b, sizeof b, "LV %d", level); txt5(b, 5, 23, CGD);
  for (int i = 0; i < lives && i < 5; i++) blit(S_MINI, 50 + i * 8, 22);
  panel(SCR_W - 64, 0, 64, 32);
  int alt = (int)(gh(x) - y - 9); if (alt < 0) alt = 0;
  txt5("ALT", SCR_W - 59, 5, IS + 4); snprintf(b, sizeof b, "%d", alt); txt5(b, SCR_W - 6 - (int)strlen(b) * 4, 5, CWH);
  txt5("V", SCR_W - 59, 14, IS + 4); snprintf(b, sizeof b, "%d", (int)floorf(vy * 10 + 0.5f)); txt5(b, SCR_W - 6 - (int)strlen(b) * 4, 14, okCol(vy, vyMax));
  int ay_ = vy >= 0 ? 15 : 18; uint8_t cv = okCol(vy, vyMax);              // fleche montee / descente
  for (int k = 0; k < 3; k++) for (int i = -k; i <= k; i++) pset(SCR_W - 52 + i, vy >= 0 ? ay_ + k : ay_ + 2 - k, cv);
  txt5("H", SCR_W - 59, 23, IS + 4); snprintf(b, sizeof b, "%d", (int)floorf(vx * 10 + 0.5f)); txt5(b, SCR_W - 6 - (int)strlen(b) * 4, 23, okCol(fabsf(vx), vxMax));
  uint8_t ca = okCol(fabsf(ang), angMax);                                  // jauge d'angle sous le panneau
  for (int x = SCR_W - 62; x < SCR_W - 2; x++) pset(x, 29, ca);
}

static void render() {
  int ox = shake > 0 ? ((shake & 1) ? 2 : -2) : 0;
  if (!fb) { canvas.fillScreen(0); }
  else { drawSky(ox); drawTerrain(ox); if (state != TITLE) drawHUD(); convert(); }
  float sx_ = SCR_W / 2 + (x - camx) + ox, sy_ = y;
  if (state != CRASH && state != OVER && state != TITLE) drawShip(sx_, sy_, ang, thrusting && state == FLY, flameT);
  if (state == TITLE) { sx_ = 120 + sinf(animT * 0.03f) * 20; sy_ = 52 + sinf(animT * 0.05f) * 4; drawShip(sx_, sy_, sinf(animT * 0.03f + 1.5f) * 0.18f, true, animT); }
  for (auto &p : parts) if (p.life > 0) {
    int px = (int)(SCR_W / 2 + (p.x - camx)) + ox, py = (int)p.y;
    if (p.kind == 1) { canvas.drawLine(px, py, px + (int)(p.vx * 3), py + (int)(p.vy * 3), p.c); }
    else { uint16_t c = p.life * 3 < p.max ? mixc(p.c, PAL[IS], 140) : p.c; canvas.fillRect(px, py, p.life > p.max / 2 ? 2 : 1, p.life > p.max / 2 ? 2 : 1, c); }
  }
  if (state == CRASH && stateT < 12) canvas.fillCircle((int)(SCR_W / 2 + (x - camx)) + ox, (int)y, 6 + stateT * 3, stateT < 4 ? PAL[CWH] : mixc(PAL[CGD], PAL[IT + 1], stateT * 20));
  if (state == TITLE) {
    txt("LUNAR", SCR_W / 2 + 2, 3, &fonts::Font4, PAL[IB + 1], textdatum_t::top_center, 1.2f); txt("LUNAR", SCR_W / 2, 1, &fonts::Font4, PAL[CWH], textdatum_t::top_center, 1.2f);
    txt("LANDER", SCR_W / 2 + 2, 74, &fonts::Font4, PAL[IW], textdatum_t::top_center, 1.2f); txt("LANDER", SCR_W / 2, 72, &fonts::Font4, PAL[CGD], textdatum_t::top_center, 1.2f);
    if ((animT / 25) & 1) txtO(L("PRESS A", "APPUIE SUR A"), SCR_W / 2, 110, &fonts::Font2, TFT_WHITE, PAL[CBK], textdatum_t::top_center);
    if (best > 0) { char b[24]; snprintf(b, sizeof b, L("best %lu", "record %lu"), (unsigned long)best); txt(b, SCR_W / 2, 36, &fonts::Font2, PAL[CGD], textdatum_t::top_center); }
    return;
  }
  if (y < 4) { canvas.fillTriangle((int)sx_ - 5, 40, (int)sx_ + 5, 40, (int)sx_, 34, PAL[CGD]); }
  char b[32];
  if (state == READY && (stateT / 6) % 4 != 3) { snprintf(b, sizeof b, L("LEVEL %d", "NIVEAU %d"), level); txtO(b, SCR_W / 2, 52, &fonts::Font4, TFT_WHITE, PAL[CBK], textdatum_t::top_center); }
  if (state == LANDED) { snprintf(b, sizeof b, "+%d  (x%d)", gain, padM[lastPad]); ui::notice(L("LANDED!", "POSE !"), b, nullptr, P_S); }
  if (state == CRASH && stateT > 20) ui::notice("CRASH", crashWhy, nullptr, P_R);
  if (state == PAUSED) ui::pause();
  if (state == OVER) ui::gameOver("GAME OVER", score, best, (score) > 0 && (uint32_t)(score) >= (uint32_t)(best));
}

void loop() {
  uint32_t now = micros();
  if (last == 0) last = now;
  acc += now - last; last = now; if (acc > 100000) acc = 100000;
  bool a = M5.BtnA.wasPressed(), bb = M5.BtnB.wasPressed(), p = BTN_PWR.wasPressed();
  State before = state; (void)before;
  switch (state) {
    case TITLE: if (a || bb) { newGame(); sfx(660, 40); } break;
    case FLY: case READY: if (p) { state = PAUSED; thrusting = false; sfx(440, 50); } break;
    case PAUSED: if (p) { state = FLY; sfx(660, 50); } break;
    case LANDED: if ((a || bb) && stateT > 50) { level++; genTerrain(); startRun(); sfx(660, 40); } break;
    case OVER: if ((a || bb) && stateT > 50) { newGame(); sfx(660, 40); } break;
    default: break;
  }
  while (acc >= STEP_US) { step(); acc -= STEP_US; }
  render();
  bgm::run(6, state == FLY || state == READY);
  present(0, 0);
}

void icon(int x0, int y0) {
  for (int yy = 0; yy < 64; yy += 4) canvas.fillRect(x0, y0 + yy, 64, 4, mixc(rgb(4, 4, 24), rgb(40, 24, 70), yy * 4));
  for (int i = 0; i < 12; i++) canvas.drawPixel(x0 + (i * 23 + 5) % 62, y0 + (i * 17 + 3) % 36, rgb(220, 220, 240));
  canvas.fillCircle(x0 + 50, y0 + 12, 6, rgb(40, 100, 210)); canvas.fillCircle(x0 + 48, y0 + 11, 2, rgb(46, 150, 80));
  // sol
  for (int i = 0; i < 64; i++) {
    int g = 50 + (int)(sinf(i * 0.2f) * 3) + (i > 40 ? (i - 40) / 3 : 0); if (i > 12 && i < 40) g = 54;
    canvas.drawFastVLine(x0 + i, y0 + g, 64 - g, rgb(110, 110, 124)); canvas.drawFastVLine(x0 + i, y0 + g, 2, rgb(200, 200, 214));
  }
  canvas.fillRect(x0 + 12, y0 + 54, 28, 3, rgb(250, 200, 30)); for (int i = 0; i < 28; i += 8) canvas.fillRect(x0 + 12 + i, y0 + 54, 4, 3, rgb(30, 30, 40));
  drawShip(x0 + 26, y0 + 36, 0.12f, true, 1);
}

void preview(int cx, int cy) { static bool d = false; if (!d) { decodeShip(); d = true; }   // ecran Skins ouvert avant le jeu : le module n'etait pas encore decode (apercu vide)
  drawShip((float)cx, (float)cy, sinf(millis() * 0.003f) * 0.15f, true, (int)(millis() / 60)); }
}  // namespace lander
