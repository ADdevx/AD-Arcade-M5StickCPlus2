// Banc v1.10.5 : joue Invaders, Meteors et Stack en lisant leurs variables internes (vagues, etoiles, score apres 220 blocs).
// Compiler avec tools/hs/build_fix.sh ; code de sortie 0 = tout est bon.
#include <M5Unified.h>
#include <Preferences.h>
#include <fstream>
#include <sstream>
#include "../../src/main.cpp"
#include "../../src/invaders.cpp"
#include "../../src/space.cpp"
#include "../../src/stack.cpp"
lgfx::IFont fonts::Font0{0}, fonts::Font2{2}, fonts::Font4{4}, fonts::Font8{8}, fonts::Font8x8C64{9}, fonts::AsciiFont8x16{10};
std::vector<TextRec> g_texts; M5_ M5; Ser_ Serial;
std::map<std::string,int>& Preferences::store() { static std::map<std::string,int> m; return m; }
static uint32_t g_us = 1000000, g_rand = 12345;
uint32_t micros() { return g_us; } uint32_t millis() { return g_us/1000; } void delay(uint32_t ms) { }
uint32_t esp_random() { g_rand = g_rand*1664525u+1013904223u; return g_rand>>8; }
static float g_ax=0,g_ay=0,g_az=1;
void Imu_::getAccel(float* x,float* y,float* z) { *x=g_ax; *y=g_ay; *z=g_az; }
static m5::rtc_date_t g_rtc;
static m5::rtc_time_t g_rtt{10,30,0}; m5::rtc_time_t Rtc_::getTime(){return g_rtt;} void Rtc_::setTime(const m5::rtc_time_t& t){g_rtt=t; fprintf(stderr,"RTC time %d:%02d\n",t.hours,t.minutes);}
m5::rtc_date_t Rtc_::getDate() { return g_rtc; } void Rtc_::setDate(const m5::rtc_date_t& d) { g_rtc = d; fprintf(stderr, "RTC set %d-%d-%d\n", d.year, d.month, d.date); }
void M5Canvas::pushSprite(int,int) {}
static int bad = 0;
static void check(bool ok, const char* what) { printf("%s %s\n", ok ? "OK  " : "FAIL", what); if (!ok) bad++; }
static void tickF(void (*fn)(), bool a = false) { M5.BtnA.wp = a; g_us += 20000; g_texts.clear(); fn(); M5.BtnA.wp = false; }
int main() {
  g_rtc.year = 2026; g_rtc.month = 12; g_rtc.date = 22;
  { Preferences p; p.begin("tilt", false); p.putBool("ok", true); p.putInt("ax", 0); p.putInt("ay", 1); p.putInt("sx", 1); p.putInt("sy", 1); }
  setup();
  // --- Invaders : 12 vagues de suite, puis partie perdue et record garde
  { using namespace invaders;
    begin(); tickF(invaders::loop, true); check(state == PLAY && wave == 1, "invaders demarre vague 1");
    bool ok = true; uint32_t s0 = 0;
    for (int w = 1; w <= 12; w++) {
      invul = 100000; lives = 3;
      for (int r = 0; r < AROWS; r++) for (int c = 0; c < ACOLS; c++) alive[r][c] = 0;
      alive[0][3] = 1; nAlive = 1; pb = true; pbx = gx + 3 * APX + 8; pby = gy + 16; for (auto& b : bombs) b.on = false;
      int t = 0; while (state == PLAY && t++ < 20) tickF(invaders::loop);
      if (state != WAVEUP) { ok = false; printf("   vague %d : pas de WAVEUP\n", w); break; }
      t = 0; while (state == WAVEUP && t++ < 200) tickF(invaders::loop, t == 5);
      if (state != PLAY || wave != w + 1 || nAlive != AROWS * ACOLS || t < 70 || t > 90 || score <= s0) { ok = false; printf("   apres vague %d : state %d wave %d alive %d t %d\n", w, (int)state, wave, nAlive, t); break; }
      s0 = score;
    }
    check(ok, "invaders enchaine 12 vagues (score conserve)");
    invul = 0; lives = 1; bombs[0] = {padX, (float)SHIP_Y, true}; int t = 0; while (state == PLAY && t++ < 20) tickF(invaders::loop);
    check(state == OVER && best >= s0, "invaders game over + record"); }
  // --- Meteors : les etoiles defilent et reviennent en haut
  { using namespace space;
    begin(); tickF(space::loop); float y0[36]; for (int i = 0; i < 36; i++) y0[i] = space::stars[i].y; for (int i = 0; i < 10; i++) tickF(space::loop);
    int mv = 0, out = 0; for (int i = 0; i < 36; i++) if (space::stars[i].y != y0[i]) mv++;
    for (int i = 0; i < 2000; i++) { tickF(space::loop); for (auto& s : space::stars) if (s.y < 0 || s.y > SCR_H || s.x < 0 || s.x >= SCR_W) out++; }
    check(mv == 36, "meteors : 36 etoiles bougent"); check(out == 0, "meteors : etoiles dans l'ecran"); }
  // --- Stack : 500 poses parfaites, score = nombre d'etages, camera continue
  { using namespace stack;
    begin(); tickF(stack::loop, true); bool ok = true; float maxJump = 0;
    for (int k = 1; k <= 500; k++) {
      for (int q = 0; q < 40; q++) tickF(stack::loop);
      float top = layerY(n - 1); mx = LY[n - 1].x; mw = LY[n - 1].w; drop();
      float d = fabsf(layerY(n - 2) - top); if (d > maxJump) maxJump = d;
      if (floors() != k) { ok = false; printf("   pose %d : score %d\n", k, floors()); break; }
    }
    check(ok, "stack : 500 etages comptes"); check(maxJump < 0.01f, "stack : image sans saut");
    mx = -200; drop(); check(state == OVER && best == 500, "stack : record 500"); }
  printf(bad ? "%d ECHEC(S)\n" : "TOUT OK\n", bad); return bad;
}
