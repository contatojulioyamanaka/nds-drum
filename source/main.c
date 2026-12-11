#include <nds.h>
#include <fat.h>
#include <stdio.h>

#define TRACKS 8
u8 grid[TRACKS][16];
int step = 0, bpm = 120, tick = 0;

int main(void) {
  fatInitDefault();
  consoleDemoInit();
  iprintf("Drum Machine\nToque na tela\n");
  while (1) {
    scanKeys();
    if (keysDown() & KEY_TOUCH) {
      touchPosition t; touchRead(&t);
      int x = t.px / 16, y = t.py / 24;
      if (y < TRACKS && x < 16) grid[y][x] ^= 1;
    }
    if (++tick >= 900 / bpm) {
      tick = 0; step = (step + 1) & 15;
      for (int i = 0; i < TRACKS; i++)
        if (grid[i][step]) { /* tocar sample i aqui */ }
    }
    swiWaitForVBlank();
  }
  return 0;
}
