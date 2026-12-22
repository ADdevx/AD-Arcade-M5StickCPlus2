// ============================================================================
//  AD ARCADE - M5StickC Plus2
//  Menu facon console + jeux. Menu : B (cote) = suivant, HAUT (PWR) = precedent, M5 (A) = lancer
//  Dans un jeu : maintenir HAUT (PWR) 1,5 s = retour au menu
// ============================================================================
#include "common.h"            // en premier : il detecte aussi le Cardputer quand on compile avec l'IDE Arduino
#ifdef AD_CARDPUTER
#include <M5Cardputer.h>
#endif
#include "icons_art.h"

M5Canvas canvas(&M5.Display);

int  g_bright = 2;
bool g_sound = true;
bool g_music = true;
int  g_sleepIdx = 1;
int  g_theme = 0;                             // theme de couleurs du menu
int  g_lang = 0;                              // 0 = English, 1 = Francais
int  g_vol = 3;                               // volume 0..5
int  g_diff = 1;                              // 0 facile, 1 normal, 2 difficile
int g_kbdX = 0, g_kbdY = 0;
bool g_noIntro = false, g_crt = false, g_invert = false, g_rainbow = false, g_fps = false;
bool g_unlockAll = false;                     // mode admin
int  g_skin = 0;                              // apparence du heros
uint32_t g_rngState = 1; bool g_rngSeeded = false;
bool g_quit = false;
int  g_ctrl = 0; bool g_btnCtrl = false;     // commandes : 0 demander, 1 inclinaison, 2 boutons
bool g_flip = false;                          // ecran retourne
bool g_pwrIsC = false;                        // M5Stack Core : le bouton C remplace PWR (voir BTN_PWR dans common.h)
static int g_baseRot = SCR_ROT;
uint8_t* idxBuffer() { static uint8_t* b = nullptr; if (!b) b = (uint8_t*)malloc(240 * 135); return b; }
void applyRotation() { M5.Display.setRotation((g_baseRot + (g_flip ? 2 : 0)) & 3); M5.Display.fillScreen(0); }   // fillScreen : efface le bord sur grand ecran
static const int BRI[5] = {30, 70, 120, 180, 255};
static const uint32_t SLEEP_MS[5] = {30000, 60000, 120000, 300000, 0};
static Preferences mp;

static const int VOLS[6] = {0, 40, 80, 140, 200, 255};
void applyBrightness() { M5.Display.setBrightness(BRI[g_bright]); }
void applyVolume() { g_sound = g_vol > 0; M5.Speaker.setVolume(VOLS[g_vol]); }
void saveSettings() { mp.putInt("ctl", g_ctrl); mp.putBool("flip", g_flip); mp.putInt("bri", g_bright); mp.putInt("vol", g_vol); mp.putBool("snd", g_sound); mp.putBool("mus", g_music); mp.putInt("slp", g_sleepIdx); mp.putInt("lang", g_lang); mp.putInt("theme", g_theme); mp.putInt("diff", g_diff); mp.putInt("skin", g_skin); mp.putBool("unl", g_unlockAll); mp.putBool("ni", g_noIntro); mp.putBool("crt", g_crt); mp.putBool("inv", g_invert); mp.putBool("rbw", g_rainbow); }

// ----------------------------------------------------------------------------- skins (apparences du heros)
namespace skin {
struct Sk { const char* en; const char* fr; int need; uint8_t col[4][3]; };     // col : corps, ombre, reflet, accent
static const Sk SK[] = {
  {"Classic", "Classique", 0,  {{0,0,0},{0,0,0},{0,0,0},{0,0,0}}},
  {"Aqua",    "Aqua",      4,  {{60,200,230},{20,100,140},{170,240,255},{255,220,90}}},
  {"Flame",   "Flamme",    10, {{255,130,40},{170,50,20},{255,210,120},{255,240,80}}},
  {"Jungle",  "Jungle",    18, {{80,200,90},{30,100,50},{170,240,150},{255,220,60}}},
  {"Candy",   "Bonbon",    28, {{255,130,190},{170,60,120},{255,200,230},{120,230,255}}},
  {"Royal",   "Royal",     40, {{80,100,240},{30,40,140},{160,180,255},{255,215,70}}},
  {"Golden",  "Dore",      55, {{255,205,60},{150,100,10},{255,240,160},{255,255,255}}},
};
int count() { return sizeof(SK) / sizeof(SK[0]); }
const char* name(int i) { return g_lang ? SK[i].fr : SK[i].en; }
int need(int i) { return SK[i].need; }
bool unlocked(int i) { return g_unlockAll || trophy::total() >= SK[i].need; }
uint16_t c(int slot, uint16_t def) { if (g_skin <= 0 || g_skin >= count()) return def; const uint8_t* k = SK[g_skin].col[slot & 3]; return rgb(k[0], k[1], k[2]); }
}
void applyFx() { M5.Display.invertDisplay(g_invert); }

struct Conf { float x, y, vx, vy; uint16_t c; int t; };
static Conf cf[48];
void confetti() { static const uint16_t C[5] = {P_R, P_G, P_S, P_B, P_L}; for (auto &p : cf) p = {(float)rnd(10, SCR_W - 10), (float)rnd(-40, 0), rnd(-10, 10) / 10.f, rnd(8, 20) / 10.f, C[rnd(0, 4)], (int)rnd(60, 160)}; }

static uint32_t g_volToast = 0;   // heure du dernier changement de volume au clavier (Cardputer, issue #22) : jauge affichee 1,2 s

// issue #36 (Senshu-hiro2) : sur un grand ecran (M5Stack Grey/Core2/CoreS3, 320x240) l'appareil ne se tient pas debout.
// Un jeu portrait (Tetris) peut alors remplir le tampon comme une image DEBOUT de 135 x 240 et l'envoyer telle quelle, centree.
static bool g_upShown = false;
bool bigUpright() { int w = M5.Display.width(), h = M5.Display.height(); if (w < h) { int t = w; w = h; h = t; } return h >= SCR_W && w >= SCR_H; }
void presentUpright() {   // pas de bandeaux (medaille, volume) : ils sont dessines en paysage dans le tampon
  if (!g_upShown) { M5.Display.fillScreen(0); g_upShown = true; }
  M5.Display.pushImage((M5.Display.width() - SCR_H) / 2, (M5.Display.height() - SCR_W) / 2, SCR_H, SCR_W, (const lgfx::swap565_t*)canvas.getBuffer());
}

void present(int ox, int oy) {
  trophy::banner(); session::overlay();
  if (g_volToast && millis() - g_volToast < 1200) {                    // jauge de volume (= / - au clavier)
    int x = SCR_W / 2 - 46, y = SCR_H - 26;
    canvas.fillRect(x, y, 92, 20, P_K); canvas.fillRect(x + 1, y + 1, 90, 18, P_B);
    txt(g_vol ? "VOL" : L("MUTE", "MUET"), x + 6, y + 6, &fonts::Font0, g_vol ? P_K : P_R);
    for (int k = 0; k < 5; k++) { int h = 4 + k * 2; canvas.fillRect(x + 34 + k * 11, y + 16 - h, 9, h, P_K); canvas.fillRect(x + 35 + k * 11, y + 17 - h, 7, h - 2, k < g_vol ? P_S : P_L); }
  }
  for (auto &p : cf) if (p.t > 0) { p.t--; p.x += p.vx + sinf(p.y * 0.2f) * 0.4f; p.y += p.vy; if (p.y > SCR_H) p.t = 0; canvas.fillRect((int)p.x, (int)p.y, 3, 3, P_K); canvas.fillRect((int)p.x, (int)p.y, 2, 2, p.c); }
  if (g_crt) for (int y = 1; y < SCR_H; y += 3) canvas.drawFastHLine(0, y, SCR_W, P_K);
  if (g_fps) { static uint32_t t0 = 0; static int n = 0, fps = 0; n++; if (millis() - t0 >= 1000) { fps = n; n = 0; t0 = millis(); } char b[8]; snprintf(b, sizeof b, "%d", fps); canvas.fillRect(SCR_W - 20, 0, 20, 9, P_K); txt(b, SCR_W - 2, 1, &fonts::Font0, P_S, textdatum_t::top_right); }
  static float z = -1;
  static int cx = 0, cy = 0;
  if (z < 0) { int w = M5.Display.width(), h = M5.Display.height(); if (w < h) { int t = w; w = h; h = t; } z = (w >= SCR_W && h >= SCR_H) ? 0 : fminf((float)w / SCR_W, (float)h / SCR_H);
    if (z == 0) { cx = (w - SCR_W) / 2; cy = (h - SCR_H) / 2; } }                               // grand ecran (ex. M5Stack 320x240) : image centree, bord noir
  if (z == 0) {
    if (g_upShown) { M5.Display.fillScreen(0); g_upShown = false; }                               // issue #36 : on sort d'une image debout (Tetris) -> effacer les bords
    static int lox = 0, loy = 0;
    if ((cx || cy) && (ox != lox || oy != loy)) {                                              // secousse sur grand ecran : effacer les traces au bord
      const int m = 4; M5.Display.fillRect(cx - m, cy - m, SCR_W + 2 * m, m, 0); M5.Display.fillRect(cx - m, cy + SCR_H, SCR_W + 2 * m, m, 0);
      M5.Display.fillRect(cx - m, cy, m, SCR_H, 0); M5.Display.fillRect(cx + SCR_W, cy, m, SCR_H, 0);
    }
    lox = ox; loy = oy;
    canvas.pushSprite(cx + ox, cy + oy);
  }
  else canvas.pushRotateZoom(&M5.Display, M5.Display.width() / 2.0f, M5.Display.height() / 2.0f, 0, z, z);   // petit ecran : reduction, bandes noires si besoin
}

static bool g_pwrHold = false;   // vrai une frame quand l'utilisateur demande "retour au menu" (PWR maintenu ou A+B maintenus)
static bool g_bChord = false;    // B est (ou vient d'etre) appuye en meme temps que A

// M5.update() + corrections de boutons selon l'appareil :
//  - StickC / StickC Plus / StickS3 : le bouton PWR est lu par le circuit d'alimentation (AXP192 / M5PM1). La bibliotheque ne
//    donne alors que wasClicked()/wasHold() : wasPressed()/isPressed()/pressedFor() restent faux. On les recree ici
//    (un clic = appui virtuel de 120 ms). Le StickS3 ne signale jamais "maintenu" : on utilise donc aussi A+B.
//  - Nesso N1 : pas de 3e bouton, un doigt sur l'ecran joue le role de PWR.
//  - Tous : A+B maintenus ~1,2 s = retour au menu (marche meme si PWR ne peut pas etre maintenu).
void btnUpdate() {
#ifdef AD_CARDPUTER
  // M5.update() remet BtnA a l'etat du bouton Go (G0) a chaque image : l'appui clavier (Entree) etait alors
  // annule par l'anti-rebond et A ne marchait jamais au clavier. On garde l'etat de BtnA et on le recalcule nous-memes.
  m5::Button_Class keepA = M5.BtnA;
  M5Cardputer.update();
  M5.BtnA = keepA;
#else
  M5.update();
#endif
  uint32_t now = millis();
  g_pwrHold = false;
#if defined(AD_CARDPUTER)
  {                                                                                        // Cardputer : le clavier joue le role des boutons et du tilt
    auto &kb = M5Cardputer.Keyboard;
    auto &ks = kb.keysState();
    // touches choisies dans Reglages > Keys (issue #22) ; Entree/Espace, Tab/Ctrl, Suppr/` restent toujours actives
    using namespace keymap;
    bool kA = down(K_A) || kb.isKeyPressed((char)KEY_ENTER) || kb.isKeyPressed(' ') || ks.enter || ks.space;
    bool kB = down(K_B) || kb.isKeyPressed((char)KEY_TAB) || ks.tab || ks.ctrl;     // Ctrl = B aussi (Cardputer-ADV)
    bool kP = down(K_P) || kb.isKeyPressed((char)KEY_BACKSPACE) || kb.isKeyPressed('`') || ks.del;
    g_kbdX = (down(K_R) ? 1 : 0) - (down(K_L) ? 1 : 0);
    g_kbdY = (down(K_D) ? 1 : 0) - (down(K_U) ? 1 : 0);
    // volume au clavier (issue #22) : = (+) et - partout, sauf si la touche sert deja a une action
    {
      static bool volPrev = false;
      bool up = !used('=') && kb.isKeyPressed('='), dn = !used('-') && kb.isKeyPressed('-');
      if ((up || dn) && !volPrev) {
        int v = g_vol + (up ? 1 : -1); if (v >= 0 && v <= 5) { g_vol = v; applyVolume(); saveSettings(); }
        g_volToast = now; sfx(700 + g_vol * 150, 40);
      }
      volPrev = up || dn;
    }
    // le clavier de l'ADV (TCA8418) peut ne signaler un appui bref que pendant 1 image : on le prolonge 80 ms
    // pour qu'il passe l'anti-rebond des boutons (sinon "Entree" ne valide pas toujours)
    static uint32_t uA = 0, uB = 0, uP = 0;
    if (kA) uA = now + 80; if (kB) uB = now + 80; if (kP) uP = now + 80;
    // bouton G0 (Go) : lu directement (comme M5Unified). digitalRead(0) renvoie toujours LOW avec Arduino-ESP32 3.x
    // car la broche n'a pas ete declaree par pinMode() Arduino : A restait "appuye" et Entree / Go ne validaient jamais (issue #8)
    bool goBtn = !m5gfx::gpio_in(GPIO_NUM_0);
    M5.BtnA.setRawState(now, goBtn || kA || now < uA); M5.BtnB.setRawState(now, kB || now < uB); BTN_PWR.setRawState(now, kP || now < uP);
  }
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
  BTN_PWR.setRawState(now, M5.Touch.getCount() > 0);
#else
  bool pmicBtn = false;
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  pmicBtn = true;
#else
  { auto bd = M5.getBoard(); pmicBtn = (bd == m5::board_t::board_M5StickC || bd == m5::board_t::board_M5StickCPlus); }
#endif
  if (pmicBtn) {
    static uint32_t until = 0;
    if (BTN_PWR.wasHold()) g_pwrHold = true;
    if (BTN_PWR.wasClicked() || BTN_PWR.wasHold()) until = now + 120;
    BTN_PWR.setRawState(now, now < until);
  }
#endif
  static uint32_t chord = 0;
  if (M5.BtnA.isPressed() && M5.BtnB.isPressed()) { if (!chord) chord = now; else if (now - chord > 1200) { g_pwrHold = true; chord = 0; } }
  else chord = 0;
  // B a servi a un A+B (retour menu, chute Tetris...) : son relachement ne doit pas compter comme "suivant" (navStep)
  if (!M5.BtnB.isPressed() && !M5.BtnB.wasReleased()) g_bChord = false;
  if (M5.BtnA.isPressed() && M5.BtnB.isPressed()) g_bChord = true;
}

// Listes (menu, reglages, skins...) : B court = suivant, B maintenu = precedent qui se repete, PWR = precedent.
// Issue #12 : sur StickS3 le PWR n'est pas lisible, B ne faisait qu'avancer (25 entrees : un appui de trop = 24 de plus).
// "Suivant" part au relachement de B (avant 0,5 s), sinon on ne pourrait pas distinguer un appui d'un maintien.
static int navRaw() {
  static uint32_t rep = 0;
  uint32_t now = millis();
  auto &b = M5.BtnB;
  if (BTN_PWR.wasPressed()) return -1;
  if (g_bChord) return 0;
  if (b.wasClicked()) return 1;
  if (b.wasHold()) { rep = now + 380; return -1; }
  if (b.isHolding() && now >= rep) { rep = now + 170; return -1; }
  return 0;
}
// M5Stack Core : A, B, C sont en ligne sous l'ecran. B (milieu) est a gauche de C : B doit reculer et C avancer (issue #16)
int navStep() { int s = navRaw(); return g_pwrIsC ? -s : s; }

// Ou est le bouton A par rapport a l'image ? (issue #16 : sur M5Stack, A a gauche pilotait le flipper droit)
//  - StickC / Plus / Plus2 (rotation 3) : bouton M5 (A) a gauche, B en bas, PWR en haut
//  - StickS3 (rotation 3) : A a gauche aussi (issue #16, v1.10.2 : teste par Senshu-hiro2 sur son StickS3, flippers inverses ;
//    photo #36 : Tetris portrait, A en bas = a gauche en paysage). Avant on supposait A a droite.
//  - M5Stack Core : A B C en ligne sous l'ecran, A a gauche
//  - Cardputer : A = Entree (a droite du clavier), B = Tab / Ctrl (a gauche)
// L'ecran retourne (Reglages > Screen) inverse gauche et droite.
// Issue #11 (patch Senshu-hiro2) : une compilation avec une autre rotation de base (ex. -DSCR_ROT=1 sur Stick)
// tourne l'image de 180 degres, donc A change de cote. On compare la rotation reelle a la rotation de reference
// (celle des cas ci-dessus) : ecart de 2 ou 3 quarts de tour = image retournee. Ecart de 1 = correction "toujours
// en paysage" de setup(), comptee comme non retournee.
bool aIsLeft() {
#if defined(AD_CARDPUTER)
  bool left = false; int ref = 0;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  bool left = true; int ref = g_pwrIsC ? 0 : 3;       // CoreS3 et StickS3 : A a gauche (issue #16)
#else
  bool left = true; int ref = g_pwrIsC ? 0 : 3;       // Stick (rotation 3) / M5Stack Core (rotation 0) : A a gauche
#endif
  int rot = (g_baseRot + (g_flip ? 2 : 0)) & 3;
  bool turned = ((rot - ref) & 3) >= 2;
  return turned ? !left : left;
}

// Nom de l'appareil (issue #11, idee de Senshu-hiro2). Carte inconnue : numero renvoye par M5.getBoard().
const char* boardName() {
  using m5::board_t;
  switch (M5.getBoard()) {
    case board_t::board_M5Stack:          return "M5Stack";
    case board_t::board_M5StackCore2:     return "M5Stack Core2";
    case board_t::board_M5Tough:          return "M5Tough";
    case board_t::board_M5StackCoreS3:    return "M5Stack CoreS3";
    case board_t::board_M5StackCoreS3SE:  return "M5Stack CoreS3 SE";
    case board_t::board_M5StickC:         return "M5StickC";
    case board_t::board_M5StickCPlus:     return "M5StickC Plus";
    case board_t::board_M5StickCPlus2:    return "M5StickC Plus2";
    case board_t::board_M5StickS3:        return "M5StickS3";
    case board_t::board_M5Cardputer:      return "M5Cardputer";
    case board_t::board_M5CardputerADV:   return "M5Cardputer ADV";
    case board_t::board_ArduinoNessoN1:   return "Nesso N1";
    default: break;
  }
  static char b[16]; snprintf(b, sizeof b, "board %d", (int)M5.getBoard()); return b;
}

// StickS3 (issue #32) : vrai haut-parleur (codec ES8311, 22050 Hz) alors que les autres sticks ont un buzzer.
// Speaker.tone() y joue un sinus de 16 points : son different (et sous-echantillonne au-dela de 1378 Hz).
// On y joue une onde carree comme M5.Buzzer.tone() (M5Unified 0.3.1), mais via Speaker.tone() pour garder
// la file d'attente de stopPrev = false (Buzzer.tone() remplace la note en cours : les petites melodies sautaient).
static const uint8_t SQ16[16] = {0, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255};
void sfx(int freq, int ms, bool stopPrev) {
  if (!g_sound) return;
  bgm::onSfx(ms);
  if (M5.getBoard() == m5::board_t::board_M5StickS3 && freq > 0) {
    size_t n = 16; while (n > 4 && (uint32_t)freq * n > M5.Speaker.config().sample_rate) n >>= 1;   // meme regle que Buzzer.tone
    M5.Speaker.tone(freq, ms, -1, stopPrev, &SQ16[(16 - n) / 2], n);
  } else M5.Speaker.tone(freq, ms, -1, stopPrev);
}

struct GameDef { const char* en; const char* fr; void (*begin)(); void (*loop)(); void (*icon)(int, int); };
static const GameDef GAMES[] = {
  {"CHROME DINO",    "CHROME DINO",    dino::begin,     dino::loop,     dino::icon},
  {"FLAP BIRD",      "FLAP BIRD",      flap::begin,     flap::loop,     flap::icon},
  {"METEORS",        "METEORES",       space::begin,    space::loop,    space::icon},
  {"MAZE",           "LABYRINTHE",     maze::begin,     maze::loop,     maze::icon},
  {"BREAKOUT",       "CASSE-BRIQUES",  breakout::begin, breakout::loop, breakout::icon},
  {"INVADERS",       "INVADERS",       invaders::begin, invaders::loop, invaders::icon},
  {"SLALOM",         "SLALOM",         ski::begin,      ski::loop,      ski::icon},
  {"STACK",          "STACK",          stack::begin,    stack::loop,    stack::icon},
  {"RACING",         "COURSE",         race::begin,     race::loop,     race::icon},
  {"FLIGHT",         "AVION",          sky::begin,      sky::loop,      sky::icon},
  {"RIVER",          "RIVIERE",        river::begin,    river::loop,    river::icon},
  {"FISH",           "POISSON",        fish::begin,     fish::loop,     fish::icon},
  {"TETRIS",         "TETRIS",         tetris::begin,   tetris::loop,   tetris::icon},
  {"SNAKE",          "SNAKE",          snake::begin,    snake::loop,    snake::icon},
  {"LUNAR LANDER",   "ALUNISSAGE",     lander::begin,   lander::loop,   lander::icon},
  {"EMBERWOOD",      "EMBERWOOD",      zelda::begin,    zelda::loop,    zelda::icon},
  {"TOWER DEFENSE",  "TOWER DEFENSE",  td::begin,       td::loop,       td::icon},
  {"FLIPPER",        "FLIPPER",        pinball::begin,  pinball::loop,   pinball::icon},
  {"DAILY",          "DEFI DU JOUR",   daily::begin,    daily::loop,    daily::icon},
  {"2 PLAYERS",      "2 JOUEURS",        duo::begin,      duo::loop,      duo::icon},
  {"TROPHIES",       "TROPHEES",       trophy::begin,   trophy::loop,   trophy::icon},
  {"STATS",          "STATS",          stats::begin,    stats::loop,    stats::icon},
  {"MUSIC",          "MUSIQUE",        music::begin,    music::loop,    music::icon},
  {"SKINS",          "SKINS",          skins::begin,    skins::loop,    skins::icon},
  {"SETTINGS",       "REGLAGES",       settings::begin, settings::loop, settings::icon},
};
static const int NGAMES = sizeof(GAMES) / sizeof(GAMES[0]);
void gameBegin(int idx) { stats::play(idx); ctrl::prepare(idx); GAMES[idx].begin(); }
void gameLoop(int idx) { GAMES[idx].loop(); }
const char* gameName(int idx) { return L(GAMES[idx].en, GAMES[idx].fr); }
// icones du menu au style Emberwood (tools/art/icons.py -> icons_art.h) ; sinon l'icone dessinee par le jeu
static bool artIcon(int idx, int x, int y) {
  if (idx < 0 || idx >= (int)sizeof(iart::ICON_FOR) || iart::ICON_FOR[idx] == 255) return false;
  const iart::Icon& ic = iart::ICONS[iart::ICON_FOR[idx]];
  const uint16_t* pal = iart::PAL + ic.pal; const uint8_t* p = iart::DATA + ic.data;
  int n = 0;
  while (n < 64 * 64) {
    int run = p[0]; uint16_t c = pal[p[1]]; p += 2;
    int j = n / 64, i = n - j * 64;
    while (run > 0) { int len = 64 - i < run ? 64 - i : run; canvas.drawFastHLine(x + i, y + j, len, c); run -= len; n += len; i = 0; j++; }
  }
  return true;
}
void gameIcon(int idx, int x, int y) { if (!artIcon(idx, x, y)) GAMES[idx].icon(x, y); }
// ----------------------------------------------------------------------------- commandes : inclinaison ou boutons
namespace ctrl {
// jeux (index du menu) jouables aux boutons + aide affichee sur l'ecran de choix
static const int8_t SUP[] = {12, 13};          // Tetris, Snake (les autres jeux restent a l'inclinaison)
bool supports(int g) { for (int8_t s : SUP) if (s == g) return true; return false; }
int remembered(int g) { Preferences p; p.begin("ctrl", true); char k[6]; snprintf(k, sizeof k, "g%d", g); int v = p.getInt(k, 0); p.end(); return v; }
void remember(int g, bool b) { Preferences p; p.begin("ctrl", false); char k[6]; snprintf(k, sizeof k, "g%d", g); p.putInt(k, b ? 1 : 0); p.end(); }
void prepare(int g) { g_btnCtrl = supports(g) && (g_ctrl == 2 || (g_ctrl == 0 && remembered(g) == 1));
#ifdef ZTEST
  fprintf(stderr, "prepare %d ctrl=%d rem=%d -> %d%c", g, g_ctrl, remembered(g), (int)g_btnCtrl, 10);
#endif
}
const char* hint(int g) {
  switch (g) {
    case 8:  return L("A: right  B: left  A+B: nitro", "A : droite  B : gauche  A+B : nitro");
    case 5:  return L("A: right  B: left  (auto fire)", "A : droite  B : gauche  (tir auto)");
    case 12: if (bigUpright()) return L("A/C: move  B: rotate  hold A+C: drop", "A/C : bouger  B : tourner  A+C : chute");   // issue #36 : M5Stack, image debout
             if (M5.getBoard() == m5::board_t::board_M5StickS3) return L("A/B: move  tap A+B: rotate  hold: drop", "A/B : bouger  A+B : tourner  tenir : chute");   // issue #36
             // v1.10.2 : l'aide disait encore "PWR : tourner" (v1.8.2) alors que Tetris fait PWR = gauche, B = droite, A = tourner
             return L("PWR/B: move  A: rotate  hold A+B: drop", "PWR/B : bouger  A : tourner  A+B : chute");
    case 13: return aIsLeft() ? L("A: turn left  B: turn right", "A : tourne a gauche  B : a droite")
                              : L("A: turn right  B: turn left", "A : tourne a droite  B : a gauche");
    case 14: return L("A/B: rotate  A+B: thrust", "A/B : pivoter  A+B : poussee");
    default: return L("A: right  B: left", "A : droite  B : gauche");
  }
}
static float bv = 0;
float x() {
  if (!g_btnCtrl) return tilt::x();
  bool a = M5.BtnA.isPressed(), b = M5.BtnB.isPressed();
  float target = (a && !b) ? 0.62f : ((b && !a) ? -0.62f : 0.f);
  bv += (target - bv) * 0.30f; if (fabsf(bv) < 0.01f) bv = 0;
  return bv;
}
}  // namespace ctrl

static int sel = 0, running = -1;
static int choosing = -1, chooseSel = 0;      // ecran "inclinaison ou boutons ?" avant un jeu
static void drawChoose() {
  ui::bg((int)(millis() / 60));
  ui::header(gameName(choosing), P_G);
  txt(L("How do you want to play?", "Comment veux-tu jouer ?"), SCR_W / 2, 22, &fonts::Font0, P_K, textdatum_t::top_center);
  for (int k = 0; k < 2; k++) {
    int x = 14 + k * 112, y = 34, w = 100, h = 62; bool on = k == chooseSel;
    canvas.fillRect(x - 1, y - 1, w + 2, h + 2, P_K); canvas.fillRect(x, y, w, h, on ? P_S : P_B);
    if (on) { canvas.fillRect(x, y, w, 2, P_G); canvas.drawRect(x - 3, y - 3, w + 6, h + 6, P_K); }
    int cx = x + w / 2, cy = y + 24;
    if (k == 0) {                                      // M5 penche
      for (int i = -14; i <= 14; i++) { int yy = cy + i / 3; canvas.drawFastVLine(cx + i, yy - 8, 16, P_K); }
      for (int i = -12; i <= 12; i++) { int yy = cy + i / 3; canvas.drawFastVLine(cx + i, yy - 6, 12, P_M); }
      canvas.fillTriangle(cx - 30, cy + 8, cx - 22, cy + 3, cx - 22, cy + 13, P_R); canvas.fillTriangle(cx + 30, cy - 8, cx + 22, cy - 13, cx + 22, cy - 3, P_R);
    } else {                                           // boutons A / B
      for (int b = 0; b < 2; b++) { int bx = cx - 18 + b * 24; canvas.fillCircle(bx + 6, cy, 10, P_K); canvas.fillCircle(bx + 6, cy, 8, b ? P_R : P_G); txt(b ? "A" : "B", bx + 6, cy - 6, &fonts::Font2, P_K, textdatum_t::top_center); }
    }
    txt(k == 0 ? L("TILT", "INCLINAISON") : L("BUTTONS", "BOUTONS"), cx, y + h - 16, &fonts::Font0, P_K, textdatum_t::top_center);
  }
  txt(chooseSel ? ctrl::hint(choosing) : L("Tilt the console to steer", "Incline la console pour diriger"), SCR_W / 2, 104, &fonts::Font0, P_K, textdatum_t::top_center);
  ui::footer(L("B: change   A: play", "B : changer   A : jouer"));
}
static float slide = 0;                       // animation de defilement (en tuiles)
static uint32_t lastAct = 0;                  // dernier appui (pour l'ecran de veille)
static int saver = 0;                         // 0 = normal, 1 = veille (animation), 2 = ecran eteint
static int batLevel = 100; static bool batChg = false; static uint32_t batT = 0;

// ----------------------------------------------------------------------------- menu
static void dim(int x, int y) {                   // tuile non selectionnee : couleurs a moitie (l'icone reste lisible, plus de rayures)
  uint16_t* p = (uint16_t*)canvas.getBuffer(); if (!p) return;
  static int8_t sw = -1;                          // ordre des octets du tampon
  if (sw < 0) { uint16_t k = p[0]; canvas.drawPixel(0, 0, (uint16_t)0x1234); sw = p[0] != 0x1234; p[0] = k; }
  int x0 = x < 0 ? 0 : x, x1 = x + 64 > SCR_W ? SCR_W : x + 64, y0 = y < 0 ? 0 : y, y1 = y + 64 > SCR_H ? SCR_H : y + 64;
  for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) {
    uint16_t v = p[j * SCR_W + i]; if (sw) v = (uint16_t)((v >> 8) | (v << 8));
    v = (v >> 1) & 0x7BEF; p[j * SCR_W + i] = sw ? (uint16_t)((v >> 8) | (v << 8)) : v;
  }
}

static void drawBattery(int x, int y, int lvl, bool chg) {            // pile pixel art : 4 segments + pourcentage
  uint16_t col = lvl <= 15 ? P_R : (lvl <= 35 ? P_G : P_S);
  canvas.fillRect(x, y, 22, 11, P_K); canvas.fillRect(x + 22, y + 3, 3, 5, P_K); canvas.fillRect(x + 1, y + 1, 20, 9, P_B);
  int seg = (lvl + 12) / 25; if (seg > 4) seg = 4; if (seg < 1 && lvl > 0) seg = 1;
  for (int i = 0; i < seg; i++) canvas.fillRect(x + 2 + i * 5, y + 2, 4, 7, col);
  if (chg) { canvas.fillTriangle(x + 12, y + 1, x + 7, y + 6, x + 11, y + 6, P_K); canvas.fillTriangle(x + 10, y + 5, x + 14, y + 5, x + 9, y + 10, P_K); }
  char b[8]; snprintf(b, sizeof b, "%d%%", lvl); txt(b, x + 28, y + 2, &fonts::Font0, P_B, textdatum_t::top_left);
}

static uint16_t rainbow(int h) {
  h &= 255; int r, g, b;
  if (h < 85) { r = 255 - h * 3; g = h * 3; b = 0; } else if (h < 170) { h -= 85; r = 0; g = 255 - h * 3; b = h * 3; } else { h -= 170; r = h * 3; g = 0; b = 255 - h * 3; }
  return rgb(r, g, b);
}
struct Star { float x, y, v; };
static Star stars[40]; static bool starsInit = false;
static void initStars() { for (auto &s : stars) s = {(float)rnd(0, SCR_W), (float)rnd(0, SCR_H), 0.15f + (float)rnd(0, 100) / 120.0f}; starsInit = true; }

static uint32_t toastT = 0; static bool adapted = false;                                    // message "FLAT / UPRIGHT" apres une (re)stabilisation
static const uint16_t ACC_RGB[21][3] = {                       // couleur d'ambiance de chaque entree
  {120,200,120},{250,210,60},{120,160,255},{110,220,200},{250,120,90},{120,230,130},{90,190,255},{255,170,70},{240,70,70},{90,170,255},{70,200,230},{70,150,255},{170,90,240},{90,220,90},{200,200,220},{255,150,60},{90,220,170},{255,200,60},{120,210,255},{255,110,190},{170,176,200}};
[[maybe_unused]] static uint16_t accOf(int idx) { const uint16_t* c = ACC_RGB[idx % 21]; return rgb(c[0], c[1], c[2]); }

// ----------------------------------------------------------------------------- themes de couleurs du menu
struct Theme { const char* en; const char* fr; uint8_t acc[3], top[3], bot[3], mtnFar[3], mtnNear[3], ground[3]; };
static const Theme THEMES[] = {
  {"Auto",    "Auto",     {0, 0, 0},       {8, 8, 30},   {66, 26, 92},  {24, 14, 52}, {34, 18, 66}, {20, 10, 44}},   // couleur propre a chaque jeu
  {"Ocean",   "Ocean",    {60, 200, 255},  {4, 12, 34},  {10, 64, 110}, {8, 30, 62},  {10, 44, 84}, {6, 24, 50}},
  {"Sunset",  "Coucher",  {255, 130, 60},  {30, 8, 28},  {140, 44, 56}, {60, 16, 40}, {86, 24, 48}, {40, 10, 30}},
  {"Forest",  "Foret",    {90, 230, 120},  {4, 22, 16},  {16, 74, 50},  {8, 40, 30},  {12, 58, 40}, {6, 34, 24}},
  {"Sakura",  "Sakura",   {255, 130, 200}, {32, 8, 36},  {130, 44, 116},{66, 18, 70}, {94, 28, 90}, {44, 12, 50}},
  {"Gold",    "Or",       {255, 210, 80},  {22, 16, 4},  {100, 70, 12}, {50, 34, 8},  {74, 52, 10}, {36, 24, 6}},
  {"Mono",    "Mono",     {220, 224, 240}, {10, 10, 14}, {54, 54, 66},  {26, 26, 34}, {38, 38, 48}, {18, 18, 24}},
};
int  themeCount() { return sizeof(THEMES) / sizeof(THEMES[0]); }
const char* themeName(int i) { return g_lang ? THEMES[i].fr : THEMES[i].en; }
static inline uint16_t thc(const uint8_t* c) { return rgb(c[0], c[1], c[2]); }


static void drawMenu() {
  uint32_t t = millis();
  static const uint16_t PALA[4] = {P_S, P_G, P_R, P_B};
  uint16_t acc = g_rainbow ? PALA[(t / 140) & 3] : (g_theme ? thc(THEMES[g_theme].acc) : PALA[sel & 3]);
  ui::bg((int)(t / (g_rainbow ? 12 : 50)));
  // --- barre du haut
  canvas.fillRect(0, 0, SCR_W, 21, P_K); canvas.fillRect(0, 0, SCR_W, 19, P_D); canvas.fillRect(0, 0, SCR_W, 1, P_M); canvas.fillRect(0, 19, SCR_W, 1, P_G);
  drawBattery(4, 4, batLevel, batChg);
  char b[24]; snprintf(b, sizeof b, "%d/%d", sel + 1, NGAMES); txt(b, SCR_W - 4, 6, &fonts::Font0, P_B, textdatum_t::top_right);
  // titre centre ENTRE la pile (finit vers x = 56) et le compteur : avant il etait centre en x = 141 et sa largeur reelle
  // (~133 px en Font4) chevauchait "10/25".."25/25" (issue #16, photos M5Stack Grey / Core2 de Senshu-hiro2)
  const int titleCx = (58 + (SCR_W - 4 - (int)strlen(b) * 6 - 4)) / 2;
  if (!(toastT && t - toastT < 2200)) { const char* T = "AD ARCADE"; txt(T, titleCx + 1, 3, &fonts::Font4, P_R, textdatum_t::top_center); txtO(T, titleCx, 2, &fonts::Font4, P_G, P_K, textdatum_t::top_center); }
  // --- carrousel
  float pulse = (sinf(t * 0.008f) + 1) * 0.5f;
  for (int d = -1; d <= 1; d++) {
    int idx = (sel + d + NGAMES) % NGAMES;
    float px = SCR_W / 2 - 32 + (d - slide) * 82;
    int ix = (int)px, iy = 28 + (d == 0 ? (((t / 260) & 1) ? 0 : -1) : 5);
    if (ix > SCR_W || ix < -64) continue;
    float cen = 1.0f - fminf(1.0f, fabsf(d - slide));            // 1 = pile au centre
    canvas.fillRect(ix + 6, 98, 52, 3, P_K);                      // ombre au sol
    if (cen > 0.5f) {
      canvas.fillRect(ix - 6, iy - 6, 76, 76, P_K);               // cadre : noir, couleur d'ambiance, noir
      canvas.fillRect(ix - 5, iy - 5, 74, 74, pulse > 0.5f ? acc : P_B);
      canvas.fillRect(ix - 2, iy - 2, 68, 68, P_K);
      canvas.fillRect(ix - 5, iy - 5, 74, 1, P_B);
      for (int k = 0; k < 4; k++) { int cx = ix - 6 + (k & 1) * 74, cy = iy - 6 + (k >> 1) * 74; canvas.fillRect(cx - 1, cy - 1, 4, 4, P_K); canvas.fillRect(cx, cy, 2, 2, P_G); }
    }
    gameIcon(idx, ix, iy);
    if (cen < 0.5f) dim(ix, iy);
  }
  { int bob = (int)((t / 250) & 1); uint16_t ar = P_G;
    canvas.fillTriangle(3 - bob, 62, 14 - bob, 50, 14 - bob, 74, P_K); canvas.fillTriangle(6 - bob, 62, 13 - bob, 53, 13 - bob, 71, ar);
    canvas.fillTriangle(SCR_W - 3 + bob, 62, SCR_W - 14 + bob, 50, SCR_W - 14 + bob, 74, P_K); canvas.fillTriangle(SCR_W - 6 + bob, 62, SCR_W - 13 + bob, 53, SCR_W - 13 + bob, 71, ar); }
  // --- plaque du nom + pagination
  const char* nm = L(GAMES[sel].en, GAMES[sel].fr);
  canvas.fillRect(16, 103, 208, 21, P_K); canvas.fillRect(17, 104, 206, 19, P_B); canvas.fillRect(17, 104, 206, 2, P_L); canvas.fillRect(17, 121, 206, 2, P_L);
  canvas.fillRect(19, 106, 3, 3, acc); canvas.fillRect(218, 106, 3, 3, acc); canvas.fillRect(19, 118, 3, 3, acc); canvas.fillRect(218, 118, 3, 3, acc);
  txt(nm, SCR_W / 2 + 1, 106, &fonts::Font4, P_L, textdatum_t::top_center); txt(nm, SCR_W / 2, 105, &fonts::Font4, P_K, textdatum_t::top_center);
  for (int i = 0; i < NGAMES; i++) {                                                     // points de pagination
    int x = SCR_W / 2 - (NGAMES * 9) / 2 + i * 9 + 1; bool on = i == sel;
    canvas.fillRect(x, 127, on ? 6 : 4, on ? 6 : 4, P_K); canvas.fillRect(x + 1, 128, on ? 4 : 2, on ? 4 : 2, on ? acc : P_M);
  }
  if (toastT && t - toastT < 2200) {                                                     // posture detectee par le gyroscope
    bool flat = tilt::posture() == 0; int w = 104;                                         // a la place du titre (ne cache plus l'icone)
    canvas.fillRect(titleCx - w / 2, 2, w, 15, P_K); canvas.fillRect(titleCx + 1 - w / 2, 3, w - 2, 13, P_S);
    txt(flat ? L("FLAT MODE", "MODE A PLAT") : L("UPRIGHT MODE", "MODE DEBOUT"), titleCx, 6, &fonts::Font0, P_K, textdatum_t::top_center);
  }
}

// ----------------------------------------------------------------------------- ecran de veille
static float svx = 60, svy = 30, svdx = 0.9f, svdy = 0.7f; static int svGame = 0;
static void drawSaver() {
  canvas.fillScreen(0);
  for (int i = 0; i < 20; i++) { int sx = (i * 61 + 7) % SCR_W, sy = (i * 37 + 11) % SCR_H; if (((millis() / 400) + i) % 5) canvas.drawPixel(sx, sy, rgb(70, 74, 100)); }
  svx += svdx; svy += svdy; bool hit = false;
  if (svx < 0) { svx = 0; svdx = -svdx; hit = true; } if (svx > SCR_W - 64) { svx = SCR_W - 64; svdx = -svdx; hit = true; }
  if (svy < 0) { svy = 0; svdy = -svdy; hit = true; } if (svy > SCR_H - 64) { svy = SCR_H - 64; svdy = -svdy; hit = true; }
  if (hit) svGame = (svGame + 1) % NGAMES;
  gameIcon(svGame, (int)svx, (int)svy);
  present(0, 0);
}

static void toMenu() {
  music::end(); session::end(); stats::flush(); bgm::stop(); running = -1; slide = 0; g_quit = false; lastAct = millis(); saver = 0; if (adapted) { toastT = millis(); adapted = false; }
  M5.Speaker.stop(); applyBrightness(); g_btnCtrl = false; choosing = -1;
  sdbak::save();                                // issue #21 : copie des reglages / scores sur la carte SD (Cardputer seulement)
}

// ----------------------------------------------------------------------------- intro facon demo scene des annees 90
static void intro() {
  const char* SCROLL = "     WELCOME TO AD ARCADE ***  18 GAMES IN YOUR POCKET ***  TILT  PRESS  PLAY ***  "
                       "TETRIS  SNAKE  LUNAR LANDER  FLAP BIRD  RACING  FLIGHT  AND MORE ***  "
                       "37 FAMOUS TUNES TO PLAY ***  CODED ON AN ESP32 WITH LOVE ***  GREETINGS TO ALL M5 FANS ***  ENJOY !!!     ";
  const int SL = strlen(SCROLL);
  // nom de l'appareil reel (issue #11) : avant, "M5STICKC PLUS2" s'affichait sur tous les modeles
  char SUB[40]; snprintf(SUB, sizeof SUB, "WELCOME  -  %s EDITION", boardName());
  for (char* p = SUB; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
  static const int ARP[16] = {220, 262, 330, 440, 330, 262, 220, 262, 196, 247, 294, 392, 294, 247, 196, 247};
  if (!starsInit) initStars();
  float sx = SCR_W; int t = 0;
  btnUpdate();
  uint32_t nextF = millis();                    // issue #11 (Senshu-hiro2) : cadence fixe calee sur millis() -> meme tempo sur tous les appareils
  while (true) {
    btnUpdate();
    if (t > 15 && (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || BTN_PWR.wasPressed())) break;
    sx -= 5.0f; if (sx + SL * 12 < 0) break;
    canvas.fillScreen(rgb(4, 2, 16));
    for (int y = 0; y < SCR_H; y += 3) canvas.fillRect(0, y, SCR_W, 3, mixc(rgb(4, 2, 16), rgb(30, 12, 52), y * 256 / SCR_H));
    for (int k = 0; k < 3; k++) {                                              // barres "copper"
      int cy = 56 + (int)(sinf(t * 0.055f + k * 1.9f) * 38);
      uint16_t base = k == 0 ? rgb(255, 90, 40) : (k == 1 ? rgb(40, 200, 255) : rgb(230, 60, 255));
      for (int d = -8; d <= 8; d++) { int lvl = (9 - abs(d)) * 28; uint16_t c = mixc(rgb(8, 2, 20), base, lvl > 256 ? 256 : lvl); if (d == 0) c = mixc(base, TFT_WHITE, 120); canvas.drawFastHLine(0, cy + d, SCR_W, c); }
    }
    for (auto &st : stars) { st.x -= st.v * 2.5f; if (st.x < 0) { st.x += SCR_W; st.y = rnd(0, SCR_H); } canvas.drawPixel((int)st.x, (int)st.y, st.v > 0.8f ? TFT_WHITE : rgb(150, 150, 210)); }
    // logo : lettres qui tombent puis ondulent
    const char* LOGO = "AD ARCADE";
    for (int i = 0; i < 9; i++) {
      int tt = t - i * 4; if (tt < 0) continue;
      int y = 30 + (tt < 18 ? -((18 - tt) * (18 - tt)) / 3 : 0) + (int)(sinf(t * 0.14f + i * 0.7f) * 7);
      int x = 12 + i * 24; char ch[2] = {LOGO[i], 0}; if (ch[0] == ' ') continue;
      txt(ch, x + 3, y + 3, &fonts::Font0, rgb(10, 4, 30), textdatum_t::top_left, 4.0f);
      txt(ch, x + 1, y + 1, &fonts::Font0, TFT_WHITE, textdatum_t::top_left, 4.0f);
      txt(ch, x, y, &fonts::Font0, rainbow(i * 26 + t * 5), textdatum_t::top_left, 4.0f);
    }
    int n = (t - 50) / 2; if (n > (int)strlen(SUB)) n = strlen(SUB);
    if (n > 0) { char sb[40]; memcpy(sb, SUB, n); sb[n] = 0; txt(sb, SCR_W / 2, 78, &fonts::Font0, (t / 4) & 1 ? rgb(255, 230, 120) : TFT_WHITE, textdatum_t::top_center, 1.0f); }
    canvas.fillRect(0, 98, SCR_W, 37, rgb(0, 0, 0)); canvas.drawFastHLine(0, 98, SCR_W, rainbow(t * 4)); canvas.drawFastHLine(0, 99, SCR_W, rainbow(t * 4 + 60)); canvas.drawFastHLine(0, 134, SCR_W, rainbow(t * 4 + 120));
    for (int i = 0; i < SL; i++) {
      int x = (int)sx + i * 12; if (x < -12 || x > SCR_W) continue;
      char ch[2] = {SCROLL[i], 0}; if (ch[0] == ' ') continue;
      int y = 109 + (int)(sinf(t * 0.2f + i * 0.5f) * 7);
      txt(ch, x + 1, y + 1, &fonts::Font0, rgb(40, 20, 60), textdatum_t::top_left, 2.0f);
      txt(ch, x, y, &fonts::Font0, rainbow(i * 14 + t * 6), textdatum_t::top_left, 2.0f);
    }
    present(0, 0);
    if (t % 4 == 0) sfx(ARP[(t / 4) & 15] * ((t / 64) & 1 ? 2 : 1), 90);
    if (t % 16 == 0) sfx(ARP[(t / 16) & 3] / 2, 120, false);
    t++;
    nextF += 32; int32_t wait = (int32_t)(nextF - millis());   // 32 ms par image, quel que soit le temps de dessin
    if (wait > 0) delay(wait); else nextF = millis();          // appareil trop lent : on repart de maintenant
  }
  M5.Speaker.stop();
  for (int f = 0; f < 12; f++) {                                              // fondu en damier
    for (int by = 0; by < 9; by++) for (int bx = 0; bx < 15; bx++) if (((bx * 7 + by * 3) % 13) < f + 1) canvas.fillRect(bx * 16, by * 16, 16, 16, rgb(12, 10, 30));
    present(0, 0); delay(25);
  }
  sfx(660, 70); sfx(880, 70, false); sfx(1320, 140, false);
}

void setup() {
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;              // M5Unified ne demarre pas Serial par defaut : necessaire pour le journal de diagnostic (issue #8)
#ifdef AD_CARDPUTER
  M5Cardputer.begin(cfg, true);
#else
  M5.begin(cfg);
#endif
#if defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT
  // issue #11 (Senshu-hiro2) : sur USB CDC (StickS3, Cardputer) chaque ecriture Serial attendait
  // jusqu'a 100 ms (tx_timeout_ms du core) quand aucun terminal ne lit -> Input test saccade / fige
  Serial.setTxTimeoutMs(0);
#endif
  if (M5.getBoard() == m5::board_t::board_M5StickCPlus2) { pinMode(4, OUTPUT); digitalWrite(4, HIGH); }   // maintien de l'alimentation (StickC Plus2 uniquement)
  { auto bd = M5.getBoard();
    g_pwrIsC = bd == m5::board_t::board_M5Stack || bd == m5::board_t::board_M5StackCore2 || bd == m5::board_t::board_M5Tough
            || bd == m5::board_t::board_M5StackCoreS3 || bd == m5::board_t::board_M5StackCoreS3SE;
    if (g_pwrIsC) g_baseRot = 0; }                                                               // M5Stack Core : paysage normal (boutons en bas) = rotation 0 (teste sur Grey, issue #9)
  // journal de demarrage sur le port serie (115200) : aide les rapports de bug (issue #8)
  Serial.printf("[AD Arcade] v%s board=%d (%s) imu=%d pwrIsC=%d\n", AD_VERSION, (int)M5.getBoard(), boardName(), (int)M5.Imu.isEnabled(), (int)g_pwrIsC);
  M5.Display.setRotation(g_baseRot);
  if (M5.Display.width() < M5.Display.height()) g_baseRot = (g_baseRot + 1) & 3;   // securite : toujours en paysage (selon la version de M5GFX)
  applyRotation();
  sdbak::boot();                                // issue #21 : diagnostic NVS + restauration depuis la carte SD si la NVS a ete effacee
  mp.begin("arcade", false);
  sel = mp.getInt("sel", 0); if (sel < 0 || sel >= NGAMES) sel = 0;
  g_bright = mp.getInt("bri", 2); if (g_bright < 0 || g_bright > 4) g_bright = 2;
  g_vol = mp.isKey("vol") ? mp.getInt("vol", 3) : (mp.getBool("snd", true) ? 3 : 0); if (g_vol < 0 || g_vol > 5) g_vol = 3;
  g_diff = mp.getInt("diff", 1); if (g_diff < 0 || g_diff > 2) g_diff = 1;
  g_unlockAll = mp.getBool("unl", false); g_noIntro = mp.getBool("ni", false); g_crt = mp.getBool("crt", false); g_invert = mp.getBool("inv", false); g_rainbow = mp.getBool("rbw", false); applyFx();
  g_skin = mp.getInt("skin", 0); if (g_skin < 0 || g_skin >= skin::count()) g_skin = 0;
  g_music = mp.getBool("mus", true);
  g_lang = mp.getInt("lang", 0) ? 1 : 0; g_theme = mp.getInt("theme", 0); if (g_theme < 0 || g_theme >= themeCount()) g_theme = 0;
  g_sleepIdx = mp.getInt("slp", 1); if (g_sleepIdx < 0 || g_sleepIdx > 4) g_sleepIdx = 1;
  g_ctrl = mp.getInt("ctl", 0); if (g_ctrl < 0 || g_ctrl > 2) g_ctrl = 0; g_flip = mp.getBool("flip", false); applyRotation();
  applyBrightness();
  applyVolume();
  canvas.setColorDepth(16);
  canvas.createSprite(SCR_W, SCR_H);
  tilt::load();
  if (g_skin && !skin::unlocked(g_skin)) g_skin = 0;                    // securite : apparence non debloquee
  if (!g_noIntro) intro();
  if (tilt::valid()) { tilt::zero(); if (M5.Imu.isEnabled()) toastT = millis(); }             // stabilisation unique : la position tenue au demarrage = "a plat" pour tous les jeux
#ifndef AD_SKIPWIZ                              // AD_SKIPWIZ : .bin de test pour l'emulateur (le calibrage demande d'incliner l'appareil)
  else wizard::begin();                         // premier demarrage : assistant (langue, calibrage, date + heure)
#endif
  lastAct = millis();
}

void loop() {
  btnUpdate();
  bool anyBtn = M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || BTN_PWR.wasPressed();
  if (itest::active()) {                                                    // test des boutons (issue #8) : A+B ou PWR maintenus = sortir
    if (g_pwrHold || BTN_PWR.pressedFor(1500)) { itest::end(); sfx(440, 60); sfx(330, 90, false); } else itest::loop();
    lastAct = millis(); return;
  }
  if (wizard::active()) { wizard::loop(); lastAct = millis(); return; }
  if (tilt::calibrating()) { tilt::calibrationStep(); lastAct = millis(); return; }
  if (running >= 0) {
    if (BTN_PWR.pressedFor(1500) || g_pwrHold || g_quit) { sfx(440, 60); sfx(330, 90, false); toMenu(); return; }
    GAMES[running].loop();
    stats::tick(running < trophy::T_GAMES ? running : session::activeGame());
    return;
  }
  if (choosing >= 0) {                                                      // ecran de choix des commandes
    if (M5.BtnB.wasPressed() || BTN_PWR.wasPressed()) { chooseSel ^= 1; sfx(1200, 15); }
    if (M5.BtnA.wasPressed()) {
      ctrl::remember(choosing, chooseSel == 1); sfx(880, 40); sfx(1320, 60, false);
      if (!chooseSel && tilt::adapt()) adapted = true;
      g_quit = false; sel = choosing; choosing = -1; gameBegin(sel); running = sel; lastAct = millis(); return;
    }
    drawChoose(); present(0, 0); lastAct = millis(); return;
  }
  uint32_t now = millis();
  // ----- ecran de veille (uniquement dans le menu)
  if (saver) {
    if (anyBtn) { saver = 0; applyBrightness(); lastAct = now; if (M5.BtnB.isPressed()) g_bChord = true; return; }   // le 1er appui reveille seulement (B : ne pas avancer au relachement)
    if (saver == 1) { drawSaver(); delay(16); if (now - lastAct > SLEEP_MS[g_sleepIdx] + 60000) { saver = 2; M5.Display.setBrightness(0); } }
    else delay(40);
    return;
  }
  if (anyBtn) lastAct = now;
  if (SLEEP_MS[g_sleepIdx] && now - lastAct > SLEEP_MS[g_sleepIdx]) { saver = 1; M5.Display.setBrightness(BRI[g_bright] > 40 ? 40 : BRI[g_bright]); return; }
  if (now - batT > 3000 || batT == 0) {
    batT = now; int l = M5.Power.getBatteryLevel(); if (l >= 0) batLevel = l > 100 ? 100 : l;
    batChg = M5.Power.isCharging() == m5::Power_Class::is_charging;
  }
  int nav = navStep();                                                      // B court = suivant, B maintenu / PWR = precedent (issue #12)
  if (nav > 0) { sel = (sel + 1) % NGAMES; slide = -1; sfx(1200, 20); }
  if (nav < 0) { sel = (sel + NGAMES - 1) % NGAMES; slide = 1; sfx(1000, 20); }
  if (slide != 0) { slide *= 0.7f; if (fabsf(slide) < 0.03f) slide = 0; }
  if (M5.BtnA.wasPressed()) {
    mp.putInt("sel", sel); sfx(880, 50); sfx(1320, 90, false);
    if (ctrl::supports(sel) && g_ctrl == 0) { choosing = sel; chooseSel = ctrl::remembered(sel); return; }   // inclinaison ou boutons ?
    if (tilt::adapt()) adapted = true;                                      // detecte a plat / debout et re-stabilise si besoin
    g_quit = false; if (sel < trophy::T_GAMES) gameBegin(sel); else GAMES[sel].begin(); running = sel;
    return;
  }
  drawMenu();
  present(0, 0);
}
