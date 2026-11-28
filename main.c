/*
 * ARENA DE ACERO - juego de espada y escudo en primera persona para PSP (homebrew)
 * Texturas generadas por codigo, estilo voxel.
 */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <psppower.h>
#include <psputils.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("ArenaDeAcero", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCR_W 480
#define SCR_H 272
#define BUF_W 512
#define PI 3.14159265f
#define WHITE 0xffffffffu
#define FOGCOL 0xffeed8bcu
/* Si al mover el stick izquierda/derecha va al reves, cambia 1.0f por -1.0f */
#define STRAFE_SIGN 1.0f

/* ---------- salida limpia con HOME ---------- */
static int exit_cb(int a, int b, void *c) { sceKernelExitGame(); return 0; }
static int cb_thread(SceSize args, void *argp) {
    int id = sceKernelCreateCallback("exit", exit_cb, NULL);
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}
static void setup_callbacks(void) {
    int t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0);
    if (t >= 0) sceKernelStartThread(t, 0, 0);
}

/* ---------- utilidades ---------- */
static unsigned int seed = 12345;
static float rnd(void) { seed = seed * 1664525u + 1013904223u; return ((seed >> 8) & 0xffff) / 65535.0f; }
static unsigned int rgb(int r, int g, int b) { return 0xff000000u | (b << 16) | (g << 8) | r; }
static unsigned int shade(unsigned int c, float f) {
    return rgb((int)((c & 255) * f), (int)(((c >> 8) & 255) * f), (int)(((c >> 16) & 255) * f));
}
static float d2(float ax, float az, float bx, float bz) { float x = ax - bx, z = az - bz; return x * x + z * z; }
static int clampi(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
static unsigned int mixc(int r, int g, int b, int n) { return rgb(clampi(r + n), clampi(g + n), clampi(b + n)); }
static int hs(int x, int y, int t) {
    unsigned int h = (unsigned int)(x * 374761393 + y * 668265263 + t * 2246822519u);
    h = (h ^ (h >> 13)) * 1274126177u;
    return (int)((h ^ (h >> 16)) & 255);
}

/* ---------- texturas procedurales ---------- */
static unsigned int __attribute__((aligned(16))) atlas[128 * 128];
static unsigned int __attribute__((aligned(16))) grass[32 * 32];

static void gen_tex(void) {
    for (int t = 0; t < 16; t++)
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++) {
                int n = (hs(x, y, t) - 128) / 9;
                unsigned int c;
                switch (t) {
                case 0: /* acero */
                    c = mixc(164, 172, 184, n);
                    if (x == 0 || y == 0 || x == 15 || y == 15) c = mixc(118, 126, 140, n / 2);
                    if ((x == 3 || x == 12) && (y == 3 || y == 12)) c = mixc(215, 220, 230, 0);
                    break;
                case 1: /* tela (se tine con el color del vertice) */
                    c = mixc(236, 236, 236, n / 2);
                    if (((x + y) & 3) == 0) c = mixc(206, 206, 206, n / 2);
                    break;
                case 2: /* ladrillo de piedra */
                    c = mixc(152, 148, 140, n);
                    if ((y & 7) == 0 || (((x + ((y >> 3) & 1) * 8) & 15) == 0)) c = mixc(96, 93, 88, n / 2);
                    break;
                case 3: /* madera */
                    c = mixc(98, 68, 40, n);
                    if ((x & 3) == 1) c = mixc(72, 50, 30, n);
                    break;
                case 4: /* hojas */
                    c = mixc(50, 122, 48, n * 2);
                    if (hs(x, y, 99) > 200) c = mixc(30, 86, 34, n);
                    break;
                case 5: /* oro */
                    c = mixc(217, 164, 65, n);
                    if (x == 0 || y == 0) c = mixc(245, 205, 110, 0);
                    if (x == 15 || y == 15) c = mixc(160, 115, 40, 0);
                    break;
                case 6: /* casco con visera */
                    c = mixc(164, 172, 184, n);
                    if (x == 0 || y == 0 || x == 15 || y == 15) c = mixc(118, 126, 140, 0);
                    if (y >= 6 && y <= 8 && x >= 2 && x <= 13) c = mixc(18, 18, 24, 0);
                    break;
                case 7: c = mixc(76, 50, 34, n); break; /* cuero */
                case 8: /* hoja de espada */
                    c = mixc(214, 220, 230, n / 2);
                    if (x == 7 || x == 8) c = mixc(244, 247, 252, 0);
                    break;
                case 9: /* fuego */
                    c = mixc(255, 150, 30, n);
                    if (hs(x, y, 7) > 150) c = mixc(255, 225, 90, 0);
                    break;
                case 10: /* agua */
                    c = mixc(63, 134, 200, n / 2);
                    if (hs(x, y, 5) > 235) c = mixc(130, 185, 230, 0);
                    break;
                case 11: c = mixc(111, 134, 168, n * 2); break; /* roca montana */
                case 12: /* lona de tienda */
                    c = mixc(216, 204, 174, n / 2);
                    if ((x & 3) == 0) c = mixc(190, 178, 150, 0);
                    break;
                case 13: /* cota de malla */
                    c = mixc(79, 84, 99, n / 2);
                    if (((x + y) & 1) == 0) c = mixc(110, 116, 132, 0);
                    break;
                case 14: /* puerta oscura */
                    c = mixc(34, 26, 40, n / 2);
                    if ((x & 3) == 0) c = mixc(22, 16, 28, 0);
                    break;
                default: c = mixc(250, 250, 250, n / 6); break; /* nube / nieve */
                }
                atlas[(((t >> 3) * 16 + y) * 128) + ((t & 7) * 16 + x)] = c;
            }
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            int n = (hs(x, y, 50) - 128) / 7, h = hs(x, y, 51);
            unsigned int c = mixc(84, 140, 52, n);
            if (h > 242) c = mixc(134, 102, 62, 0);
            else if (h < 22) c = mixc(66, 112, 40, 0);
            grass[y * 32 + x] = c;
        }
}

/* ---------- geometria ---------- */
typedef struct { float u, v; unsigned int c; float x, y, z; } V;
typedef struct { unsigned int c; short x, y, z; } HV;
#define MAXV 48000
#define MAXH 16000
static V  __attribute__((aligned(16))) pool[MAXV];
static V  __attribute__((aligned(16))) groundv[6];
static HV __attribute__((aligned(16))) hud[MAXH];
static HV __attribute__((aligned(16))) skyv[12];
static int nv = 0, nstatic = 0, nh = 0;
static unsigned int __attribute__((aligned(16))) dlist[262144];

static void vtx(float u, float v, unsigned int c, float x, float y, float z) {
    V *o = &pool[nv++];
    o->u = u; o->v = v; o->c = c; o->x = x; o->y = y; o->z = z;
}

/* caja con textura. cell>0 subdivide las caras en celdas de ese tamano (textura repetida estilo bloques).
   ftile>=0 usa otra textura en la cara frontal (+z local). */
static void boxx(float px, float pz, float ry, float lx, float ly, float lz,
                 float sx, float sy, float sz, int tile, unsigned int tint, float cell, int ftile) {
    static const int F[6][4] = {{0,4,6,2},{1,5,7,3},{0,1,5,4},{2,3,7,6},{0,1,3,2},{4,5,7,6}};
    static const float SH[6] = {.72f, .86f, .50f, 1.0f, .66f, .80f};
    float s = sinf(ry), c = cosf(ry), X[8], Y[8], Z[8];
    for (int i = 0; i < 8; i++) {
        float dx = ((i & 1) ? .5f : -.5f) * sx + lx;
        float dy = ((i & 2) ? .5f : -.5f) * sy;
        float dz = ((i & 4) ? .5f : -.5f) * sz + lz;
        X[i] = px + dx * c + dz * s;
        Z[i] = pz - dx * s + dz * c;
        Y[i] = ly + dy;
    }
    for (int f = 0; f < 6; f++) {
        int t = (f == 5 && ftile >= 0) ? ftile : tile;
        float u0 = (t & 7) / 8.f + .002f, u1 = ((t & 7) + 1) / 8.f - .002f;
        float v0 = (t >> 3) / 8.f + .002f, v1 = ((t >> 3) + 1) / 8.f - .002f;
        unsigned int col = shade(tint, SH[f]);
        int a = F[f][0], b = F[f][1], d = F[f][3];
        float ax = X[b] - X[a], ay = Y[b] - Y[a], az = Z[b] - Z[a];
        float bx = X[d] - X[a], by = Y[d] - Y[a], bz = Z[d] - Z[a];
        int na = 1, nb = 1;
        if (cell > 0) {
            na = (int)ceilf(sqrtf(ax * ax + ay * ay + az * az) / cell);
            nb = (int)ceilf(sqrtf(bx * bx + by * by + bz * bz) / cell);
            if (na < 1) na = 1;
            if (nb < 1) nb = 1;
        }
        if (nv + na * nb * 6 > MAXV) return;
        for (int i = 0; i < na; i++)
            for (int j = 0; j < nb; j++) {
                float fa0 = (float)i / na, fa1 = (float)(i + 1) / na, fb0 = (float)j / nb, fb1 = (float)(j + 1) / nb;
                float x00 = X[a] + ax * fa0 + bx * fb0, y00 = Y[a] + ay * fa0 + by * fb0, z00 = Z[a] + az * fa0 + bz * fb0;
                float x10 = X[a] + ax * fa1 + bx * fb0, y10 = Y[a] + ay * fa1 + by * fb0, z10 = Z[a] + az * fa1 + bz * fb0;
                float x11 = X[a] + ax * fa1 + bx * fb1, y11 = Y[a] + ay * fa1 + by * fb1, z11 = Z[a] + az * fa1 + bz * fb1;
                float x01 = X[a] + ax * fa0 + bx * fb1, y01 = Y[a] + ay * fa0 + by * fb1, z01 = Z[a] + az * fa0 + bz * fb1;
                vtx(u0, v1, col, x00, y00, z00); vtx(u1, v1, col, x10, y10, z10); vtx(u1, v0, col, x11, y11, z11);
                vtx(u0, v1, col, x00, y00, z00); vtx(u1, v0, col, x11, y11, z11); vtx(u0, v0, col, x01, y01, z01);
            }
    }
}
static void box(float px, float pz, float ry, float lx, float ly, float lz,
                float sx, float sy, float sz, int tile, unsigned int tint) {
    boxx(px, pz, ry, lx, ly, lz, sx, sy, sz, tile, tint, 0, -1);
}

/* ---------- 2D: rectangulos y texto ---------- */
static void rect(int x, int y, int w, int h, unsigned int c) {
    if (nh + 6 > MAXH || w <= 0 || h <= 0) return;
    HV *v = &hud[nh]; nh += 6;
    v[0].c = v[1].c = v[2].c = v[3].c = v[4].c = v[5].c = c;
    v[0].x = x;     v[0].y = y;     v[0].z = 0;
    v[1].x = x + w; v[1].y = y;     v[1].z = 0;
    v[2].x = x + w; v[2].y = y + h; v[2].z = 0;
    v[3] = v[0]; v[4] = v[2];
    v[5].x = x;     v[5].y = y + h; v[5].z = 0;
}
static const unsigned char FONT[41][7] = {
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
    {4,4,4,4,4,0,4},{0,4,4,0,4,4,0},{0,0,0,31,0,0,0},{0,0,0,0,0,12,12},{0,0,0,0,0,0,0}};
static const unsigned char *glyph(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c >= 'A' && c <= 'Z') return FONT[c - 'A'];
    if (c >= '0' && c <= '9') return FONT[26 + c - '0'];
    if (c == '!') return FONT[36];
    if (c == ':') return FONT[37];
    if (c == '-') return FONT[38];
    if (c == '.') return FONT[39];
    return FONT[40];
}
static void draw_text(const char *s, int x, int y, int sc, unsigned int col, int shadow) {
    for (; *s; s++, x += 6 * sc) {
        const unsigned char *g = glyph(*s);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
            int o = pass == 0 ? sc : 0;
            unsigned int cc = pass == 0 ? 0xff101010u : col;
            for (int r = 0; r < 7; r++) {
                int c0 = 0;
                while (c0 < 5) {
                    if (g[r] & (16 >> c0)) {
                        int c1 = c0;
                        while (c1 < 5 && (g[r] & (16 >> c1))) c1++;
                        rect(x + c0 * sc + o, y + r * sc + o, (c1 - c0) * sc, sc, cc);
                        c0 = c1;
                    } else c0++;
                }
            }
        }
    }
}
static void draw_textc(const char *s, int y, int sc, unsigned int col) {
    int w = (int)strlen(s) * 6 * sc - sc;
    draw_text(s, (SCR_W - w) / 2, y, sc, col, 1);
}
static void num(char *b, int v) {
    int n = 0;
    if (v < 0) v = 0;
    if (v > 999) v = 999;
    if (v >= 100) b[n++] = '0' + v / 100;
    if (v >= 10) b[n++] = '0' + (v / 10) % 10;
    b[n++] = '0' + v % 10;
    b[n] = 0;
}

/* ---------- caja rotada (espadas, escudo, vista en primera persona) ----------
   Marco local: +x derecha, +y arriba, -z hacia delante. Rota Z, luego X, luego yaw. */
static void boxr(float bx, float by, float bz, float yaw, float lx, float ly, float lz,
                 float ox, float oy, float oz, float sx, float sy, float sz,
                 float ax, float az, int tile, unsigned int tint) {
    static const int F[6][4] = {{0,4,6,2},{1,5,7,3},{0,1,5,4},{2,3,7,6},{0,1,3,2},{4,5,7,6}};
    static const float SH[6] = {.72f, .86f, .50f, 1.0f, .66f, .80f};
    float ca = cosf(ax), sa = sinf(ax), cz = cosf(az), szn = sinf(az), cw = cosf(yaw), sw = sinf(yaw);
    float X[8], Y[8], Z[8];
    for (int i = 0; i < 8; i++) {
        float x = ((i & 1) ? .5f : -.5f) * sx + ox;
        float y = ((i & 2) ? .5f : -.5f) * sy + oy;
        float z = ((i & 4) ? .5f : -.5f) * sz + oz;
        float x1 = x * cz - y * szn, y1 = x * szn + y * cz;
        float y2 = y1 * ca - z * sa, z2 = y1 * sa + z * ca;
        x1 += lx; y2 += ly; z2 += lz;
        X[i] = bx + x1 * cw + z2 * sw;
        Z[i] = bz - x1 * sw + z2 * cw;
        Y[i] = by + y2;
    }
    if (nv + 36 > MAXV) return;
    float u0 = (tile & 7) / 8.f + .002f, u1 = ((tile & 7) + 1) / 8.f - .002f;
    float v0 = (tile >> 3) / 8.f + .002f, v1 = ((tile >> 3) + 1) / 8.f - .002f;
    for (int f = 0; f < 6; f++) {
        unsigned int col = shade(tint, SH[f]);
        int a = F[f][0], b = F[f][1], c = F[f][2], d = F[f][3];
        vtx(u0, v1, col, X[a], Y[a], Z[a]); vtx(u1, v1, col, X[b], Y[b], Z[b]); vtx(u1, v0, col, X[c], Y[c], Z[c]);
        vtx(u0, v1, col, X[a], Y[a], Z[a]); vtx(u1, v0, col, X[c], Y[c], Z[c]); vtx(u0, v0, col, X[d], Y[d], Z[d]);
    }
}

/* ---------- textura del suelo de la arena ---------- */
static unsigned int __attribute__((aligned(16))) arena[32 * 32];
static void gen_arena(void) {
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            int n = (hs(x, y, 70) - 128) / 8, h = hs(x, y, 71);
            unsigned int c = mixc(198, 172, 122, n);
            if (h > 245) c = mixc(150, 148, 142, 0);
            else if (h < 18) c = mixc(160, 134, 92, 0);
            arena[y * 32 + x] = c;
        }
}

/* ---------- estado del juego ---------- */
#define NE 10
#define HALF 29.f
typedef struct { float x, z, ry, hp, cd, wind, sw, ph, fl, stun; int alive, type; } En;
typedef struct { float x, y, z, vx, vy, vz, life; unsigned int col; } Pt;
static En e[NE];
static Pt pt[40];
static float pl_x, pl_z, yaw, php, sws, blockA, blkT, hf, wf, bob, shake, gt, popf, interm;
static int swHit, wave, kills, gstate, nvw;
static char popt[40];

static void popmsg(const char *s) { strncpy(popt, s, 39); popt[39] = 0; popf = 2.0f; }
static void burst(float x, float y, float z, int n, unsigned int col) {
    for (int k = 0; k < 40 && n > 0; k++)
        if (pt[k].life <= 0) {
            pt[k].x = x; pt[k].y = y; pt[k].z = z;
            pt[k].vx = (rnd() - .5f) * 6; pt[k].vy = rnd() * 4 + 1; pt[k].vz = (rnd() - .5f) * 6;
            pt[k].life = .5f + rnd() * .3f; pt[k].col = col; n--;
        }
}
static void spawn_e(int i) {
    int tries = 0;
    do {
        float a = rnd() * 6.283f, r = 18 + rnd() * 8;
        e[i].x = sinf(a) * r; e[i].z = cosf(a) * r; tries++;
    } while (d2(e[i].x, e[i].z, pl_x, pl_z) < 14 * 14 && tries < 12);
    e[i].type = (wave >= 3 && (i % 3 == 0)) ? 1 : 0;
    float h = 60 + wave * 10; if (h > 130) h = 130;
    e[i].hp = h + (e[i].type ? 40 : 0);
    e[i].alive = 1; e[i].cd = 1.f + rnd(); e[i].wind = 0; e[i].sw = 0; e[i].fl = 0; e[i].stun = 0; e[i].ph = 0;
    e[i].ry = atan2f(pl_x - e[i].x, pl_z - e[i].z);
}
static void start_wave(void) {
    char b[8];
    wave++;
    int n = 2 + wave; if (n > NE) n = NE;
    for (int i = 0; i < NE; i++) { e[i].alive = 0; if (i < n) spawn_e(i); }
    num(b, wave);
    strcpy(popt, "OLEADA "); strcat(popt, b); popf = 2.4f;
}
static void new_game(int st) {
    gstate = st; pl_x = 0; pl_z = -20; yaw = 0; php = 100; sws = 0; blockA = 0; blkT = 0;
    hf = 0; wf = 0; shake = 0; wave = 0; kills = 0; interm = 0; popf = 0;
    for (int i = 0; i < NE; i++) e[i].alive = 0;
    for (int i = 0; i < 40; i++) pt[i].life = 0;
    if (st == 0) start_wave();
}
static void kill_e(int i) {
    e[i].alive = 0; kills++;
    burst(e[i].x, 1.2f, e[i].z, 12, rgb(190, 30, 30));
    popmsg(kills % 5 == 0 ? "RACHA!" : "BAJA!");
}
static void do_hit(void) {
    float fx = sinf(yaw), fz = cosf(yaw), bd = 3.4f * 3.4f; int bi = -1;
    for (int i = 0; i < NE; i++) {
        if (!e[i].alive) continue;
        float dx = e[i].x - pl_x, dz = e[i].z - pl_z, d = dx * dx + dz * dz;
        if (d < bd) {
            float l = sqrtf(d) + .001f;
            if ((dx * fx + dz * fz) / l > .5f) { bd = d; bi = i; }
        }
    }
    if (bi < 0) return;
    float dmg = e[bi].stun > 0 ? 55.f : 34.f;
    e[bi].hp -= dmg; e[bi].fl = .15f; e[bi].wind = 0; e[bi].cd += .5f;
    e[bi].x += fx * .9f; e[bi].z += fz * .9f;
    burst(e[bi].x, 1.3f, e[bi].z, 6, rgb(200, 40, 40));
    shake = .12f;
    if (e[bi].hp <= 0) kill_e(bi);
}
static void enemy_strike(int i, float dist) {
    float dmg = 10.f + wave; if (dmg > 22) dmg = 22;
    if (e[i].type) dmg += 4;
    if (dist > 2.9f) return;
    float fx = sinf(yaw), fz = cosf(yaw);
    float tx = (e[i].x - pl_x) / (dist + .001f), tz = (e[i].z - pl_z) / (dist + .001f);
    int front = (fx * tx + fz * tz) > .2f;
    if (blockA > .6f && front) {
        if (blkT < .3f) {
            e[i].stun = 1.8f; e[i].wind = 0;
            popmsg("PARADA!"); wf = .5f;
            burst(pl_x + fx * 1.2f, 1.5f, pl_z + fz * 1.2f, 10, rgb(255, 220, 100));
        } else {
            php -= dmg * .1f; wf = .25f;
            burst(pl_x + fx * 1.2f, 1.5f, pl_z + fz * 1.2f, 6, rgb(255, 220, 100));
        }
    } else {
        php -= dmg; hf = .6f; shake = .25f;
    }
    if (php <= 0) { php = 0; gstate = 2; }
}

static void upd(float dt, SceCtrlData *pad, unsigned int pressed) {
    gt += dt;
    if (popf > 0) popf -= dt;
    if (hf > 0) hf -= dt;
    if (wf > 0) wf -= dt;
    if (shake > 0) shake -= dt;
    for (int k = 0; k < 40; k++)
        if (pt[k].life > 0) {
            pt[k].life -= dt; pt[k].vy -= 12 * dt;
            pt[k].x += pt[k].vx * dt; pt[k].y += pt[k].vy * dt; pt[k].z += pt[k].vz * dt;
            if (pt[k].y < .05f) { pt[k].y = .05f; pt[k].vy = 0; }
        }
    if (gstate == 3) { yaw += dt * .3f; if (pressed & PSP_CTRL_START) new_game(0); return; }
    if (gstate == 2) { if (pressed & PSP_CTRL_START) new_game(0); return; }

    /* giro */
    if (pad->Buttons & (PSP_CTRL_LTRIGGER | PSP_CTRL_LEFT))  yaw -= 2.8f * dt;
    if (pad->Buttons & (PSP_CTRL_RTRIGGER | PSP_CTRL_RIGHT)) yaw += 2.8f * dt;

    /* escudo */
    if (pad->Buttons & PSP_CTRL_SQUARE) {
        if (blockA < .05f) blkT = 0;
        blockA += dt * 7.f; if (blockA > 1) blockA = 1;
        blkT += dt;
    } else { blockA -= dt * 7.f; if (blockA < 0) blockA = 0; blkT = 99; }

    /* movimiento */
    float sx = (pad->Lx - 128) / 128.f, sy = (128 - pad->Ly) / 128.f;
    if (fabsf(sx) < .2f) sx = 0;
    if (fabsf(sy) < .2f) sy = 0;
    float fx = sinf(yaw), fz = cosf(yaw), rx = -fz, rz = fx;
    float mx = fx * sy + rx * sx * STRAFE_SIGN, mz = fz * sy + rz * sx * STRAFE_SIGN;
    float len = sqrtf(mx * mx + mz * mz);
    if (len > .01f) {
        if (len > 1) { mx /= len; mz /= len; len = 1; }
        float sp = blockA > .5f ? 2.8f : 5.5f;
        pl_x += mx * sp * dt; pl_z += mz * sp * dt;
        bob += len * 9.f * dt;
    }

    /* espada */
    if ((pressed & PSP_CTRL_CROSS) && sws <= 0 && blockA < .3f) { sws = .38f; swHit = 0; }
    if (sws > 0) {
        sws -= dt;
        float s = 1.f - sws / .38f;
        int bi = -1; float bd = 6.f * 6.f;
        for (int i = 0; i < NE; i++) {
            if (!e[i].alive) continue;
            float dx = e[i].x - pl_x, dz = e[i].z - pl_z, d = dx * dx + dz * dz;
            if (d < bd && (dx * fx + dz * fz) / (sqrtf(d) + .001f) > .3f) { bd = d; bi = i; }
        }
        if (bi >= 0) {
            float da = atan2f(e[bi].x - pl_x, e[bi].z - pl_z) - yaw;
            while (da > PI) da -= 2 * PI;
            while (da < -PI) da += 2 * PI;
            yaw += da * (8.f * dt > 1.f ? 1.f : 8.f * dt);
        }
        if (!swHit && s >= .45f) { swHit = 1; do_hit(); }
        if (sws < 0) sws = 0;
    }

    /* enemigos */
    for (int i = 0; i < NE; i++) {
        En *q = &e[i];
        if (!q->alive) continue;
        if (q->fl > 0) q->fl -= dt;
        if (q->sw > 0) q->sw -= dt;
        if (q->cd > 0) q->cd -= dt;
        float dx = pl_x - q->x, dz = pl_z - q->z, dist = sqrtf(dx * dx + dz * dz) + .001f;
        q->ry = atan2f(dx, dz);
        if (q->stun > 0) { q->stun -= dt; q->x -= dx / dist * 1.5f * dt; q->z -= dz / dist * 1.5f * dt; continue; }
        if (q->wind > 0) {
            q->wind -= dt;
            if (q->wind <= 0) { enemy_strike(i, dist); q->sw = .2f; q->cd = 1.1f + rnd() * .7f; }
            continue;
        }
        float sp = 2.8f + wave * .15f; if (sp > 4.2f) sp = 4.2f;
        if (dist > 2.0f) {
            float lxn = -dz / dist, lzn = dx / dist, st = sinf(gt * 1.3f + i) * 1.0f;
            q->x += (dx / dist * sp + lxn * st) * dt;
            q->z += (dz / dist * sp + lzn * st) * dt;
            q->ph += 9.f * dt;
        }
        if (dist < 2.5f && q->cd <= 0) q->wind = .55f;
    }
    for (int i = 0; i < NE; i++) {
        if (!e[i].alive) continue;
        float dx = e[i].x - pl_x, dz = e[i].z - pl_z, d = dx * dx + dz * dz;
        if (d < 1.4f * 1.4f && d > .0001f) { float l = sqrtf(d), k = (1.4f - l) / l; e[i].x += dx * k; e[i].z += dz * k; }
        for (int j = i + 1; j < NE; j++) {
            if (!e[j].alive) continue;
            float ex = e[j].x - e[i].x, ez = e[j].z - e[i].z, dd = ex * ex + ez * ez;
            if (dd < 1.f && dd > .0001f) {
                float l = sqrtf(dd), k = (1.f - l) * .5f / l;
                e[i].x -= ex * k; e[i].z -= ez * k; e[j].x += ex * k; e[j].z += ez * k;
            }
        }
        if (e[i].x > HALF) { e[i].x = HALF; }
        if (e[i].x < -HALF) { e[i].x = -HALF; }
        if (e[i].z > HALF) { e[i].z = HALF; }
        if (e[i].z < -HALF) { e[i].z = -HALF; }
    }
    if (pl_x > HALF) { pl_x = HALF; }
    if (pl_x < -HALF) { pl_x = -HALF; }
    if (pl_z > HALF) { pl_z = HALF; }
    if (pl_z < -HALF) { pl_z = -HALF; }

    /* oleadas */
    int alive_n = 0;
    for (int i = 0; i < NE; i++) if (e[i].alive) alive_n++;
    if (gstate == 0) {
        if (interm > 0) { interm -= dt; if (interm <= 0) start_wave(); }
        else if (alive_n == 0) {
            interm = 3.f; php += 25; if (php > 100) php = 100;
            popmsg("OLEADA SUPERADA!");
        }
    }
}

/* ---------- escena estatica ---------- */
static const float TX[8] = {-29, -29, 29, 29, -12, 12, -12, 12};
static const float TZ[8] = {-12, 12, -12, 12, -29, -29, 29, 29};

static void build_static(void) {
    nv = 0;
    for (int i = 0; i < 14; i++) {
        float a = i / 14.f * 6.283f, r = 250 + rnd() * 20, x = sinf(a) * r, z = cosf(a) * r;
        float w = 60 + rnd() * 30, tt = 1.f;
        for (int l = 0; l < 5; l++) {
            int snow = (l == 4);
            boxx(x, z, a, 0, 9 + l * 18, 0, w * tt, 18, w * tt, snow ? 15 : 11,
                 snow ? rgb(240, 245, 255) : rgb(230 - l * 8, 230 - l * 8, 235), 0, -1);
            tt *= .72f;
        }
    }
    /* muros de la arena */
    boxx(0, 31, 0, 0, 4.5f, 0, 66, 9, 2, 2, WHITE, 4, -1);
    boxx(0, -31, 0, 0, 4.5f, 0, 66, 9, 2, 2, WHITE, 4, -1);
    boxx(31, 0, 0, 0, 4.5f, 0, 2, 9, 62, 2, WHITE, 4, -1);
    boxx(-31, 0, 0, 0, 4.5f, 0, 2, 9, 62, 2, WHITE, 4, -1);
    for (int i = -15; i <= 15; i += 2) {
        boxx(i * 2.f, 31, 0, 0, 10, 0, 2, 2, 2, 2, WHITE, 0, -1);
        boxx(i * 2.f, -31, 0, 0, 10, 0, 2, 2, 2, 2, WHITE, 0, -1);
        if (i > -15 && i < 15) {
            boxx(31, i * 2.f, 0, 0, 10, 0, 2, 2, 2, 2, WHITE, 0, -1);
            boxx(-31, i * 2.f, 0, 0, 10, 0, 2, 2, 2, 2, WHITE, 0, -1);
        }
    }
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2) {
            boxx(sx * 32.f, sz * 32.f, 0, 0, 9, 0, 7, 18, 7, 2, WHITE, 4, -1);
            boxx(sx * 32.f, sz * 32.f, 0, 0, 18.8f, 0, 8, 1.6f, 8, 2, WHITE, 0, -1);
            box(sx * 32.f, sz * 32.f, 0, 0, 14, -sz * 3.6f, 4, 8, .2f, 1, rgb(176, 40, 40));
        }
    /* estandartes en los muros interiores */
    for (int k = -1; k <= 1; k++) {
        float p = k * 18.f;
        box(p, 29.8f, 0, 0, 6, 0, 4, 6.5f, .25f, 1, rgb(176, 40, 40));
        box(p, 29.7f, 0, 0, 9.4f, 0, 4.4f, .5f, .3f, 5, WHITE);
        box(p, -29.8f, 0, 0, 6, 0, 4, 6.5f, .25f, 1, rgb(176, 40, 40));
        box(p, -29.7f, 0, 0, 9.4f, 0, 4.4f, .5f, .3f, 5, WHITE);
        box(29.8f, p, PI / 2, 0, 6, 0, 4, 6.5f, .25f, 1, rgb(40, 80, 190));
        box(29.7f, p, PI / 2, 0, 9.4f, 0, 4.4f, .5f, .3f, 5, WHITE);
        box(-29.8f, p, PI / 2, 0, 6, 0, 4, 6.5f, .25f, 1, rgb(40, 80, 190));
        box(-29.7f, p, PI / 2, 0, 9.4f, 0, 4.4f, .5f, .3f, 5, WHITE);
    }
    /* antorchas (postes) */
    for (int i = 0; i < 8; i++) box(TX[i] * .97f, TZ[i] * .97f, 0, 0, 1.4f, 0, .35f, 2.8f, .35f, 3, WHITE);
    /* arboles fuera */
    for (int i = 0; i < 50; i++) {
        float a = rnd() * 6.283f, r = 55 + rnd() * 120, x = sinf(a) * r, z = cosf(a) * r;
        float k = .85f + rnd() * .5f;
        box(x, z, 0, 0, 1.5f * k, 0, .8f, 3 * k, .8f, 3, WHITE);
        box(x, z, 0, 0, 3.8f * k, 0, 4.2f * k, 2, 4.2f * k, 4, WHITE);
        box(x, z, 0, 0, 5.6f * k, 0, 3.0f * k, 2, 3.0f * k, 4, rgb(235, 245, 235));
        box(x, z, 0, 0, 7.3f * k, 0, 1.8f * k, 2, 1.8f * k, 4, rgb(220, 235, 220));
    }
    nstatic = nv;
}

/* ---------- escena dinamica ---------- */
static void draw_enemy(int i) {
    En *q = &e[i];
    if (!q->alive) return;
    float px = q->x, pz = q->z, ry = q->ry, lg = sinf(q->ph) * .3f;
    unsigned int cl = q->type ? rgb(70, 70, 90) : rgb(205, 50, 50);
    unsigned int tc = q->fl > 0 ? rgb(255, 130, 130) : cl;
    unsigned int dark = q->type ? rgb(110, 110, 125) : rgb(170, 170, 185);
    unsigned int steel = q->type ? rgb(150, 150, 170) : WHITE;
    boxx(px, pz, ry, -.2f, .4f,  lg, .36f, .8f, .38f, 13, dark, 0, -1);
    boxx(px, pz, ry,  .2f, .4f, -lg, .36f, .8f, .38f, 13, dark, 0, -1);
    boxx(px, pz, ry, 0, 1.2f, 0, .8f, .8f, .44f, 1, tc, 0, -1);
    boxx(px, pz, ry, 0, 1.3f, .14f, .66f, .5f, .18f, 0, steel, 0, -1);
    boxx(px, pz, ry, 0, 1.88f, 0, .52f, .52f, .52f, 0, steel, 0, 6);
    boxx(px, pz, ry, 0, 2.25f, -.06f, .12f, .26f, .42f, 1, cl, 0, -1);
    boxx(px, pz, ry, -.54f, 1.2f, 0, .26f, .8f, .28f, 0, steel, 0, -1);
    boxx(px, pz, ry,  .54f, 1.2f, 0, .26f, .8f, .28f, 0, steel, 0, -1);
    boxx(px, pz, ry,  .7f, 1.25f, .15f, .12f, .8f, .6f, 5, WHITE, 0, -1);
    boxx(px, pz, ry,  .77f, 1.25f, .15f, .08f, .5f, .35f, 1, cl, 0, -1);
    /* espada en la mano derecha */
    float ax;
    if (q->stun > 0) ax = 1.0f;
    else if (q->wind > 0) ax = -.9f + 1.7f * (1.f - q->wind / .55f);
    else if (q->sw > 0) ax = .8f - 2.5f * (1.f - q->sw / .2f);
    else ax = -.9f;
    float yw = ry + PI;
    boxr(px, 0, pz, yw, .5f, 1.1f, -.3f, 0, .75f, 0, .11f, 1.2f, .05f, ax, 0, 8, WHITE);
    boxr(px, 0, pz, yw, .5f, 1.1f, -.3f, 0, .1f, 0, .5f, .1f, .12f, ax, 0, 5, WHITE);
    boxr(px, 0, pz, yw, .5f, 1.1f, -.3f, 0, -.1f, 0, .09f, .3f, .09f, ax, 0, 7, WHITE);
}

static void build_dynamic(void) {
    nv = nstatic;
    for (int i = 0; i < NE; i++) draw_enemy(i);
    for (int k = 0; k < 40; k++)
        if (pt[k].life > 0) box(pt[k].x, pt[k].z, 0, 0, pt[k].y, 0, .16f, .16f, .16f, 1, pt[k].col);
    for (int i = 0; i < 8; i++) {
        float fl = 1.f + .25f * sinf(gt * 9.f + i * 1.7f);
        box(TX[i] * .97f, TZ[i] * .97f, 0, 0, 3.1f + .1f * fl, 0, .5f * fl, .6f * fl, .5f * fl, 9, WHITE);
    }
    for (int i = 0; i < 8; i++) {
        float bx = (i * 97) % 600 - 300.f, z = ((i * 53) % 400) - 200.f;
        float x = fmodf(bx + gt * 2.f + 400.f, 800.f) - 400.f;
        boxx(x, z, 0, 0, 75 + (i % 3) * 5, 0, 36 + (i % 4) * 8, 4, 18 + (i % 3) * 6, 15, WHITE, 0, -1);
    }
    nvw = nv;
}

/* espada y escudo en vista de primera persona (espacio de camara) */
static void build_view(void) {
    float b = sinf(bob) * .02f, b2 = fabsf(cosf(bob)) * .02f;
    float ax, az, px, py = -.78f + b2 - blockA * .4f, pz = -.7f, s = 0;
    if (sws > 0) s = 1.f - sws / .38f;
    if (sws > 0) {
        ax = -.7f + (s < .3f ? 1.0f * (s / .3f) : 1.0f - 2.2f * ((s - .3f) / .7f));
        az = -.35f + .85f * s;
        px = .42f - .3f * s;
        pz = -.7f - .25f * sinf(s * PI);
    } else { ax = -.7f + b; az = -.35f; px = .42f; }
    boxr(0, 0, 0, 0, px, py, pz, 0, .75f, 0, .11f, 1.2f, .05f, ax, az, 8, WHITE);
    boxr(0, 0, 0, 0, px, py, pz, 0, .1f, 0, .5f, .1f, .12f, ax, az, 5, WHITE);
    boxr(0, 0, 0, 0, px, py, pz, 0, -.1f, 0, .09f, .3f, .09f, ax, az, 7, WHITE);
    boxr(0, 0, 0, 0, px, py, pz, 0, -.28f, 0, .14f, .1f, .14f, ax, az, 5, WHITE);
    boxr(0, 0, 0, 0, px, py, pz, 0, -.75f, .05f, .2f, .8f, .2f, ax, az, 0, WHITE);
    /* escudo */
    float cx = -.58f + .58f * blockA, cyy = -.5f + .38f * blockA + b2, czz = -.85f + .15f * blockA;
    float w = .55f + .5f * blockA, h = .75f + .2f * blockA, sa = .25f * (1.f - blockA);
    boxr(0, 0, 0, 0, cx, cyy, czz, 0, 0, 0, w, h, .08f, -.1f * (1.f - blockA), sa, 5, WHITE);
    boxr(0, 0, 0, 0, cx, cyy, czz, 0, 0, .05f, w * .8f, h * .8f, .08f, -.1f * (1.f - blockA), sa, 1, rgb(50, 95, 215));
    boxr(0, 0, 0, 0, cx, cyy, czz, 0, 0, .1f, w * .25f, w * .25f, .08f, -.1f * (1.f - blockA), sa, 5, WHITE);
    boxr(0, 0, 0, 0, cx - .1f, cyy - .75f, czz + .35f, 0, 0, 0, .2f, .2f, .9f, .3f, 0, 0, WHITE);
}

static void build_hud(void) {
    char b[8];
    nh = 0;
    if (gstate == 3) {
        rect(0, 0, SCR_W, SCR_H, 0x50000000);
        draw_textc("ARENA DE ACERO", 44, 5, rgb(235, 180, 70));
        draw_textc("MATA A TODOS TUS RIVALES", 100, 2, WHITE);
        if (fmodf(gt, 1.2f) < .8f) draw_textc("PULSA START", 140, 2, WHITE);
        draw_textc("X ESPADA   CUADRADO ESCUDO", 182, 2, rgb(220, 220, 220));
        draw_textc("STICK MOVER   L R GIRAR", 204, 2, rgb(220, 220, 220));
        draw_textc("BLOQUEA A TIEMPO PARA PARAR", 232, 2, rgb(255, 215, 90));
        return;
    }
    if (hf > 0) rect(0, 0, SCR_W, SCR_H, ((int)(hf * 220) << 24) | 0x000000c0);
    if (wf > 0) rect(0, 0, SCR_W, SCR_H, ((int)(wf * 200) << 24) | 0x0090e0ff);
    /* mira */
    if (blockA < .3f) {
        rect(236, 135, 8, 2, 0xc0ffffff); rect(239, 132, 2, 8, 0xc0ffffff);
    }
    /* vida */
    rect(8, 248, 154, 14, 0xff202020);
    rect(10, 250, (int)(150 * php / 100), 10, php > 30 ? rgb(200, 35, 35) : rgb(255, 80, 40));
    draw_text("VIDA", 10, 232, 2, WHITE, 1);
    /* oleada y bajas */
    char w1[16] = "OLEADA ";
    num(b, wave); strcat(w1, b);
    draw_text(w1, 10, 8, 2, WHITE, 1);
    char k1[16] = "BAJAS ";
    num(b, kills); strcat(k1, b);
    draw_text(k1, SCR_W - 10 - (int)strlen(k1) * 12 + 2, 8, 2, WHITE, 1);
    if (popf > 0 && gstate == 0) draw_textc(popt, 60, 3, rgb(235, 180, 70));
    if (gstate == 2) {
        rect(0, 0, SCR_W, SCR_H, 0x900000c0);
        draw_textc("HAS MUERTO", 60, 5, rgb(255, 110, 110));
        char r[24] = "OLEADA ";
        num(b, wave); strcat(r, b); draw_textc(r, 130, 3, WHITE);
        char r2[24] = "BAJAS ";
        num(b, kills); strcat(r2, b); draw_textc(r2, 164, 3, WHITE);
        if (fmodf(gt, 1.2f) < .8f) draw_textc("PULSA START", 215, 2, WHITE);
    }
}

/* ---------- render ---------- */
static void sky_quads(void) {
    unsigned int top = 0xffc8783fu, hor = FOGCOL;
    skyv[0].c = top; skyv[0].x = 0;       skyv[0].y = 0;   skyv[0].z = 0;
    skyv[1].c = top; skyv[1].x = SCR_W;   skyv[1].y = 0;   skyv[1].z = 0;
    skyv[2].c = hor; skyv[2].x = SCR_W;   skyv[2].y = 140; skyv[2].z = 0;
    skyv[3] = skyv[0]; skyv[4] = skyv[2];
    skyv[5].c = hor; skyv[5].x = 0;       skyv[5].y = 140; skyv[5].z = 0;
    for (int i = 6; i < 12; i++) skyv[i].c = hor;
    skyv[6].x = 0;     skyv[6].y = 140; skyv[7].x = SCR_W; skyv[7].y = 140; skyv[8].x = SCR_W; skyv[8].y = SCR_H;
    skyv[9] = skyv[6]; skyv[10] = skyv[8]; skyv[11].x = 0; skyv[11].y = SCR_H;
    for (int i = 6; i < 12; i++) skyv[i].z = 0;
}
static V __attribute__((aligned(16))) floorv[6];
static void ground_quads(void) {
    float e1 = 400.f, r1 = 100.f, e2 = 30.f, r2 = 7.5f;
    float P[4][4] = {{-e1, -e1, 0, 0}, {e1, -e1, r1, 0}, {e1, e1, r1, r1}, {-e1, e1, 0, r1}};
    float Q[4][4] = {{-e2, -e2, 0, 0}, {e2, -e2, r2, 0}, {e2, e2, r2, r2}, {-e2, e2, 0, r2}};
    int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) {
        groundv[i].x = P[idx[i]][0]; groundv[i].y = -.4f; groundv[i].z = P[idx[i]][1];
        groundv[i].u = P[idx[i]][2]; groundv[i].v = P[idx[i]][3]; groundv[i].c = WHITE;
        floorv[i].x = Q[idx[i]][0]; floorv[i].y = 0; floorv[i].z = Q[idx[i]][1];
        floorv[i].u = Q[idx[i]][2]; floorv[i].v = Q[idx[i]][3]; floorv[i].c = WHITE;
    }
}

static void render(void) {
    sceKernelDcacheWritebackAll();
    sceGuStart(GU_DIRECT, dlist);
    sceGuClearColor(FOGCOL);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGuDisable(GU_DEPTH_TEST); sceGuDisable(GU_TEXTURE_2D); sceGuDisable(GU_FOG);
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 12, 0, skyv);

    float sh = shake > 0 ? sinf(gt * 60.f) * shake * .25f : 0;
    float eyey = 1.75f + sinf(bob) * .05f + sh;
    float fx = sinf(yaw), fz = cosf(yaw);
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
    sceGumPerspective(65.0f, (float)SCR_W / SCR_H, 0.5f, 420.0f);
    ScePspFVector3 eye = {pl_x, eyey, pl_z};
    ScePspFVector3 ctr = {pl_x + fx, eyey - .05f, pl_z + fz};
    ScePspFVector3 up = {0, 1, 0};
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity(); sceGumLookAt(&eye, &ctr, &up);
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    sceGuEnable(GU_DEPTH_TEST); sceGuEnable(GU_TEXTURE_2D); sceGuEnable(GU_FOG);

    int fmt = GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D;
    sceGuTexImage(0, 32, 32, 32, grass);
    sceGumDrawArray(GU_TRIANGLES, fmt, 6, 0, groundv);
    sceGuTexImage(0, 32, 32, 32, arena);
    sceGumDrawArray(GU_TRIANGLES, fmt, 6, 0, floorv);
    sceGuTexImage(0, 128, 128, 128, atlas);
    sceGumDrawArray(GU_TRIANGLES, fmt, nvw, 0, pool);

    /* espada y escudo: se dibujan encima de todo */
    if (gstate != 3 && nv > nvw) {
        sceGuDisable(GU_FOG);
        sceGuClear(GU_DEPTH_BUFFER_BIT);
        sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
        sceGumPerspective(65.0f, (float)SCR_W / SCR_H, 0.05f, 20.0f);
        sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
        sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
        sceGumDrawArray(GU_TRIANGLES, fmt, nv - nvw, 0, pool + nvw);
    }

    sceGuDisable(GU_DEPTH_TEST); sceGuDisable(GU_TEXTURE_2D); sceGuDisable(GU_FOG);
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, nh, 0, hud);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

static void init_gu(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, dlist);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_W);
    sceGuDispBuffer(SCR_W, SCR_H, (void *)0x88000, BUF_W);
    sceGuDepthBuffer((void *)0x110000, BUF_W);
    sceGuOffset(2048 - (SCR_W / 2), 2048 - (SCR_H / 2));
    sceGuViewport(2048, 2048, SCR_W, SCR_H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCR_W, SCR_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuDisable(GU_CULL_FACE);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_REPEAT, GU_REPEAT);
    sceGuTexScale(1.0f, 1.0f);
    sceGuTexOffset(0.0f, 0.0f);
    sceGuAmbientColor(0xffffffff);
    sceGuFog(50.0f, 280.0f, FOGCOL);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static SceCtrlData pad_g;
int main(void) {
    setup_callbacks();
    scePowerSetClockFrequency(333, 333, 166);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    init_gu();
    gen_tex();
    gen_arena();
    sky_quads();
    ground_quads();
    new_game(3);
    build_static();

    unsigned int old = 0;
    unsigned int last = sceKernelGetSystemTimeLow();
    memset(&pad_g, 0, sizeof(pad_g));
    while (1) {
        sceCtrlPeekBufferPositive(&pad_g, 1);
        unsigned int now = sceKernelGetSystemTimeLow();
        float dt = (now - last) / 1000000.0f; last = now;
        if (dt > .05f) dt = .05f;
        upd(dt, &pad_g, pad_g.Buttons & ~old);
        old = pad_g.Buttons;
        build_dynamic();
        if (gstate != 3) build_view();
        build_hud();
        render();
    }
    return 0;
}
