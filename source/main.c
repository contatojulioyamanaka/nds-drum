#include <nds.h>
#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <dirent.h>
#include <sys/stat.h>

#define TRACKS 8
#define STEPS 16
#define NPAT 16
#define MAXPOS 32
#define RATE 16000
#define MAXLEN 80000
#define MAXENT 256
#define NTHEMES 5
#define LROWS 10
#define GX0 40
#define GY0 28
#define CW 13
#define RH 19
#define C8(r,g,b) (RGB8(r,g,b) | BIT(15))
#define INK C8(70,56,82)

typedef struct {
  const char *name;
  u16 bg, card, line, text, dim, accent, accText, off, offBeat, head;
} Theme;

typedef struct { int x, y, w, h; } Rc;
typedef struct { const char *l; u32 k; } FBtn;
typedef struct { char name[64]; u8 dir; } Ent;
typedef struct { int len; float f0, f1, tn, nz; } SynthDef;

static const Theme themes[NTHEMES] = {
  {"Algodao", C8(253,244,247), C8(255,255,255), C8(240,214,226), C8(96,76,96),
   C8(176,152,170), C8(255,170,203), C8(100,48,78), C8(246,232,238), C8(236,214,226), C8(255,214,112)},
  {"Menta", C8(236,248,242), C8(251,255,253), C8(198,230,216), C8(56,88,78),
   C8(138,174,160), C8(124,214,174), C8(36,84,66), C8(224,241,233), C8(206,232,219), C8(255,206,132)},
  {"Lavanda", C8(243,239,252), C8(252,250,255), C8(218,208,240), C8(78,68,112),
   C8(152,142,188), C8(180,160,242), C8(60,44,110), C8(233,228,247), C8(219,211,243), C8(255,198,216)},
  {"Pessego", C8(255,243,235), C8(255,252,248), C8(248,220,200), C8(112,76,64),
   C8(192,152,136), C8(255,178,142), C8(110,58,40), C8(250,234,224), C8(244,219,204), C8(150,214,200)},
  {"Noite", C8(44,42,64), C8(58,56,82), C8(84,80,112), C8(234,230,250),
   C8(150,146,184), C8(176,156,240), C8(40,30,80), C8(72,70,98), C8(84,82,114), C8(255,214,140)},
};

static const u16 trkCol[TRACKS] = {
  C8(255,154,162), C8(255,201,150), C8(250,232,140), C8(178,232,170),
  C8(146,220,226), C8(150,184,248), C8(198,166,242), C8(246,168,214)
};
static const char *trkName[TRACKS] = {"KICK","SNARE","C.HAT","O.HAT","CLAP","TOM","COWBL","RIM"};
static const u8 panT[TRACKS] = {64, 60, 50, 78, 64, 44, 84, 64};
static const u8 lvlVol[4] = {0, 50, 90, 127};
static const u8 nextLvl[4] = {2, 0, 3, 1};

static const SynthDef sdef[TRACKS] = {
  {5000,160,45,1.0f,0.0f}, {3500,220,170,0.6f,0.9f}, {900,0,0,0.0f,1.0f}, {5000,0,0,0.0f,0.9f},
  {2600,900,700,0.2f,1.0f}, {4500,130,70,1.0f,0.0f}, {3000,560,540,0.9f,0.05f}, {1200,1000,700,0.7f,0.3f}
};

/* ---------- fonte 5x7 ---------- */
static const u8 font5x7[95][5] = {
{0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x56,0x20,0x50},{0x00,0x05,0x03,0x00,0x00},
{0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
{0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
{0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
{0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},
{0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},{0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},
{0x32,0x49,0x79,0x41,0x3E},
{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},
{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},
{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,0x09,0x09,0x09,0x06},
{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},
{0x00,0x7F,0x41,0x41,0x00},{0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},{0x04,0x02,0x01,0x02,0x04},
{0x40,0x40,0x40,0x40,0x40},{0x00,0x01,0x02,0x04,0x00},
{0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7F},
{0x38,0x54,0x54,0x54,0x18},{0x08,0x7E,0x09,0x01,0x02},{0x0C,0x52,0x52,0x52,0x3E},{0x7F,0x08,0x04,0x04,0x78},
{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x44,0x3D,0x00},{0x7F,0x10,0x28,0x44,0x00},{0x00,0x41,0x7F,0x40,0x00},
{0x7C,0x04,0x18,0x04,0x78},{0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},{0x7C,0x14,0x14,0x14,0x08},
{0x08,0x14,0x14,0x18,0x7C},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},{0x04,0x3F,0x44,0x40,0x20},
{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},
{0x0C,0x50,0x50,0x50,0x3C},{0x44,0x64,0x54,0x4C,0x44},
{0x00,0x08,0x36,0x41,0x00},{0x00,0x00,0x7F,0x00,0x00},{0x00,0x41,0x36,0x08,0x00},{0x10,0x08,0x08,0x10,0x08}
};

/* ---------- estado ---------- */
static u16 *fbM, *fbS;
static u16 *vramM, *vramS;

/* Buffers de desenho: 256 x 192 pixels por tela. */
static u16 backM[256 * 192];
static u16 backS[256 * 192];
static int theme = 0;
static bool mainOnBottom = true;
static int focus = 0;
static bool dirtyG = true, dirtyP = true;
static int bpm = 120, master = 110;
static bool playing = false, songMode = false, firstStep = false;
static int step = 0, songPos = 0, songCursor = 0, songScroll = 0, curPat = 0, songLen = 1;
static u8 order[MAXPOS];
static u8 pat[NPAT][TRACKS][STEPS];
static u8 mute[TRACKS];
static int curX = 0, curY = 0;
static int tab = 0, smpSel = 0, cfgSel = 0, slot = 0, clearArm = 0;
static char msg[48] = "";
static int msgTimer = 0;
static volatile int pendingSteps = 0, vbl = 0;
static bool fatok = false, scanned = false;

static s8 *smp[TRACKS];
static int slen[TRACKS], srate[TRACKS], chan[TRACKS];
static char sname[TRACKS][24];
static char spath[TRACKS][64];

static Ent ents[MAXENT];
static int nEnts = 0, fSel = 0, fScroll = 0, target = 0;
static char cwd[128] = "/";

static const Rc rPrev = {4,4,14,12}, rNext = {60,4,14,12}, rMode = {80,4,34,12};
static const Rc rMinus = {140,4,12,12}, rPlus = {176,4,12,12}, rPlay = {196,4,56,12};

static const char *tabNames[4] = {"SONG","SAMPLES","ARQUIVOS","CONFIG"};
static const char *tabHint[4] = {
  "Cima/Baixo: posicao  Esq/Dir: pattern",
  "A: escolher arquivo  B: ouvir",
  "A: abrir/carregar  B: voltar",
  "Esq/Dir: ajustar  A: executar"
};
static const FBtn fbSong[4] = {{"<PAT",KEY_LEFT},{"PAT>",KEY_RIGHT},{"+POS",KEY_A},{"-POS",KEY_B}};
static const FBtn fbSmp[4]  = {{"SINT.",KEY_LEFT},{"TROCAR",KEY_A},{"OUVIR",KEY_B},{"MUTE",KEY_RIGHT}};
static const FBtn fbFile[4] = {{"OK",KEY_A},{"VOLTA",KEY_B},{"PG-",KEY_LEFT},{"PG+",KEY_RIGHT}};
static const FBtn fbCfg[4]  = {{"-",KEY_LEFT},{"+",KEY_RIGHT},{"OK",KEY_A},{"",0}};
static const FBtn *fbTabs[4] = {fbSong, fbSmp, fbFile, fbCfg};

/* ---------- desenho ---------- */
static u16 mix(u16 a, u16 b, int t) {
  int ar = a & 31, ag = (a >> 5) & 31, ab = (a >> 10) & 31;
  int br = b & 31, bg = (b >> 5) & 31, bb = (b >> 10) & 31;
  int r = (ar * (256 - t) + br * t) >> 8;
  int g = (ag * (256 - t) + bg * t) >> 8;
  int l = (ab * (256 - t) + bb * t) >> 8;
  return (u16)(r | (g << 5) | (l << 10) | BIT(15));
}

static void fillRect(u16 *fb, int x, int y, int w, int h, u16 c) {
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > 256) w = 256 - x;
  if (y + h > 192) h = 192 - y;
  if (w <= 0 || h <= 0) return;
  for (int j = y; j < y + h; j++) dmaFillHalfWords(c, fb + j * 256 + x, w * 2);
}

/*
 * Compara o buffer desenhado com a VRAM e copia somente
 * a faixa alterada de cada linha. Isso evita apagar e redesenhar
 * a tela inteira diretamente enquanto ela está sendo exibida.
 */
static void presentDiff(const u16 *src, u16 *dst) {
  for (int y = 0; y < 192; y++) {
    const u16 *s = src + y * 256;
    u16 *d = dst + y * 256;
    int first = 0;
    int last = 255;

    while (first < 256 && s[first] == d[first]) first++;
    if (first == 256) continue;

    while (last > first && s[last] == d[last]) last--;

    memcpy(d + first, s + first,
           (size_t)(last - first + 1) * sizeof(u16));
  }
}

static void rrect(u16 *fb, int x, int y, int w, int h, u16 c) {
  fillRect(fb, x + 1, y, w - 2, h, c);
  fillRect(fb, x, y + 1, w, h - 2, c);
}

static void frameRect(u16 *fb, int x, int y, int w, int h, u16 c) {
  fillRect(fb, x, y, w, 1, c);
  fillRect(fb, x, y + h - 1, w, 1, c);
  fillRect(fb, x, y, 1, h, c);
  fillRect(fb, x + w - 1, y, 1, h, c);
}

static void text(u16 *fb, int x, int y, const char *s, u16 c) {
  for (; *s && x < 256; s++, x += 6) {
    int ch = (unsigned char)*s;
    if (ch < 32 || ch > 126) ch = '?';
    const u8 *g = font5x7[ch - 32];
    for (int cx = 0; cx < 5; cx++) {
      int px = x + cx;
      if (px < 0 || px >= 256) continue;
      u8 bits = g[cx];
      for (int r = 0; r < 7; r++) {
        if ((bits >> r) & 1) {
          int py = y + r;
          if (py >= 0 && py < 192) fb[py * 256 + px] = c;
        }
      }
    }
  }
}

static int tw(const char *s) { return (int)strlen(s) * 6; }
static void textC(u16 *fb, int cx, int y, const char *s, u16 c) { text(fb, cx - tw(s) / 2, y, s, c); }

static void btn(u16 *fb, int x, int y, int w, int h, const char *l, u16 bg, u16 fg) {
  rrect(fb, x, y, w, h, bg);
  text(fb, x + (w - tw(l)) / 2, y + (h - 7) / 2, l, fg);
}

static bool hit(const Rc *r, int x, int y) {
  return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

static void clipCopy(char *d, size_t n, const char *s, int maxc) {
  size_t l = strlen(s);
  if ((int)l > maxc) l = maxc;
  if (l >= n) l = n - 1;
  memcpy(d, s, l);
  d[l] = 0;
}

static void setmsg(const char *m) {
  snprintf(msg, sizeof msg, "%s", m);
  msgTimer = 240;
  dirtyG = dirtyP = true;
}

static void vblCb(void) { vbl++; }
static void timerCb(void) { pendingSteps++; }

/* ---------- samples ---------- */
static u32 rd32(const u8 *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24); }
static u32 rd16(const u8 *p) { return p[0] | (p[1] << 8); }

static int icmp(const char *a, const char *b) {
  while (*a && *b) {
    int ca = tolower((unsigned char)*a), cb = tolower((unsigned char)*b);
    if (ca != cb) return ca - cb;
    a++; b++;
  }
  return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static bool isWav(const char *n) {
  size_t l = strlen(n);
  return l >= 4 && icmp(n + l - 4, ".wav") == 0;
}

static void stopTrack(int t) {
  if (chan[t] >= 0) { soundKill(chan[t]); chan[t] = -1; }
}

static void setSample(int t, s8 *p, int len, int sr) {
  stopTrack(t);
  s8 *old = smp[t];
  smp[t] = p; slen[t] = len; srate[t] = sr;
  DC_FlushRange(p, len);
  if (old) free(old);
}

static float rngf(void) {
  static u32 r = 12345;
  r ^= r << 13; r ^= r >> 17; r ^= r << 5;
  return ((int)(r & 0xFF) - 128) / 128.0f;
}

static void synthTrack(int t) {
  const SynthDef *d = &sdef[t];
  s8 *b = malloc(d->len);
  if (!b) return;
  float ph = 0, prev = 0;
  for (int i = 0; i < d->len; i++) {
    float k = (float)i / d->len;
    float env = (1.0f - k); env *= env;
    float f = d->f0 + (d->f1 - d->f0) * k;
    ph += 6.2831853f * f / RATE;
    float n = rngf();
    float hp = n - prev; prev = n;
    float v = (sinf(ph) * d->tn + hp * d->nz) * env * 127.0f;
    if (v > 127) v = 127;
    if (v < -128) v = -128;
    b[i] = (s8)v;
  }
  setSample(t, b, d->len, RATE);
  spath[t][0] = 0;
  snprintf(sname[t], sizeof sname[t], "sintetico");
}

static void playTrack(int t, int vol) {
  if (!smp[t]) return;
  if (vol > 127) vol = 127;
  chan[t] = soundPlaySample(smp[t], SoundFormat_8Bit, slen[t], srate[t], vol, panT[t], false, 0);
}

/* 0 ok, 1 nao abriu, 2 nao e wav, 3 formato nao suportado, 4 sem memoria */
static int loadWav(int t, const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) return 1;
  u8 h[12];
  if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) { fclose(f); return 2; }
  int ch = 0, bits = 0; long sr = 0; u32 dataLen = 0;
  bool haveFmt = false, haveData = false;
  u8 ck[8];
  while (fread(ck, 1, 8, f) == 8) {
    u32 cl = rd32(ck + 4);
    if (!memcmp(ck, "fmt ", 4)) {
      u8 fm[16];
      if (cl < 16 || fread(fm, 1, 16, f) != 16) break;
      u32 fmt = rd16(fm);
      if (fmt != 1 && fmt != 0xFFFE) { fclose(f); return 3; }
      ch = rd16(fm + 2); sr = rd32(fm + 4); bits = rd16(fm + 14);
      haveFmt = true;
      fseek(f, (long)(cl - 16 + (cl & 1)), SEEK_CUR);
    } else if (!memcmp(ck, "data", 4)) {
      dataLen = cl; haveData = true; break;
    } else {
      fseek(f, (long)(cl + (cl & 1)), SEEK_CUR);
    }
  }
  if (!haveFmt || !haveData || ch < 1 || ch > 2 || (bits != 8 && bits != 16) || sr <= 0) { fclose(f); return 3; }
  int frame = (bits / 8) * ch;
  u32 maxFrames = dataLen / frame;
  if (maxFrames == 0 || maxFrames > MAXLEN) maxFrames = MAXLEN;
  s8 *o = malloc(maxFrames);
  if (!o) { fclose(f); return 4; }
  static u8 blk[2048 * 4];
  u32 done = 0;
  while (done < maxFrames) {
    u32 want = maxFrames - done;
    if (want > 2048) want = 2048;
    size_t got = fread(blk, frame, want, f);
    if (got == 0) break;
    for (size_t i = 0; i < got; i++) {
      const u8 *q = blk + i * frame;
      o[done + i] = (bits == 8) ? (s8)((int)q[0] - 128) : (s8)(((s16)rd16(q)) >> 8);
    }
    done += got;
  }
  fclose(f);
  if (done < 1) { free(o); return 3; }
  if (sr > 65535) sr = 65535;
  setSample(t, o, (int)done, (int)sr);

  const char *base = strrchr(path, '/');
  base = base ? base + 1 : path;
  int l = (int)strlen(base);
  if (isWav(base)) l -= 4;
  if (l > 22) l = 22;
  memcpy(sname[t], base, l); sname[t][l] = 0;
  if (strlen(path) < sizeof spath[t]) snprintf(spath[t], sizeof spath[t], "%s", path);
  else spath[t][0] = 0;
  return 0;
}

/* ---------- navegador de arquivos ---------- */
static bool isRoot(const char *p) {
  size_t n = strlen(p);
  return n <= 1 || p[n - 1] == '/';
}

static void upDir(void) {
  if (isRoot(cwd)) return;
  char *s = strrchr(cwd, '/');
  if (!s) return;
  if (s == cwd) cwd[1] = 0;
  else if (s[-1] == ':') s[1] = 0;
  else *s = 0;
}

static int entCmp(const void *pa, const void *pb) {
  const Ent *a = pa, *b = pb;
  if (a->dir != b->dir) return (int)b->dir - (int)a->dir;
  return icmp(a->name, b->name);
}

static void scanDir(void) {
  nEnts = 0; fSel = 0; fScroll = 0; scanned = true;
  DIR *d = opendir(cwd);
  if (!d && strcmp(cwd, "/") == 0) {
    strcpy(cwd, "fat:/"); d = opendir(cwd);
    if (!d) { strcpy(cwd, "sd:/"); d = opendir(cwd); }
    if (!d) strcpy(cwd, "/");
  }
  if (!d) { setmsg("Erro ao ler pasta"); return; }
  int off = 0;
  if (!isRoot(cwd)) { strcpy(ents[0].name, ".."); ents[0].dir = 1; nEnts = 1; off = 1; }
  struct dirent *e;
  while ((e = readdir(d)) && nEnts < MAXENT) {
    const char *n = e->d_name;
    if (n[0] == '.' && (n[1] == 0 || (n[1] == '.' && n[2] == 0))) continue;
    if (strlen(n) > 62) continue;
    char full[192];
    snprintf(full, sizeof full, "%s%s%s", cwd, isRoot(cwd) ? "" : "/", n);
    struct stat st;
    if (stat(full, &st) != 0) continue;
    bool dir = S_ISDIR(st.st_mode);
    if (!dir && !isWav(n)) continue;
    snprintf(ents[nEnts].name, sizeof ents[nEnts].name, "%s", n);
    ents[nEnts].dir = dir;
    nEnts++;
  }
  closedir(d);
  qsort(&ents[off], nEnts - off, sizeof(Ent), entCmp);
}

static void fileEnsure(void) {
  if (fSel < fScroll) fScroll = fSel;
  if (fSel >= fScroll + LROWS) fScroll = fSel - LROWS + 1;
  if (fScroll < 0) fScroll = 0;
}

static void fileActivate(void) {
  if (nEnts == 0) return;
  Ent *e = &ents[fSel];
  if (e->dir) {
    if (strcmp(e->name, "..") == 0) upDir();
    else {
      if (strlen(cwd) + strlen(e->name) + 2 >= sizeof cwd) { setmsg("Caminho longo demais"); return; }
      if (!isRoot(cwd)) strcat(cwd, "/");
      strcat(cwd, e->name);
    }
    scanDir();
    return;
  }
  char full[192];
  snprintf(full, sizeof full, "%s%s%s", cwd, isRoot(cwd) ? "" : "/", e->name);
  int r = loadWav(target, full);
  if (r == 0) {
    playTrack(target, 127 * master / 127);
    char m[48];
    snprintf(m, sizeof m, "%s: %s", trkName[target], sname[target]);
    setmsg(m);
  } else if (r == 1) setmsg("Nao foi possivel abrir");
  else setmsg("WAV nao suportado (PCM 8/16)");
}

/* ---------- motor ---------- */
static void startTimer(void) {
  int n = 490927 / bpm;
  timerStart(0, ClockDivider_1024, (u16)(0x10000 - n), timerCb);
}

static void setBpm(int v) {
  if (v < 40) v = 40;
  if (v > 240) v = 240;
  if (v == bpm) return;
  bpm = v;
  if (playing) startTimer();
}

static void stopPlay(void) {
  playing = false;
  timerStop(0);
  pendingSteps = 0;
}

static void songEnsure(void) {
  if (songCursor < songScroll) songScroll = songCursor;
  if (songCursor >= songScroll + LROWS) songScroll = songCursor - LROWS + 1;
  if (songScroll < 0) songScroll = 0;
}

static void startPlay(void) {
  if (songMode) { songPos = songCursor; curPat = order[songPos]; }
  step = 0; firstStep = true; pendingSteps = 1; playing = true;
  startTimer();
}

static void togglePlay(void) {
  if (playing) stopPlay(); else startPlay();
  dirtyG = dirtyP = true;
}

static void toggleMode(void) {
  songMode = !songMode;
  setmsg(songMode ? "Modo: SONG (toca a ordem)" : "Modo: PATTERN (loop)");
}

static void advanceStep(void) {
  if (firstStep) { firstStep = false; step = 0; }
  else {
    step++;
    if (step >= STEPS) {
      step = 0;
      if (songMode) {
        songPos = (songPos + 1) % songLen;
        curPat = order[songPos];
        songCursor = songPos;
        songEnsure();
        dirtyP = true;
      }
    }
  }
  for (int t = 0; t < TRACKS; t++) {
    int l = pat[curPat][t][step] & 3;
    if (l && !mute[t]) playTrack(t, lvlVol[l] * master / 127);
  }
  dirtyG = true;
}

static void cycleStep(int x, int y) {
  u8 *s = &pat[curPat][y][x];
  *s = nextLvl[*s & 3];
  if (*s && !playing && !mute[y]) playTrack(y, lvlVol[*s] * master / 127);
}

static void patChange(int d) {
  curPat = (curPat + d + NPAT) % NPAT;
}

static void clearAll(void) {
  memset(pat, 0, sizeof pat);
  memset(order, 0, sizeof order);
  songLen = 1; songCursor = 0; songScroll = 0; songPos = 0; curPat = 0;
  setmsg("Tudo limpo");
}

static void initDemo(void) {
  for (int s = 0; s < 16; s += 4) pat[0][0][s] = 2;
  pat[0][1][4] = 2; pat[0][1][12] = 2;
  for (int s = 0; s < 16; s += 2) pat[0][2][s] = (s % 4 == 0) ? 2 : 1;
  pat[0][3][14] = 2;
}

/* ---------- musicas ---------- */
static void saveSong(void) {
  if (!fatok) { setmsg("SD nao encontrado"); return; }
  mkdir("/songs", 0777);
  char p[40];
  snprintf(p, sizeof p, "/songs/song%d.drm", slot);
  FILE *f = fopen(p, "wb");
  if (!f) { setmsg("Erro ao salvar"); return; }
  u8 h[16] = {'D','R','M','2', (u8)(bpm & 255), (u8)(bpm >> 8), (u8)songLen, (u8)master, (u8)theme, 0,0,0,0,0,0,0};
  bool ok = fwrite(h, 1, 16, f) == 16 &&
            fwrite(order, 1, MAXPOS, f) == MAXPOS &&
            fwrite(mute, 1, TRACKS, f) == TRACKS &&
            fwrite(pat, 1, sizeof pat, f) == sizeof pat &&
            fwrite(spath, 1, sizeof spath, f) == sizeof spath;
  fclose(f);
  setmsg(ok ? "Musica salva" : "Erro ao gravar");
}

static void loadSong(void) {
  if (!fatok) { setmsg("SD nao encontrado"); return; }
  char p[40];
  snprintf(p, sizeof p, "/songs/song%d.drm", slot);
  FILE *f = fopen(p, "rb");
  if (!f) { setmsg("Slot vazio"); return; }
  static u8 tOrder[MAXPOS], tMute[TRACKS], tPat[NPAT][TRACKS][STEPS];
  static char tPath[TRACKS][64];
  u8 h[16];
  bool ok = fread(h, 1, 16, f) == 16 && !memcmp(h, "DRM2", 4) &&
            fread(tOrder, 1, MAXPOS, f) == MAXPOS &&
            fread(tMute, 1, TRACKS, f) == TRACKS &&
            fread(tPat, 1, sizeof tPat, f) == sizeof tPat &&
            fread(tPath, 1, sizeof tPath, f) == sizeof tPath;
  fclose(f);
  if (!ok) { setmsg("Arquivo invalido"); return; }
  int b = h[4] | (h[5] << 8);
  if (b < 40) b = 40;
  if (b > 240) b = 240;
  bpm = b;
  songLen = h[6]; if (songLen < 1) songLen = 1; if (songLen > MAXPOS) songLen = MAXPOS;
  master = h[7]; if (master > 127) master = 127;
  if (h[8] < NTHEMES) theme = h[8];
  for (int i = 0; i < MAXPOS; i++) order[i] = tOrder[i] % NPAT;
  memcpy(mute, tMute, sizeof mute);
  memcpy(pat, tPat, sizeof pat);
  songCursor = 0; songScroll = 0; songPos = 0; curPat = order[0];
  for (int t = 0; t < TRACKS; t++) {
    tPath[t][63] = 0;
    if (!(tPath[t][0] && loadWav(t, tPath[t]) == 0)) synthTrack(t);
  }
  if (playing) startTimer();
  setmsg("Musica carregada");
}

/* ---------- tela: grade ---------- */
static void renderGrid(void) {
  u16 *fb = fbM;
  const Theme *T = &themes[theme];
  char b[32];
  fillRect(fb, 0, 0, 256, 192, T->bg);

  rrect(fb, 2, 2, 252, 16, focus == 0 ? T->accent : T->line);
  rrect(fb, 3, 3, 250, 14, T->card);
  u16 bb = T->offBeat, bf = T->text;
  btn(fb, rPrev.x, rPrev.y, rPrev.w, rPrev.h, "<", bb, bf);
  snprintf(b, sizeof b, "PAT %02d", curPat + 1);
  text(fb, 22, 7, b, T->text);
  btn(fb, rNext.x, rNext.y, rNext.w, rNext.h, ">", bb, bf);
  btn(fb, rMode.x, rMode.y, rMode.w, rMode.h, songMode ? "SONG" : "PAT",
      songMode ? T->accent : bb, songMode ? T->accText : bf);
  text(fb, 120, 7, "BPM", T->dim);
  btn(fb, rMinus.x, rMinus.y, rMinus.w, rMinus.h, "-", bb, bf);
  snprintf(b, sizeof b, "%3d", bpm);
  text(fb, 155, 7, b, T->text);
  btn(fb, rPlus.x, rPlus.y, rPlus.w, rPlus.h, "+", bb, bf);
  btn(fb, rPlay.x, rPlay.y, rPlay.w, rPlay.h, playing ? "STOP" : "PLAY",
      playing ? T->accent : bb, playing ? T->accText : bf);

  for (int c = 0; c < STEPS; c++) {
    u16 pc = (playing && c == step) ? T->head : ((c % 4 == 0) ? T->line : T->offBeat);
    fillRect(fb, GX0 + c * CW, 22, 12, 3, pc);
  }

  for (int t = 0; t < TRACKS; t++) {
    int y = GY0 + t * RH;
    u16 tc = trkCol[t];
    bool m = mute[t];
    u16 lc = m ? mix(tc, T->bg, 170) : tc;
    rrect(fb, 2, y, 36, 17, lc);
    text(fb, 5, y + 5, trkName[t], INK);
    if (m) fillRect(fb, 5, y + 8, 30, 1, INK);
    for (int c = 0; c < STEPS; c++) {
      int x = GX0 + c * CW;
      int l = pat[curPat][t][c] & 3;
      u16 base = (c % 4 == 0) ? T->offBeat : T->off;
      bool head = (playing && c == step);
      u16 col;
      if (l == 0) col = head ? mix(base, T->head, 110) : base;
      else {
        col = (l == 1) ? mix(base, tc, 150) : tc;
        if (m) col = mix(col, T->bg, 150);
        if (head) col = mix(col, T->head, 130);
      }
      rrect(fb, x, y, 12, 17, col);
      if (l == 3) fillRect(fb, x + 4, y + 6, 4, 5, mix(col, T->card, 170));
    }
  }
  u16 cc = (focus == 0) ? T->text : T->dim;
  if (curX < 0) frameRect(fb, 1, GY0 + curY * RH - 1, 38, 19, cc);
  else frameRect(fb, GX0 + curX * CW - 1, GY0 + curY * RH - 1, 14, 19, cc);

  if (msgTimer > 0) text(fb, 8, 184, msg, T->text);
  else text(fb, 8, 184, "A:nota B:ouvir L/R:pattern X:modo Y:foco", T->dim);
}

/* ---------- tela: painel ---------- */
static void renderPanel(void) {
  u16 *fb = fbS;
  const Theme *T = &themes[theme];
  char b[64];
  fillRect(fb, 0, 0, 256, 192, T->bg);
  for (int i = 0; i < 4; i++) {
    int x = 2 + i * 64;
    bool sel = (i == tab);
    rrect(fb, x, 2, 62, 16, sel ? T->accent : T->card);
    textC(fb, x + 31, 6, tabNames[i], sel ? T->accText : T->dim);
  }
  fillRect(fb, 2, 19, 252, 2, focus == 1 ? T->accent : T->line);
  rrect(fb, 2, 23, 252, 143, T->card);
  u16 hl = mix(T->card, T->accent, 120);

  if (tab == 0) {
    text(fb, 8, 26, "POS", T->dim);
    text(fb, 40, 26, "PATTERN", T->dim);
    text(fb, 104, 26, "MAPA", T->dim);
    snprintf(b, sizeof b, "LEN %02d", songLen);
    text(fb, 246 - tw(b), 26, b, T->dim);
    for (int i = 0; i < LROWS; i++) {
      int p = songScroll + i;
      if (p >= songLen) break;
      int y = 37 + i * 12, pn = order[p];
      if (p == songCursor) rrect(fb, 4, y - 2, 248, 12, hl);
      if (playing && songMode && p == songPos) text(fb, 6, y, ">", T->text);
      snprintf(b, sizeof b, "%02d", p + 1);
      text(fb, 14, y, b, T->text);
      rrect(fb, 38, y - 1, 50, 10, trkCol[pn % TRACKS]);
      snprintf(b, sizeof b, "PAT %02d", pn + 1);
      text(fb, 44, y, b, INK);
      for (int s = 0; s < STEPS; s++) {
        bool any = false;
        for (int t = 0; t < TRACKS; t++) if (pat[pn][t][s]) any = true;
        fillRect(fb, 104 + s * 9, y, 7, 7, any ? trkCol[pn % TRACKS] : T->offBeat);
      }
    }
  } else if (tab == 1) {
    text(fb, 8, 26, "TRILHA", T->dim);
    text(fb, 50, 26, "SAMPLE", T->dim);
    text(fb, 188, 26, "DUR", T->dim);
    for (int i = 0; i < TRACKS; i++) {
      int y = 37 + i * 12;
      if (i == smpSel) rrect(fb, 4, y - 2, 248, 12, hl);
      rrect(fb, 6, y - 1, 40, 10, trkCol[i]);
      text(fb, 11, y, trkName[i], INK);
      clipCopy(b, sizeof b, sname[i], 22);
      text(fb, 50, y, b, T->text);
      int ms = (int)((long long)slen[i] * 1000 / (srate[i] ? srate[i] : 1));
      snprintf(b, sizeof b, "%d.%02ds", ms / 1000, (ms % 1000) / 10);
      text(fb, 188, y, b, T->dim);
      if (mute[i]) text(fb, 238, y, "M", T->text);
    }
    clipCopy(b, sizeof b, spath[smpSel][0] ? spath[smpSel] : "(sintetico)", 40);
    text(fb, 8, 138, b, T->dim);
    snprintf(b, sizeof b, "%d amostras  %d Hz", slen[smpSel], srate[smpSel]);
    text(fb, 8, 150, b, T->dim);
  } else if (tab == 2) {
    char p[40];
    size_t l = strlen(cwd);
    if (l > 26) snprintf(p, sizeof p, "...%s", cwd + l - 23);
    else snprintf(p, sizeof p, "%s", cwd);
    text(fb, 8, 26, p, T->dim);
    snprintf(b, sizeof b, "->%s", trkName[target]);
    text(fb, 190, 26, b, T->text);
    if (nEnts == 0) text(fb, 12, 37, "(vazio)", T->dim);
    for (int i = 0; i < LROWS; i++) {
      int e = fScroll + i;
      if (e >= nEnts) break;
      int y = 37 + i * 12;
      if (e == fSel) rrect(fb, 4, y - 2, 240, 12, hl);
      if (ents[e].dir) { rrect(fb, 8, y, 9, 7, T->accent); fillRect(fb, 8, y - 1, 4, 1, T->accent); }
      else rrect(fb, 8, y, 9, 7, trkCol[target]);
      char nm[48];
      clipCopy(nm, sizeof nm, ents[e].name, 34);
      if (ents[e].dir) strcat(nm, "/");
      text(fb, 22, y, nm, T->text);
    }
    if (nEnts > LROWS) {
      fillRect(fb, 248, 35, 3, 120, T->off);
      int th = 120 * LROWS / nEnts;
      if (th < 6) th = 6;
      int ty = 35 + (120 - th) * fScroll / (nEnts - LROWS);
      fillRect(fb, 248, ty, 3, th, T->accent);
    }
  } else {
    static const char *lab[7] = {"Tempo (BPM)","Tema","Volume","Slot da musica","Salvar musica","Carregar musica","Limpar tudo"};
    for (int i = 0; i < 7; i++) {
      int y = 28 + i * 17;
      if (i == cfgSel) rrect(fb, 4, y - 3, 248, 16, hl);
      text(fb, 12, y + 1, lab[i], T->text);
      if (i == 2) {
        rrect(fb, 146, y + 2, 70, 7, T->off);
        fillRect(fb, 146, y + 2, 70 * master / 127, 7, T->accent);
        snprintf(b, sizeof b, "%d%%", master * 100 / 127);
        text(fb, 222, y + 1, b, T->text);
      } else {
        if (i == 0) snprintf(b, sizeof b, "< %d >", bpm);
        else if (i == 1) snprintf(b, sizeof b, "< %s >", themes[theme].name);
        else if (i == 3) snprintf(b, sizeof b, "< %d >", slot + 1);
        else snprintf(b, sizeof b, "A");
        rrect(fb, 146, y - 1, 96, 13, T->offBeat);
        textC(fb, 194, y + 2, b, T->text);
      }
    }
  }

  if (msgTimer > 0) text(fb, 6, 169, msg, T->text);
  else text(fb, 6, 169, tabHint[tab], T->dim);

  const FBtn *fbt = fbTabs[tab];
  for (int i = 0; i < 4; i++) {
    if (!fbt[i].l[0]) continue;
    btn(fb, 2 + i * 64, 180, 62, 11, fbt[i].l, T->offBeat, T->text);
  }
}

/* ---------- entrada ---------- */
static void setTab(int t) {
  tab = (t + 4) % 4;
  if (tab == 2 && !scanned) scanDir();
}

static void panelKey(u32 k) {
  if (!(tab == 3 && cfgSel == 6 && k == KEY_A)) clearArm = 0;
  if (tab == 0) {
    if (k == KEY_UP && songCursor > 0) songCursor--;
    else if (k == KEY_DOWN && songCursor < songLen - 1) songCursor++;
    else if (k == KEY_LEFT) order[songCursor] = (order[songCursor] + NPAT - 1) % NPAT;
    else if (k == KEY_RIGHT) order[songCursor] = (order[songCursor] + 1) % NPAT;
    else if (k == KEY_A && songLen < MAXPOS) {
      for (int i = songLen; i > songCursor + 1; i--) order[i] = order[i - 1];
      order[songCursor + 1] = order[songCursor];
      songLen++; songCursor++;
    } else if (k == KEY_B && songLen > 1) {
      for (int i = songCursor; i < songLen - 1; i++) order[i] = order[i + 1];
      songLen--;
      if (songCursor >= songLen) songCursor = songLen - 1;
      if (songPos >= songLen) songPos = 0;
    }
    curPat = order[songCursor];
    songEnsure();
  } else if (tab == 1) {
    if (k == KEY_UP && smpSel > 0) smpSel--;
    else if (k == KEY_DOWN && smpSel < TRACKS - 1) smpSel++;
    else if (k == KEY_A) { target = smpSel; setTab(2); }
    else if (k == KEY_B) playTrack(smpSel, 127 * master / 127);
    else if (k == KEY_LEFT) { synthTrack(smpSel); setmsg("Som sintetico restaurado"); }
    else if (k == KEY_RIGHT) mute[smpSel] ^= 1;
    curY = smpSel;
  } else if (tab == 2) {
    if (k == KEY_UP && fSel > 0) fSel--;
    else if (k == KEY_DOWN && fSel < nEnts - 1) fSel++;
    else if (k == KEY_LEFT) { fSel -= LROWS; if (fSel < 0) fSel = 0; }
    else if (k == KEY_RIGHT) { fSel += LROWS; if (fSel > nEnts - 1) fSel = nEnts - 1; if (fSel < 0) fSel = 0; }
    else if (k == KEY_A) fileActivate();
    else if (k == KEY_B) {
      if (!isRoot(cwd)) { upDir(); scanDir(); }
      else setTab(1);
    }
    fileEnsure();
  } else {
    if (k == KEY_UP && cfgSel > 0) cfgSel--;
    else if (k == KEY_DOWN && cfgSel < 6) cfgSel++;
    else if (k == KEY_LEFT || k == KEY_RIGHT) {
      int d = (k == KEY_RIGHT) ? 1 : -1;
      if (cfgSel == 0) setBpm(bpm + d);
      else if (cfgSel == 1) theme = (theme + d + NTHEMES) % NTHEMES;
      else if (cfgSel == 2) { master += d * 8; if (master < 0) master = 0; if (master > 127) master = 127; }
      else if (cfgSel == 3) slot = (slot + d + 10) % 10;
    } else if (k == KEY_A) {
      if (cfgSel == 4) saveSong();
      else if (cfgSel == 5) loadSong();
      else if (cfgSel == 6) {
        if (clearArm) { clearAll(); clearArm = 0; }
        else { clearArm = 1; setmsg("Aperte A de novo p/ limpar tudo"); }
      }
    }
  }
}

static void gridKey(u32 k) {
  if (k == KEY_LEFT && curX > -1) curX--;
  else if (k == KEY_RIGHT && curX < STEPS - 1) curX++;
  else if (k == KEY_UP && curY > 0) curY--;
  else if (k == KEY_DOWN && curY < TRACKS - 1) curY++;
  else if (k == KEY_A) {
    if (curX < 0) mute[curY] ^= 1;
    else cycleStep(curX, curY);
  } else if (k == KEY_B) playTrack(curY, 110 * master / 127);
  smpSel = curY;
}

static void gridTouch(int x, int y) {
  if (hit(&rPrev, x, y)) patChange(-1);
  else if (hit(&rNext, x, y)) patChange(1);
  else if (hit(&rMode, x, y)) toggleMode();
  else if (hit(&rMinus, x, y)) setBpm(bpm - 5);
  else if (hit(&rPlus, x, y)) setBpm(bpm + 5);
  else if (hit(&rPlay, x, y)) togglePlay();
  else if (y >= GY0 && y < GY0 + TRACKS * RH) {
    int r = (y - GY0) / RH;
    if (x >= GX0 && x < GX0 + STEPS * CW) {
      curX = (x - GX0) / CW; curY = r; smpSel = r;
      cycleStep(curX, curY);
    } else if (x < 38) {
      curX = -1; curY = r; smpSel = r;
      mute[r] ^= 1;
    }
  }
}

static void panelTouch(int x, int y) {
  if (y < 20) { setTab((x - 2) / 64); return; }
  if (y >= 180) {
    int i = (x - 2) / 64;
    if (i >= 0 && i < 4) {
      const FBtn *b = &fbTabs[tab][i];
      if (b->k) panelKey(b->k);
    }
    return;
  }
  if (tab == 3) {
    if (y >= 27 && y < 27 + 7 * 17) {
      int i = (y - 27) / 17;
      if (i == cfgSel && i >= 4) panelKey(KEY_A);
      else cfgSel = i;
    }
    return;
  }
  if (y >= 36 && y < 156) {
    int i = (y - 36) / 12;
    if (tab == 0) {
      int p = songScroll + i;
      if (p < songLen) { songCursor = p; curPat = order[p]; }
    } else if (tab == 1) {
      if (i < TRACKS) {
        if (i == smpSel) panelKey(KEY_A);
        else { smpSel = i; curY = i; }
      }
    } else if (tab == 2) {
      int e = fScroll + i;
      if (e < nEnts) {
        if (e == fSel) panelKey(KEY_A);
        else fSel = e;
      }
    }
  }
}

static void handleTouch(int x, int y) {
  if (mainOnBottom) { focus = 0; gridTouch(x, y); }
  else { focus = 1; panelTouch(x, y); }
  dirtyG = dirtyP = true;
}

static void swapScreens(void) {
  mainOnBottom = !mainOnBottom;
  if (mainOnBottom) lcdMainOnBottom(); else lcdMainOnTop();
  focus = mainOnBottom ? 0 : 1;
}

static void flushFramebuffers(void) {
  if (fbM) DC_FlushRange(fbM, 256 * 192 * 2);
  if (fbS) DC_FlushRange(fbS, 256 * 192 * 2);
}

static void updateUiTimer(void) {
  if (msgTimer > 0) {
    msgTimer--;
    if (msgTimer == 0) {
      dirtyG = true;
      dirtyP = true;
    }
  }
}

static void presentFrames(void) {
  if (!dirtyG && !dirtyP) return;
  swiWaitForVBlank();
  if (dirtyG) { renderGrid(); dirtyG = false; }
  if (dirtyP) { renderPanel(); dirtyP = false; }
  flushFramebuffers();
}

/* ---------- main ---------- */
int main(void) {
  videoSetMode(MODE_5_2D);
  videoSetModeSub(MODE_5_2D);
  vramSetBankA(VRAM_A_MAIN_BG);
  vramSetBankC(VRAM_C_SUB_BG);
  int bgm = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
  int bgs = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
  vramM = bgGetGfxPtr(bgm);
  vramS = bgGetGfxPtr(bgs);

  fbM = backM;
  fbS = backS;

  memset(backM, 0, sizeof backM);
  memset(backS, 0, sizeof backS);
  lcdMainOnBottom();
  soundEnable();
  keysSetRepeat(14, 4);
  irqSet(IRQ_VBLANK, vblCb);
  irqEnable(IRQ_VBLANK);

  for (int t = 0; t < TRACKS; t++) { chan[t] = -1; synthTrack(t); }
  initDemo();
  fatok = fatInitDefault();
  if (fatok) {
    mkdir("/drums", 0777);
    mkdir("/songs", 0777);
    struct stat st;
    if (stat("/drums", &st) == 0 && S_ISDIR(st.st_mode)) strcpy(cwd, "/drums");
  } else setmsg("SD nao encontrado");

  int lastVbl = vbl;
  while (1) {
    swiIntrWait(1, IRQ_VBLANK | IRQ_TIMER0);
    scanKeys();
    u32 d = keysDown(), r = keysDownRepeat();

    if (d & KEY_TOUCH) { touchPosition tp; touchRead(&tp); handleTouch(tp.px, tp.py); }
    if (d & KEY_START) togglePlay();
    if (d & KEY_SELECT) { swapScreens(); dirtyG = dirtyP = true; }
    if (d & KEY_Y) { focus ^= 1; dirtyG = dirtyP = true; }
    if (d & KEY_X) toggleMode();
    if (d & KEY_L) { if (focus == 0) patChange(-1); else setTab(tab - 1); dirtyG = dirtyP = true; }
    if (d & KEY_R) { if (focus == 0) patChange(1); else setTab(tab + 1); dirtyG = dirtyP = true; }

    static const u32 dirs[4] = {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT};
    for (int i = 0; i < 4; i++) {
      if (r & dirs[i]) { if (focus == 0) gridKey(dirs[i]); else panelKey(dirs[i]); dirtyG = dirtyP = true; }
    }
    if (d & KEY_A) { if (focus == 0) gridKey(KEY_A); else panelKey(KEY_A); dirtyG = dirtyP = true; }
    if (d & KEY_B) { if (focus == 0) gridKey(KEY_B); else panelKey(KEY_B); dirtyG = dirtyP = true; }

    while (playing && pendingSteps > 0) { pendingSteps--; advanceStep(); }

    int dv = vbl - lastVbl; lastVbl = vbl;
    if (msgTimer > 0) {
      msgTimer -= dv;
      if (msgTimer <= 0) { msgTimer = 0; dirtyG = dirtyP = true; }
    }

    if (dirtyG) {
      dirtyG = false;
      renderGrid();
      presentDiff(fbM, vramM);
    }

    if (dirtyP) {
      dirtyP = false;
      renderPanel();
      presentDiff(fbS, vramS);
    }
  }
  return 0;
}
