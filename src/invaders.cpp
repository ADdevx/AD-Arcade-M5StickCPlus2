// ============================================================================
//  INVADERS - M5 a l'horizontale : pencher = deplacer le canon ; M5 (A) = tirer
//  B (cote) = recalibrer (ecran titre) ; HAUT (PWR) = pause
// ============================================================================
#include "common.h"
#include "invaders_art.h"

namespace invaders {

static const uint32_t STEP_US = 20000;
static const int ACOLS = 8, AROWS = 4, APX = 22, APY = 15, AW = 16, AH = 14;
static const int SHIP_Y = 117, HUD_H = 14, GROUND_Y = 131;
enum State { TITLE, READY, PLAY, PAUSED, WAVEUP, OVER };
static State state = TITLE;
static Preferences pr;
static uint32_t last = 0, acc = 0;

// rangees : guepe, scarabee, scarabee, meduse (art : tools/art/invaders.py)
static const uint8_t ROWTYPE[AROWS] = {0, 1, 1, 2};
static const int ROWPTS[AROWS] = {30, 20, 20, 10};

static uint8_t alive[AROWS][ACOLS]; static int nAlive = 0;
static float gx, gy; static int dir = 1, moveT = 0, frame = 0, noteI = 0;
static float padX = 120, padV = 0;
static int lives = 3, wave = 1, invul = 0, endT = 0, animT = 0;
static uint32_t score = 0, best = 0;
static bool pb = false; static float pbx, pby;
struct Bomb { float x, y; bool on; }; static Bomb bombs[3]; static int bombT = 60;
struct Boom { float x, y; int t; }; static Boom booms[8];
static bool ufoOn = false; static float ufoX; static int ufoDir = 1, ufoT = 900, ufoPts = 50;
static uint8_t shield[3][5][12];
static const int SH_X[3] = {36, 108, 180}, SH_Y = 99;
static const char* SHAPE[5] = {"011111111110", "111111111111", "111111111111", "111100001111", "111000000111"};

static void boom(float x, float y) { for (auto &b : booms) if (b.t <= 0) { b = {x, y, 14}; return; } }
static void resetShields() { for (int s = 0; s < 3; s++) for (int r = 0; r < 5; r++) for (int c = 0; c < 12; c++) shield[s][r][c] = SHAPE[r][c] == '1'; }

static void startWave() {
  gx = 20; gy = 20 + (wave > 5 ? 4 : wave - 1) * 6; dir = 1; moveT = 0; frame = 0;
  memset(alive, 1, sizeof alive); nAlive = AROWS * ACOLS;
  for (auto &b : bombs) b.on = false;
  pb = false; for (auto &b : booms) b.t = 0;
  bombT = 60; resetShields();
}
static void reset() {
  lives = difi(5, 3, 2); wave = 1; score = 0; padX = SCR_W / 2; padV = 0; invul = 0; animT = 0; endT = 0;
  ufoOn = false; ufoT = rnd(700, 1200);
  startWave();
}
void begin() {
  pr.begin(dns("invaders"), false); best = pr.getInt("best", 0);
  tilt::load(); px16::init();
  reset(); state = TITLE; last = 0; acc = 0;
}

static void gameOver() {
  state = OVER; endT = 0;
  trophy::record(trophy::T_INVADERS, score); if (score > best) { best = score; pr.putInt("best", best); }
  sfx(300, 120); sfx(120, 320, false);
}
static void playerHit() {
  boom(padX, SHIP_Y + 3); boom(padX - 7, SHIP_Y); boom(padX + 7, SHIP_Y);
  for (auto &b : bombs) b.on = false;
  sfx(220, 120); sfx(110, 220, false);
  if (--lives <= 0) { gameOver(); return; }
  invul = 100;
}

// un projectile au point (px,py) touche-t-il un bouclier ? (et le ronge)
static bool shieldHit(float px, float py) {
  for (int s = 0; s < 3; s++) {
    int lx = (int)px - SH_X[s], ly = (int)py - SH_Y;
    if (lx < 0 || lx >= 24 || ly < 0 || ly >= 10) continue;
    int cx = lx / 2, cy = ly / 2;
    if (!shield[s][cy][cx]) continue;
    shield[s][cy][cx] = 0;
    for (int k = 0; k < 3; k++) { int nx = cx + (int)rnd(0, 2) - 1, ny = cy + (int)rnd(0, 2) - 1; if (nx >= 0 && nx < 12 && ny >= 0 && ny < 5) shield[s][ny][nx] = 0; }
    return true;
  }
  return false;
}
static void eatShields() {            // les envahisseurs qui descendent detruisent les boucliers
  for (int r = 0; r < AROWS; r++) for (int c = 0; c < ACOLS; c++) if (alive[r][c]) {
    int ax = (int)gx + c * APX, ay = (int)gy + r * APY;
    for (int s = 0; s < 3; s++) {
      if (ax + AW < SH_X[s] || ax > SH_X[s] + 24 || ay + AH < SH_Y || ay > SH_Y + 10) continue;
      for (int cy = 0; cy < 5; cy++) for (int cx = 0; cx < 12; cx++) {
        int px = SH_X[s] + cx * 2, py = SH_Y + cy * 2;
        if (px + 2 > ax && px < ax + AW && py + 2 > ay && py < ay + AH) shield[s][cy][cx] = 0;
      }
    }
  }
}

static int interval() { int v = 2 + (int)(nAlive * dif(0.75f, 0.55f, 0.45f)) - (wave - 1) * 2; return v < 2 ? 2 : v; }
static void moveAliens() {
  int minC = ACOLS, maxC = -1, maxR = -1;
  for (int r = 0; r < AROWS; r++) for (int c = 0; c < ACOLS; c++) if (alive[r][c]) { if (c < minC) minC = c; if (c > maxC) maxC = c; if (r > maxR) maxR = r; }
  if (maxC < 0) return;
  float left = gx + minC * APX, right = gx + maxC * APX + AW;
  bool edge = (dir > 0 && right + 3 > SCR_W - 3) || (dir < 0 && left - 3 < 3);
  if (edge) { gy += 6; dir = -dir; } else gx += dir * 3;
  frame ^= 1;
  static const int NOTES[4] = {131, 117, 104, 98};
  sfx(NOTES[noteI++ & 3], 45);
  eatShields();
  if (gy + maxR * APY + AH >= SHIP_Y - 1) { boom(padX, SHIP_Y + 3); gameOver(); }
}

static void spawnBomb() {
  int cols[ACOLS], n = 0;
  for (int c = 0; c < ACOLS; c++) for (int r = 0; r < AROWS; r++) if (alive[r][c]) { cols[n++] = c; break; }
  if (!n) return;
  int c = cols[rnd(0, n - 1)], rr = 0;
  for (int r = AROWS - 1; r >= 0; r--) if (alive[r][c]) { rr = r; break; }
  for (auto &b : bombs) if (!b.on) { b = {gx + c * APX + AW / 2.f, gy + rr * APY + AH, true}; return; }
}

static void step() {
  animT++;
  for (auto &b : booms) if (b.t > 0) b.t--;
  if (state == TITLE || state == PAUSED) return;
  if (state == OVER) { endT++; return; }
  // vague suivante apres 1,6 s (ligne perdue en v1.8.0 : le jeu restait bloque sur "WAVE CLEAR!" ; le message est dessine par render)
  if (state == WAVEUP) { if (++endT > 80) { wave++; startWave(); state = PLAY; sfx(660, 40); } return; }
  tilt::update();
  float t = ctrl::x(); if (fabsf(t) < 0.07f) t = 0; else t = t > 0 ? t - 0.07f : t + 0.07f;
  padV += (t * 4.8f - padV) * 0.3f;
  padX = clampf(padX + padV, 10, SCR_W - 10);
  // ----- PLAY -----
  if (invul > 0) invul--;
  if (++moveT >= interval()) { moveT = 0; moveAliens(); if (state != PLAY) return; }
  if (--bombT <= 0) { spawnBomb(); int v = (int)(rnd(30, 70) * dif(1.4f, 1.0f, 0.75f)) - wave * 4; int mn = difi(18, 14, 10); bombT = v < mn ? mn : v; }
  // ovni
  if (ufoOn) {
    ufoX += ufoDir * 1.2f; if ((animT & 7) == 0) sfx(900 + (animT & 8) * 20, 20);
    if (ufoX < -20 || ufoX > SCR_W + 4) { ufoOn = false; ufoT = rnd(800, 1500); }
  } else if (--ufoT <= 0) { ufoOn = true; ufoDir = rnd(0, 1) ? 1 : -1; ufoX = ufoDir > 0 ? -18 : SCR_W + 2; ufoPts = 50 * (int)rnd(1, 3); }
  // tir du joueur
  if (pb) {
    pby -= 6;
    bool done = false;
    if (pby < HUD_H) done = true;
    if (!done && ufoOn && pbx >= ufoX && pbx <= ufoX + 16 && pby >= 15 && pby <= 24) { score += ufoPts; boom(ufoX + 8, 19); ufoOn = false; ufoT = rnd(800, 1500); sfx(1400, 60); sfx(1900, 90, false); done = true; }
    for (int r = 0; r < AROWS && !done; r++) for (int c = 0; c < ACOLS && !done; c++) if (alive[r][c]) {
      float ax = gx + c * APX, ay = gy + r * APY;
      if (pbx >= ax && pbx <= ax + AW && pby >= ay && pby <= ay + AH) {
        alive[r][c] = 0; nAlive--; score += ROWPTS[r]; boom(ax + AW / 2, ay + AH / 2); sfx(600, 30); sfx(300, 50, false); done = true;
      }
    }
    if (!done && shieldHit(pbx, pby)) done = true;
    if (done) pb = false;
  }
  // bombes
  for (auto &b : bombs) if (b.on) {
    b.y += 1.7f + wave * 0.12f;
    if (b.y > GROUND_Y) { b.on = false; continue; }
    if (shieldHit(b.x, b.y + 3)) { b.on = false; continue; }
    if (!invul && b.y + 4 >= SHIP_Y && b.y <= SHIP_Y + 8 && fabsf(b.x - padX) < 8) { b.on = false; playerHit(); if (state != PLAY) return; }
  }
  if (nAlive <= 0) { state = WAVEUP; endT = 0; pb = false; sfx(988, 80); sfx(1318, 80, false); sfx(1760, 160, false); }
}

// ---------------------------------------------------------------------------- dessin (remaster 16 bits)
using namespace px16;
static const Sheet ART = {invart::SPR, invart::BLOB};

static void backdrop() {                       // fond exporte + etoiles qui scintillent + fenetres du village qui s'eteignent
  bg(invart::BG);
  int tw = animT / 14;
  for (int i = 0; i < 46; i += 3) if ((tw + i) % 11 == 0) {
    uint32_t h = hsh(i, 17, 9); int x = h % SCR_W, y = 15 + (int)((h >> 6) % 62);
    if (x > 178 && y > 24 && y < 68) continue;                                  // pas devant la lune
    pset(x, y, CWH); pset(x + 1, y, IB + 2); pset(x - 1, y, IB + 2); pset(x, y + 1, IB + 2); pset(x, y - 1, IB + 2);
  }
  for (int i = 0; i < 11; i++) if (((i * 7 + animT / 90) % 5) == 0) {
    int x = 6 + i * 22 + (int)(hsh(i, 5, 5) % 7) + 3, y = 118 - (6 + (int)(hsh(i, 6, 5) % 6)) + 3;
    pset(x, y, CBK); pset(x + 1, y, CBK); pset(x, y + 1, CBK); pset(x + 1, y + 1, CBK);
  }
}
static bool sh(int s, int x, int y) { return x >= 0 && x < 24 && y >= 0 && y < 10 && shield[s][y / 2][x / 2]; }
static void drawShield(int s) {                // muret moussu, le bord casse passe a l'ombre
  for (int y = 0; y < 10; y++) for (int x = 0; x < 24; x++) if (sh(s, x, y)) {
    bool joint = y % 4 == 3 || (x + (y / 4) * 3) % 7 == 6;
    uint8_t v = joint ? IS + 1 : (hsh(x, y, 4) % 5 == 0 ? IS + 3 : IS + 2);
    if (y == 0) v = hsh(x, 1, 2) % 3 ? IF_ + 3 : IS + 4;
    if (y == 1 && hsh(x, 1, 2) % 3 == 1) v = IF_ + 2;
    if (y > 0 && (!sh(s, x + 1, y) || !sh(s, x, y + 1))) v = IS;
    pset(SH_X[s] + x, SH_Y + y, v);
  }
}
static void drawAlien(int type, int fr, int x, int y) { blit(ART, (uint8_t)(invart::S_WASP0 + type * 2 + fr), x, y); }

static void render() {
  if (!fb) { canvas.fillScreen(P_K); return; }
  backdrop();
  char b[32];
  if (state == TITLE) {
    for (int t = 0; t < 3; t++) {              // parade des envahisseurs avec leurs points
      int x = 46 + t * 58, y = 62 + (int)(sinf(animT * 0.06f + t) * 2.5f);
      drawAlien(t, (animT / 20) & 1, x, y);
      snprintf(b, sizeof b, "%d", t == 0 ? 30 : t == 1 ? 20 : 10); text(b, x + 20, y + 5, CGD);
    }
    blit(ART, (uint8_t)(invart::S_SAUCER0 + ((animT / 10) & 1)), (int)(animT * 0.8f) % 290 - 25, 14);
    convert(); blitSkin(ART, invart::S_CANNON, SCR_W / 2 - 10, SHIP_Y - 2);
    txtO("INVADERS", SCR_W / 2, 26, &fonts::Font4, PAL[CGD], PAL[CBK], textdatum_t::top_center, 1.3f);
    if (best > 0) { snprintf(b, sizeof b, L("best %lu","record %lu"), (unsigned long)best); txtO(b, SCR_W / 2, 86, &fonts::Font2, PAL[CWH], PAL[CBK], textdatum_t::top_center); }
    else if ((animT / 25) & 1) txtO(L("PRESS A", "APPUIE SUR A"), SCR_W / 2, 88, &fonts::Font0, PAL[CWH], PAL[CBK], textdatum_t::top_center);
    return;
  }
  for (int s = 0; s < 3; s++) drawShield(s);
  for (int r = 0; r < AROWS; r++) for (int c = 0; c < ACOLS; c++) if (alive[r][c]) drawAlien(ROWTYPE[r], frame, (int)gx + c * APX, (int)gy + r * APY);
  if (ufoOn) blit(ART, (uint8_t)(invart::S_SAUCER0 + ((animT / 6) & 1)), (int)ufoX - 2, 14);
  if (pb) { int x = (int)pbx, y = (int)pby - 2;                                   // tir : eclair bleu
    for (int j = 0; j < 8; j++) { pset(x, y + j, j < 5 ? CWH : IB + 4); pset(x + 1, y + j, j < 6 ? IB + 4 : IB + 2); }
    for (int j = 1; j < 8; j += 2) { pset(x - 1, y + j, IB + 2); pset(x + 2, y + j, IB + 2); } }
  for (auto &q : bombs) if (q.on) for (int j = 0; j < 8; j++) {                    // bombes : acide qui ondule
    int o = ((j + animT / 2) / 2) & 1, x = (int)q.x + o, y = (int)q.y - 3 + j;
    pset(x - 1, y, IG); pset(x + 2, y, IG); pset(x, y, j > 4 ? IG + 4 : IG + 3); pset(x + 1, y, j > 4 ? IG + 3 : IG + 2); }
  // bandeau
  snprintf(b, sizeof b, "%lu", (unsigned long)score); text(b, 5, 3, CWH);
  snprintf(b, sizeof b, L("WAVE %d","VAGUE %d"), wave); text(b, SCR_W / 2 - (int)strlen(b) * 2, 3, CGD);
  for (int i = 0; i < lives - (state == OVER ? 0 : 1); i++) blitHalf(ART, invart::S_CANNON, SCR_W - 14 - i * 14, 3);
  bool front = false; for (auto &q : booms) if (q.t > 0 && q.y > SHIP_Y - 4) front = true;
  if (!front) for (auto &q : booms) if (q.t > 0) blit(ART, (uint8_t)(invart::S_BURST0 + (14 - q.t) / 3), (int)q.x - 16, (int)q.y - 16);
  convert();
  if (state != OVER && (invul == 0 || (animT & 4))) blitSkin(ART, invart::S_CANNON, (int)padX - 10, SHIP_Y - 2);
  if (front) for (auto &q : booms) if (q.t > 0) blitSkin(ART, (uint8_t)(invart::S_BURST0 + (14 - q.t) / 3), (int)q.x - 16, (int)q.y - 16, true);   // le canon explose : devant lui
  if (state == PAUSED) ui::pause();
  if (state == WAVEUP) ui::notice(L("WAVE CLEAR!", "VAGUE REUSSIE !"), L("GET READY", "PREPARE-TOI"), nullptr, P_S);
  if (state == OVER) ui::gameOver("GAME OVER", score, best, score > 0 && score >= best);
}

void loop() {
  uint32_t now = micros();
  if (last == 0) last = now;
  acc += now - last; last = now; if (acc > 100000) acc = 100000;
  bool a = M5.BtnA.wasPressed(), p = BTN_PWR.wasPressed();
  switch (state) {
    case TITLE: if (a) { reset(); state = PLAY; sfx(660, 40); } break;
        case PLAY:
      if (p) { state = PAUSED; sfx(440, 50); }
      else if ((a || g_btnCtrl) && !pb) {                              // mode boutons : tir automatique
       pb = true; pbx = padX; pby = SHIP_Y - 3; sfx(1500, 20); sfx(900, 30, false); }
      break;
    case PAUSED: if (p || a) { state = PLAY; sfx(660, 50); } break;
    case WAVEUP: break;
    case OVER: if (a && endT > 40) { reset(); state = PLAY; sfx(660, 40); } break;
    default: break;
  }
  while (acc >= STEP_US) { step(); acc -= STEP_US; }
  render();
  bgm::run(11, state == PLAY);
  present(0, 0);
}

void icon(int x, int y) {                       // secours : le menu affiche l'icone de icons_art.h
  canvas.fillRoundRect(x, y, 64, 64, 6, PAL[IB]); canvas.fillRect(x + 2, y + 44, 60, 18, PAL[IT]);
  for (int r = 0; r < 2; r++) for (int c = 0; c < 3; c++) blitSkin(ART, (uint8_t)(invart::S_WASP0 + r * 4), x + 5 + c * 19, y + 6 + r * 17);
  blitSkin(ART, invart::S_CANNON, x + 22, y + 46);
}

}  // namespace invaders
