// ============================================================================
//  TEST DES BOUTONS (issue #8) - ecran de diagnostic pour les rapports de bug
//  Montre l'etat brut de A / B / PWR, du bouton Go et du clavier (Cardputer), et du capteur de mouvement.
//  Ouvert depuis Reglages > Input test, ou en maintenant B 2 s sur l'ecran de langue du premier demarrage
//  (c'est la que le bug #8 bloquait). Sortie : A+B maintenus ou PWR maintenu. Les changements sont aussi
//  ecrits sur le port serie (115200).
// ============================================================================
#include "common.h"
#ifdef AD_CARDPUTER
#include <M5Cardputer.h>
#endif

namespace itest {
static bool on = false;
static int nA = 0, nB = 0, nP = 0;

bool active() { return on; }
void begin() { on = true; nA = nB = nP = 0; Serial.printf("[AD Arcade] input test v%s board=%d (%s)\n", AD_VERSION, (int)M5.getBoard(), boardName()); }
void end() { on = false; }

static void key(int x, int y, const char* name, bool down, int count) {
  canvas.fillRect(x, y, 70, 26, P_K);
  canvas.fillRect(x + 1, y + 1, 68, 24, down ? P_S : P_L);
  txt(name, x + 35, y + 2, &fonts::Font2, P_K, textdatum_t::top_center);
  char b[12]; snprintf(b, sizeof b, "x%d", count);
  txt(b, x + 35, y + 17, &fonts::Font0, P_K, textdatum_t::top_center);
}

// Issue #11 (patch Senshu-hiro2, v1.9.5) : le bouton power du StickS3 n'est pas lisible -> pas de case PWR ;
// sur M5Stack, PWR = bouton C -> case et aide nommees "C" ; memoire PSRAM affichee si presente.
static bool pwrShown() { return M5.getBoard() != m5::board_t::board_M5StickS3; }

void loop() {
  if (M5.BtnA.wasPressed()) { nA++; Serial.println("[AD Arcade] A pressed"); sfx(1200, 15); }
  if (M5.BtnB.wasPressed()) { nB++; Serial.println("[AD Arcade] B pressed"); sfx(1000, 15); }
  if (pwrShown() && BTN_PWR.wasPressed()) { nP++; Serial.println("[AD Arcade] PWR pressed"); sfx(800, 15); }

  canvas.fillScreen(P_D);
  ui::header("INPUT TEST", P_G);
  char b[64];
  snprintf(b, sizeof b, "v%s  %s  imu %s", AD_VERSION, boardName(), M5.Imu.isEnabled() ? "on" : "off");   // nom de la carte (issue #11)
  txt(b, SCR_W / 2, 20, &fonts::Font0, P_B, textdatum_t::top_center);

  key(8, 30, "A", M5.BtnA.isPressed(), nA);
  key(85, 30, "B", M5.BtnB.isPressed(), nB);
  if (pwrShown()) key(162, 30, g_pwrIsC ? "C" : "PWR", BTN_PWR.isPressed(), nP);

  int y = 61;
#ifdef AD_CARDPUTER
  {
    auto &kb = M5Cardputer.Keyboard;
    auto &ks = kb.keysState();
    bool go = !m5gfx::gpio_in(GPIO_NUM_0);
    snprintf(b, sizeof b, "Go(G0): %s   keys: %d", go ? "DOWN" : "up", (int)kb.keyList().size());
    txt(b, 8, y, &fonts::Font0, P_B); y += 11;
    int n = 0; char list[40] = "";
    for (const auto &p : kb.keyList()) {
      if (n > 32) break;
      uint8_t c = kb.getKeyValue(p).value_first;
      n += snprintf(list + n, sizeof list - n, c > 32 && c < 127 ? "%c " : "%02X ", c);
    }
    snprintf(b, sizeof b, "> %s", list);
    txt(b, 8, y, &fonts::Font0, P_S); y += 11;
    snprintf(b, sizeof b, "enter %d  space %d  tab %d  del %d  ctrl %d", ks.enter, ks.space, ks.tab, ks.del, ks.ctrl);
    txt(b, 8, y, &fonts::Font0, P_B); y += 11;
    static size_t last = 0;
    if (kb.keyList().size() != last) { last = kb.keyList().size(); Serial.printf("[AD Arcade] keys=%d go=%d %s\n", (int)last, (int)go, list); }
  }
#endif
  if (M5.Imu.isEnabled()) {
    float ax = 0, ay = 0, az = 0; M5.Imu.getAccel(&ax, &ay, &az);
    snprintf(b, sizeof b, "accel  x %+.2f  y %+.2f  z %+.2f", ax, ay, az);
    txt(b, 8, y, &fonts::Font0, P_B); y += 11;
  }
  int bat = M5.Power.getBatteryLevel();
  snprintf(b, sizeof b, "bat %d%%", bat);
  txt(b, 8, y, &fonts::Font0, P_L);
  sdbak::diag(b, sizeof b);                          // issue #21 / #11 : memoire libre, place NVS, nombre de demarrages
  txt(b, 62, y, &fonts::Font0, P_G);
#ifndef ZTEST
  if (ESP.getPsramSize() > 512) {
    y += 11; snprintf(b, sizeof b, "PSRAM %u/%u kB free", (unsigned)(ESP.getFreePsram() / 1024), (unsigned)(ESP.getPsramSize() / 1024));
    txt(b, 8, y, &fonts::Font0, P_G);
  }
#endif

  if (!pwrShown()) ui::footer(L("hold A+B: exit", "A+B longs : sortir"));
  else if (g_pwrIsC) ui::footer(L("hold A+B or C: exit", "A+B ou C longs : sortir"));
  else ui::footer(L("hold A+B or PWR: exit", "A+B ou PWR longs : sortir"));
  present(0, 0); delay(10);
}
}  // namespace itest
