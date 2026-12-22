// ============================================================================
//  METEORES - M5 tenu a l'horizontale : pencher a droite / a gauche = le vaisseau suit
//  M5 (A) = jouer ; B (cote) = recalibrer ; HAUT (PWR) = pause
// ============================================================================
#include "common.h"
#include "meteors_art.h"

namespace space {

static const uint32_t STEP_US = 20000;
static const int SHIP_Y = 116;
enum State { TITLE, READY, PLAY, PAUSED, OVER };
static State state = TITLE;
static Preferences pr;
static uint32_t last = 0, acc = 0;
static float shipX = 120, shipV = 0;
static int lives = 3, invul = 0, overT = 0, animT = 0;
static uint32_t score = 0, best = 0;
static float speedMul = 1.0f; static int spawnT = 0;
struct Met { float x, y, vx, vy, r, ang, spin; uint8_t shape[8]; bool on; };
static Met mets[10];
struct Star { float x, y, v; };
static Star stars[36];
struct Spark { float x, y, vx, vy; int life; };
static Spark sparks[24];

static void spark(float x, float y, int n) {
  for (int i = 0; i < n; i++) for (auto &s : sparks) if (s.life <= 0) { float a = rnd(0, 628) / 100.f, v = rnd(5, 25) / 10.f; s = {x, y, cosf(a) * v, sinf(a) * v, (int)rnd(10, 26)}; break; }
}
static void reset() {
  shipX = SCR_W / 2; shipV = 0; lives = difi(5, 3, 2); invul = 0; score = 0; speedMul = dif(0.8f, 1.0f, 1.25f); spawnT = 30; animT = 0; overT = 0;
  for (auto &m : mets) m.on = false;
  for (auto &s : sparks) s.life = 0;
}
void begin() {
  pr.begin(dns("space"), false); best = pr.getInt("best", 0);
  tilt::load(); px16::init();
  for (auto &s : stars) s = {(float)rnd(0, SCR_W), (float)rnd(0, SCR_H), rnd(4, 20) / 10.f};
  reset(); state = TITLE; last = 0; acc = 0;
}

static void spawn() {
  for (auto &m : mets) if (!m.on) {
    m.on = true; m.r = rnd(5, 14); m.x = rnd(m.r, SCR_W - m.r); m.y = -m.r - 2;
    m.vy = (rnd(10, 22) / 10.f) * speedMul; m.vx = ((int)rnd(0, 20) - 10) / 20.f;
    m.ang = 0; m.spin = ((int)rnd(0, 20) - 10) / 100.f;
    for (int i = 0; i < 8; i++) m.shape[i] = rnd(72, 100);
    return;
  }
}
static void gameOver() {
  state = OVER; overT = 0;
  trophy::record(trophy::T_METEORS, score / 10); if (score / 10 > best) { best = score / 10; pr.putInt("best", best); }
  sfx(300, 120); sfx(120, 300, false);
}

static void step() {
  animT++;
  // defilement des etoiles (perdu en v1.8.0) ; esp_random et pas rnd : le decor ne doit pas decaler le hasard du defi du jour
  for (auto &s : stars) { s.y += s.v * (state == PLAY ? 1.f + speedMul * 0.4f : 1.f); if (s.y > SCR_H) { s.y = 0; s.x = (float)(esp_random() % SCR_W); } }
  for (auto &p : sparks) if (p.life > 0) { p.x += p.vx; p.y += p.vy; p.life--; }
  if (state == TITLE) return;
  if (state == OVER) { overT++; for (auto &m : mets) if (m.on) { m.y += m.vy; m.ang += m.spin; if (m.y > SCR_H + 20) m.on = false; } return; }
  tilt::update();
  float t = ctrl::x(); if (fabsf(t) < 0.08f) t = 0; else t = t > 0 ? t - 0.08f : t + 0.08f;
  float target = t * 5.0f;
  shipV += (target - shipV) * 0.25f;
  shipX += shipV; shipX = clampf(shipX, 9, SCR_W - 9);
  // PLAY
  score++;
  speedMul = dif(0.8f, 1.0f, 1.25f) + score / 1500.f; if (speedMul > 2.6f) speedMul = 2.6f;
  if (--spawnT <= 0) { spawn(); spawnT = (int)(rnd(18, 42) / (0.6f + speedMul * 0.4f)); if (spawnT < 6) spawnT = 6; }
  if (invul > 0) invul--;
  for (auto &m : mets) if (m.on) {
    m.x += m.vx; m.y += m.vy; m.ang += m.spin;
    if (m.y > SCR_H + m.r + 2) { m.on = false; continue; }
    float dx = m.x - shipX, dy = m.y - (SHIP_Y + 1);
    float rr = m.r * 0.82f + 5.0f;
    if (!invul && dx * dx + dy * dy < rr * rr) {
      m.on = false; spark(m.x, m.y, 14); spark(shipX, SHIP_Y, 10);
      if (--lives <= 0) { gameOver(); return; }
      invul = 80; sfx(200, 100); sfx(110, 140, false);
    }
  }
}

// ---------------------------------------------------------------------------- dessin (remaster 16 bits, art : tools/art/meteors.py)
using namespace px16;
static const Sheet ART = {metart::SPR, metart::BLOB};

static void drawTail(const Met &m) {           // trainee de feu tramee, ligne par ligne derriere la roche
  float R = m.r, Ln = R * 3.1f, dx = -m.vx / (m.vy > 0.2f ? m.vy : 0.2f); int n = (int)Ln;
  for (int u = 0; u <= n; u++) {
    float k = u / Ln, w = R * 0.95f * powf(1 - k, 0.75f) + sinf(u * 0.6f - animT * 0.9f) * 0.9f * k; if (w < 0.5f) w = 0.5f;
    float cx = m.x + dx * u; int y = (int)m.y - u; if (y < 0) break; if (y >= SCR_H) continue;
    int x0 = (int)(cx - w), x1 = (int)(cx + w); if (x0 < 0) x0 = 0; if (x1 > SCR_W - 1) x1 = SCR_W - 1;
    float base = (1 - k) * 1.25f - 0.225f, iw = 0.55f / w;
    for (int x = x0; x <= x1; x++) {
      float heat = base - fabsf(x - cx) * iw + (BAYER[y & 3][x & 3] + 0.5f) * (0.45f / 16);
      if (heat <= -0.12f) continue;
      fb[y * 240 + x] = heat > 0.95f ? CWH : heat > 0.68f ? CGD : heat > 0.42f ? IT + 3 : heat > 0.2f ? IT + 2 : heat > 0.02f ? IT + 1 : IT;
    }
  }
}
static void drawMeteor(const Met &m) {         // 10 tailles x 12 angles ; 3 roches (pierre, terre, fer)
  int R = (int)m.r; R = R < 5 ? 5 : R > 14 ? 14 : R;
  int a = (int)floorf(m.ang * (12 / 6.2831853f) + 0.5f) % 12; if (a < 0) a += 12;
  static const int MAT[3] = {IE, IS, IT};
  blit(ART, (uint8_t)(metart::S_ROCK5_0 + (R - 5) * 12 + a), (int)m.x - R - 3, (int)m.y - R - 3, IS, MAT[m.shape[0] % 3]);
}
static void drawShip(int x, int y, float bank, bool flame) {      // sur le canvas (ailes et nez aux couleurs du skin)
  if (flame) blitSkin(ART, (uint8_t)(metart::S_FLAME0 + ((animT / 2) & 3)), x - 3, y + 9, true);
  blitSkin(ART, bank < -0.25f ? metart::S_SHIPL : bank > 0.25f ? metart::S_SHIPR : metart::S_SHIP, x - 13, y - 13);
}
static void backdrop() {
  bg(metart::BG);
  for (auto &s : stars) {                      // 3 plans d'etoiles, derriere la planete
    int x = (int)s.x, y = (int)s.y; float px_ = x - 30, py_ = y - 112; if (px_ * px_ + py_ * py_ < 27 * 27) continue;
    if (s.v > 1.5f) { pset(x, y, CWH); pset(x, y - 1, IB + 3); pset(x, y - 2, IB + 2); pset(x, y - 3, IB + 1); }
    else pset(x, y, s.v > 0.9f ? IS + 3 : IS + 1);
  }
}
static void render() {
  if (!fb) { canvas.fillScreen(P_K); return; }
  backdrop();
  for (auto &m : mets) if (m.on) drawTail(m);
  for (auto &m : mets) if (m.on) drawMeteor(m);
  for (auto &p : sparks) if (p.life > 0) { uint8_t c = p.life > 18 ? CWH : p.life > 12 ? CGD : p.life > 6 ? IT + 3 : IT + 1; int x = (int)p.x, y = (int)p.y; pset(x, y, c); pset(x + 1, y, c); if (p.life > 8) { pset(x, y + 1, c); pset(x + 1, y + 1, c); } }
  char b[24];
  if (state == PLAY || state == PAUSED || state == READY) {
    snprintf(b, sizeof b, "%lu", (unsigned long)(score / 10));
    plate(2, 2, (int)strlen(b) * 4 + 9, 13); text(b, 7, 6, CWH);
    int w = lives * 14 + 5; plate(SCR_W - 2 - w, 2, w, 13);
    for (int i = 0; i < lives; i++) blitHalf(ART, metart::S_SHIP, SCR_W - 18 - i * 14, 2);
  }
  convert();
  if (state != OVER && state != TITLE && (invul == 0 || (animT & 4))) drawShip((int)shipX, SHIP_Y, shipV / 5.0f, true);
  if (state == TITLE) {
    drawShip(SCR_W / 2, 100, sinf(animT * 0.04f) * 0.6f, true);
    txtO(L("METEORS","METEORES"), SCR_W / 2, 12, &fonts::Font4, PAL[CGD], PAL[CBK], textdatum_t::top_center, 1.4f);
    if (best > 0) { snprintf(b, sizeof b, L("best %lu","record %lu"), (unsigned long)best); txtO(b, SCR_W / 2, 58, &fonts::Font2, PAL[CWH], PAL[CBK], textdatum_t::top_center); }
    else if ((animT / 25) & 1) txtO(L("PRESS A", "APPUIE SUR A"), SCR_W / 2, 60, &fonts::Font0, PAL[CWH], PAL[CBK], textdatum_t::top_center);
  }
  if (state == PAUSED) ui::pause();
  if (state == OVER) ui::gameOver(L("SHIP DESTROYED", "VAISSEAU DETRUIT"), (uint32_t)(score / 10), best, score / 10 > 0 && score / 10 >= best);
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
    case OVER: if (a && overT > 40) { reset(); state = PLAY; sfx(660, 40); } break;
    default: break;
  }
  while (acc >= STEP_US) { if (state != PAUSED) step(); acc -= STEP_US; }
  render();
  bgm::run(8, state == PLAY);
  present(0, 0);
}

void icon(int x, int y) {                       // secours : le menu affiche l'icone de icons_art.h
  canvas.fillRoundRect(x, y, 64, 64, 6, PAL[IB]);
  blitSkin(ART, metart::S_ROCK5_0 + 9 * 12, x + 24, y + 3); blitSkin(ART, metart::S_ROCK5_0 + 3 * 12, x + 4, y + 18); drawShip(x + 32, y + 46, 0, true);
}

void preview(int cx, int cy) { drawShip(cx, cy, sinf(millis() * 0.003f) * 0.6f, true); }
}  // namespace space
