// ============================================================================
//  TETRIS - champ 10x20, sac de 7, rotation SRS avec wall kicks, piece fantome,
//  2 pieces suivantes, delai de verrouillage, animation de lignes, niveaux, record.
//  Inclinaison gauche/droite = deplacer (repetition auto) ; incliner vers l'avant = chute douce
//  M5 (A) = rotation ; B (cote) = chute instantanee ; HAUT (PWR) = pause
// ============================================================================
#include "common.h"
#include "snake_art.h"                                       // palette 48 couleurs commune au remaster

namespace tetris {

static const uint32_t STEP_US = 20000;
static const int FW = 10, FH = 20, CS = 10, FX = 17, FY = 19;   // v1.10.0 : portrait 135 x 240 (appareil tenu debout)
enum State { TITLE, PLAY, CLEAR, PAUSED, OVER };
static State state = TITLE;
static Preferences pr;
static uint32_t last = 0, acc = 0;

// pieces : I O T S Z J L ; couleurs
static uint16_t PCOL[9];
static const int8_t BASE[7][4][2] = {
  {{0,1},{1,1},{2,1},{3,1}},   // I (boite 4)
  {{1,0},{2,0},{1,1},{2,1}},   // O
  {{1,0},{0,1},{1,1},{2,1}},   // T (boite 3)
  {{1,0},{2,0},{0,1},{1,1}},   // S
  {{0,0},{1,0},{1,1},{2,1}},   // Z
  {{0,0},{0,1},{1,1},{2,1}},   // J
  {{2,0},{0,1},{1,1},{2,1}},   // L
};
static const int BOX[7] = {4, 4, 3, 3, 3, 3, 3};
static int8_t SH[7][4][4][2];  // [piece][rotation][cell][x,y]
// wall kicks SRS (rotation horaire), convention du wiki (y vers le haut) ; on inverse y au moment de l'appliquer
static const int8_t KJ[4][5][2] = {
  {{0,0},{-1,0},{-1,1},{0,-2},{-1,-2}},
  {{0,0},{1,0},{1,-1},{0,2},{1,2}},
  {{0,0},{1,0},{1,1},{0,-2},{1,-2}},
  {{0,0},{-1,0},{-1,-1},{0,2},{-1,2}},
};
static const int8_t KI[4][5][2] = {
  {{0,0},{-2,0},{1,0},{-2,-1},{1,2}},
  {{0,0},{-1,0},{2,0},{-1,2},{2,-1}},
  {{0,0},{2,0},{-1,0},{2,1},{-1,-2}},
  {{0,0},{1,0},{-2,0},{1,-2},{-2,1}},
};

static uint8_t grid[FH][FW];
struct Piece { int t, r, x, y; };
static Piece cur;
static int bag[7], bagN = 0, nextq[3];
static int level = 1, lines = 0, combo = -1;
static uint32_t score = 0, best = 0;
static int gravT = 0, lockT = 0, lockResets = 0, dasT = 0, lastDir = 0;
static int clearT = 0, clearN = 0, clearRows[4], overT = 0, animT = 0, shake = 0, bannerT = 0, lvlT = 0;
static const char* banner = "";
static int appear = 0, hintT = 0;
// issue #36 : le bouton PWR du StickS3 n'est pas lisible (voir itest.cpp) -> autre jeu de commandes en mode boutons
static bool noPwr() { return M5.getBoard() == m5::board_t::board_M5StickS3; }
// issue #36 : M5Stack (ecran 320x240, boutons A B C en bas) : l'image portrait est affichee DEBOUT, l'appareil reste a plat
static bool up() { return bigUpright(); }
// rampe de palette de chaque piece (1..7 = I O T S Z J L, 8 = pierre de fin de partie)
static const uint8_t PR[9] = {7, 6, 3, 5, 0, 8, 7, 2, 7};
static inline uint8_t PI_(int k, int t) { return PR[k] * 5 + t; }

struct Part { float x, y, vx, vy; int life; uint16_t c; };   // c = indice de palette
static Part parts[48];

static void spark(float x, float y, uint16_t c, int n, float spd) {
  for (int i = 0; i < n; i++) for (auto &p : parts) if (p.life <= 0) {
    float a = rnd(0, 628) / 100.f, v = rnd(3, 10) / 10.f * spd;
    p = {x, y, cosf(a) * v, sinf(a) * v - 0.4f, (int)rnd(14, 30), c}; break;
  }
}

static const int GRAV[20] = {40, 36, 32, 28, 23, 19, 15, 11, 7, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2, 1};

static void buildShapes() {
  for (int t = 0; t < 7; t++) {
    for (int c = 0; c < 4; c++) { SH[t][0][c][0] = BASE[t][c][0]; SH[t][0][c][1] = BASE[t][c][1]; }
    for (int r = 1; r < 4; r++) for (int c = 0; c < 4; c++) {
      if (t == 1) { SH[t][r][c][0] = SH[t][0][c][0]; SH[t][r][c][1] = SH[t][0][c][1]; continue; }
      int x = SH[t][r - 1][c][0], y = SH[t][r - 1][c][1];
      SH[t][r][c][0] = BOX[t] - 1 - y; SH[t][r][c][1] = x;
    }
  }
  PCOL[1] = rgb(0, 215, 230); PCOL[2] = rgb(250, 212, 40); PCOL[3] = rgb(176, 76, 224); PCOL[4] = rgb(84, 212, 72);
  PCOL[5] = rgb(232, 62, 62); PCOL[6] = rgb(62, 104, 242); PCOL[7] = rgb(250, 142, 40); PCOL[8] = rgb(110, 116, 140);
}

static int pull() {
  if (bagN == 0) {
    for (int i = 0; i < 7; i++) bag[i] = i;
    for (int i = 6; i > 0; i--) { int j = rnd(0, i); int t = bag[i]; bag[i] = bag[j]; bag[j] = t; }
    bagN = 7;
  }
  return bag[--bagN];
}

static bool collide(int t, int r, int px, int py) {
  for (int c = 0; c < 4; c++) {
    int x = px + SH[t][r][c][0], y = py + SH[t][r][c][1];
    if (x < 0 || x >= FW || y >= FH) return true;
    if (y >= 0 && grid[y][x]) return true;
  }
  return false;
}
static bool grounded() { return collide(cur.t, cur.r, cur.x, cur.y + 1); }

static bool spawn() {
  cur.t = nextq[0]; nextq[0] = nextq[1]; nextq[1] = nextq[2]; nextq[2] = pull();
  cur.r = 0; cur.x = 3; cur.y = cur.t == 0 ? -1 : 0;
  gravT = 0; lockT = 0; lockResets = 0; appear = 6;
  return !collide(cur.t, cur.r, cur.x, cur.y);
}

static void reset() {
  memset(grid, 0, sizeof grid);
  bagN = 0; for (int i = 0; i < 3; i++) nextq[i] = pull();
  level = 1; lines = 0; score = 0; combo = -1; dasT = 0; lastDir = 0; clearT = 0; overT = 0; shake = 0; bannerT = 0; lvlT = 0;
  for (auto &p : parts) p.life = 0;
  spawn();
}

static void initArt();
void begin() {
  initArt();
  pr.begin(dns("tetris"), false); best = pr.getInt("best", 0);
  tilt::load(); buildShapes();
  reset(); state = TITLE; last = 0; acc = 0; animT = 0;
}

static bool tryMove(int dx, int dy) {
  if (collide(cur.t, cur.r, cur.x + dx, cur.y + dy)) return false;
  cur.x += dx; cur.y += dy;
  if (grounded() && lockResets < 15) { lockT = 0; lockResets++; }
  return true;
}
static bool rotate() {
  if (cur.t == 1) return false;
  const int8_t(*K)[2] = cur.t == 0 ? KI[cur.r] : KJ[cur.r];
  int nr = (cur.r + 1) & 3;
  for (int k = 0; k < 5; k++) {
    int nx = cur.x + K[k][0], ny = cur.y - K[k][1];
    if (!collide(cur.t, nr, nx, ny)) {
      cur.r = nr; cur.x = nx; cur.y = ny;
      if (grounded() && lockResets < 15) { lockT = 0; lockResets++; }
      return true;
    }
  }
  return false;
}
static int ghostY() { int y = cur.y; while (!collide(cur.t, cur.r, cur.x, y + 1)) y++; return y; }

static void gameOver() {
  state = OVER; overT = 0;
  trophy::record(trophy::T_TETRIS, score); if (score > best) { best = score; pr.putInt("best", best); }
  sfx(300, 120); sfx(180, 160, false); sfx(90, 320, false);
}

static void lockPiece() {
  for (int c = 0; c < 4; c++) {
    int x = cur.x + SH[cur.t][cur.r][c][0], y = cur.y + SH[cur.t][cur.r][c][1];
    if (y >= 0 && y < FH && x >= 0 && x < FW) grid[y][x] = cur.t + 1;
  }
  sfx(200, 30);
  clearN = 0;
  for (int y = 0; y < FH; y++) { bool full = true; for (int x = 0; x < FW; x++) if (!grid[y][x]) { full = false; break; } if (full && clearN < 4) clearRows[clearN++] = y; }
  if (clearN) {
    state = CLEAR; clearT = 0;
    for (int i = 0; i < clearN; i++) for (int x = 0; x < FW; x++) spark(FX + x * CS + CS / 2, FY + clearRows[i] * CS + CS / 2, PI_(grid[clearRows[i]][x], 4), 1, 1.4f);
    static const char* NM[5] = {"", "SINGLE", "DOUBLE", "TRIPLE", "TETRIS!"};
    banner = NM[clearN]; bannerT = 60;
    if (clearN == 4) { sfx(660, 70); sfx(880, 70, false); sfx(1320, 70, false); sfx(1760, 160, false); shake = 10; }
    else { sfx(520, 60); sfx(780, 70, false); if (clearN > 1) sfx(1040, 90, false); }
  } else {
    combo = -1;
    if (!spawn()) gameOver();
  }
}

static void finishClear() {
  for (int i = 0; i < clearN; i++) {                      // supprime les lignes (de haut en bas)
    int row = clearRows[i];
    for (int y = row; y > 0; y--) memcpy(grid[y], grid[y - 1], FW);
    memset(grid[0], 0, FW);
  }
  static const int PTS[5] = {0, 100, 300, 500, 800};
  combo++;
  score += PTS[clearN] * level + (combo > 0 ? 50 * combo * level : 0);
  lines += clearN;
  int nl = lines / 10 + 1;
  if (nl > level) { level = nl; lvlT = 70; sfx(988, 60); sfx(1318, 100, false); }
  if (score > best) { best = score; pr.putInt("best", best); }
  state = PLAY;
  if (!spawn()) gameOver();
}

static void hardDrop() {
  int gy = ghostY(), d = gy - cur.y;
  for (int c = 0; c < 4; c++) {                           // trainee
    int x = FX + (cur.x + SH[cur.t][cur.r][c][0]) * CS + CS / 2, y = FY + (cur.y + SH[cur.t][cur.r][c][1]) * CS;
    for (int k = 0; k < 2; k++) spark(x, y + 4 + k * 6, PI_(cur.t + 1, 4), 1, 0.35f);
  }
  cur.y = gy; score += d * 2; shake = 5; sfx(120, 40);
  lockPiece();
}

static void step() {
  animT++;
  for (auto &p : parts) if (p.life > 0) { p.x += p.vx; p.y += p.vy; p.vy += 0.05f; p.life--; }
  if (shake > 0) shake--;
  if (bannerT > 0) bannerT--;
  if (lvlT > 0) lvlT--;
  if (appear > 0) appear--;
  if (hintT > 0) hintT--;
  if (state == TITLE || state == PAUSED) return;
  if (state == OVER) { overT++; return; }
  if (state == CLEAR) { if (++clearT >= 24) finishClear(); return; }

  tilt::update();
  if (tilt::shaken()) { hardDrop(); return; }         // v1.10.0 : secouer l'appareil = chute instantanee (inclinaison ET boutons)
  // portrait (appareil tenu debout, bouton M5 en bas) : l'axe gauche/droite de l'ecran = l'axe haut/bas du mode paysage
  bool imu = M5.Imu.isEnabled();
  float tx = imu ? -tilt::y() : tilt::x(), ty = imu ? -tilt::x() : tilt::y();
  if (up()) { tx = tilt::x(); ty = tilt::y(); }      // issue #36 : M5Stack tenu normalement (paysage), image debout
#ifndef AD_CARDPUTER
  // issue #36 / #11 : Tetris garde le bouton A en bas meme avec l'ecran retourne (convert() annule le retournement),
  // donc l'inclinaison ne doit pas etre inversee non plus (tilt::x/y l'inversent quand g_flip)
  if (imu && g_flip && !up()) { tx = -tx; ty = -ty; }
#endif
  if (g_btnCtrl) {                                   // boutons : PWR (cote gauche) = gauche, B (cote droit) = droite, A = tourner, A+B tenus = chute
    static int bothT = 0;
    bool ba = M5.BtnA.isPressed(), bb = M5.BtnB.isPressed(), bp = BTN_PWR.isPressed();
    if (up()) {
      // issue #36 : M5Stack, boutons A B C de gauche a droite sous l'image debout : A = gauche, C = droite,
      // B = tourner (dans loop), A+C tenus = chute
      bool bc = BTN_PWR.isPressed();
      if (ba && bc) { if (++bothT == 18) { hardDrop(); return; } tx = 0; }
      else { bothT = 0; tx = bc ? 1.f : (ba ? -1.f : 0.f); }
      ty = 0;
    } else if (noPwr()) {
      // issue #36 : StickS3, PWR illisible (M5Unified ne lit le M5PM1 que par un "clic" que l'appareil n'envoie pas)
      // -> la fleche gauche ne marchait jamais. A (en bas) = gauche, B (cote droit) = droite,
      // A+B tapes ensemble = tourner, A+B tenus = chute. Un bouton seul n'agit qu'apres 3 images (60 ms) pour laisser le temps
      // d'appuyer sur le 2e bouton d'un accord sans faire un pas de cote.
      static int winT = 0; static bool chord = false;
      if (ba && bb) { chord = true; winT = 0; if (++bothT == 18) { hardDrop(); return; } tx = 0; }
      else if (!ba && !bb) { if (chord && bothT < 18 && rotate()) sfx(1100, 12); chord = false; bothT = 0; winT = 0; tx = 0; }
      else if (chord) tx = 0;                                                  // un bouton relache apres un accord : on attend l'autre
      else { tx = ++winT < 3 ? 0.f : (ba ? -1.f : 1.f); }
      ty = 0;
    } else {
    if (ba && bb) { if (++bothT == 18) { hardDrop(); return; } tx = 0; }
    else { bothT = 0; tx = bb ? 1.f : (bp ? -1.f : 0.f); }
    ty = 0;
    }
  }
  // inclinaison moins nerveuse : seuil plus haut pour partir, hysteresis pour s'arreter,
  // un petit delai avant le 1er pas, puis une longue pause avant la repetition (1 inclinaison = 1 case)
  static int armT = 0;
  int dir = lastDir;
  if (tx > 0.40f) dir = 1; else if (tx < -0.40f) dir = -1;
  else if (fabsf(tx) < 0.22f) dir = 0;
  if (dir == 0) { dasT = 0; lastDir = 0; armT = 0; }
  else if (dir != lastDir) {
    if (++armT >= (g_btnCtrl ? 1 : 3)) { armT = 0; dasT = 0; lastDir = dir; if (tryMove(dir, 0)) sfx(900, 10); }
  } else {
    armT = 0; dasT++;
    int iv = fabsf(tx) > 0.75f ? 4 : 7;
    if (dasT >= 20 && (dasT - 20) % iv == 0 && tryMove(dir, 0)) sfx(900, 8);
  }
  bool sd = ty > 0.45f;
  int gf = (int)(GRAV[level > 20 ? 19 : level - 1] * dif(1.4f, 1.0f, 0.72f) + 0.5f); if (gf < 1) gf = 1;
  if (++gravT >= (sd ? 2 : gf)) {
    gravT = 0;
    if (tryMove(0, 1)) { if (sd) score += 1; }
  }
  if (grounded()) { if (++lockT >= (sd ? 8 : 26)) { lockPiece(); return; } }
  else lockT = 0;
}

// ----------------------------------------------------------------------------- dessin (remaster 16 bits, PORTRAIT 135 x 240)
// Tout est dessine en indices de palette dans idxBuffer() vu comme une image 135 x 240, puis tourne
// d'un quart de tour a la conversion : on tient l'appareil debout, bouton M5 en bas.
using namespace snkart;
static uint8_t* fb = nullptr; static bool swap16 = true;
static const int PW = 135, PH = 240;
enum { IG = 0, IF_ = 5, IE = 10, IW = 15, IP = 20, IT = 25, IB = 30, IS = 35, IK = 40 };
static const uint8_t CWH = 45, CBK = 46, CGD = 47;
static inline void pset(int x, int y, uint8_t c) { if ((unsigned)x < (unsigned)PW && (unsigned)y < (unsigned)PH) fb[y * PW + x] = c; }
static void prect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) pset(x + i, y + j, c); }
static inline uint16_t sw(uint16_t c) { return swap16 ? (uint16_t)((c >> 8) | (c << 8)) : c; }
static void convert() {                                  // portrait (px, py) -> paysage (239 - py, px)
  uint16_t* out = (uint16_t*)canvas.getBuffer(); uint16_t lut[48];
  for (int i = 0; i < 48; i++) lut[i] = sw(PAL[i]);
  if (up()) { for (int i = 0; i < PW * PH; i++) out[i] = lut[fb[i]]; return; }   // issue #36 : M5Stack, image debout sans rotation (presentUpright)
#ifndef AD_CARDPUTER
  if (g_flip) {   // issue #36 / #11 (idee de Senshu-hiro2) : ecran retourne -> image tournee de 180 deg ici aussi, A reste en bas
    for (int py = 0; py < PH; py++) { const uint8_t* src = fb + py * PW; for (int px = 0; px < PW; px++) out[(134 - px) * 240 + py] = lut[src[px]]; }
    return;
  }
#endif
  for (int py = 0; py < PH; py++) { const uint8_t* src = fb + py * PW; int X = 239 - py; for (int px = 0; px < PW; px++) out[px * 240 + X] = lut[src[px]]; }
}
// police pixel 3x5 (A-Z, 0-9, ponctuation utile)
static uint16_t glyph(char c) {
  static const char* K = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!:=-.'+";
  static const uint16_t G[] = {0x2BED,0x6BAE,0x3923,0x6B6E,0x79A7,0x79A4,0x396B,0x5BED,0x7497,0x126A,0x5BAD,0x4927,0x5FED,0x6B6D,0x2B6A,0x6BA4,0x2B73,0x6BAD,0x388E,0x7492,0x5B6F,0x5B6A,0x5BFD,0x5AAD,0x5A92,0x72A7,0x7B6F,0x2C97,0x73E7,0x73CF,0x5BC9,0x79CF,0x79EF,0x7292,0x7BEF,0x7BCF,0x2482,0x0410,0x0E38,0x01C0,0x0002,0x2400,0x05D0};
  const char* p = strchr(K, c >= 'a' && c <= 'z' ? c - 32 : c); return p ? G[p - K] : 0;
}
static int textW(const char* s, int k) { return (int)strlen(s) * 4 * k - k; }
static void ptext(const char* s, int x, int y, int k, uint8_t col, uint8_t sh = CBK) {
  for (const char* q = s; *q; q++, x += 4 * k) { uint16_t g = glyph(*q); if (!g) continue;
    for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g & (1 << (14 - (j * 3 + i))))
      prect(x + i * k + (pass ? 0 : 1), y + j * k + (pass ? 0 : 1), k, k, pass ? col : sh); }
}
static void ptextC(const char* s, int cx, int y, int k, uint8_t col) { ptext(s, cx - textW(s, k) / 2, y, k, col); }

// gemme (case) : biseau clair en haut a gauche, sombre en bas a droite, facette centrale + eclat
static void gem(int x, int y, int s, int k, bool ghost = false) {
  int r = PR[k];
  if (ghost) { for (int i = 0; i < s; i++) { if ((i & 1) == 0) { pset(x + i, y, r * 5 + 2); pset(x + i, y + s - 1, r * 5 + 2); pset(x, y + i, r * 5 + 2); pset(x + s - 1, y + i, r * 5 + 2); } } return; }
  for (int j = 0; j < s; j++) for (int i = 0; i < s; i++) {
    int t = 2;
    if (i == 0 || j == 0) t = 3; else if (i == s - 1 || j == s - 1) t = 0;
    else if (i == 1 || j == 1) t = 4; else if (i == s - 2 || j == s - 2) t = 1;
    else if (s >= 8 && i >= s / 2 - 1 && i <= s / 2 && j >= s / 2 - 1 && j <= s / 2) t = 3;
    pset(x + i, y + j, r * 5 + t);
  }
  if (s >= 6) pset(x + 2, y + 2, CWH);
  if (k == 2 && s >= 8) pset(x + s / 2, y + s / 2, CGD);
}
static void miniPiece(int t, int cx, int cy, int s) {
  int minx = 9, maxx = -9, miny = 9, maxy = -9;
  for (int c = 0; c < 4; c++) { int x = SH[t][0][c][0], y = SH[t][0][c][1]; if (x < minx) minx = x; if (x > maxx) maxx = x; if (y < miny) miny = y; if (y > maxy) maxy = y; }
  int w = (maxx - minx + 1) * s, h = (maxy - miny + 1) * s;
  for (int c = 0; c < 4; c++) gem(cx - w / 2 + (SH[t][0][c][0] - minx) * s, cy - h / 2 + (SH[t][0][c][1] - miny) * s, s, t + 1);
}
static inline uint32_t hsh(int x, int y, int sd) { return (((uint32_t)x * 73856093u) ^ ((uint32_t)y * 19349663u) ^ ((uint32_t)sd * 83492791u)) & 0xffff; }
// decor : murs de pierre de la tour, nuit etoilee, braseros
static void drawBack() {
  for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) {
    int bx = (x + ((y / 8) & 1) * 6) % 12, by = y % 8; uint32_t h = hsh(x / 12, y / 8, 4);
    uint8_t v = (bx == 0 || by == 0) ? IS : ((h & 3) == 0 ? IS + 1 : IS + 2);
    if (bx == 1 && by > 0) v = IS + 3; if (by == 1 && bx > 0) v = IS + 3;
    fb[y * PW + x] = v;
  }
  for (int i = 0; i < 2; i++) {                                           // braseros sur les murs
    int bx = i ? 125 : 9, by = 150; int f = (animT / 4 + i) & 1;
    prect(bx - 3, by, 7, 3, IW + 1); prect(bx - 2, by + 3, 5, 2, IW);
    for (int k = 0; k < 6; k++) { int w = 3 - k / 2; prect(bx - w + (k < 3 ? f : 0), by - 1 - k, w * 2 + 1, 1, k < 2 ? CGD : (k < 4 ? IT + 3 : IT + 4)); }
    pset(bx, by - 2, CWH);
  }
}
static void drawField(int ox) {
  // cadre de pierre sculptee
  prect(ox + FX - 4, FY - 4, FW * CS + 8, FH * CS + 8, IS);
  prect(ox + FX - 3, FY - 3, FW * CS + 6, FH * CS + 6, IS + 3);
  prect(ox + FX - 2, FY - 2, FW * CS + 4, FH * CS + 4, IS + 1);
  for (int y = 0; y < FH * CS; y++) for (int x = 0; x < FW * CS; x++) {   // puits : bleu nuit, colonnes alternees, points de grille
    uint8_t v = CBK;                                    // fond sombre + fins reperes de grille (plus de grosses bandes)
    if (x % CS == 0 && y % CS == 0) v = IB + 1; else if (x % CS == 0 && (y & 1)) v = IB;
    fb[(FY + y) * PW + ox + FX + x] = v;
  }
  for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) if (grid[y][x]) {
    bool clr = false; if (state == CLEAR) for (int i = 0; i < clearN; i++) if (clearRows[i] == y) clr = true;
    if (clr) {
      int k = clearT - abs(x * 2 - 9) / 2; if (k > 14) continue;
      if (k >= 0 && ((clearT / 3) & 1)) { prect(ox + FX + x * CS, FY + y * CS, CS, CS, CWH); continue; }
    }
    gem(ox + FX + x * CS, FY + y * CS, CS, grid[y][x]);
  }
  if (state == OVER) {                                    // le puits se remplit de pierre, du bas vers le haut
    int rows = overT / 2; if (rows > FH) rows = FH;
    for (int y = FH - rows; y < FH; y++) for (int x = 0; x < FW; x++) gem(ox + FX + x * CS, FY + y * CS, CS, 8);
  }
  if (state == PLAY) {
    int gy = ghostY();
    if (gy != cur.y) for (int c = 0; c < 4; c++) { int x = cur.x + SH[cur.t][cur.r][c][0], y = gy + SH[cur.t][cur.r][c][1]; if (y >= 0) gem(ox + FX + x * CS, FY + y * CS, CS, cur.t + 1, true); }
    bool flash = grounded() && (lockT * 3 / 2) % 6 < 2 && lockT > 6;
    for (int c = 0; c < 4; c++) {
      int x = cur.x + SH[cur.t][cur.r][c][0], y = cur.y + SH[cur.t][cur.r][c][1];
      if (y >= 0) { if (flash) prect(ox + FX + x * CS, FY + y * CS, CS, CS, CWH); else gem(ox + FX + x * CS, FY + y * CS, CS, cur.t + 1); }
    }
  }
}
// bandeau du haut (score + record en petit) et piece suivante en bas
static void drawHud() {
  prect(0, 0, PW, 15, IW + 1); for (int x = 0; x < PW; x++) { pset(x, 0, IW + 3); pset(x, 14, IW); if ((x + 3) % 7 == 0) for (int y = 2; y < 13; y++) pset(x, y, IW); }
  char b[16]; snprintf(b, sizeof b, "%lu", (unsigned long)score); ptext(b, 4, 3, 2, CWH);
  snprintf(b, sizeof b, "%lu", (unsigned long)best); int bw = textW(b, 1);
  ptext(b, PW - 4 - bw, 5, 1, CGD);
  int cx = PW - 4 - bw - 10; static const int8_t CR[7][2] = {{0, 3}, {1, 2}, {2, 3}, {3, 1}, {4, 3}, {5, 2}, {6, 3}};
  for (auto& c : CR) pset(cx + c[0], 4 + c[1], CGD); for (int d = 0; d < 7; d++) { pset(cx + d, 8, CGD); pset(cx + d, 9, IW + 4); }
  int ny = FY + FH * CS + 4;                              // piece suivante, petite, en bas
  prect(PW / 2 - 34, ny, 68, PH - ny - 1, IS); prect(PW / 2 - 33, ny + 1, 66, PH - ny - 3, CBK);
  ptext("NEXT", PW / 2 - 29, ny + (PH - ny) / 2 - 3, 1, IS + 3);
  miniPiece(nextq[0], PW / 2 + 14, ny + (PH - ny) / 2, 4);
}
static void initArt() { fb = idxBuffer(); canvas.drawPixel(0, 0, 0x1234); swap16 = ((uint16_t*)canvas.getBuffer())[0] != 0x1234; }
static void panel(int y, int h) { prect(10, y, PW - 20, h, IS); prect(11, y + 1, PW - 22, h - 2, CBK); prect(12, y + 2, PW - 24, 1, IS + 3); }

static void renderTitle() {
  drawBack();
  for (int i = 0; i < 5; i++) {                           // gemmes qui tombent
    int t = (i * 3 + 1) % 7, px = 14 + i * 26, py = ((animT * (1 + (i & 1)) / 2 + i * 50) % (PH + 60)) - 30;
    miniPiece(t, px, py, 7);
  }
  panel(52, 74);
  static const char* TT = "TETRIS";
  for (int i = 0; i < 6; i++) { char ch[2] = {TT[i], 0}; ptext(ch, 18 + i * 17, 62 + (int)(sinf(animT * 0.08f + i * 0.9f) * 3), 4, PR[(i % 7) + 1] * 5 + 4); }
  if ((animT / 25) & 1) ptextC(L("PRESS A", "APPUIE SUR A"), PW / 2, 96, 1, CWH);
  char b[24]; if (best > 0) { snprintf(b, sizeof b, L("BEST %lu", "RECORD %lu"), (unsigned long)best); ptextC(b, PW / 2, 110, 1, CGD); }
  if (!up()) ptextC(L("HOLD IT UPRIGHT", "TIENS-LE DEBOUT"), PW / 2, 150, 1, IS + 4);
  ptextC(L("SHAKE = DROP!", "SECOUE = CHUTE !"), PW / 2, 162, 1, IB + 4);
}

static void render() {
  if (!fb) { canvas.fillScreen(0); return; }
  if (state == TITLE) { renderTitle(); convert(); return; }
  drawBack();
  int ox = shake > 0 ? ((shake & 1) ? 1 : -1) : 0;
  drawField(ox);
  for (auto &p : parts) if (p.life > 0) prect((int)p.x, (int)p.y, 2, 2, p.life > 14 ? CWH : (uint8_t)p.c);
  drawHud();
  char b[24];
  if (hintT > 0 && state == PLAY) { panel(70, 24); ptextC(L("SHAKE = DROP!", "SECOUE = CHUTE !"), PW / 2, 79, 1, IB + 4); }   // message de depart (court)
  if (bannerT > 0 && state != OVER) {
    int yy = 100 - (bannerT > 50 ? (bannerT - 50) : 0) * 2;
    ptextC(banner, PW / 2, yy, 2, clearN == 4 ? CGD : CWH);
  }
  if (state == PAUSED) { panel(90, 40); ptextC("PAUSE", PW / 2, 100, 3, CWH); ptextC(L("A: PLAY", "A : JOUER"), PW / 2, 120, 1, IS + 4); }
  if (state == OVER && overT > 40) {
    bool rec = score > 0 && score >= best;
    panel(64, 96); ptextC("GAME", PW / 2, 72, 3, IT + 4); ptextC("OVER", PW / 2, 92, 3, IT + 4);
    snprintf(b, sizeof b, "%lu", (unsigned long)score); ptextC(b, PW / 2, 116, 2, CWH);
    snprintf(b, sizeof b, L("BEST %lu", "RECORD %lu"), (unsigned long)best); ptextC(rec ? L("NEW RECORD!", "RECORD !") : b, PW / 2, 133, 1, CGD);
    if ((overT / 20) & 1) ptextC(L("A: RETRY", "A : REJOUER"), PW / 2, 146, 1, IS + 4);
  }
  convert();
}

void loop() {
  uint32_t now = micros();
  if (last == 0) last = now;
  acc += now - last; last = now; if (acc > 100000) acc = 100000;
  bool a = M5.BtnA.wasPressed(), bb = M5.BtnB.wasPressed(), p = BTN_PWR.wasPressed();
  switch (state) {
    case TITLE: if (a || bb) { reset(); state = PLAY; hintT = 150; sfx(660, 40); } break;
    case PLAY:
      if (g_btnCtrl) { if ((up() ? bb : a && !noPwr()) && rotate()) sfx(1100, 12); }   // issue #36 : M5Stack, B (milieu) = tourner        // mode boutons : A = tourner, PWR / B = deplacer (dans step) ; StickS3 : voir step()
      else if (p) { state = PAUSED; sfx(440, 50); } else { if (a && rotate()) sfx(1100, 12); if (bb) hardDrop(); }
      break;
    case PAUSED: if (p || a || bb) { state = PLAY; sfx(660, 50); } break;
    case CLEAR: break;
    case OVER: if ((a || bb) && overT > 70) { reset(); state = PLAY; sfx(660, 40); } break;
  }
  while (acc >= STEP_US) { step(); acc -= STEP_US; }
  render();
  bgm::run(2, state == PLAY || state == CLEAR);
  if (up()) presentUpright(); else present(0, 0);
}

void icon(int x, int y) {
  if (PCOL[1] == 0) buildShapes();
  canvas.fillRoundRect(x, y, 64, 64, 6, rgb(24, 28, 70));
  canvas.fillRect(x + 12, y + 4, 40, 56, rgb(10, 12, 30)); canvas.drawRect(x + 11, y + 3, 42, 58, rgb(120, 140, 230));
  static const uint8_t ST[5][5] = {{0,0,0,0,0},{0,0,0,0,0},{0,0,7,0,0},{1,1,7,3,0},{6,5,5,3,3}};
  auto cellR = [&](int cx, int cy, int k) { uint16_t c = PAL[PR[k] * 5 + 2], lt = PAL[PR[k] * 5 + 4], dk = PAL[PR[k] * 5];
    canvas.fillRect(cx, cy, 8, 8, dk); canvas.fillRect(cx, cy, 7, 7, lt); canvas.fillRect(cx + 1, cy + 1, 6, 6, c); canvas.drawPixel(cx + 2, cy + 2, 0xFFFF); };
  for (int j = 2; j < 5; j++) for (int i = 0; i < 5; i++) if (ST[j][i]) cellR(x + 12 + i * 8, y + 20 + j * 8, ST[j][i]);
  static const int8_t T[4][2] = {{1,0},{0,1},{1,1},{2,1}};
  for (int c = 0; c < 4; c++) cellR(x + 20 + T[c][0] * 8, y + 8 + T[c][1] * 8, 3);
  cellR(x + 44, y + 12, 1); cellR(x + 44, y + 20, 1);
}

}  // namespace tetris
