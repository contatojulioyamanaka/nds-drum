#include <nds.h>
#include <stdio.h>

int main(void) {
  consoleDemoInit();
  iprintf("Drum Machine\n");
  while (1) {
    swiWaitForVBlank();
  }
  return 0;
}
