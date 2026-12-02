// Test #16 bis : bouton physiquement a gauche = action de gauche dans Tetris et Snake (mode boutons)
#include "../../src/tetris.cpp"
#include "../../src/snake.cpp"
#include <cstdio>
extern void lr_frame(bool aWp, bool aHeld, bool bWp, bool bHeld);
int lr_tetris(bool flip) {
  g_flip = flip; g_btnCtrl = true; tetris::begin();
  lr_frame(true, false, false, false); tetris::loop();                 // TITLE -> PLAY
  int x0 = tetris::cur.x;
  for (int i = 0; i < 30; i++) { lr_frame(i == 0, true, false, false); tetris::loop(); }   // A maintenu
  int x1 = tetris::cur.x;
  for (int i = 0; i < 5; i++) { lr_frame(false, false, false, false); tetris::loop(); }
  return x1 - x0;
}
int lr_snake(bool flip) {
  g_flip = flip; g_btnCtrl = true; snake::begin();
  lr_frame(true, false, false, false); snake::loop();                  // TITLE -> PLAY
  int d0 = snake::dir;
  lr_frame(true, false, false, false); snake::loop();                  // A
  for (int i = 0; i < 40; i++) { lr_frame(false, false, false, false); snake::loop(); }
  return d0 * 10 + snake::dir;
}
