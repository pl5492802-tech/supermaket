#include "render.h"
#include <math.h>
#include <string.h>

#define NEAR 0.08f
#define FOCAL 400.0f

uint32_t r_fb[RW * RH];
static float zb[RW * RH];
static V3 cam;
static float cyaw, syaw, cpit, spit;

void r_camera(V3 pos, float yaw, float pitch)
{
    cam = pos;
    cyaw = cosf(yaw); syaw = sinf(yaw);
    cpit = cosf(pitch); spit = sinf(pitch);
}

void r_clear(uint32_t argb)
{
    for (int i = 0; i < RW * RH; i++) r_fb[i] = argb;
    memset(zb, 0, sizeof zb);
}

static V3 to_cam(V3 p)
{
    float dx = p.x - cam.x, dy = p.y - cam.y, dz = p.z - cam.z;
    float xr = cyaw * dx - syaw * dz;
    float zr = syaw * dx + cyaw * dz;
    V3 r = { xr, cpit * dy - spit * zr, spit * dy + cpit * zr };
    return r;
}

static uint32_t shade_col(uint32_t c, float s)
{
    if (s > 1.0f) s = 1.0f;
    uint32_t r = (uint32_t)(((c >> 16) & 255) * s);
    uint32_t g = (uint32_t)(((c >> 8) & 255) * s);
    uint32_t b = (uint32_t)((c & 255) * s);
    return 0xFF000000u | r << 16 | g << 8 | b;
}

/* preenche um poligono convexo ja projetado; iz = 1/z (linear na tela) */
static void fill_poly(const float *sx, const float *sy, const float *iz, int n, uint32_t col)
{
    float ymin = 1e9f, ymax = -1e9f;
    for (int i = 0; i < n; i++) {
        if (sy[i] < ymin) ymin = sy[i];
        if (sy[i] > ymax) ymax = sy[i];
    }
    int y0 = (int)ceilf(ymin - 0.5f), y1 = (int)floorf(ymax - 0.5f);
    if (y0 < 0) y0 = 0;
    if (y1 > RH - 1) y1 = RH - 1;
    for (int y = y0; y <= y1; y++) {
        float py = y + 0.5f, xl = 1e9f, xr = -1e9f, zl = 0, zr = 0;
        for (int i = 0; i < n; i++) {
            int j = i + 1 == n ? 0 : i + 1;
            float ya = sy[i], yb = sy[j];
            if ((ya <= py && yb > py) || (yb <= py && ya > py)) {
                float t = (py - ya) / (yb - ya);
                float x = sx[i] + t * (sx[j] - sx[i]);
                float z = iz[i] + t * (iz[j] - iz[i]);
                if (x < xl) { xl = x; zl = z; }
                if (x > xr) { xr = x; zr = z; }
            }
        }
        if (xr < xl) continue;
        int xs = (int)ceilf(xl - 0.5f), xe = (int)floorf(xr - 0.5f);
        if (xs < 0) xs = 0;
        if (xe > RW - 1) xe = RW - 1;
        if (xs > xe) continue;
        float dz = xr > xl ? (zr - zl) / (xr - xl) : 0.0f;
        float z = zl + dz * ((xs + 0.5f) - xl);
        uint32_t *fp = r_fb + y * RW + xs;
        float *zp = zb + y * RW + xs;
        for (int x = xs; x <= xe; x++, fp++, zp++, z += dz)
            if (z > *zp) { *zp = z; *fp = col; }
    }
}

static void poly_world(const V3 *p, int n, uint32_t col)
{
    V3 in[8], out[10];
    int m = 0;
    for (int i = 0; i < n; i++) in[i] = to_cam(p[i]);
    for (int i = 0; i < n; i++) {
        V3 a = in[i], b = in[i + 1 == n ? 0 : i + 1];
        int ain = a.z >= NEAR, bin = b.z >= NEAR;
        if (ain) out[m++] = a;
        if (ain != bin) {
            float t = (NEAR - a.z) / (b.z - a.z);
            V3 c = { a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), NEAR };
            out[m++] = c;
        }
    }
    if (m < 3) return;
    float sx[10], sy[10], iz[10];
    for (int i = 0; i < m; i++) {
        float inv = 1.0f / out[i].z;
        sx[i] = RW * 0.5f + out[i].x * inv * FOCAL;
        sy[i] = RH * 0.5f - out[i].y * inv * FOCAL;
        iz[i] = inv;
    }
    fill_poly(sx, sy, iz, m, col);
}

void r_quad(V3 a, V3 b, V3 c, V3 d, uint32_t argb, float shade)
{
    V3 p[4] = { a, b, c, d };
    poly_world(p, 4, shade_col(argb, shade));
}

void r_boxy(float cx, float y0, float cz, float hw, float h, float hd, float yaw, uint32_t argb)
{
    float c = cosf(yaw), s = sinf(yaw);
    float ax = c, az_x = s, ax_z = -s, az_z = c;       /* eixos locais (x e z) no mundo */
    V3 P[8];
    for (int i = 0; i < 8; i++) {
        float sx = (i & 1) ? hw : -hw, sz = (i & 4) ? hd : -hd;
        P[i].x = cx + ax * sx + az_x * sz;
        P[i].z = cz + ax_z * sx + az_z * sz;
        P[i].y = y0 + ((i & 2) ? h : 0.0f);
    }
    float rx = cam.x - cx, ry = cam.y - (y0 + h * 0.5f), rz = cam.z - cz;
    float dx = rx * ax + rz * ax_z;                    /* camera no espaco local da caixa */
    float dz = rx * az_x + rz * az_z;
    V3 q[4];
    if (dx > hw)  { q[0] = P[1]; q[1] = P[3]; q[2] = P[7]; q[3] = P[5]; poly_world(q, 4, shade_col(argb, 0.72f)); }
    if (dx < -hw) { q[0] = P[0]; q[1] = P[2]; q[2] = P[6]; q[3] = P[4]; poly_world(q, 4, shade_col(argb, 0.78f)); }
    if (dz > hd)  { q[0] = P[4]; q[1] = P[5]; q[2] = P[7]; q[3] = P[6]; poly_world(q, 4, shade_col(argb, 0.9f)); }
    if (dz < -hd) { q[0] = P[0]; q[1] = P[1]; q[2] = P[3]; q[3] = P[2]; poly_world(q, 4, shade_col(argb, 0.82f)); }
    if (ry < -h * 0.5f) { q[0] = P[0]; q[1] = P[1]; q[2] = P[5]; q[3] = P[4]; poly_world(q, 4, shade_col(argb, 0.6f)); }
    if (ry > h * 0.5f) { q[0] = P[2]; q[1] = P[3]; q[2] = P[7]; q[3] = P[6]; poly_world(q, 4, shade_col(argb, 1.0f)); }
}

void r_box(float x0, float y0, float z0, float x1, float y1, float z1, uint32_t argb)
{
    r_boxy((x0 + x1) * 0.5f, y0, (z0 + z1) * 0.5f, (x1 - x0) * 0.5f, y1 - y0, (z1 - z0) * 0.5f, 0.0f, argb);
}

void r_rect(int x, int y, int w, int h, uint32_t argb)
{
    int x0 = x / 2, y0 = y / 2, x1 = (x + w + 1) / 2, y1 = (y + h + 1) / 2;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > RW) x1 = RW;
    if (y1 > RH) y1 = RH;
    uint32_t a = argb >> 24, ia = 255 - a;
    uint32_t sr = (argb >> 16 & 255) * a, sg = (argb >> 8 & 255) * a, sb = (argb & 255) * a;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) {
            uint32_t d = r_fb[j * RW + i];
            uint32_t r = (sr + (d >> 16 & 255) * ia) / 255;
            uint32_t g = (sg + (d >> 8 & 255) * ia) / 255;
            uint32_t b = (sb + (d & 255) * ia) / 255;
            r_fb[j * RW + i] = 0xFF000000u | r << 16 | g << 8 | b;
        }
}

void r_blit(const uint32_t *img, int w, int h, int x, int y, int dim)
{
    int x0 = x / 2, y0 = y / 2;
    for (int j = 0; j < h; j++) {
        int dy = y0 + j;
        if (dy < 0 || dy >= RH) continue;
        for (int i = 0; i < w; i++) {
            int dx = x0 + i;
            if (dx < 0 || dx >= RW) continue;
            uint32_t c = img[j * w + i], a = c >> 24;
            if (!a) continue;
            uint32_t sr = (c >> 16 & 255) * (uint32_t)dim >> 8, sg = (c >> 8 & 255) * (uint32_t)dim >> 8, sb = (c & 255) * (uint32_t)dim >> 8;
            if (sr > 255) sr = 255;
            if (sg > 255) sg = 255;
            if (sb > 255) sb = 255;
            uint32_t d = r_fb[dy * RW + dx], ia = 255 - a;
            uint32_t r = (sr * a + (d >> 16 & 255) * ia) / 255;
            uint32_t g = (sg * a + (d >> 8 & 255) * ia) / 255;
            uint32_t b = (sb * a + (d & 255) * ia) / 255;
            r_fb[dy * RW + dx] = 0xFF000000u | r << 16 | g << 8 | b;
        }
    }
}

/* como r_blit, mas reduz a imagem para dw x dh pixels virtuais (media de caixa, com alfa pre-multiplicado) */
void r_blit_scaled(const uint32_t *img, int w, int h, int x, int y, int dw, int dh, int dim)
{
    int x0 = x / 2, y0 = y / 2, tw = dw / 2, th = dh / 2;
    if (tw < 1 || th < 1) return;
    for (int j = 0; j < th; j++) {
        int dy = y0 + j;
        if (dy < 0 || dy >= RH) continue;
        int sy0 = j * h / th, sy1 = (j + 1) * h / th;
        if (sy1 <= sy0) sy1 = sy0 + 1;
        for (int i = 0; i < tw; i++) {
            int dx = x0 + i;
            if (dx < 0 || dx >= RW) continue;
            int sx0 = i * w / tw, sx1 = (i + 1) * w / tw;
            if (sx1 <= sx0) sx1 = sx0 + 1;
            uint32_t sa = 0, sr = 0, sg = 0, sb = 0, cnt = (uint32_t)((sx1 - sx0) * (sy1 - sy0));
            for (int sy = sy0; sy < sy1; sy++)
                for (int sx = sx0; sx < sx1; sx++) {
                    uint32_t c = img[sy * w + sx], a = c >> 24;
                    sa += a; sr += (c >> 16 & 255) * a; sg += (c >> 8 & 255) * a; sb += (c & 255) * a;
                }
            if (!sa) continue;
            uint32_t a = sa / cnt;
            uint32_t cr = sr / sa * (uint32_t)dim >> 8, cg = sg / sa * (uint32_t)dim >> 8, cb = sb / sa * (uint32_t)dim >> 8;
            if (cr > 255) cr = 255;
            if (cg > 255) cg = 255;
            if (cb > 255) cb = 255;
            uint32_t d = r_fb[dy * RW + dx], ia = 255 - a;
            uint32_t r = (cr * a + (d >> 16 & 255) * ia) / 255;
            uint32_t g = (cg * a + (d >> 8 & 255) * ia) / 255;
            uint32_t b = (cb * a + (d & 255) * ia) / 255;
            r_fb[dy * RW + dx] = 0xFF000000u | r << 16 | g << 8 | b;
        }
    }
}
