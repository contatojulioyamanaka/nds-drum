#include <nds.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#define TRACKS 8
#define STEPS 16
#define RATE 16000
#define MAXLEN 6000
#define CW 16
#define CH 22
#define C(r,g,b) (RGB15(r,g,b) | BIT(15))

static s8 smp[TRACKS][MAXLEN] __attribute__((aligned(32)));
static int slen[TRACKS];
static u8 grid[TRACKS][STEPS];
static u16 *fb;
static int step = STEPS - 1, bpm = 120, acc = 0;
static bool playing = true;
static u32 rng = 12345;

static const u16 col[TRACKS] = {
  C(31,6,6), C(31,20,4), C(28,28,4), C(8,28,8),
  C(4,26,28), C(8,12,31), C(22,8,31), C(31,8,22)
};

static int rnd(void) {
  rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
  return (int)(rng & 0xFF) - 128;
}

static void synth(int t, int len, float f0, float f1, float tn, float nz) {
  float ph = 0; int prev = 0;
  slen[t] = len;
  for (int i = 0; i < len; i++) {
    float k = (float)i / len;
    float env = 1.0f - k; env *= env;
    float f = f0 + (f1 - f0) * k;
    ph += 6.2831853f * f / RATE;
    int n = rnd();
    float hp = (n - prev) / 256.0f; prev = n;
    float v = (sinf(ph) * tn + hp * nz) * env * 127.0f;
    if (v > 127) v = 127;
    if (v < -128) v = -128;
    smp[t][i] = (s8)v;
  }
}

static void makeSamples(void) {
  synth(0, 5000, 160, 45, 1.0f, 0.0f);   // kick
  synth(1, 3500, 220, 170, 0.6f, 0.9f);  // snare
  synth(2, 900, 0, 0, 0.0f, 1.0f);       // hat fechado
  synth(3, 5000, 0, 0, 0.0f, 0.9f);      // hat aberto
  synth(4, 2600, 900, 700, 0.2f, 1.0f);  // clap
  synth(5, 4500, 130, 70, 1.0f, 0.0f);   // tom
  synth(6, 3000, 560, 540, 0.9f, 0.05f); // cowbell
  synth(7, 1200, 1000, 700, 0.7f, 0.3f); // rim
  DC_FlushRange(smp, sizeof(smp));
}

static void rect(int x, int y, int w, int h, u16 c) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++)
      fb[j * 256 + i] = c;
}

static void drawCell(int t, int s) {
  bool on = grid[t][s], head = (s == step);
  u16 c;
  if (on) c = head ? C(31,31,31) : col[t];
  else if (head) c = C(10,10,10);
  else c = (s % 4 == 0) ? C(6,6,7) : C(3,3,4);
  rect(s * CW + 1, t * CH + 1, CW - 2, CH - 2, c);
}

static void drawColumn(int s) {
  for (int t = 0; t < TRACKS; t++) drawCell(t, s);
}

static void drawAll(void) {
  for (int s = 0; s < STEPS; s++) drawColumn(s);
}

static void showInfo(void) {
  consoleClear();
  printf("Drum Machine\n\n");
  printf("BPM: %d   %s\n\n", bpm, playing ? "PLAY" : "STOP");
  printf("CIMA/BAIXO: BPM\nSTART: play/stop\nSELECT: limpar\n\n");
  printf("Linhas: Kick Snare CHat\nOHat Clap Tom Cowbell Rim\n");
}

int main(void) {
  lcdMainOnBottom();
  videoSetMode(MODE_5_2D);
  vramSetBankA(VRAM_A_MAIN_BG);
  int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
  fb = bgGetGfxPtr(bg);
  consoleDemoInit();
  soundEnable();
  keysSetRepeat(15, 4);
  makeSamples();
  rect(0, 0, 256, 192, C(0,0,0));
  drawAll();
  showInfo();

  while (1) {
    swiWaitForVBlank();
    scanKeys();
    u32 down = keysDown(), rep = keysDownRepeat();
    bool info = false;

    if (down & KEY_TOUCH) {
      touchPosition tp; touchRead(&tp);
      int x = tp.px / CW, y = tp.py / CH;
      if (x < STEPS && y < TRACKS) { grid[y][x] ^= 1; drawCell(y, x); }
    }
    if (rep & KEY_UP)   { bpm = bpm < 240 ? bpm + 5 : 240; info = true; }
    if (rep & KEY_DOWN) { bpm = bpm > 40 ? bpm - 5 : 40; info = true; }
    if (down & KEY_START) { playing = !playing; acc = 0; info = true; }
    if (down & KEY_SELECT) { memset(grid, 0, sizeof(grid)); drawAll(); }

    if (playing) {
      acc += bpm * 4;
      if (acc >= 3600) {
        acc -= 3600;
        int old = step;
        step = (step + 1) % STEPS;
        drawColumn(old);
        drawColumn(step);
        for (int t = 0; t < TRACKS; t++)
          if (grid[t][step])
            soundPlaySample(smp[t], SoundFormat_8Bit, slen[t], RATE, 127, 64, false, 0);
      }
    }
    if (info) showInfo();
  }
  return 0;
}
