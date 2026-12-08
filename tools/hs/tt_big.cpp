// Test #36 (v1.10.3) : Tetris DEBOUT sur M5Stack (ecran 320x240), BIG=1
#include "../../src/tetris.cpp"
#include <cstdio>
extern void lr_frame(bool aWp, bool aHeld, bool bWp, bool bHeld);
static void run(bool aW, bool aH, bool bW, bool bH, int n, bool c = false) { for (int i = 0; i < n; i++) { lr_frame(i == 0 && aW, aH, i == 0 && bW, bH); M5.BtnPWR.held = c; M5.BtnPWR.tick(); tetris::loop(); } }
static void start() { g_flip = false; g_btnCtrl = true; tetris::begin(); lr_frame(true, false, false, false); tetris::loop(); run(false, false, false, false, 3); }
static void shot(const char* n) {
  FILE* f = fopen(n, "wb"); fprintf(f, "P6\n%d %d\n255\n", M5.Display.upW, M5.Display.upH);
  const uint16_t* b = (const uint16_t*)M5.Display.upBuf;
  for (int i = 0; i < M5.Display.upW * M5.Display.upH; i++) { uint16_t c = b[i]; if (tetris::swap16) c = (uint16_t)((c >> 8) | (c << 8)); fputc(((c >> 11) & 31) << 3, f); fputc(((c >> 5) & 63) << 2, f); fputc((c & 31) << 3, f); } fclose(f);
}
void big_tests() {
  printf("bigUpright=%d hint=%s\n", (int)bigUpright(), ctrl::hint(12));
  g_flip = false; g_btnCtrl = false; tetris::begin(); run(false,false,false,false,2); shot("big_title.ppm");
  printf("push x=%d y=%d w=%d h=%d (attendu 92 0 135 240)\n", M5.Display.upX, M5.Display.upY, M5.Display.upW, M5.Display.upH);
  start(); int x0 = tetris::cur.x; run(true, true, false, false, 6); printf("A tenu : dx=%d (attendu <0)\n", tetris::cur.x - x0); run(false,false,false,false,3);
  start(); x0 = tetris::cur.x; run(false, false, false, false, 6, true); printf("C tenu : dx=%d (attendu >0)\n", tetris::cur.x - x0); run(false,false,false,false,3);
  start(); tetris::cur.t = 2; int r0 = tetris::cur.r; x0 = tetris::cur.x; run(false, false, true, true, 1); run(false,false,false,false,2); printf("t=%d B : dr=%d (attendu !=0) dx=%d (attendu 0)\n", tetris::cur.t, tetris::cur.r - r0, tetris::cur.x - x0);
  for (int i = 0; i < 200; i++) run(false,false,false,false,1); shot("big_play.ppm");
}
