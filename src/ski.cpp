// ============================================================================
//  SLALOM - M5 a l'horizontale : pencher a droite / a gauche = le skieur tourne
//  Evite les arbres et les rochers, passe entre les portes (rouge/bleu) pour marquer
//  B (cote) = recalibrer (ecran titre) ; HAUT (PWR) = pause
// ============================================================================
#include "common.h"
#include "ski_art.h"

namespace ski {

static const uint32_t STEP_US = 20000;
static const int SKY = 40;                 // y du skieur
static const float GATE_HALF = 24;
enum State { TITLE, READY, PLAY, PAUSED, OVER };
static State state = TITLE;
static Preferences pr;
static uint32_t last = 0, acc = 0;

struct Obj { float x, y; uint8_t type; bool scored, on; };      // 0 arbre, 1 petit arbre, 2 rocher, 3 porte
static Obj objs[20];
struct Deco { float x, y; uint8_t s; }; static Deco deco[14];
struct Track { float xl, xr, y; }; static Track trk[48]; static int nTrk = 0;
struct Pop { float x, y; int t; char s[10]; uint16_t col; }; static Pop pops[4];

static float sx = 120, sv = 0, speed = 1.8f;
static int lives = 3, invul = 0, endT = 0, animT = 0, combo = 0, gates = 0, missT = 0, steps = 0, slowT = 0;
static float dist = 0, spawnAcc = 0;
static uint32_t score = 0, best = 0, bonus = 0;

static float scroll = 0;                                  // defilement de la neige

static void pop(float x, float y, const char* s, uint16_t col) { for (auto &p : pops) if (p.t <= 0) { p.x = x; p.y = y; p.t = 40; p.col = col; strncpy(p.s, s, 9); p.s[9] = 0; return; } }

static void spawnObj(float x, uint8_t type) {
  for (auto &o : objs) if (!o.on) { o = {x, (float)SCR_H + 50, type, false, true}; return; }
}
static void spawnRow() {
  int r = rnd(0, 99);
  if (r < 44) {                                          // 1 a 3 arbres
    int n = rnd(1, 3); float xs[3];
    for (int i = 0; i < n; i++) {
      for (int tries = 0; tries < 8; tries++) { xs[i] = rnd(20, 220); bool ok = true; for (int j = 0; j < i; j++) if (fabsf(xs[i] - xs[j]) < 34) ok = false; if (ok) break; }
      spawnObj(xs[i], rnd(0, 2) ? 0 : 1);
    }
  } else if (r < 58) spawnObj(rnd(24, 216), 2);          // rocher
  else if (r < 85) spawnObj(rnd(50, 190), 3);            // porte
}

static int8_t SN[256];                                   // table de sinus (neige)
static void reset() {
  sx = SCR_W / 2; sv = 0; speed = 1.8f * dif(0.88f, 1.0f, 1.1f); lives = difi(5, 3, 2); invul = 0; combo = 0; gates = 0; score = 0; bonus = 0; dist = 0; steps = 0; slowT = 0; spawnAcc = 0; nTrk = 0; endT = 0; missT = 0;
  for (auto &o : objs) o.on = false;
  for (auto &p : pops) p.t = 0;
  for (int i = 0; i < 14; i++) deco[i] = {(float)((i & 1) ? SCR_W - 4 + (int)rnd(0, 8) : 2 - (int)rnd(0, 8)), (float)(i * 13 + rnd(0, 8)), (uint8_t)rnd(0, 1)};
}
void begin() {
  pr.begin(dns("ski"), false); best = pr.getInt("best", 0);
  tilt::load(); px16::init(); for (int i = 0; i < 256; i++) SN[i] = (int8_t)(sinf(i * 6.2831853f / 256) * 64);
  reset(); state = TITLE; last = 0; acc = 0;
}

static void gameOver() {
  state = OVER; endT = 0;
  trophy::record(trophy::T_SLALOM, score); if (score > best) { best = score; pr.putInt("best", best); }
  sfx(300, 120); sfx(120, 320, false);
}
static void crash() {
  if (--lives <= 0) { gameOver(); return; }
  invul = 80; slowT = 120; combo = 0; speed = 1.4f; sv = 0;
  sfx(180, 90); sfx(100, 140, false); pop(sx, SKY - 14, L("OUCH!","AIE !"), rgb(230, 70, 60));
}

static void step() {
  animT++;
  for (auto &p : pops) if (p.t > 0) { p.t--; p.y -= 0.6f; }
  if (state == TITLE || state == PAUSED) return;
  if (state == OVER) { endT++; }
  if (state == PLAY || state == READY || state == OVER) {
    if (state != OVER) {
      tilt::update();
      float t = ctrl::x(); if (fabsf(t) < 0.07f) t = 0; else t = t > 0 ? t - 0.07f : t + 0.07f;
      sv += (t * 4.0f - sv) * 0.22f;
      sx = clampf(sx + sv, 10, SCR_W - 10);
    }
  }
  float sp = (state == PLAY) ? speed : speed * 0.9f;
  if (state == OVER) { speed *= 0.96f; sp = speed; }
  // defilement du decor
  scroll += sp;
  for (auto &d : deco) { d.y -= sp; if (d.y < -26) { d.y = SCR_H + 46 + rnd(0, 10); d.x = (rnd(0, 1)) ? SCR_W - 4 + (int)rnd(0, 8) : 2 - (int)rnd(0, 8); d.s = rnd(0, 1); } }
  for (int i = 0; i < nTrk; i++) trk[i].y -= sp;
  while (nTrk > 0 && trk[0].y < -4) { memmove(&trk[0], &trk[1], sizeof(Track) * (nTrk - 1)); nTrk--; }
  if (state != OVER && nTrk < 48 && !(invul > 0 && (animT & 2))) trk[nTrk++] = {sx - 3, sx + 3, (float)SKY + 9};
  for (auto &o : objs) if (o.on) { o.y -= sp; if (o.y < -26) o.on = false; }
  if (state != PLAY) return;
  // ----- PLAY -----
  steps++;
  float dm_ = dif(0.88f, 1.0f, 1.1f); float base = (1.8f + steps * 0.0009f) * dm_; if (base > 4.3f * dm_) base = 4.3f * dm_;
  if (slowT > 0) { slowT--; base = base * 0.6f; }
  speed += (base - speed) * 0.04f;
  dist += speed; score = (uint32_t)(dist / 9.0f) + bonus;
  spawnAcc += speed;
  float spacing = 42 - speed * 2.2f;
  if (spawnAcc >= spacing) { spawnAcc -= spacing; spawnRow(); }
  if (invul > 0) invul--;
  if (missT > 0) missT--;
  for (auto &o : objs) if (o.on) {
    float cy = SKY + 8;
    if (o.type == 3) {
      if (!o.scored && o.y <= cy) {
        o.scored = true;
        if (fabsf(sx - o.x) < GATE_HALF - 3) { combo++; gates++; int pts = 20 + (combo > 6 ? 6 : combo) * 5; char b[16]; snprintf(b, sizeof b, "+%d", pts); bonus += pts; pop(sx, SKY - 14, b, rgb(70, 190, 70)); sfx(1100 + (combo > 6 ? 6 : combo) * 90, 40); sfx(1500 + (combo > 6 ? 6 : combo) * 90, 50, false); }
        else { combo = 0; missT = 40; pop(sx, SKY - 14, L("MISS","RATE"), rgb(230, 120, 40)); sfx(260, 80); }
      }
      continue;
    }
    if (invul > 0) continue;
    float dx = fabsf(sx - o.x), dy = fabsf(cy - o.y);
    bool hit = false;
    if (o.type == 0) hit = dx < 9 && dy < 6;
    else if (o.type == 1) hit = dx < 8 && dy < 5;
    else hit = dx < 11 && dy < 6;
    if (hit) { o.on = false; crash(); if (state != PLAY) return; break; }
  }
}

// ---------------------------------------------------------------------------
// dessin (remaster 16 bits, planche : tools/art/arcade4.py)
using namespace px16;
static const Sheet ART = {skiart::SPR, skiart::BLOB};
static void drawSnow() {                       // congeres douces tramees + cristaux, ancrees au sol
  int off = (int)scroll;
  for (int y = 0; y < SCR_H; y++) {
    uint32_t wy = (uint32_t)(y + off); uint8_t* row = fb + y * 240; const uint8_t* by = BAYER[wy & 3];
    // phases en 1/256 de tour * 256 : x*0,045+y*0,05 ; y*0,11-x*0,018 ; x*0,12
    uint32_t p1 = wy * 522, p2 = wy * 1147, p3 = 0;
    for (int x = 0; x < 240; x += 4, p1 += 469 * 4, p2 -= 188 * 4, p3 += 1252 * 4) {                             // relief calcule par blocs de 4 pixels
      int n = SN[(p1 >> 8) & 255] + SN[(p2 >> 8) & 255] * 4 / 5 + SN[(p3 >> 8) & 255] / 2;                     // unite : 64 = 1,0
      if (n >= -26) { memset(row + x, CWH, 4); continue; }
      for (int k = 0; k < 4; k++) { int d = by[k]; uint8_t v = (n + 64) * 16 <= d * 38 + 19 ? IS + 4 : CWH; if (n < -112 + d * 2) v = ((k + wy) & 1) ? IS + 3 : IS + 4; row[x + k] = v; }
    }
    uint32_t h = hsh((int)(wy & 1023), 9, 6); if (h & 1) row[(h >> 3) % 240] = IB + 3;
  }
}
static void groundShade(int cx, int cy, int w) {
  float iw = 1.0f / ((w + 3) * (w + 3));
  for (int y = -3; y <= 3; y++) for (int x = -w; x < w + 3; x++) if (x * x * iw + y * y / 11.5f < 1) pset(cx + 3 + x, cy + y, ((x + y) & 1) ? IS + 3 : IB + 4);
}
static void put(uint8_t id, int x, int y) { blit(ART, id, x - skiart::SPR[id].w / 2, y + 3 - skiart::SPR[id].h); }
static void drawThing(int type, int x, int y) {
  if (type == 3) {
    int k = (animT / 8) % 5;
    for (int i = x - 21; i < x + 22; i += 5) { pset(i, y, IT + 3); pset(i + 1, y, IT + 3); }
    blit(ART, (uint8_t)(skiart::S_RED0 + k), x - 25, y - 21); blit(ART, (uint8_t)(skiart::S_BLUE0 + k), x + 11, y - 21);
  } else if (type == 2) { groundShade(x, y, 10); put(skiart::S_ROCK, x, y); }
  else { groundShade(x, y, type ? 7 : 10); put(type ? skiart::S_PINE2 : skiart::S_PINE, x, y); }
}
static void drawSkier(int x, float lean) {
  groundShade(x, SKY + 10, 5);
  blit(ART, lean < -0.25f ? skiart::S_SKIL : lean > 0.25f ? skiart::S_SKIR : skiart::S_SKI, x - 13, SKY - 11);
  if (state == PLAY && fabsf(lean) > 0.25f) for (int i = 0; i < 10; i++) { uint32_t h = hsh(i, animT / 3, 8); pset(x - (int)(lean * (6 + h % 9)) + (int)(h % 5) - 2, SKY + 8 - (int)((h >> 4) % 10), i & 1 ? IB + 4 : IS + 3); }   // neige soulevee
}

static void render() {
  if (!fb) { canvas.fillScreen(P_B); return; }
  drawSnow();
  for (int i = 1; i < nTrk; i++) {             // traces
    int y0 = (int)trk[i - 1].y, y1 = (int)trk[i].y, m = y1 > y0 ? y1 - y0 : 1;
    for (int y = y0; y <= y1; y++) { int xl = (int)(trk[i - 1].xl + (trk[i].xl - trk[i - 1].xl) * (y - y0) / m); pset(xl - 1, y, IS + 3); pset(xl, y, IB + 4); pset(xl + 6, y, IS + 3); pset(xl + 7, y, IB + 4); }
  }
  // objets + sapins des bords, tries par y (les plus hauts d'abord = derriere)
  struct It { int16_t x, y; uint8_t t; } it[36]; int n = 0;
  for (auto &o : objs) if (o.on) it[n++] = {(int16_t)o.x, (int16_t)o.y, o.type};
  for (auto &d : deco) it[n++] = {(int16_t)d.x, (int16_t)d.y, d.s};
  if (state != TITLE && (invul == 0 || (animT & 4))) it[n++] = {(int16_t)sx, (int16_t)(SKY + 9), 9};
  for (int i = 1; i < n; i++) { It k = it[i]; int j = i - 1; while (j >= 0 && it[j].y > k.y) { it[j + 1] = it[j]; j--; } it[j + 1] = k; }
  for (int k = 0; k < n; k++) { if (it[k].t == 9) drawSkier(it[k].x, sv / 4.0f); else drawThing(it[k].t, it[k].x, it[k].y); }
  for (int i = 0; i < 22; i++) { uint32_t h = hsh(i, 3, 41); int x = ((int)(h % 240) + (int)(6 * sinf(animT * 0.04f + i)) + 240) % 240; pset(x, (int)(((h >> 4) + animT * (1 + (i & 1)) / 2) % SCR_H), i & 1 ? IB + 3 : IB + 4); }   // flocons
  char b[32];
  if (state != TITLE) {
    snprintf(b, sizeof b, "%lu", (unsigned long)score); plate(2, 2, (int)strlen(b) * 4 + 9, 13); text(b, 7, 6, CWH);
    if (combo >= 2) { snprintf(b, sizeof b, "X%d", combo); plate(2, 17, (int)strlen(b) * 4 + 9, 13); text(b, 7, 21, CGD); }
    int w = lives * 10 + 5; plate(SCR_W - 2 - w, 2, w, 13); for (int i = 0; i < lives; i++) blit(ART, skiart::S_HEART, SCR_W - 13 - i * 10, 5);
  }
  convert();
  for (auto &p : pops) if (p.t > 0) ui::popText((int)p.x, (int)p.y, p.s, p.col);
  if (state == TITLE) {
    canvas.fillRoundRect(40, 30, 160, 58, 8, PAL[CBK]); canvas.fillRoundRect(42, 32, 156, 54, 7, PAL[IB + 1]); canvas.drawRoundRect(43, 33, 154, 52, 6, PAL[IB + 3]);
    txtO("SLALOM", SCR_W / 2, 37, &fonts::Font4, PAL[CWH], PAL[IB], textdatum_t::top_center, 1.2f);
    if (best > 0) { snprintf(b, sizeof b, L("best %lu","record %lu"), (unsigned long)best); txtO(b, SCR_W / 2, 67, &fonts::Font2, PAL[CWH], PAL[CBK], textdatum_t::top_center); }
    else if ((animT / 25) & 1) txtO(L("PRESS A", "APPUIE SUR A"), SCR_W / 2, 71, &fonts::Font0, PAL[CWH], PAL[CBK], textdatum_t::top_center);
  }
  if (state == PAUSED) ui::pause();
  if (state == OVER) ui::gameOver(L("FINISHED!", "TERMINE !"), score, best, (score) > 0 && (uint32_t)(score) >= (uint32_t)(best));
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
    default: break;
  }
  while (acc >= STEP_US) { step(); acc -= STEP_US; }
  render();
  bgm::run(12, state == PLAY);
  present(0, 0);
}

void icon(int x, int y) {                       // secours : le menu affiche l'icone de icons_art.h
  canvas.fillRoundRect(x, y, 64, 64, 6, PAL[CWH]); blitSkin(ART, skiart::S_SKI, x + 19, y + 18, true); blitSkin(ART, skiart::S_RED0, x + 3, y + 34, true); blitSkin(ART, skiart::S_BLUE0, x + 46, y + 34, true);
}

}  // namespace ski
