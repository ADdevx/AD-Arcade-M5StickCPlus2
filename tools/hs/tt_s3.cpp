// Test #36 (v1.10.2) : Tetris en mode boutons sur StickS3 (PWR illisible) et #16 aIsLeft sur StickS3
#include "../../src/tetris.cpp"
#include <cstdio>
extern void lr_frame(bool aWp, bool aHeld, bool bWp, bool bHeld);
static void run(bool aW, bool aH, bool bW, bool bH, int n) { for (int i = 0; i < n; i++) { lr_frame(i == 0 && aW, aH, i == 0 && bW, bH); tetris::loop(); } }
static void start() { g_flip = false; g_btnCtrl = true; tetris::begin(); lr_frame(true, false, false, false); tetris::loop(); run(false, false, false, false, 3); }
void s3_tests() {
  printf("aIsLeft=%d (attendu 1)\n", (int)aIsLeft());
  start(); int x0 = tetris::cur.x; run(true, true, false, false, 2); int x1 = tetris::cur.x; run(true, true, false, false, 20); int x2 = tetris::cur.x; run(false,false,false,false,3);
  printf("A tenu : 2 images dx=%d (attendu 0), 22 images dx=%d (attendu <0)\n", x1 - x0, x2 - x0);
  start(); x0 = tetris::cur.x; run(false, false, true, true, 22); printf("B tenu : dx=%d (attendu >0)\n", tetris::cur.x - x0); run(false,false,false,false,3);
  start(); x0 = tetris::cur.x; int r0 = tetris::cur.r, y0 = tetris::cur.y;
  run(true, true, true, true, 5); run(false, false, false, false, 2);
  printf("A+B tape : dr=%d (attendu !=0) dx=%d (attendu 0)\n", tetris::cur.r - r0, tetris::cur.x - x0);
  start(); y0 = tetris::cur.y; int t0 = tetris::cur.t; run(true, true, true, true, 20); run(false, false, false, false, 2);
  printf("A+B tenu : piece changee=%d ou y %d->%d (attendu chute)\n", (int)(tetris::cur.t != t0 || tetris::cur.y < y0), y0, tetris::cur.y);
}
