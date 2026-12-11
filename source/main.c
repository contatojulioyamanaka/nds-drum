#include <nds.h>
#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>

#define TRACKS 8
#define STEPS 16
#define RATE 16000
#define SYNLEN 6000
#define MAXLEN 64000
#define CW 16
#define CH 22
#define C(r,g,b) (RGB15(r,g,b) | BIT(15))

static s8 *smp[TRACKS];
static int slen[TRACKS], srate[TRACKS];
static u8 grid[TRACKS][STEPS];
static u16 *fb;
static int step = STEPS - 1, bpm = 120, acc = 0, slot = 0;
static bool playing = true, fatok = false;
static u32 rng = 12345;
static char msg[40] = "";

static const char *names[TRACKS] = {
  "kick", "snare", "chat", "ohat", "clap", "tom", "cowbell", "rim"
};
static const u16 col[TRACKS] = {
  C(31,6,6), C(31,20,4), C(28,28,4), C(8,28,8),
  C(4,26,28), C(8,12,31), C(22,8,31), C(31,8,22)
};

static void setmsg(const char *m) { snprintf(msg, sizeof msg, "%s", m); }

static int rnd(void) {
  rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
  return (int)(rng & 0xFF) - 128;
}

static s8 *allocBuf(int n) {
  int sz = (n + 31) & ~31;
  s8 *p = aligned_alloc(32, sz);
  if (p) memset(p, 0, sz);
  return p;
}

static void setSample(int t, s8 *p, int len, int sr) {
  s8 *old = smp[t];
  smp[t] = p; slen[t] = len; srate[t] = sr;
  DC_FlushRange(p, (len + 31) & ~31);
  if (old) free(old);
}

static void synth(int t, int len, float f0, float f1, float tn, float nz) {
  s8 *b = allocBuf(len);
  if (!b) return;
  float ph = 0; int prev = 0;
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
    b[i] = (s8)v;
  }
  setSample(t, b, len, RATE);
}

static void makeSynth(void) {
  synth(0, 5000, 160, 45, 1.0f, 0.0f);
  synth(1, 3500, 220, 170, 0.6f, 0.9f);
  synth(2, 900, 0, 0, 0.0f, 1.0f);
  synth(3, 5000, 0, 0, 0.0f, 0.9f);
  synth(4, 2600, 900, 700, 0.2f, 1.0f);
  synth(5, 4500, 130, 70, 1.0f, 0.0f);
  synth(6, 3000, 560, 540, 0.9f, 0.05f);
  synth(7, 1200, 1000, 700, 0.7f, 0.3f);
}

static u32 rd32(const u8 *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24); }
static u32 rd16(const u8 *p) { return p[0] | (p[1] << 8); }

static bool loadWav(int t, const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) return false;
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (size < 44 || size > 400000) { fclose(f); return false; }
  u8 *d = malloc(size);
  if (!d) { fclose(f); return false; }
  if (fread(d, 1, size, f) != (size_t)size) { free(d); fclose(f); return false; }
  fclose(f);
  if (memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) { free(d); return false; }

  int ch = 0, bits = 0; long sr = 0;
  const u8 *pcm = NULL; long plen = 0;
  long p = 12;
  while (p + 8 <= size) {
    long cl = rd32(d + p + 4);
    if (!memcmp(d + p, "fmt ", 4) && p + 24 <= size) {
      if (rd16(d + p + 8) != 1) { free(d); return false; }
      ch = rd16(d + p + 10);
      sr = rd32(d + p + 12);
      bits = rd16(d + p + 22);
    } else if (!memcmp(d + p, "data", 4)) {
      pcm = d + p + 8;
      plen = (p + 8 + cl > size) ? size - p - 8 : cl;
      break;
    }
    p += 8 + cl + (cl & 1);
  }
  if (!pcm || ch < 1 || sr <= 0 || (bits != 8 && bits != 16)) { free(d); return false; }

  int frame = (bits / 8) * ch;
  int n = plen / frame;
  if (n > MAXLEN) n = MAXLEN;
  if (n < 1) { free(d); return false; }
  s8 *o = allocBuf(n);
  if (!o) { free(d); return false; }
  for (int i = 0; i < n; i++) {
    const u8 *q = pcm + i * frame;
    if (bits == 8) o[i] = (s8)((int)q[0] - 128);
    else o[i] = (s8)(((s16)rd16(q)) >> 8);
  }
  free(d);
  if (sr > 65535) sr = 65535;
  setSample(t, o, n, (int)sr);
  return true;
}

static void loadSamples(void) {
  if (!fatok) { setmsg("SD nao encontrado"); return; }
  int ok = 0;
  char path[48];
  for (int t = 0; t < TRACKS; t++) {
    snprintf(path, sizeof path, "/drums/%s.wav", names[t]);
    if (loadWav(t, path)) ok++;
  }
  char m[40];
  snprintf(m, sizeof m, "Samples do SD: %d/8", ok);
  setmsg(m);
}

static void saveSong(void) {
  if (!fatok) { setmsg("SD nao encontrado"); return; }
  mkdir("/songs", 0777);
  char path[40];
  snprintf(path, sizeof path, "/songs/song%d.drm", slot);
  FILE *f = fopen(path, "wb");
  if (!f) { setmsg("Erro ao salvar"); return; }
  u8 hdr[8] = {'D', 'R', 'M', '1', (u8)(bpm & 255), (u8)(bpm >> 8), 0, 0};
  fwrite(hdr, 1, 8, f);
  fwrite(grid, 1, sizeof(grid), f);
  fclose(f);
  setmsg("Musica salva");
}

static void drawAll(void);

static void loadSong(void) {
  if (!fatok) { setmsg("SD nao encontrado"); return; }
  char path[40];
  snprintf(path, sizeof path, "/songs/song%d.drm", slot);
  FILE *f = fopen(path, "rb");
  if (!f) { setmsg("Slot vazio"); return; }
  u8 hdr[8];
  static u8 tmp[TRACKS][STEPS];
  if (fread(hdr, 1, 8, f) != 8 || memcmp(hdr, "DRM1", 4) ||
      fread(tmp, 1, sizeof(tmp), f) != sizeof(tmp)) {
    fclose(f); setmsg("Arquivo invalido"); return;
  }
  fclose(f);
  int b = hdr[4] | (hdr[5] << 8);
  bpm = (b < 40) ? 40 : (b > 240 ? 240 : b);
  memcpy(grid, tmp, sizeof(grid));
  drawAll();
  setmsg("Musica carregada");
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
  printf("BPM: %d  %s\n", bpm, playing ? "PLAY" : "STOP");
  printf("Slot: %d\n", slot);
  printf("%s\n\n", msg);
  printf("Cima/Baixo: BPM\nStart: play/stop\nSelect: limpar\n");
  printf("L/R: slot\nA: salvar  B: carregar\nY: recarregar samples\n");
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

  makeSynth();
  fatok = fatInitDefault();
  if (fatok) { mkdir("/drums", 0777); mkdir("/songs", 0777); }
  loadSamples();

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
    if (down & KEY_SELECT) { memset(grid, 0, sizeof(grid)); drawAll(); setmsg("Grade limpa"); info = true; }
    if (down & KEY_L) { slot = (slot + 9) % 10; info = true; }
    if (down & KEY_R) { slot = (slot + 1) % 10; info = true; }
    if (down & KEY_A) { saveSong(); info = true; }
    if (down & KEY_B) { loadSong(); info = true; }
    if (down & KEY_Y) { loadSamples(); info = true; }

    if (playing) {
      acc += bpm * 4;
      if (acc >= 3600) {
        acc -= 3600;
        int old = step;
        step = (step + 1) % STEPS;
        drawColumn(old);
        drawColumn(step);
        for (int t = 0; t < TRACKS; t++)
          if (grid[t][step] && smp[t])
            soundPlaySample(smp[t], SoundFormat_8Bit, slen[t], srate[t], 127, 64, false, 0);
      }
    }
    if (info) showInfo();
  }
  return 0;
}
