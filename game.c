/* Supermercado 360: simulador de supermercado em 3D, primeira pessoa. */
#include "game.h"
#include "render.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EYE 1.65f
#define NPROD 12
#define BOX_ITEMS 8
#define TIER_MAX 8
#define NSLOT 36
#define MAXBOX 24
#define MAXCUST 10
#define QMAX 4
#define OPEN_MIN 480
#define CLOSE_MIN 1200

enum { GS_TITLE, GS_PLAY, GS_TERM, GS_PAY, GS_SUMMARY };
enum { IK_NONE, IK_SLOT, IK_BOX, IK_TERM, IK_SIGN, IK_COUNTER };
enum { CS_SHOP, CS_TOQUEUE, CS_QUEUE, CS_SERVED, CS_LEAVE };

typedef struct { const char *nome; int custo; int mercado; uint32_t cor; } Prod;
static const Prod PROD[NPROD] = {
    { "Leite", 120, 200, 0xFFEFF3FF },     { "Pao", 80, 150, 0xFFD9A25B },
    { "Refrigerante", 110, 220, 0xFFD03030 }, { "Biscoito", 90, 180, 0xFFE0B030 },
    { "Ovos", 150, 260, 0xFFF0E6C8 },      { "Suco", 130, 250, 0xFFF08A20 },
    { "Macarrao", 100, 190, 0xFFE8D060 },  { "Chocolate", 140, 280, 0xFF6B3A20 },
    { "Arroz", 200, 350, 0xFFF5F5F0 },     { "Feijao", 170, 300, 0xFF8A4A2A },
    { "Sabao em po", 250, 450, 0xFF40B0E0 }, { "Cafe", 300, 550, 0xFF4A2A18 },
};
static const int LVL_XP[] = { 0, 6, 16, 32, 56 };
#define NLVL 5

typedef struct { int prod, count, price; } Slot;
typedef struct { int on, prod, n; float x, y, z, yaw, ty; } Box;
typedef struct {
    int on, state, wn, wi, cn, scanned, total, card, tol;
    int wl[5], cart[8], cartp[8];
    int wpn, wpi;
    float x, z, face, walk, timer, patience, wpx[6], wpz[6], hs;
    int mv, fem, hat;
    uint32_t shirt, skin, hair, pants;
} Cust;
typedef struct { float x0, z0, x1, z1; } Rect;

static Slot slot[NSLOT];
static Box box[MAXBOX];
static Cust cust[MAXCUST];
static Rect solid[16];
static int nsolid;
static int q[QMAX], qn;

static int gs, money, day, level, served, is_open, carry, help_on;
static int day_rev, day_cost, day_cust, day_rent;
static float px, pz, yaw, pitch, clock_min, spawn_t, tsec, repeat_t, msg_t, dlt_t, look_t, look_yaw;
static int dlt;
static char msg[80];
static int aim_k, aim_i, prev_held;
static int term_sel, cart_n[NPROD], pay_chg, pay_due, pay_paid, pay_cust, pay_done;
static float pay_t;
static char pay_msg[80];
static uint32_t seed = 12345u;

static int rnd(int n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (int)(seed % (uint32_t)n); }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

static const char *rs(int c)
{
    static char b[8][28];
    static int k;
    char *o = b[k++ & 7];
    snprintf(o, 28, "%sR$ %d,%02d", c < 0 ? "-" : "", abs(c) / 100, abs(c) % 100);
    return o;
}

static void say(const char *s) { snprintf(msg, sizeof msg, "%s", s); msg_t = 3.0f; }
static void money_add(int v)
{
    money += v;
    dlt = dlt_t > 0 ? dlt + v : v;
    dlt_t = 2.5f;
}
static int unlocked(void) { int n = 4 + 2 * (level - 1); return n > NPROD ? NPROD : n; }

/* ---------- geometria da loja ---------- */
static void slot_pos(int s, float *cx, float *cy, float *cz)
{
    int u = s / 3, t = s % 3, row = u / 4, col = u % 4;
    *cx = 2.0f + col * 2.7f + 1.2f;
    *cy = 0.12f + t * 0.62f + 0.2f;
    *cz = 5.0f + row * 2.6f;
}

static void build_solids(void)
{
    nsolid = 0;
    for (int u = 0; u < 12; u++) {
        float x0 = 2.0f + (u % 4) * 2.7f, z0 = 5.0f + (u / 4) * 2.6f;
        solid[nsolid++] = (Rect){ x0, z0, x0 + 2.4f, z0 + 0.6f };
    }
    solid[nsolid++] = (Rect){ 10.0f, 1.6f, 13.0f, 2.5f };
    solid[nsolid++] = (Rect){ 14.6f, 10.0f, 15.8f, 11.0f };
}

static int blocked(float x, float z, float r)
{
    if (x < r || x > 16.0f - r || z < r || z > 12.0f - r) return 1;
    for (int i = 0; i < nsolid; i++)
        if (x > solid[i].x0 - r && x < solid[i].x1 + r && z > solid[i].z0 - r && z < solid[i].z1 + r) return 1;
    return 0;
}

/* ---------- caixas ---------- */
static int box_spawn(int prod, int n, float x, float z, float y, float ty)
{
    for (int i = 0; i < MAXBOX; i++)
        if (!box[i].on) { box[i] = (Box){ 1, prod, n, x, y, z, 0.0f, ty }; return i; }
    return -1;
}

static int free_boxes(void) { int n = 0; for (int i = 0; i < MAXBOX; i++) n += !box[i].on; return n; }

/* area de entrega: ao lado do computador, 2 colunas x 8 fileiras, 2 andares */
static void spot_pos(int k, float *x, float *z, float *ty)
{
    int layer = k / 16, pos = k % 16;
    *x = 14.6f + 0.8f * (pos % 2);
    *z = 9.4f - 0.62f * (pos / 2);
    *ty = layer * 0.4f;
}

static int spot_has(float x, float z, int upper)
{
    for (int i = 0; i < MAXBOX; i++) {
        if (!box[i].on || i == carry) continue;
        if (fabsf(box[i].x - x) < 0.3f && fabsf(box[i].z - z) < 0.3f && (box[i].ty > 0.2f) == upper) return 1;
    }
    return 0;
}

static void deliver(int prod)
{
    for (int k = 0; k < 24; k++) {
        float x, z, ty;
        spot_pos(k, &x, &z, &ty);
        int upper = k >= 16;
        if (spot_has(x, z, upper)) continue;
        if (upper && !spot_has(x, z, 0)) continue;
        box_spawn(prod, BOX_ITEMS, x, z, ty + 2.6f, ty);
        return;
    }
    box_spawn(prod, BOX_ITEMS, 14.6f, 4.6f, 2.6f, 0.0f);
}

/* gravidade das caixas: caem ate o chao ou ate a caixa de baixo */
static void update_boxes(float dt)
{
    for (int i = 0; i < MAXBOX; i++) {
        Box *b = &box[i];
        if (!b->on || i == carry) continue;
        float sup = 0.0f;
        for (int j = 0; j < MAXBOX; j++) {
            if (j == i || !box[j].on || j == carry) continue;
            if (fabsf(box[j].x - b->x) < 0.3f && fabsf(box[j].z - b->z) < 0.3f && box[j].y < b->y - 0.15f)
                if (box[j].ty + 0.4f > sup) sup = box[j].ty + 0.4f;
        }
        b->ty = sup;
        if (b->y > sup) { b->y -= 5.0f * dt; if (b->y < sup) b->y = sup; }
        else b->y = sup;
    }
}

/* ---------- clientes ---------- */
static void qpos(int i, float *x, float *z) { *x = 11.5f; *z = 2.95f + 0.55f * i; }

static void cust_go(Cust *c, float tx, float tz)
{
    c->wpn = 0; c->wpi = 0;
    float cz = c->z;
    if (cz < 0.8f) { c->wpx[c->wpn] = 8.0f; c->wpz[c->wpn++] = 1.0f; cz = 1.0f; }
    if ((tz > 4.3f || cz > 4.3f) && fabsf(cz - tz) > 0.5f) {
        c->wpx[c->wpn] = 1.0f; c->wpz[c->wpn++] = cz;
        c->wpx[c->wpn] = 1.0f; c->wpz[c->wpn++] = tz;
    }
    c->wpx[c->wpn] = tx; c->wpz[c->wpn++] = tz;
}

static void cust_leave(Cust *c)
{
    c->state = CS_LEAVE;
    c->wpn = 0; c->wpi = 0;
    c->wpx[c->wpn] = 8.0f; c->wpz[c->wpn++] = 3.2f;
    c->wpx[c->wpn] = 8.0f; c->wpz[c->wpn++] = -3.0f;
}

static void shop_target(Cust *c)
{
    int s = c->wl[c->wi];
    float cx, cy, cz;
    slot_pos(s, &cx, &cy, &cz);
    cust_go(c, cx, cz - 0.8f);
}

static void randomize_look(Cust *c)
{
    static const uint32_t shirts[] = { 0xFFC04040, 0xFF4070C0, 0xFF40A060, 0xFFC0A030, 0xFF9050B0, 0xFF50B0B0 };
    c->shirt = shirts[rnd(6)];
    static const uint32_t skins[] = { 0xFFF1C9A5, 0xFFE0AC85, 0xFFC68642, 0xFF8D5524, 0xFF5C3A21 };
    static const uint32_t hairs[] = { 0xFF1B1B1B, 0xFF4A2C17, 0xFF8B5A2B, 0xFFD9B35B, 0xFF9A9A9A, 0xFFA52A2A };
    static const uint32_t pantss[] = { 0xFF2B3A67, 0xFF3B3B3B, 0xFF5A4630, 0xFF1F4E3D, 0xFF6B6B6B };
    c->skin = skins[rnd(5)]; c->hair = hairs[rnd(6)]; c->pants = pantss[rnd(5)];
    c->fem = rnd(2); c->hat = !c->fem && rnd(4) == 0;
    c->hs = 0.92f + 0.016f * (float)rnd(10);
}

static void spawn_customer(void)
{
    int free_i = -1, act = 0;
    for (int i = 0; i < MAXCUST; i++) { if (!cust[i].on) { if (free_i < 0) free_i = i; } else act++; }
    int maxc = 2 + level;
    if (free_i < 0 || act >= maxc) return;
    int cand[NSLOT], nc = 0;
    for (int s = 0; s < NSLOT; s++) if (slot[s].count > 0 && slot[s].prod >= 0) cand[nc++] = s;
    if (nc == 0) return;
    Cust *c = &cust[free_i];
    memset(c, 0, sizeof *c);
    c->on = 1; c->state = CS_SHOP; c->x = 8.0f; c->z = -2.5f; c->face = 0.0f;
    c->tol = 115 + rnd(35);
    c->card = rnd(2);
    randomize_look(c);
    int want = 1 + rnd(3) + (level >= 3);
    if (want > 5) want = 5;
    if (want > nc) want = nc;
    for (int k = 0; k < want; k++) {
        int j = rnd(nc);
        c->wl[c->wn++] = cand[j];
        cand[j] = cand[--nc];
    }
    shop_target(c);
}

static void queue_remove(int ci)
{
    int j = 0;
    for (int i = 0; i < qn; i++) if (q[i] != ci) q[j++] = q[i];
    qn = j;
}

static void update_customers(float dt)
{
    for (int i = 0; i < MAXCUST; i++) {
        Cust *c = &cust[i];
        if (!c->on) continue;
        /* andar */
        float tx = c->x, tz = c->z;
        int walking = 0;
        if (c->state == CS_QUEUE || c->state == CS_SERVED) {
            int pos = 0;
            for (int k = 0; k < qn; k++) if (q[k] == i) pos = k;
            qpos(pos, &tx, &tz);
            walking = fabsf(tx - c->x) + fabsf(tz - c->z) > 0.05f;
            if (!walking && c->state == CS_QUEUE && pos == 0) { c->state = CS_SERVED; c->patience = 70.0f; c->scanned = 0; }
        } else if (c->wpi < c->wpn) {
            tx = c->wpx[c->wpi]; tz = c->wpz[c->wpi];
            walking = 1;
        }
        c->mv = walking;
        if (walking) {
            float dx = tx - c->x, dz = tz - c->z, d = sqrtf(dx * dx + dz * dz);
            float step = 1.4f * dt;
            if (d <= step) {
                c->x = tx; c->z = tz;
                if (c->state != CS_QUEUE && c->state != CS_SERVED) c->wpi++;
            } else {
                c->x += dx / d * step; c->z += dz / d * step;
                c->face = atan2f(dx, dz);
                c->walk += dt;
            }
        }
        /* comportamento */
        switch (c->state) {
        case CS_SHOP:
            if (c->wpi >= c->wpn) {
                c->timer += dt;
                if (c->timer > 1.3f) {
                    c->timer = 0;
                    Slot *s = &slot[c->wl[c->wi]];
                    if (s->count > 0 && s->prod >= 0 && s->price * 100 <= PROD[s->prod].mercado * c->tol && c->cn < 8) {
                        s->count--;
                        c->cart[c->cn] = s->prod; c->cartp[c->cn] = s->price;
                        c->total += s->price; c->cn++;
                    }
                    if (++c->wi >= c->wn) c->state = c->cn ? CS_TOQUEUE : CS_LEAVE;
                    else shop_target(c);
                    if (c->state == CS_LEAVE) cust_leave(c);
                }
            }
            break;
        case CS_TOQUEUE:
            if (qn < QMAX) { q[qn++] = i; c->state = CS_QUEUE; }
            break;
        case CS_SERVED:
            c->patience -= dt;
            if (c->patience <= 0 && !(gs == GS_PAY && pay_cust == i)) {
                queue_remove(i);
                cust_leave(c);
                say("Um cliente cansou de esperar e foi embora!");
            }
            break;
        case CS_LEAVE:
            if (c->wpi >= c->wpn) c->on = 0;
            break;
        default: break;
        }
    }
}

static void check_level(void)
{
    int nl = 1;
    for (int i = 1; i < NLVL; i++) if (served >= LVL_XP[i]) nl = i + 1;
    if (nl > level) { level = nl; say("Subiu de nivel! Novos produtos no computador."); }
}

/* ---------- jogo ---------- */
static int customers_inside(void) { for (int i = 0; i < MAXCUST; i++) if (cust[i].on) return 1; return 0; }

static void new_day(void)
{
    clock_min = OPEN_MIN; is_open = 0; spawn_t = 3.0f;
    day_rev = day_cost = day_cust = 0;
    for (int i = 0; i < MAXCUST; i++) cust[i].on = 0;
    qn = 0;
}

void game_init(void)
{
    memset(slot, 0, sizeof slot);
    for (int i = 0; i < NSLOT; i++) slot[i].prod = -1;
    memset(box, 0, sizeof box);
    dlt_t = 0; look_t = 0;
    memset(cust, 0, sizeof cust);
    build_solids();
    money = 50000; day = 1; level = 1; served = 0; carry = -1; help_on = 1;
    px = 8.0f; pz = 2.4f; yaw = 0.0f; pitch = 0.0f;
    gs = GS_TITLE; tsec = 0; msg_t = 0;
    memset(cart_n, 0, sizeof cart_n);
    new_day();
    /* uma caixa de leite e uma de pao para comecar */
    deliver(0);
    deliver(1);
    for (int i = 0; i < MAXBOX; i++) if (box[i].on) box[i].y = box[i].ty;
}

static void find_aim(void)
{
    aim_k = IK_NONE; aim_i = -1;
    float best = 0.0f;
    float cp = cosf(pitch), dxv = sinf(yaw) * cp, dyv = sinf(pitch), dzv = cosf(yaw) * cp;
#define TRY(k, i, cx, cy, cz, reach, minv) do { \
        float vx = (cx) - px, vy = (cy) - EYE, vz = (cz) - pz; \
        float d = sqrtf(vx * vx + vy * vy + vz * vz); \
        if (d < (reach) && d > 0.05f) { \
            float sc = (vx * dxv + vy * dyv + vz * dzv) / d - (minv); \
            if (sc > best) { best = sc; aim_k = (k); aim_i = (i); } } } while (0)
    for (int s = 0; s < NSLOT; s++) {
        float cx, cy, cz;
        slot_pos(s, &cx, &cy, &cz);
        TRY(IK_SLOT, s, cx, cy, cz, 2.8f, 0.95f);
    }
    for (int i = 0; i < MAXBOX; i++)
        if (box[i].on && i != carry) TRY(IK_BOX, i, box[i].x, box[i].y + 0.25f, box[i].z, 2.8f, 0.93f);
    TRY(IK_TERM, 0, 15.0f, 1.0f, 10.5f, 3.2f, 0.85f);
    TRY(IK_SIGN, 0, 9.6f, 1.6f, 0.1f, 3.4f, 0.88f);
    TRY(IK_COUNTER, 0, 11.5f, 1.0f, 2.0f, 3.2f, 0.85f);
#undef TRY
}

static Cust *served_customer(void)
{
    if (qn > 0 && cust[q[0]].on && cust[q[0]].state == CS_SERVED) return &cust[q[0]];
    return NULL;
}

static void start_payment(Cust *c)
{
    pay_cust = (int)(c - cust);
    pay_done = 0; pay_t = 0; pay_msg[0] = 0;
    if (c->card) { pay_paid = c->total; pay_due = 0; }
    else {
        static const int bills[] = { 500, 1000, 2000, 5000, 10000 };
        int k = 0;
        while (k < 4 && bills[k] < c->total) k++;
        if (rnd(3) == 0 && k < 4) k++;
        pay_paid = bills[k]; pay_due = pay_paid - c->total;
    }
    pay_chg = 0;
    gs = GS_PAY;
}

static void finish_payment(void)
{
    Cust *c = &cust[pay_cust];
    int gain = c->card ? c->total : pay_paid - pay_chg;
    money_add(gain); day_rev += gain; day_cust++; served++;
    queue_remove(pay_cust);
    cust_leave(c);
    check_level();
    gs = GS_PLAY;
}

static void update_play(const PadIn *in, float dt, int pressed)
{
    /* olhar e andar */
    if (look_t > 0) {
        look_t -= dt;
        float d = look_yaw - yaw;
        while (d > 3.14159f) d -= 6.28318f;
        while (d < -3.14159f) d += 6.28318f;
        yaw += d * clampf(5.0f * dt, 0, 1);
        pitch += (-0.35f - pitch) * clampf(5.0f * dt, 0, 1);
    }
    yaw += in->rx * 2.4f * dt;
    pitch = clampf(pitch + in->ry * 1.8f * dt, -1.0f, 1.0f);
    float sp = 2.6f + 1.8f * in->rt;
    float fx = sinf(yaw), fz = cosf(yaw), rx_ = cosf(yaw), rz_ = -sinf(yaw);
    float mx = (fx * in->ly + rx_ * in->lx) * sp * dt, mz = (fz * in->ly + rz_ * in->lx) * sp * dt;
    if (!blocked(px + mx, pz, 0.3f)) px += mx;
    if (!blocked(px, pz + mz, 0.3f)) pz += mz;

    find_aim();
    if (pressed & K_Y) help_on = !help_on;
    repeat_t -= dt;
    int a_hit = (pressed & K_A) || ((in->held & K_A) && repeat_t <= 0.0f);

    if ((pressed & K_B) && carry >= 0) {
        Box *b = &box[carry];
        float nx = px + sinf(yaw) * 0.9f, nz = pz + cosf(yaw) * 0.9f;
        if (blocked(nx, nz, 0.2f)) { nx = px; nz = pz; }
        b->x = nx; b->z = nz; b->y = 0; b->ty = 0; b->yaw = yaw;
        carry = -1;
    }

    switch (aim_k) {
    case IK_BOX:
        if ((pressed & K_A) && carry < 0) { carry = aim_i; }
        break;
    case IK_SLOT: {
        Slot *s = &slot[aim_i];
        if (carry >= 0 && a_hit) {
            Box *b = &box[carry];
            if (s->count == 0 || s->prod == b->prod) {
                if (s->count < TIER_MAX) {
                    if (s->count == 0 && s->prod != b->prod) { s->prod = b->prod; s->price = PROD[b->prod].mercado; }
                    s->count++; b->n--;
                    repeat_t = 0.13f;
                    if (b->n <= 0) { b->on = 0; carry = -1; }
                }
            } else if (pressed & K_A) say("Essa prateleira tem outro produto.");
        } else if (s->prod >= 0 && s->count > 0) {
            int step = 10;
            if (pressed & K_RIGHT) s->price = (int)clampf((float)(s->price + step), 10.0f, (float)PROD[s->prod].mercado * 3);
            if (pressed & K_LEFT) s->price = (int)clampf((float)(s->price - step), 10.0f, (float)PROD[s->prod].mercado * 3);
        }
        break; }
    case IK_TERM:
        if (pressed & K_A) { gs = GS_TERM; term_sel = 0; }
        break;
    case IK_SIGN:
        if (pressed & K_A) {
            if (is_open) { is_open = 0; say("Loja fechada."); }
            else if (clock_min >= CLOSE_MIN - 10) say("Ja esta tarde demais para abrir hoje.");
            else { is_open = 1; say("Loja aberta! Os clientes vao chegar."); }
        }
        break;
    case IK_COUNTER: {
        Cust *c = served_customer();
        if (c && a_hit && c->scanned < c->cn) {
            c->scanned++; repeat_t = 0.28f;
            if (c->scanned == c->cn) start_payment(c);
        }
        break; }
    default: break;
    }
}

static void update_term(int pressed)
{
    int n = unlocked();
    if (pressed & K_UP) term_sel = (term_sel + n - 1) % n;
    if (pressed & K_DOWN) term_sel = (term_sel + 1) % n;
    if ((pressed & K_A) || (pressed & K_RIGHT)) { if (cart_n[term_sel] < 9) cart_n[term_sel]++; }
    if ((pressed & K_X) || (pressed & K_LEFT)) { if (cart_n[term_sel] > 0) cart_n[term_sel]--; }
    if (pressed & K_B) gs = GS_PLAY;
    if (pressed & K_Y) {
        int total = 0, boxes = 0;
        for (int i = 0; i < NPROD; i++) { total += cart_n[i] * PROD[i].custo * BOX_ITEMS; boxes += cart_n[i]; }
        if (boxes == 0) say("O carrinho esta vazio.");
        else if (total > money) say("Dinheiro insuficiente.");
        else if (boxes > free_boxes()) say("Sem espaco: muitas caixas na loja.");
        else {
            money_add(-total); day_cost += total;
            for (int i = 0; i < NPROD; i++) for (int k = 0; k < cart_n[i]; k++) deliver(i);
            memset(cart_n, 0, sizeof cart_n);
            say("Compra feita! As caixas chegaram ao lado do computador.");
            look_yaw = atan2f(15.2f - px, 7.2f - pz); look_t = 1.8f;
            gs = GS_PLAY;
        }
    }
}

static void update_pay(int pressed, float dt)
{
    Cust *c = &cust[pay_cust];
    if (c->card) {
        pay_t += dt;
        snprintf(pay_msg, sizeof pay_msg, "Pagamento no cartao...");
        if (pay_t > 1.0f) finish_payment();
        return;
    }
    if (pressed & K_UP) pay_chg += 100;
    if (pressed & K_DOWN) pay_chg -= 100;
    if (pressed & K_RIGHT) pay_chg += 10;
    if (pressed & K_LEFT) pay_chg -= 10;
    if (pay_chg < 0) pay_chg = 0;
    if (pay_chg > pay_paid) pay_chg = pay_paid;
    if (pressed & K_A) {
        if (pay_chg == pay_due) say("Troco certo!");
        else if (pay_chg > pay_due) say("Voce deu troco a mais!");
        else say("Voce deu troco a menos...");
        finish_payment();
    }
}

static void update_summary(int pressed)
{
    if (pressed & K_A) {
        day++;
        new_day();
        gs = GS_PLAY;
    }
}

int game_update(const PadIn *in, float dt)
{
    if (dt > 0.1f) dt = 0.1f;
    int pressed = in->held & ~prev_held;
    prev_held = in->held;
    tsec += dt;
    if (msg_t > 0) msg_t -= dt;
    if (dlt_t > 0) dlt_t -= dt;
    update_boxes(dt);
    if (pressed & K_BACK) return 0;

    if (gs == GS_TITLE) {
        if (pressed & (K_A | K_START)) gs = GS_PLAY;
        return 1;
    }
    /* relogio e clientes continuam durante terminal e pagamento */
    if (gs != GS_SUMMARY) {
        clock_min += dt * 2.0f;
        if (clock_min >= CLOSE_MIN && is_open) { is_open = 0; say("Fim do expediente: loja fechada."); }
        if (is_open) {
            spawn_t -= dt;
            if (spawn_t <= 0) { spawn_customer(); spawn_t = 4.0f + (float)rnd(7) - (float)level * 0.5f; }
        }
        update_customers(dt);
        if (clock_min >= CLOSE_MIN && !customers_inside() && gs == GS_PLAY) {
            day_rent = 2500 + 500 * level;
            money_add(-day_rent);
            gs = GS_SUMMARY;
        }
    }
    switch (gs) {
    case GS_PLAY: update_play(in, dt, pressed); break;
    case GS_TERM: update_term(pressed); break;
    case GS_PAY: update_pay(pressed, dt); break;
    case GS_SUMMARY: update_summary(pressed); break;
    default: break;
    }
    return 1;
}

/* ---------- desenho ---------- */
/* peca do corpo na posicao local (lx a direita, lz para a frente) do cliente, ja girada para onde ele olha */
static void part(const Cust *c, float lx, float y0, float lz, float hw, float h, float hd, uint32_t col)
{
    float sn = sinf(c->face), cs = cosf(c->face);
    r_boxy(c->x + cs * lx + sn * lz, y0 * c->hs, c->z - sn * lx + cs * lz, hw, h * c->hs, hd, c->face, col);
}

static void draw_person(const Cust *c)
{
    float amp = c->mv ? 1.0f : 0.0f;
    float sw = sinf(c->walk * 9.0f) * 0.13f * amp;
    float bob = 0.02f * fabsf(sinf(c->walk * 9.0f)) * amp;
    uint32_t dark = 0xFF202024;
    float y = bob / c->hs;
    /* pernas e sapatos */
    uint32_t leg = c->fem ? c->skin : c->pants;
    for (int k = 0; k < 2; k++) {
        float lx = k ? 0.085f : -0.085f, lz = k ? -sw : sw;
        part(c, lx, 0.07f + y, lz, 0.065f, 0.43f, 0.075f, leg);
        part(c, lx, y, lz + 0.03f, 0.07f, 0.07f, 0.115f, dark);
    }
    /* saia ou cinto */
    if (c->fem) part(c, 0, 0.42f + y, 0, 0.2f, 0.26f, 0.13f, c->pants);
    else part(c, 0, 0.48f + y, 0, 0.18f, 0.06f, 0.105f, dark);
    /* tronco e bracos */
    float tw = c->fem ? 0.165f : 0.19f;
    part(c, 0, 0.52f + y, 0, tw, 0.60f, 0.10f, c->shirt);
    for (int k = 0; k < 2; k++) {
        float lx = k ? tw + 0.055f : -tw - 0.055f, lz = k ? sw * 0.8f : -sw * 0.8f;
        part(c, lx, 0.58f + y, lz, 0.045f, 0.50f, 0.055f, c->shirt);
        part(c, lx, 0.50f + y, lz, 0.04f, 0.09f, 0.05f, c->skin);
    }
    /* pescoco e cabeca */
    part(c, 0, 1.11f + y, 0, 0.04f, 0.07f, 0.04f, c->skin);
    part(c, 0, 1.17f + y, 0, 0.095f, 0.24f, 0.10f, c->skin);
    /* cabelo (ou bone) */
    if (c->hat) {
        part(c, 0, 1.38f + y, 0, 0.105f, 0.08f, 0.11f, 0xFFB03030);
        part(c, 0, 1.38f + y, 0.13f, 0.09f, 0.02f, 0.06f, 0xFFB03030);
    } else {
        part(c, 0, 1.38f + y, 0, 0.105f, 0.07f, 0.108f, c->hair);
        part(c, 0, 1.2f + y, -0.085f, 0.105f, 0.2f, 0.03f, c->hair);
        if (c->fem) {
            part(c, 0, 0.92f + y, -0.09f, 0.1f, 0.3f, 0.03f, c->hair);
            part(c, -0.1f, 1.1f + y, 0, 0.012f, 0.28f, 0.09f, c->hair);
            part(c, 0.1f, 1.1f + y, 0, 0.012f, 0.28f, 0.09f, c->hair);
        }
    }
    /* olhos e boca */
    part(c, -0.04f, 1.3f + y, 0.1f, 0.016f, 0.026f, 0.01f, 0xFF101010);
    part(c, 0.04f, 1.3f + y, 0.1f, 0.016f, 0.026f, 0.01f, 0xFF101010);
    part(c, 0, 1.22f + y, 0.1f, 0.03f, 0.014f, 0.01f, 0xFF9A4A4A);
}

static void draw_world(void)
{
    V3 eye = { px, EYE, pz };
    float cy = yaw, cp = pitch;
    if (gs == GS_TITLE) { eye = (V3){ 8.0f, 1.9f, 1.2f }; cy = sinf(tsec * 0.4f) * 0.7f; cp = -0.05f; }
    r_camera(eye, cy, cp);
    r_clear(0xFF8EC8F0);
    /* rua */
    r_quad((V3){ -40, -0.02f, -0.2f }, (V3){ 56, -0.02f, -0.2f }, (V3){ 56, -0.02f, -40 }, (V3){ -40, -0.02f, -40 }, 0xFF707478, 1.0f);
    /* piso xadrez */
    for (int i = 0; i < 16; i++)
        for (int j = 0; j < 12; j++)
            r_quad((V3){ (float)i, 0, (float)j }, (V3){ i + 1.0f, 0, (float)j }, (V3){ i + 1.0f, 0, j + 1.0f }, (V3){ (float)i, 0, j + 1.0f },
                   ((i + j) & 1) ? 0xFFE2DFD2 : 0xFFC9C5B8, 1.0f);
    /* zona de entrega */
    r_quad((V3){ 14.15f, 0.01f, 4.7f }, (V3){ 15.95f, 0.01f, 4.7f }, (V3){ 15.95f, 0.01f, 9.8f }, (V3){ 14.15f, 0.01f, 9.8f }, 0xFFE8C020, 0.95f);
    r_quad((V3){ 13.4f, 0.01f, 9.9f }, (V3){ 14.5f, 0.01f, 9.9f }, (V3){ 14.5f, 0.01f, 11.1f }, (V3){ 13.4f, 0.01f, 11.1f }, 0xFF2A7FD0, 0.95f);
    /* paredes e teto */
    r_box(-0.2f, 0, 0, 0, 3, 12, 0xFFD8E2EE);
    r_box(16, 0, 0, 16.2f, 3, 12, 0xFFD8E2EE);
    r_box(0, 0, 12, 16, 3, 12.2f, 0xFFEADFC8);
    r_box(0, 0, -0.2f, 7, 3, 0, 0xFFEADFC8);
    r_box(9, 0, -0.2f, 16, 3, 0, 0xFFEADFC8);
    r_box(7, 2.4f, -0.2f, 9, 3, 0, 0xFFEADFC8);
    r_quad((V3){ 0, 3, 0 }, (V3){ 16, 3, 0 }, (V3){ 16, 3, 12 }, (V3){ 0, 3, 12 }, 0xFFF4F4F0, 0.9f);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++)
        r_box(2.5f + i * 3.6f, 2.92f, 1.5f + j * 4.0f, 3.9f + i * 3.6f, 3.0f, 2.1f + j * 4.0f, 0xFFFFFFE8);
    /* placa ABERTO / FECHADO */
    r_box(9.1f, 1.35f, 0.0f, 10.1f, 1.85f, 0.08f, is_open ? 0xFF30C040 : 0xFFD03030);
    /* prateleiras */
    for (int u = 0; u < 12; u++) {
        float x0 = 2.0f + (u % 4) * 2.7f, z0 = 5.0f + (u / 4) * 2.6f;
        r_box(x0, 0, z0 + 0.52f, x0 + 2.4f, 1.95f, z0 + 0.6f, 0xFF8A8F98);
        r_box(x0, 0, z0, x0 + 0.05f, 1.95f, z0 + 0.6f, 0xFF6C727C);
        r_box(x0 + 2.35f, 0, z0, x0 + 2.4f, 1.95f, z0 + 0.6f, 0xFF6C727C);
        r_box(x0, 1.9f, z0, x0 + 2.4f, 1.95f, z0 + 0.6f, 0xFF6C727C);
        for (int t = 0; t < 3; t++) {
            float yb = 0.06f + t * 0.62f;
            r_box(x0 + 0.05f, yb, z0, x0 + 2.35f, yb + 0.06f, z0 + 0.6f, 0xFFB8BCC4);
            r_box(x0 + 0.05f, yb, z0 - 0.02f, x0 + 2.35f, yb + 0.05f, z0, 0xFFFFE070);
            Slot *s = &slot[u * 3 + t];
            for (int k = 0; k < s->count; k++) {
                int v = s->prod % 3;
                float hw = v == 0 ? 0.07f : 0.1f, h = v == 0 ? 0.36f : v == 1 ? 0.22f : 0.26f;
                r_boxy(x0 + 0.2f + k * 0.28f, yb + 0.06f, z0 + 0.2f, hw, h, hw + 0.03f, 0.0f, PROD[s->prod].cor);
            }
        }
    }
    /* balcao e caixa registradora */
    r_box(10, 0, 1.6f, 13, 0.95f, 2.5f, 0xFF7A5230);
    r_box(9.95f, 0.95f, 1.55f, 13.05f, 1.0f, 2.55f, 0xFFD0D0D4);
    r_box(10.3f, 1.0f, 1.7f, 10.9f, 1.22f, 2.2f, 0xFF202428);
    r_box(10.3f, 1.22f, 1.7f, 10.9f, 1.26f, 2.2f, 0xFF30D0E0);
    Cust *sc = served_customer();
    if (sc) for (int k = 0; k < sc->cn; k++)
        r_boxy(11.2f + k * 0.22f, 1.0f, 2.25f, 0.08f, 0.2f, 0.08f, 0, k < sc->scanned ? 0xFF606060 : PROD[sc->cart[k]].cor);
    /* computador de pedidos: mesa, monitor com tela acesa, teclado e placa na parede */
    r_box(14.6f, 0, 10.0f, 15.8f, 0.74f, 11.0f, 0xFF4A4F58);
    r_box(14.55f, 0.74f, 9.95f, 15.85f, 0.8f, 11.05f, 0xFF9A7A55);
    r_box(15.3f, 0.8f, 10.42f, 15.42f, 0.9f, 10.58f, 0xFF202428);
    r_box(15.2f, 0.9f, 10.1f, 15.44f, 1.38f, 10.9f, 0xFF15181C);
    r_box(15.17f, 0.94f, 10.14f, 15.2f, 1.34f, 10.86f, 0xFF30B0E0);
    r_box(15.15f, 1.22f, 10.2f, 15.17f, 1.26f, 10.8f, 0xFFD8F8FF);
    r_box(15.15f, 1.12f, 10.2f, 15.17f, 1.16f, 10.65f, 0xFFD8F8FF);
    r_box(15.15f, 1.02f, 10.2f, 15.17f, 1.06f, 10.5f, 0xFFFFE070);
    r_box(14.75f, 0.8f, 10.3f, 15.05f, 0.83f, 10.7f, 0xFF30343A);
    r_box(14.85f, 0.8f, 10.78f, 14.95f, 0.83f, 10.86f, 0xFF30343A);
    r_box(15.9f, 1.9f, 10.0f, 16.0f, 2.4f, 11.0f, 0xFF2A7FD0);
    /* caixas no chao */
    for (int i = 0; i < MAXBOX; i++)
        if (box[i].on && i != carry) {
            r_boxy(box[i].x, box[i].y, box[i].z, 0.24f, 0.4f, 0.24f, box[i].yaw, 0xFFB58A55);
            r_boxy(box[i].x, box[i].y + 0.4f, box[i].z, 0.2f, 0.02f, 0.2f, box[i].yaw, PROD[box[i].prod].cor);
        }
    for (int i = 0; i < MAXCUST; i++) if (cust[i].on) draw_person(&cust[i]);
    /* caixa na mao */
    if (carry >= 0 && gs != GS_TITLE) {
        float bx = px + sinf(yaw) * 0.75f + cosf(yaw) * 0.32f, bz = pz + cosf(yaw) * 0.75f - sinf(yaw) * 0.32f;
        r_boxy(bx, 1.05f, bz, 0.22f, 0.36f, 0.22f, yaw, 0xFFB58A55);
        r_boxy(bx, 1.41f, bz, 0.18f, 0.02f, 0.18f, yaw, PROD[box[carry].prod].cor);
    }
}

static void text_c(int cx, int y, int sc, uint32_t col, const char *s)
{
    plat_text(cx - (int)strlen(s) * 5 * sc, y, sc, col, s);
}

static void draw_hud(void)
{
    char b[160];
    /* mira */
    r_rect(638 * 2 / 2 + 0, 358, 4, 4, 0xC0FFFFFF);
    /* painel superior */
    r_rect(16, 16, 380, 108, 0x90000000);
    int hh = (int)clock_min / 60, mm = (int)clock_min % 60;
    snprintf(b, sizeof b, "Dia %d   %02d:%02d   %s", day, hh, mm, is_open ? "ABERTO" : "FECHADO");
    plat_text(28, 22, 1, is_open ? 0xFF60FF60 : 0xFFFF7070, b);
    snprintf(b, sizeof b, "Dinheiro: %s", rs(money));
    plat_text(28, 46, 1, 0xFFFFFFFF, b);
    if (dlt_t > 0 && dlt != 0) {
        snprintf(b, sizeof b, "%s%s", dlt > 0 ? "+" : "", rs(dlt));
        plat_text(250, 46, 1, dlt > 0 ? 0xFF60FF60 : 0xFFFF6060, b);
    }
    snprintf(b, sizeof b, "Nivel %d  (clientes: %d)", level, served);
    plat_text(28, 70, 1, 0xFFFFE070, b);
    snprintf(b, sizeof b, "Vendas hoje: %s", rs(day_rev));
    plat_text(28, 94, 1, 0xFFB0E0FF, b);

    int y = 640;
    if (aim_k == IK_SLOT) {
        Slot *s = &slot[aim_i];
        if (s->prod >= 0 && s->count > 0) {
            snprintf(b, sizeof b, "%s  x%d/%d   Preco %s   (mercado %s)", PROD[s->prod].nome, s->count, TIER_MAX, rs(s->price), rs(PROD[s->prod].mercado));
            text_c(640, y, 1, 0xFFFFFFFF, b);
            text_c(640, y + 24, 1, 0xFFC0C0C0, carry >= 0 ? "A: colocar item" : "<  >  mudar preco");
        } else {
            text_c(640, y, 1, 0xFFFFFFFF, "Prateleira vazia");
            text_c(640, y + 24, 1, 0xFFC0C0C0, carry >= 0 ? "A: colocar item (segure A)" : "Pegue uma caixa para abastecer");
        }
    } else if (aim_k == IK_BOX) {
        snprintf(b, sizeof b, "Caixa de %s (%d itens)", PROD[box[aim_i].prod].nome, box[aim_i].n);
        text_c(640, y, 1, 0xFFFFFFFF, b);
        text_c(640, y + 24, 1, 0xFFC0C0C0, carry >= 0 ? "Solte a caixa atual primeiro (B)" : "A: pegar caixa");
    } else if (aim_k == IK_TERM) {
        text_c(640, y, 1, 0xFFFFFFFF, "Computador de pedidos");
        text_c(640, y + 24, 1, 0xFFC0C0C0, "A: comprar produtos");
    } else if (aim_k == IK_SIGN) {
        text_c(640, y, 1, 0xFFFFFFFF, is_open ? "A: FECHAR a loja" : "A: ABRIR a loja");
    } else if (aim_k == IK_COUNTER) {
        Cust *c = served_customer();
        if (c) {
            snprintf(b, sizeof b, "A: passar item no caixa (%d/%d)   Total: %s", c->scanned, c->cn, rs(c->total));
            text_c(640, y, 1, 0xFFFFFFFF, b);
            text_c(640, y + 24, 1, 0xFFC0C0C0, "Segure A para passar os itens");
        } else text_c(640, y, 1, 0xFFC0C0C0, "Caixa registradora (sem cliente)");
    }
    if (carry >= 0) {
        snprintf(b, sizeof b, "Carregando: %s (%d)   B: soltar", PROD[box[carry].prod].nome, box[carry].n);
        plat_text(28, 690, 1, 0xFFFFE070, b);
    }
    if (msg_t > 0) text_c(640, 560, 1, 0xFFFFFF80, msg);
    if (help_on) {
        r_rect(884, 16, 380, 190, 0x90000000);
        plat_text(896, 22, 1, 0xFFFFE070, "CONTROLES");
        plat_text(896, 46, 1, 0xFFFFFFFF, "Analogico E: andar (RT corre)");
        plat_text(896, 70, 1, 0xFFFFFFFF, "Analogico D: olhar");
        plat_text(896, 94, 1, 0xFFFFFFFF, "A: usar / pegar / colocar");
        plat_text(896, 118, 1, 0xFFFFFFFF, "B: soltar caixa");
        plat_text(896, 142, 1, 0xFFFFFFFF, "< > na prateleira: preco");
        plat_text(896, 166, 1, 0xFFFFFFFF, "Y: esconder ajuda  BACK: sair");
    }
}

static void draw_term(void)
{
    char b[160];
    r_rect(240, 90, 800, 540, 0xE0102030);
    text_c(640, 104, 2, 0xFF60E0FF, "PEDIDOS - ATACADO");
    int n = unlocked(), total = 0;
    for (int i = 0; i < n; i++) {
        int y = 160 + i * 34;
        uint32_t col = i == term_sel ? 0xFFFFFF60 : 0xFFFFFFFF;
        snprintf(b, sizeof b, "%s%-14s  %s/caixa  (%d itens)", i == term_sel ? "> " : "  ", PROD[i].nome, rs(PROD[i].custo * BOX_ITEMS), BOX_ITEMS);
        plat_text(264, y, 1, col, b);
        snprintf(b, sizeof b, "x%d", cart_n[i]);
        plat_text(960, y, 1, col, b);
    }
    for (int i = 0; i < NPROD; i++) total += cart_n[i] * PROD[i].custo * BOX_ITEMS;
    snprintf(b, sizeof b, "Total: %s   Dinheiro: %s   Saldo apos a compra: %s", rs(total), rs(money), rs(money - total));
    text_c(640, 540, 1, money - total >= 0 ? 0xFFFFFFFF : 0xFFFF7070, b);
    text_c(640, 576, 1, 0xFFC0C0C0, "Cima/Baixo: escolher   A ou >: +1 caixa   X ou <: -1   Y: comprar   B: sair");
    if (msg_t > 0) text_c(640, 600, 1, 0xFFFFFF80, msg);
}

static void draw_pay(void)
{
    char b[160];
    Cust *c = &cust[pay_cust];
    r_rect(340, 150, 600, 330, 0xE0102030);
    text_c(640, 164, 2, 0xFF60E0FF, "PAGAMENTO");
    snprintf(b, sizeof b, "Total da compra: %s", rs(c->total));
    text_c(640, 230, 1, 0xFFFFFFFF, b);
    if (c->card) {
        text_c(640, 290, 1, 0xFFFFFF80, pay_msg);
    } else {
        snprintf(b, sizeof b, "Cliente pagou em dinheiro: %s", rs(pay_paid));
        text_c(640, 262, 1, 0xFFFFFFFF, b);
        snprintf(b, sizeof b, "Troco a devolver: %s", rs(pay_chg));
        text_c(640, 316, 2, 0xFFFFFF60, b);
        text_c(640, 380, 1, 0xFFC0C0C0, "Cima/Baixo: +/- R$ 1,00    Esq/Dir: +/- R$ 0,10");
        text_c(640, 410, 1, 0xFFC0C0C0, "A: entregar o troco");
    }
}

static void draw_summary(void)
{
    char b[160];
    r_rect(340, 120, 600, 420, 0xE0102030);
    snprintf(b, sizeof b, "FIM DO DIA %d", day);
    text_c(640, 136, 2, 0xFF60E0FF, b);
    snprintf(b, sizeof b, "Clientes atendidos: %d", day_cust); text_c(640, 220, 1, 0xFFFFFFFF, b);
    snprintf(b, sizeof b, "Vendas: %s", rs(day_rev)); text_c(640, 250, 1, 0xFFFFFFFF, b);
    snprintf(b, sizeof b, "Gastos com pedidos: %s", rs(-day_cost)); text_c(640, 280, 1, 0xFFFFFFFF, b);
    snprintf(b, sizeof b, "Aluguel: %s", rs(-day_rent)); text_c(640, 310, 1, 0xFFFFFFFF, b);
    int profit = day_rev - day_cost - day_rent;
    snprintf(b, sizeof b, "Lucro do dia: %s", rs(profit)); text_c(640, 360, 1, profit >= 0 ? 0xFF60FF60 : 0xFFFF7070, b);
    snprintf(b, sizeof b, "Saldo: %s   Nivel %d", rs(money), level); text_c(640, 400, 1, 0xFFFFE070, b);
    text_c(640, 470, 1, 0xFFC0C0C0, "A: comecar o proximo dia");
}

void game_draw(void)
{
    draw_world();
    if (gs == GS_TITLE) {
        r_rect(240, 180, 800, 330, 0xB0000000);
        text_c(640, 200, 3, 0xFFFFE070, "SUPERMERCADO 360");
        text_c(640, 290, 1, 0xFFFFFFFF, "Abasteca as prateleiras, defina os precos e atenda os clientes!");
        text_c(640, 330, 1, 0xFFC0C0C0, "1) Va ao computador (direita, no fundo) e compre caixas");
        text_c(640, 360, 1, 0xFFC0C0C0, "2) Pegue a caixa (A) e encha as prateleiras (segure A)");
        text_c(640, 390, 1, 0xFFC0C0C0, "3) Abra a loja na placa da porta e passe as compras no caixa");
        text_c(640, 450, 2, 0xFFFFFFFF, "Aperte A para comecar");
        return;
    }
    draw_hud();
    if (gs == GS_TERM) draw_term();
    if (gs == GS_PAY) draw_pay();
    if (gs == GS_SUMMARY) draw_summary();
}

#ifdef GAME_TEST
/* ganchos so para o teste no PC (tools/pc_test.c) */
void game_test_teleport(float x, float z, float yw, float pt) { px = x; pz = z; yaw = yw; pitch = pt; }
void game_test_info(int *g, int *m, int *sv, int *car, int *due, int *chg, int *srv, int *card)
{
    *g = gs; *m = money; *sv = served; *car = carry; *due = pay_due; *chg = pay_chg;
    *srv = served_customer() != NULL; *card = (gs == GS_PAY) ? cust[pay_cust].card : 0;
}
void game_test_lineup(void)
{
    for (int k = 0; k < 6; k++) {
        memset(&cust[k], 0, sizeof cust[k]);
        cust[k].on = 1; cust[k].x = 5.0f + k * 0.9f; cust[k].z = 3.2f;
        cust[k].face = 3.14159f + (k % 3 - 1) * 0.5f; cust[k].mv = k & 1; cust[k].walk = 0.3f * k;
        randomize_look(&cust[k]);
    }
}
int game_test_slotcount(int s) { return slot[s].count; }
void game_test_cheat_clock(float m) { clock_min = m; }
#endif
