// ============================================================================
//  TOUCHES DU CARDPUTER (issue #22, idee de NiNE99410) - v1.9.6
//  - 7 actions : A, B, PAUSE (= PWR), GAUCHE, DROITE, HAUT, BAS. Chacune a UNE touche choisie dans Reglages > Keys,
//    gardee dans Preferences "keys" (k0..k6). Les touches d'origine restent toujours actives pour A / B / PAUSE
//    (Entree, Espace, Go / Tab, Ctrl / Suppr, `) : impossible de se bloquer en se trompant.
//  - Volume : touches = (+) et - depuis n'importe quel ecran (sauf si elles servent a une action).
//  Ecran Reglages > Keys : B / PWR = ligne suivante / precedente, A = changer (puis appuyer sur la nouvelle touche).
// ============================================================================
#include "common.h"

#ifdef AD_CARDPUTER
#include <M5Cardputer.h>

namespace keymap {
static const uint8_t DEF[NACT] = { KEY_ENTER, KEY_TAB, KEY_BACKSPACE, ',', '/', ';', '.' };
static uint8_t keys[NACT] = { KEY_ENTER, KEY_TAB, KEY_BACKSPACE, ',', '/', ';', '.' };
static bool loaded = false;

static bool valid(uint8_t c) {                     // touche utilisable : lettre, chiffre, ponctuation, Entree, Tab, Suppr, Espace
  return c == KEY_ENTER || c == KEY_TAB || c == KEY_BACKSPACE || (c >= 0x20 && c < 0x7f);
}
void load() {
  Preferences p; p.begin("keys", true); char k[4];
  for (int i = 0; i < NACT; i++) { snprintf(k, sizeof k, "k%d", i); int v = p.getInt(k, DEF[i]); keys[i] = valid((uint8_t)v) ? (uint8_t)v : DEF[i]; }
  p.end(); loaded = true;
}
static void save() {
  Preferences p; p.begin("keys", false); char k[4];
  for (int i = 0; i < NACT; i++) { snprintf(k, sizeof k, "k%d", i); p.putInt(k, keys[i]); }
  p.end();
}
uint8_t key(int a) { if (!loaded) load(); return (a >= 0 && a < NACT) ? keys[a] : 0; }
bool down(int a) { return M5Cardputer.Keyboard.isKeyPressed((char)key(a)); }
bool used(uint8_t c) { if (!loaded) load(); for (int i = 0; i < NACT; i++) if (keys[i] == c) return true; return false; }
void reset() { for (int i = 0; i < NACT; i++) keys[i] = DEF[i]; save(); }
void set(int a, uint8_t c) {                       // une touche deja prise par une autre action : on echange les deux
  if (a < 0 || a >= NACT || !valid(c)) return;
  for (int i = 0; i < NACT; i++) if (i != a && keys[i] == c) keys[i] = keys[a];
  keys[a] = c; save();
}
const char* keyName(uint8_t c) {
  static char b[8];
  if (c == KEY_ENTER) return "ENTER"; if (c == KEY_TAB) return "TAB"; if (c == KEY_BACKSPACE) return "DEL"; if (c == ' ') return "SPACE";
  b[0] = (c >= 'a' && c <= 'z') ? (char)(c - 32) : (char)c; b[1] = 0; return b;
}
// premiere touche utilisable appuyee (0 = aucune). Les touches de modification (Fn, Shift, Ctrl, Alt, Opt) sont ignorees.
uint8_t pressed() {
  auto& kb = M5Cardputer.Keyboard;
  for (const auto& p : kb.keyList()) { uint8_t c = (uint8_t)kb.getKeyValue(p).value_first; if (valid(c)) return c; }
  return 0;
}

// ----------------------------------------------------------------------------- ecran Reglages > Keys
static const char* NAME_EN[NACT] = { "A (select)", "B", "Pause / back", "Left", "Right", "Up", "Down" };
static const char* NAME_FR[NACT] = { "A (valider)", "B", "Pause / retour", "Gauche", "Droite", "Haut", "Bas" };
static const int NROW = NACT + 2;                  // + "Reset" + "Back"
static int sel = 0, top = 0; static bool on = false, wait = false, released = false;

bool active() { return on; }
void stop() { on = false; wait = false; }
void begin() { if (!loaded) load(); on = true; sel = 0; top = 0; wait = false; }

void loop() {
  if (wait) {                                      // attente de la nouvelle touche : d'abord tout relacher (l'appui sur A / Entree)
    uint8_t c = pressed();
    if (!released) { if (!c && !M5.BtnA.isPressed()) released = true; }
    else if (c) { set(sel, c); wait = false; sfx(1100, 40); sfx(1500, 60, false); }
  } else {
    int nav = navStep();
    if (nav > 0) { sel = (sel + 1) % NROW; sfx(1200, 15); }
    else if (nav < 0) { sel = (sel + NROW - 1) % NROW; sfx(1000, 15); }
    else if (M5.BtnA.wasPressed()) {
      if (sel < NACT) { wait = true; released = false; sfx(880, 30); }
      else if (sel == NACT) { reset(); sfx(1100, 40); sfx(800, 60, false); }
      else { on = false; sfx(1000, 20); return; }
    }
  }
  ui::bg((int)(millis() / 60));
  ui::header(L("KEYS", "TOUCHES"), P_G);
  const int RH = 14, LY = 20, VIS = 7;
  if (sel < top) top = sel; if (sel > top + VIS - 1) top = sel - (VIS - 1);
  canvas.fillRect(3, LY - 1, SCR_W - 6, VIS * RH + 2, P_K); canvas.fillRect(4, LY, SCR_W - 8, VIS * RH, P_B);
  for (int i = top; i < top + VIS && i < NROW; i++) {
    int y = LY + (i - top) * RH; bool s = i == sel;
    if (s) { canvas.fillRect(4, y, SCR_W - 8, RH, P_K); canvas.fillRect(5, y + 1, SCR_W - 10, RH - 2, P_S); }
    else canvas.fillRect(4, y + RH - 1, SCR_W - 8, 1, P_L);
    const char* n = i < NACT ? (g_lang ? NAME_FR : NAME_EN)[i] : (i == NACT ? L("Reset to default", "Touches d'origine") : L("Back", "Retour"));
    txt(n, 10, y + 3, &fonts::Font0, P_K);
    if (i < NACT) {
      bool blink = s && wait && (millis() / 250) % 2;
      const char* v = s && wait ? (blink ? "?" : "") : keyName(keys[i]);
      canvas.fillRect(SCR_W - 62, y + 2, 52, RH - 4, P_K); canvas.fillRect(SCR_W - 61, y + 3, 50, RH - 6, s && wait ? P_R : P_L);
      txt(v, SCR_W - 36, y + 3, &fonts::Font0, P_K, textdatum_t::top_center);
    }
  }
  ui::footer(wait ? L("Press the new key", "Appuie sur la nouvelle touche")
                  : L("A: change  Enter/Tab/Del always work", "A : changer  Entree/Tab/Suppr marchent"));
  present(0, 0); delay(10);
}
}  // namespace keymap

#else
namespace keymap {
void load() {} uint8_t key(int) { return 0; } bool down(int) { return false; } bool used(uint8_t) { return false; }
void reset() {} void set(int, uint8_t) {} const char* keyName(uint8_t) { return ""; } uint8_t pressed() { return 0; }
bool active() { return false; } void stop() {} void begin() {} void loop() {}
}
#endif
