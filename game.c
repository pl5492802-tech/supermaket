/* Supermercado 360: simulador de supermercado em 3D, primeira pessoa. */
#include "game.h"
#include "rede.h"
#include "amigos.h"
#include "render.h"
#include "lobby.h"
#include "prod_img.h"
#include "milk3d.h"
#include "bread3d.h"
#include "cereal3d.h"
#include "pasta3d.h"
#include "juice3d.h"
#include "choco3d.h"
#include "milk_tex.h"
#include "bread_tex.h"
#include "cereal_tex.h"
#include "pasta_tex.h"
#include "juice_tex.h"
#include "choco_tex.h"
#include "jogador1_tex.h"
#include "jogador2_tex.h"
#include "avatares.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EYE 1.65f
#define NPROD 20
#define NSHOP 20  /* catalogo completo: 12 produtos base + 8 frutas da licenca */
#define BOX_ITEMS 8
#define TIER_MAX 8
#define NSLOT 36
#define MAXBOX 24
#define MAXCUST 10
#define QMAX 4
#define OPEN_MIN 480
#define CLOSE_MIN 1200

enum { GS_TITLE, GS_PLAY, GS_TERM, GS_PAY, GS_SUMMARY, GS_CONTROLS, GS_SETTINGS, GS_MAPS,
       GS_PAUSE, GS_FRIENDS, GS_ONLINE };
enum { IK_NONE, IK_SLOT, IK_BOX, IK_TERM, IK_SIGN, IK_COUNTER, IK_TRASH, IK_SHELF, IK_SHELF_PACKAGE, IK_PRICE };
enum { CS_SHOP, CS_TOQUEUE, CS_QUEUE, CS_SERVED, CS_LEAVE };

typedef struct { const char *nome; int custo; int mercado; uint32_t cor; } Prod;
static const Prod PROD[NPROD] = {
    { "Leite", 120, 200, 0xFFEFF3FF },     { "Pao", 80, 150, 0xFFD9A25B },
    { "Refrigerante", 110, 220, 0xFFD03030 }, { "Cereal", 150, 300, 0xFFE0A030 },
    { "Ovos", 150, 260, 0xFFF0E6C8 },      { "Suco", 130, 250, 0xFFF08A20 },
    { "Macarrao", 100, 190, 0xFFE8D060 },  { "Chocolate", 140, 280, 0xFF6B3A20 },
    { "Arroz", 200, 350, 0xFFF5F5F0 },     { "Feijao", 170, 300, 0xFF8A4A2A },
    { "Sabao em po", 250, 450, 0xFF40B0E0 }, { "Cafe", 300, 550, 0xFF4A2A18 },
    { "Maca", 90, 180, 0xFFE53935 },       { "Laranja", 85, 170, 0xFFFF9800 },
    { "Pera", 95, 190, 0xFF9CCC65 },        { "Limao", 80, 160, 0xFFE6D84A },
    { "Kiwi", 110, 220, 0xFF6D9F42 },       { "Abacate", 130, 260, 0xFF477A3B },
    { "Manga", 120, 240, 0xFFFFB52E },      { "Banana", 100, 200, 0xFFFFD54F },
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
    int mv, fem, hat, special; /* 0 comum, 1 cliente homem, 2 cliente mulher */
    uint32_t shirt, skin, hair, pants;
} Cust;
typedef struct { float x0, z0, x1, z1; } Rect;

static Slot slot[NSLOT];
static Box box[MAXBOX];
static Cust cust[MAXCUST];
static Rect solid[16];
static int nsolid;
static int q[QMAX], qn;

static int gs, money, day, level, served, is_open, carry;
static int fruit_license; /* licenca do hortifruti, comprada no computador */
static int fridge_license; /* licenca de refrigeracao: geladeira do novo GLB */
static int equipment_license; /* licenca de equipamentos: prateleira dupla e carrinho */
static int shelf_license; /* conjunto de prateleiras comprado no computador */
static float carry_open; /* abertura gradual das abas da caixa carregada */
static int day_rev, day_cost, day_cust, day_rent;
static float px, pz, yaw, pitch, clock_min, spawn_t, tsec, repeat_t, msg_t, dlt_t, look_t, look_yaw;
static int dlt;
static char msg[80];
static int aim_k, aim_i, prev_held;
static float shelf_x[12], shelf_z[12], preview_x, preview_z;
static float shelf_side_offset; /* ajuste lateral com LB/RB durante o posicionamento */
static int shelf_placed[12], shelf_carried = -1;
static int shelf_package_on[12];
static float shelf_package_x[12], shelf_package_z[12];
static int menu_sel;
static int maps_sel;
static int pause_sel, friends_sel;
static int online_sel, online_editing_code, online_digit;
static int friend_mode, friend_sel, friend_char;
static char friend_input[24], friend_nome[24], friend_token[AMIGOS_TOKEN];
static char friend_msg[112] = "Configure o servidor de amigos para comecar.";
static AmigosPessoa friend_list[AMIGOS_MAX];
static Cust remote_player;
static int remote_player_valid;
static int multiplayer_frames;
static AmigosPedido friend_requests[AMIGOS_MAX], friend_invites[AMIGOS_MAX];
static unsigned friend_invite_codes[AMIGOS_MAX];
static int friend_count, friend_request_count, friend_invite_count;
static char friend_invite_pending_id[40];
static int friend_invite_pending;
static float friend_heartbeat_timer;
static char online_code[7] = "100000";
static char online_msg[96] = "Crie uma sala e compartilhe o codigo com seu amigo.";
static int settings_sel;
static int price_edit_slot = -1;
static int controls_return_settings;
static float look_sensitivity = 1.0f;
static int invert_look_y;
static int term_tab, term_sel, cart_n[NPROD], pay_chg, pay_due, pay_paid, pay_cust, pay_done;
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
static int unlocked(void)
{
    int n = 4 + 2 * (level - 1);
    if (n > 12) n = 12;
    if (fruit_license) n += 8;
    return n > NSHOP ? NSHOP : n;
}

/* ---------- geometria da loja ---------- */
static void slot_pos(int s, float *cx, float *cy, float *cz)
{
    int u = s / 3, t = s % 3;
    /* A interacao acompanha a prateleira onde ela foi realmente colocada.
       Antes, o alvo ficava preso as coordenadas iniciais (2,5), mesmo apos
       mover o movel com LB/RB ou posiciona-lo em outro ponto da loja. */
    *cx = shelf_x[u] + 1.2f;
    *cy = 0.12f + t * 0.62f + 0.2f;
    *cz = shelf_z[u] + 0.3f;
}

static void build_solids(void)
{
    nsolid = 0;
    if (shelf_license) for (int u = 0; u < 12; u++) if (shelf_placed[u]) {
        float x0 = shelf_x[u], z0 = shelf_z[u];
        solid[nsolid++] = (Rect){ x0, z0, x0 + 2.4f, z0 + 0.6f };
    }
    solid[nsolid++] = (Rect){ 10.0f, 1.6f, 13.0f, 2.5f };
    solid[nsolid++] = (Rect){ 14.6f, 10.0f, 15.8f, 11.0f };
    /* fachadas do bairro: bloqueiam a entrada nas casas */
    solid[nsolid++] = (Rect){ -1.0f, -18.2f, 4.2f, -14.2f };
    solid[nsolid++] = (Rect){ 7.0f, -18.0f, 11.6f, -14.2f };
    solid[nsolid++] = (Rect){ 14.0f, -18.4f, 19.0f, -14.2f };
}

static int blocked(float x, float z, float r)
{
    if (x < -3.0f + r || x > 19.0f - r || z < -24.0f + r || z > 12.0f - r) return 1;

    /* Colisao das paredes da loja. A fachada frontal fica aberta somente
       no vao da porta (x=7..9); as laterais e o fundo sao fechados. */
    if (x < 0.0f + r || x > 16.0f - r) {
        if (z >= 0.0f - r && z <= 12.0f + r) return 1;
    }
    if (z > 12.0f - r && z < 12.35f + r && x > 0.0f - r && x < 16.0f + r) return 1;
    if (z < 0.0f + r && z > -0.35f - r) {
        if (x < 7.0f + r || x > 9.0f - r) return 1;
        /* A viga superior da porta ocupa a faixa acima de 2,4 m.
           O personagem tem altura fixa e nao pode saltar/subir ate ela. */
    }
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

static int delivery_slots_free(void)
{
    int free_count = 0;
    for (int k = 0; k < 24; k++) {
        float x, z, ty; spot_pos(k, &x, &z, &ty);
        if (!spot_has(x, z, k >= 16)) free_count++;
    }
    return free_count;
}

static int deliver(int prod)
{
    for (int k = 0; k < 24; k++) {
        float x, z, ty;
        spot_pos(k, &x, &z, &ty);
        int upper = k >= 16;
        if (spot_has(x, z, upper)) continue;
        if (upper && !spot_has(x, z, 0)) continue;
        return box_spawn(prod, BOX_ITEMS, x, z, ty + 2.6f, ty) >= 0;
    }
    /* Sem posicao livre: nunca empilhar caixas no mesmo ponto. */
    return 0;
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
    c->tol = 100; /* cliente so aceita preco ate a media de mercado */
    c->card = rnd(2);
    randomize_look(c);
    /* Os dois primeiros clientes usam os NPCs especiais enviados como referencia. */
    c->special = (free_i == 0) ? 1 : (free_i == 1 ? 2 : 0);
    if (c->special == 1) {
        c->fem = 0; c->hat = 0; c->shirt = 0xFF34394A;
        c->skin = 0xFFC68642; c->hair = 0xFF171313; c->pants = 0xFF202024;
        c->hs = 1.0f;
    } else if (c->special == 2) {
        c->fem = 1; c->hat = 0; c->shirt = 0xFFE0A020;
        c->skin = 0xFFD99A72; c->hair = 0xFF6B321C; c->pants = 0xFF202A29;
        c->hs = 1.0f;
    }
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
                    if (s->count > 0 && s->prod >= 0 && c->cn < 8) {
                        if (s->price <= PROD[s->prod].mercado) {
                            s->count--;
                            c->cart[c->cn] = s->prod; c->cartp[c->cn] = s->price;
                            c->total += s->price; c->cn++;
                        } else {
                            /* Preco acima da media: cliente reclama e nao leva o item. */
                            say(c->special == 2 || c->fem ? "Esse produto esta muito caro! Nao vou levar." : "Esse preco esta acima da media! Nao vou comprar.");
                        }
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

static void multiplayer_update(void)
{
    if (rede_estado() != R_JOGANDO) { remote_player_valid = 0; multiplayer_frames = 0; avatares_rede_reset(); return; }
    avatares_rede_update();
    if (gs == GS_PLAY && (++multiplayer_frames % 6) == 0) {
        unsigned int x = (unsigned int)clampf(px * 100.0f, 0.0f, 65535.0f);
        unsigned int z = (unsigned int)clampf(pz * 100.0f, 0.0f, 65535.0f);
        float a = yaw;
        while (a < 0.0f) a += 6.2831853f;
        while (a >= 6.2831853f) a -= 6.2831853f;
        unsigned int ang = (unsigned int)(a * (65535.0f / 6.2831853f));
        uint32_t packed = (z << 16) | (ang & 0xFFFFu);
        (void)rede_enviar(MSG_PLAYER_STATE, (int)(x >> 8), (int)(x & 255), packed);
    }
    RedeMsg m;
    while (rede_receber(&m)) {
        if (avatares_rede_msg(&m)) continue;
        if (m.tipo == MSG_PLAYER_STATE) {
            unsigned int x = ((unsigned int)(m.acao & 255) << 8) | (unsigned int)(m.slot & 255);
            unsigned int z = (m.seed >> 16) & 0xFFFFu;
            unsigned int a = m.seed & 0xFFFFu;
            memset(&remote_player,0,sizeof remote_player);
            remote_player.on=1; remote_player.hs=1.0f; remote_player.x=(float)x/100.0f;
            remote_player.z=(float)z/100.0f; remote_player.face=(float)a*(6.2831853f/65535.0f);
            remote_player.pants=0xFF263A58; remote_player.shirt=0xFF3E8CCB; remote_player.skin=0xFFD8A47D;
            remote_player.hair=0xFF33271F; remote_player.walk=0; remote_player.mv=0; remote_player_valid=1;
        }
    }
}

static void friends_refresh(void)
{
    if (!friend_token[0]) return;
    amigos_heartbeat(friend_token);
    friend_count = amigos_listar(friend_token, friend_list, AMIGOS_MAX);
    friend_request_count = amigos_pedidos(friend_token, friend_requests, AMIGOS_MAX);
    friend_invite_count = amigos_convites(friend_token, friend_invites, friend_invite_codes, AMIGOS_MAX);
    if (friend_count < 0) { friend_count = 0; snprintf(friend_msg,sizeof friend_msg,"%s",amigos_erro()); }
    if (friend_request_count < 0) friend_request_count = 0;
    if (friend_invite_count < 0) friend_invite_count = 0;
}

static void friends_open(void)
{
    friend_mode = 0; friend_sel = 0; friend_char = 0; friend_input[0] = 0;
    friend_nome[0] = 0; friend_token[0] = 0;
    if (!amigos_configurar()) { friend_mode = 5; snprintf(friend_msg,sizeof friend_msg,"%s",amigos_erro()); return; }
    if (amigos_perfil_carregar(friend_nome,sizeof friend_nome,friend_token,sizeof friend_token)) {
        friend_mode = 1; friends_refresh();
        snprintf(friend_msg,sizeof friend_msg,"A: convidar | X: adicionar | LB: pedidos | RB: convites | Y: atualizar");
    } else {
        friend_mode = 0;
        snprintf(friend_msg,sizeof friend_msg,"Escolha um apelido para criar seu perfil online.");
    }
}

static void friends_text_input(int pressed, int registrar)
{
    static const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
    const int total = (int)sizeof(chars)-1;
    if (pressed & K_UP) friend_char = (friend_char + total - 1) % total;
    if (pressed & K_DOWN) friend_char = (friend_char + 1) % total;
    if (pressed & K_A) {
        size_t n = strlen(friend_input);
        if (n < sizeof friend_input - 1) { friend_input[n] = chars[friend_char]; friend_input[n+1] = 0; }
    }
    if (pressed & K_X) { size_t n=strlen(friend_input); if(n) friend_input[n-1]=0; }
    if (pressed & K_Y) {
        if (strlen(friend_input) < 3) { snprintf(friend_msg,sizeof friend_msg,"Use pelo menos 3 caracteres."); return; }
        if (registrar) {
            if (amigos_registrar(friend_input,friend_token,sizeof friend_token) && amigos_perfil_salvar(friend_input,friend_token)) {
                snprintf(friend_nome,sizeof friend_nome,"%s",friend_input); friend_input[0]=0; friend_mode=1; friends_refresh();
                snprintf(friend_msg,sizeof friend_msg,"Perfil criado! Use X para adicionar amigos.");
            } else snprintf(friend_msg,sizeof friend_msg,"Nao foi possivel criar perfil: %.70s",amigos_erro());
        } else {
            char resultado[128];
            if (amigos_buscar(friend_token,friend_input,resultado,sizeof resultado) && resultado[0] && amigos_pedir(friend_token,friend_input))
                snprintf(friend_msg,sizeof friend_msg,"Pedido enviado para %s.",friend_input);
            else snprintf(friend_msg,sizeof friend_msg,"Nao foi possivel adicionar: %.65s",amigos_erro());
            friend_input[0]=0; friend_mode=1; friends_refresh();
        }
    }
}

static void friends_update(int pressed)
{
    if (friend_mode == 5) { if (pressed & (K_B|K_START)) gs=GS_PAUSE; return; }
    if (friend_mode == 0 || friend_mode == 2) {
        if (pressed & (K_B|K_START)) { if(friend_mode==2) friend_mode=1; else gs=GS_PAUSE; return; }
        friends_text_input(pressed, friend_mode==0); return;
    }
    if (pressed & (K_B|K_START)) { friend_mode=1; friend_sel=0; return; }
    if (pressed & K_Y) { friends_refresh(); snprintf(friend_msg,sizeof friend_msg,"Lista atualizada."); }
    if (friend_mode == 1) {
        if (pressed & K_X) { friend_mode=2; friend_input[0]=0; friend_char=0; snprintf(friend_msg,sizeof friend_msg,"Digite o apelido: A adiciona letra, X apaga, Y envia."); return; }
        if (pressed & K_LB) { friend_mode=3; friend_sel=0; return; }
        if (pressed & K_RB) { friend_mode=4; friend_sel=0; return; }
        if (pressed & K_UP) friend_sel = friend_count ? (friend_sel+friend_count-1)%friend_count : 0;
        if (pressed & K_DOWN) friend_sel = friend_count ? (friend_sel+1)%friend_count : 0;
        if ((pressed & K_A) && friend_count > 0) {
            uint32_t code=rede_codigo_novo();
            if (rede_sala_criar(code)) {
                snprintf(online_code,sizeof online_code,"%06u",(unsigned)code);
                if (amigos_convidar(friend_token,friend_list[friend_sel].nome,code))
                    snprintf(friend_msg,sizeof friend_msg,"Convite enviado para %s. Codigo %06u.",friend_list[friend_sel].nome,(unsigned)code);
                else snprintf(friend_msg,sizeof friend_msg,"Sala criada (%06u), mas o convite falhou.",(unsigned)code);
            } else snprintf(friend_msg,sizeof friend_msg,"Falha ao criar sala: confira a internet.");
        }
    } else if (friend_mode == 3) {
        if (pressed & K_UP) friend_sel=friend_request_count?(friend_sel+friend_request_count-1)%friend_request_count:0;
        if (pressed & K_DOWN) friend_sel=friend_request_count?(friend_sel+1)%friend_request_count:0;
        if (friend_request_count && (pressed & (K_A|K_X))) {
            int accept=(pressed & K_A)!=0;
            if (amigos_responder(friend_token,friend_requests[friend_sel].id,accept)) snprintf(friend_msg,sizeof friend_msg,accept?"Pedido aceito.":"Pedido recusado.");
            friends_refresh(); friend_sel=0;
        }
    } else if (friend_mode == 4) {
        if (pressed & K_UP) friend_sel=friend_invite_count?(friend_sel+friend_invite_count-1)%friend_invite_count:0;
        if (pressed & K_DOWN) friend_sel=friend_invite_count?(friend_sel+1)%friend_invite_count:0;
        if (friend_invite_count && (pressed & (K_A|K_X))) {
            int accept=(pressed & K_A)!=0;
            if (accept && rede_sala_entrar(friend_invite_codes[friend_sel])) {
                snprintf(friend_invite_pending_id,sizeof friend_invite_pending_id,"%s",friend_invites[friend_sel].id);
                friend_invite_pending = 1;
                snprintf(friend_msg,sizeof friend_msg,"Entrando na sala %06u...",friend_invite_codes[friend_sel]);
            } else if (!accept) { amigos_convite_responder(friend_token,friend_invites[friend_sel].id,0); snprintf(friend_msg,sizeof friend_msg,"Convite removido."); }
            friends_refresh(); friend_sel=0;
        }
    }
}

void game_init(void)
{
    memset(slot, 0, sizeof slot);
    for (int i = 0; i < NSLOT; i++) slot[i].prod = -1;
    memset(box, 0, sizeof box);
    dlt_t = 0; look_t = 0;
    memset(cust, 0, sizeof cust);
    money = 50000; day = 1; level = 1; served = 0; carry = -1;
    fruit_license = 0;
    fridge_license = 0;
    shelf_license = 0;
    for (int u=0; u<12; u++) { shelf_x[u]=2.0f+(u%4)*2.7f; shelf_z[u]=5.0f+(u/4)*2.6f; shelf_placed[u]=0; }
    shelf_carried=-1;
    price_edit_slot=-1;
    memset(shelf_package_on, 0, sizeof shelf_package_on);
    equipment_license = 0;
    build_solids();
    px = 8.0f; pz = 2.4f; yaw = 0.0f; pitch = 0.0f;
    gs = GS_TITLE; tsec = 0; msg_t = 0; carry_open = 0.0f;
    memset(cart_n, 0, sizeof cart_n);
    new_day();
    /* uma caixa de leite e uma de pao para comecar */
    deliver(0);
    deliver(1);
    for (int i = 0; i < MAXBOX; i++) if (box[i].on) box[i].y = box[i].ty;
}

typedef struct {
    unsigned int magic;
    int money, day, level, served, fruit_license, fridge_license, equipment_license, shelf_license;
    Slot slots[NSLOT];
    Box boxes[MAXBOX];
    int shelf_placed[12], shelf_package_on[12];
    float shelf_x[12], shelf_z[12], shelf_package_x[12], shelf_package_z[12];
} SaveData;
#define SAVE_MAGIC 0x53333630u
static int save_map(void)
{
    SaveData d; FILE *f;
    memset(&d, 0, sizeof d); d.magic = SAVE_MAGIC;
    d.money=money; d.day=day; d.level=level; d.served=served;
    d.fruit_license=fruit_license; d.fridge_license=fridge_license;
    d.equipment_license=equipment_license; d.shelf_license=shelf_license;
    memcpy(d.slots,slot,sizeof slot); memcpy(d.boxes,box,sizeof box);
    memcpy(d.shelf_placed,shelf_placed,sizeof shelf_placed);
    memcpy(d.shelf_package_on,shelf_package_on,sizeof shelf_package_on);
    memcpy(d.shelf_x,shelf_x,sizeof shelf_x); memcpy(d.shelf_z,shelf_z,sizeof shelf_z);
    memcpy(d.shelf_package_x,shelf_package_x,sizeof shelf_package_x);
    memcpy(d.shelf_package_z,shelf_package_z,sizeof shelf_package_z);
    f=fopen("supermarket360_save.dat","wb"); if(!f) return 0;
    int ok=fwrite(&d,sizeof d,1,f)==1; fclose(f); return ok;
}
static int load_map(void)
{
    SaveData d; FILE *f=fopen("supermarket360_save.dat","rb"); if(!f) return 0;
    int ok=fread(&d,sizeof d,1,f)==1; fclose(f); if(!ok || d.magic!=SAVE_MAGIC) return 0;
    money=d.money; day=d.day; level=d.level; served=d.served;
    fruit_license=d.fruit_license; fridge_license=d.fridge_license;
    equipment_license=d.equipment_license; shelf_license=d.shelf_license;
    memcpy(slot,d.slots,sizeof slot); memcpy(box,d.boxes,sizeof box);
    memcpy(shelf_placed,d.shelf_placed,sizeof shelf_placed);
    memcpy(shelf_package_on,d.shelf_package_on,sizeof shelf_package_on);
    memcpy(shelf_x,d.shelf_x,sizeof shelf_x); memcpy(shelf_z,d.shelf_z,sizeof shelf_z);
    memcpy(shelf_package_x,d.shelf_package_x,sizeof shelf_package_x);
    memcpy(shelf_package_z,d.shelf_package_z,sizeof shelf_package_z);
    memset(cust,0,sizeof cust); qn=0; carry=-1; shelf_carried=-1; price_edit_slot=-1;
    px=8.0f; pz=2.4f; yaw=0.0f; pitch=0.0f; build_solids(); new_day(); gs=GS_PLAY;
    return 1;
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
    if (shelf_license) for (int u=0; u<12; u++) if (shelf_placed[u]) {
        float cx=shelf_x[u]+1.2f, cz=shelf_z[u]+0.3f;
        TRY(IK_SHELF, u, cx, 0.95f, cz, 3.0f, 0.90f);
    }
    if (shelf_license) for (int u=0; u<12; u++) if (shelf_package_on[u]) {
        TRY(IK_SHELF_PACKAGE, u, shelf_package_x[u]+0.45f, 0.22f, shelf_package_z[u]+0.25f, 2.8f, 0.90f);
    }
    if (shelf_license) for (int s = 0; s < NSLOT; s++) {
        float cx, cy, cz;
        slot_pos(s, &cx, &cy, &cz);
        TRY(IK_SLOT, s, cx, cy, cz, 2.8f, 0.95f);
        /* Etiqueta fisica na borda frontal, logo abaixo da placa de cada nivel. */
        int u = s / 3, t = s % 3;
        float tag_x = shelf_x[u] + 1.2f;
        float tag_y = 0.10f + t * 0.62f;
        float tag_z = shelf_z[u] - 0.075f;
        if (carry < 0) TRY(IK_PRICE, s, tag_x, tag_y, tag_z, 2.8f, 0.90f);
    }
    for (int i = 0; i < MAXBOX; i++)
        if (box[i].on && i != carry) TRY(IK_BOX, i, box[i].x, box[i].y + 0.25f, box[i].z, 2.8f, 0.93f);
    TRY(IK_TERM, 0, 15.0f, 1.0f, 10.5f, 3.2f, 0.85f);
    TRY(IK_SIGN, 0, 9.6f, 1.6f, 0.1f, 3.4f, 0.88f);
    TRY(IK_COUNTER, 0, 11.5f, 1.0f, 2.0f, 3.2f, 0.85f);
    TRY(IK_TRASH, 0, 8.0f, 0.75f, -2.4f, 3.2f, 0.82f);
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
        /* Valores em centavos. Escolhe uma nota suficiente para cobrir a compra. */
        static const int bills[] = { 500, 1000, 2000, 5000, 10000, 20000, 50000 };
        int k = 0;
        while (k < 6 && bills[k] < c->total) k++;
        if (rnd(3) == 0 && k < 6) k++;
        pay_paid = bills[k];
        if (pay_paid < c->total) pay_paid = c->total;
        pay_due = pay_paid - c->total;
    }
    /* O troco correto ja aparece preenchido; o jogador pode ajustar se quiser. */
    pay_chg = c->card ? 0 : pay_due;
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
    yaw += in->rx * 2.4f * look_sensitivity * dt;
    pitch = clampf(pitch + in->ry * (invert_look_y ? -1.0f : 1.0f) * 1.8f * look_sensitivity * dt, -1.0f, 1.0f);
    float sp = 2.6f + 1.8f * in->rt;
    float fx = sinf(yaw), fz = cosf(yaw), rx_ = cosf(yaw), rz_ = -sinf(yaw);
    float mx = (fx * in->ly + rx_ * in->lx) * sp * dt, mz = (fz * in->ly + rz_ * in->lx) * sp * dt;
    if (!blocked(px + mx, pz, 0.3f)) px += mx;
    if (!blocked(px, pz + mz, 0.3f)) pz += mz;

    find_aim();
    repeat_t -= dt;
    int a_hit = (pressed & K_A) || ((in->held & K_A) && repeat_t <= 0.0f);
    /* Posicionamento da prateleira: LB/RB deslocam lateralmente a pre-visualizacao. */
    if (shelf_carried >= 0) {
        if (pressed & K_LB) shelf_side_offset -= 0.25f;
        if (pressed & K_RB) shelf_side_offset += 0.25f;
        shelf_side_offset = clampf(shelf_side_offset, -3.0f, 3.0f);
    }
    preview_x = clampf(px + sinf(yaw)*2.4f - 1.2f + cosf(yaw)*shelf_side_offset, 0.2f, 13.4f);
    preview_z = clampf(pz + cosf(yaw)*2.4f - 0.3f - sinf(yaw)*shelf_side_offset, 0.3f, 10.8f);
    /* Caixa de prateleira e um objeto fisico: A pega, B solta no chao. */
    if (shelf_carried < 0 && shelf_license && aim_k == IK_SHELF_PACKAGE && (pressed & K_A)) {
        shelf_carried = aim_i; shelf_package_on[aim_i] = 0; shelf_side_offset = 0.0f; say("Caixa de prateleira na mao.");
    }
    if (shelf_carried >= 0) {
        if (pressed & K_B) {
            shelf_package_x[shelf_carried] = clampf(px + sinf(yaw)*0.9f - 0.22f, 0.2f, 15.2f);
            shelf_package_z[shelf_carried] = clampf(pz + cosf(yaw)*0.9f - 0.12f, 0.2f, 11.2f);
            shelf_package_on[shelf_carried] = 1; shelf_carried = -1; shelf_side_offset = 0.0f;
            say("Caixa solta no chao."); find_aim();
        } else if (pressed & K_A) {
            int u=shelf_carried, ok=1; float x0=preview_x,z0=preview_z;
            if (x0 < 0.5f || x0 > 13.4f || z0 < 0.5f || z0 > 10.8f) ok=0;
            for (int j=0;j<12;j++) if (j!=u && shelf_placed[j] && x0 < shelf_x[j]+2.5f && x0+2.4f > shelf_x[j]-0.1f && z0 < shelf_z[j]+0.7f && z0+0.6f > shelf_z[j]-0.1f) ok=0;
            if (ok) { shelf_x[u]=x0; shelf_z[u]=z0; shelf_placed[u]=1; shelf_carried=-1; build_solids(); say("Prateleira posicionada!"); }
            else say("Esse local esta ocupado ou fora da loja.");
        }
        find_aim();
    } else if ((pressed & K_X) && aim_k==IK_SHELF) {
        int u=aim_i; shelf_placed[u]=0; shelf_package_on[u]=1;
        shelf_package_x[u]=shelf_x[u]+0.75f; shelf_package_z[u]=shelf_z[u]+0.15f;
        build_solids(); say("Prateleira empacotada no chao."); find_aim();
    }

    if ((pressed & K_B) && carry >= 0) {
        Box *b = &box[carry];
        float nx = px + sinf(yaw) * 0.9f, nz = pz + cosf(yaw) * 0.9f;
        if (blocked(nx, nz, 0.2f)) { nx = px; nz = pz; }
        b->x = nx; b->z = nz; b->y = 0; b->ty = 0; b->yaw = yaw;
        carry = -1; carry_open = 0.0f;
    }

    switch (aim_k) {
    case IK_TRASH:
        if ((pressed & K_A) && carry >= 0) {
            box[carry].on = 0; carry = -1; carry_open = 0.0f;
            say("Caixa descartada na lixeira!");
        } else if ((pressed & K_A) && carry < 0) say("Pegue uma caixa para jogar fora.");
        break;
    case IK_BOX:
        if ((pressed & K_A) && carry < 0) { carry = aim_i; carry_open = 0.0f; }
        break;
    case IK_PRICE: {
        Slot *s = &slot[aim_i];
        if (s->prod >= 0 && s->count > 0) {
            if (price_edit_slot != aim_i && (pressed & K_A)) {
                price_edit_slot = aim_i;
                say("Alterando preco: esquerda/direita; A ou B confirma.");
            } else if (price_edit_slot == aim_i) {
                if (pressed & K_LEFT) s->price = (int)clampf((float)(s->price - 10), 10.0f, (float)PROD[s->prod].mercado * 3);
                if (pressed & K_RIGHT) s->price = (int)clampf((float)(s->price + 10), 10.0f, (float)PROD[s->prod].mercado * 3);
                if (pressed & (K_A | K_B)) { price_edit_slot = -1; say("Preco atualizado na etiqueta."); }
            }
        } else if (pressed & K_A) say("Abasteca este nivel para definir o preco.");
        break; }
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
        }
        break; }
    case IK_TERM:
        if (pressed & K_A) { gs = GS_TERM; term_sel = 0; term_tab = 0; }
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
    /* Ao segurar qualquer caixa, as quatro abas de papelao se abrem suavemente. */
    if (carry >= 0) carry_open = clampf(carry_open + dt * 2.8f, 0.0f, 1.0f);
    else carry_open = 0.0f;
}

static int level_need(int i) { return i < 4 ? 1 : 2 + (i - 4) / 2; }

static void update_term(int pressed)
{
    int n = unlocked(), sel = term_sel;
    if ((pressed & K_RB) && term_tab < 3) {
        term_tab++;
        if (term_tab == 1) term_sel = 0;
        return;
    }
    if ((pressed & K_LB) && term_tab > 0) {
        term_tab--;
        if (term_tab == 1) term_sel = 0;
        return;
    }

    if (term_tab == 1) {
        /* Navegue entre as tres licencas com esquerda/direita. */
        if (pressed & K_LEFT) term_sel = (term_sel + 2) % 3;
        if (pressed & K_RIGHT) term_sel = (term_sel + 1) % 3;
        if (pressed & K_A) {
            if (term_sel == 0) {
                if (fruit_license) say("Licenca de hortifruti ja comprada.");
                else if (level < 2) say("A licenca de frutas exige nivel 2.");
                else if (money < 15000) say("Dinheiro insuficiente.");
                else {
                    money_add(-15000); fruit_license = 1;
                    say("Hortifruti liberado! 8 frutas no catalogo.");
                }
            } else if (term_sel == 1) {
                if (fridge_license) say("Licenca de refrigeracao ja comprada.");
                else if (level < 3) say("Refrigeracao exige nivel 3.");
                else if (money < 25000) say("Dinheiro insuficiente.");
                else {
                    money_add(-25000); fridge_license = 1;
                    say("Licenca de refrigeracao comprada!");
                }
            } else {
                if (equipment_license) say("Licenca de equipamentos ja comprada.");
                else if (level < 4) say("Equipamentos exigem nivel 4.");
                else if (money < 35000) say("Dinheiro insuficiente.");
                else {
                    money_add(-35000); equipment_license = 1;
                    say("Licenca de equipamentos comprada!");
                }
            }
        }
        if (pressed & K_B) gs = GS_PLAY;
        return;
    }
    if (term_tab == 2) {
        if (pressed & K_A) {
            if (shelf_license) say("Prateleiras ja compradas.");
            else if (money < 20000) say("Dinheiro insuficiente para as prateleiras.");
            else { money_add(-20000); shelf_license = 1; for (int u=0;u<12;u++) { shelf_placed[u]=0; shelf_package_on[u]=1; shelf_package_x[u]=13.0f+(u%3)*1.0f; shelf_package_z[u]=7.0f+(u/3)*0.8f; } build_solids(); say("Prateleiras entregues em caixas no chao!"); }
        }
        if (pressed & K_B) gs = GS_PLAY;
        return;
    }
    if (term_tab == 3) {
        if (pressed & K_B) gs = GS_PLAY;
        return;
    }

    if ((pressed & K_LEFT) && sel % 4 > 0) sel--;
    if ((pressed & K_RIGHT) && sel % 4 < 3) sel++;
    if (pressed & K_UP) sel -= 4;
    if (pressed & K_DOWN) sel += 4;
    if (sel >= 0 && sel < n) term_sel = sel;
    if (pressed & K_A) { if (cart_n[term_sel] < 9) cart_n[term_sel]++; }
    if (pressed & K_X) { if (cart_n[term_sel] > 0) cart_n[term_sel]--; }
    if (pressed & K_B) gs = GS_PLAY;
    if (pressed & K_Y) {
        int total = 0, boxes = 0;
        for (int i = 0; i < NPROD; i++) { total += cart_n[i] * PROD[i].custo * BOX_ITEMS; boxes += cart_n[i]; }
        if (boxes == 0) say("O carrinho esta vazio.");
        else if (total > money) say("Dinheiro insuficiente.");
        else if (boxes > free_boxes() || boxes > delivery_slots_free()) say("Sem espaco para entregar todas as caixas. Libere o estoque primeiro.");
        else {
            money_add(-total); day_cost += total;
            for (int i = 0; i < NPROD; i++) for (int k = 0; k < cart_n[i]; k++) {
                if (!deliver(i)) { /* protecao adicional: nao criar caixas sobrepostas */
                    say("Entrega pausada: nao ha espaco livre para todas as caixas.");
                    break;
                }
            }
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
        if (pay_chg != pay_due) {
            say(pay_chg > pay_due ? "Troco incorreto: voce esta dando a mais!" :
                                    "Troco incorreto: falta dinheiro. Ajuste o valor!");
            return;
        }
        say("Troco correto! Venda finalizada.");
        finish_payment();
    }
}

static void update_summary(int pressed)
{
    if (pressed & K_A) {
        day++;
        new_day();
        save_map();
        gs = GS_PLAY;
    }
}

int game_update(const PadIn *in, float dt)
{
    if (dt > 0.1f) dt = 0.1f;
    int pressed = in->held & ~prev_held;
    prev_held = in->held;
    tsec += dt;
    /* Mantem o transporte de rede atualizado sem bloquear o quadro do jogo. */
    rede_atualizar();
    if (friend_invite_pending && rede_estado() == R_JOGANDO) {
        amigos_convite_responder(friend_token, friend_invite_pending_id, 1);
        friend_invite_pending = 0; friend_invite_pending_id[0] = 0;
    } else if (friend_invite_pending && rede_estado() == R_ERRO) {
        friend_invite_pending = 0; friend_invite_pending_id[0] = 0;
    }
    /* Ao conectar os dois consoles, sai automaticamente das telas Online/Amigos
       e coloca ambos no mesmo mapa local da loja. */
    if (rede_estado() == R_JOGANDO && (gs == GS_ONLINE || gs == GS_FRIENDS)) {
        gs = GS_PLAY;
        say("Conectado! Voce entrou na loja com seu amigo.");
    }
    multiplayer_update();
    if (friend_token[0]) {
        friend_heartbeat_timer += dt;
        if (friend_heartbeat_timer >= 25.0f) { amigos_heartbeat(friend_token); friend_heartbeat_timer = 0.0f; }
    }
    if (msg_t > 0) msg_t -= dt;
    if (dlt_t > 0) dlt_t -= dt;
    update_boxes(dt);
    /* BACK nao fecha mais o jogo. START abre o menu de pausa. */
    if (gs == GS_PLAY && (pressed & K_START)) { pause_sel = 0; gs = GS_PAUSE; return 1; }
    if (gs == GS_PAUSE) {
        if (pressed & K_UP) pause_sel = (pause_sel + 3) % 4;
        if (pressed & K_DOWN) pause_sel = (pause_sel + 1) % 4;
        if (pressed & K_B) { gs = GS_PLAY; return 1; }
        if (pressed & K_START) { gs = GS_PLAY; return 1; }
        if (pressed & K_A) {
            if (pause_sel == 0) { friends_sel = 0; friends_open(); gs = GS_FRIENDS; }
            else if (pause_sel == 1) { online_sel = 0; online_editing_code = 0; gs = GS_ONLINE; }
            else if (pause_sel == 2) { save_map(); say("Jogo salvo!"); gs = GS_PLAY; }
            else if (pause_sel == 3) { save_map(); gs = GS_TITLE; }
        }
        return 1;
    }
    if (gs == GS_FRIENDS) { friends_update(pressed); return 1; }
    if (gs == GS_ONLINE) {
        int estado_rede = rede_estado();
        if (pressed & (K_B|K_START)) {
            if (online_editing_code) online_editing_code = 0;
            else { rede_cancelar(); gs = GS_PAUSE; }
            return 1;
        }
        if (online_editing_code) {
            if (pressed & K_LEFT) online_digit = (online_digit + 5) % 6;
            if (pressed & K_RIGHT) online_digit = (online_digit + 1) % 6;
            if (pressed & K_UP) online_code[online_digit] = (char)('0' + (online_code[online_digit] - '0' + 1) % 10);
            if (pressed & K_DOWN) online_code[online_digit] = (char)('0' + (online_code[online_digit] - '0' + 9) % 10);
            if (pressed & K_A) {
                uint32_t codigo = (uint32_t)strtoul(online_code, 0, 10);
                if (codigo >= 100000 && codigo <= 999999 && rede_sala_entrar(codigo)) {
                    snprintf(online_msg, sizeof online_msg, "Procurando a sala %s...", online_code);
                    online_editing_code = 0;
                } else snprintf(online_msg, sizeof online_msg, "Nao foi possivel iniciar a conexao.");
            }
            return 1;
        }
        if (pressed & K_UP) online_sel = (online_sel + 2) % 3;
        if (pressed & K_DOWN) online_sel = (online_sel + 1) % 3;
        if (pressed & K_A) {
            if (online_sel == 0) {
                uint32_t codigo = rede_codigo_novo();
                snprintf(online_code, sizeof online_code, "%06u", (unsigned)codigo);
                if (rede_sala_criar(codigo)) snprintf(online_msg, sizeof online_msg, "Sala criada! Passe o codigo %s ao amigo.", online_code);
                else snprintf(online_msg, sizeof online_msg, "Falha ao iniciar a rede. Verifique a internet.");
            } else if (online_sel == 1) {
                strcpy(online_code, "100000"); online_digit = 0; online_editing_code = 1;
                snprintf(online_msg, sizeof online_msg, "Use esquerda/direita para escolher e cima/baixo para mudar o numero.");
            } else { rede_cancelar(); gs = GS_PAUSE; }
        }
        if (estado_rede == R_JOGANDO) snprintf(online_msg, sizeof online_msg, "Conectado ao amigo! Canal de rede estabelecido.");
        else if (estado_rede == R_ERRO) snprintf(online_msg, sizeof online_msg, "Conexao falhou (erro %d). Confira a internet e o codigo.", rede_erro());
        return 1;
    }
    if (gs == GS_CONTROLS) { if (pressed & (K_B|K_START)) gs = controls_return_settings ? GS_SETTINGS : GS_PLAY; return 1; }
    if (gs == GS_SETTINGS) {
        if (pressed & K_UP) settings_sel = (settings_sel + 2) % 3;
        if (pressed & K_DOWN) settings_sel = (settings_sel + 1) % 3;
        if (settings_sel == 0) {
            if (pressed & K_LEFT) look_sensitivity -= 0.25f;
            if (pressed & K_RIGHT) look_sensitivity += 0.25f;
            look_sensitivity = clampf(look_sensitivity, 0.5f, 2.0f);
        } else if (settings_sel == 1) {
            if (pressed & (K_LEFT|K_RIGHT|K_A)) invert_look_y = !invert_look_y;
        } else if (settings_sel == 2 && (pressed & K_A)) {
            controls_return_settings = 1;
            gs = GS_CONTROLS;
        }
        if (pressed & (K_B|K_START)) gs = GS_TITLE;
        return 1;
    }
    if (gs == GS_MAPS) {
        if (pressed & K_UP) maps_sel = (maps_sel + 1) % 2;
        if (pressed & K_DOWN) maps_sel = (maps_sel + 1) % 2;
        if (pressed & K_B) { gs = GS_TITLE; return 1; }
        if (pressed & K_A) {
            if (maps_sel == 0) { game_init(); gs = GS_PLAY; }
            else if (load_map()) say("Sua loja foi carregada!");
            else say("Nenhuma loja salva encontrada.");
        }
        return 1;
    }
    if (gs == GS_TITLE) {
        if (pressed & K_UP) menu_sel = (menu_sel + 3) % 4;
        if (pressed & K_DOWN) menu_sel = (menu_sel + 1) % 4;
        if (pressed & K_START) menu_sel = 0;
        if (pressed & (K_A | K_START)) {
            if (menu_sel == 0) { maps_sel = 0; gs = GS_MAPS; }
            else if (menu_sel == 2) { settings_sel = 0; gs = GS_SETTINGS; }
            else say("Em breve!");
        }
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
    uint32_t leg = c->special == 1 ? 0xFF202024 : c->pants;
    for (int k = 0; k < 2; k++) {
        float lx = k ? 0.085f : -0.085f, lz = k ? -sw : sw;
        part(c, lx, 0.07f + y, lz, 0.065f, 0.43f, 0.075f, leg);
        part(c, lx, y, lz + 0.03f, 0.07f, 0.07f, 0.115f, c->special == 1 ? 0xFF70401F : (c->special == 2 ? 0xFF8B3F20 : dark));
    }
    /* saia ou cinto */
    if (c->fem) part(c, 0, 0.42f + y, 0, 0.2f, 0.26f, 0.13f, c->pants);
    else part(c, 0, 0.48f + y, 0, 0.18f, 0.06f, 0.105f, dark);
    /* tronco e bracos */
    float tw = c->fem ? 0.165f : 0.19f;
    if (c->special == 1) {
        /* Jaleco branco aberto, camisa xadrez escura e bolsos. */
        part(c, 0, 0.52f + y, 0, 0.205f, 0.62f, 0.115f, 0xFFE9E8E2);
        part(c, 0, 0.53f + y, 0.066f, 0.092f, 0.55f, 0.018f, 0xFF34394A);
        for (int k = 0; k < 4; k++) {
            float yy = 0.34f + 0.13f * k + y;
            part(c, 0, yy, 0.078f, 0.092f, 0.012f, 0.008f, 0xFFB8B9B8);
        }
        for (int k = 0; k < 3; k++) {
            float xx = -0.045f + 0.045f * k;
            part(c, xx, 0.53f + y, 0.079f, 0.006f, 0.27f, 0.008f, 0xFF858B98);
        }
        /* lapelas e bolsos do jaleco */
        part(c, -0.105f, 0.78f + y, 0.071f, 0.045f, 0.22f, 0.018f, 0xFFFFFFFF);
        part(c,  0.105f, 0.78f + y, 0.071f, 0.045f, 0.22f, 0.018f, 0xFFFFFFFF);
        part(c, -0.125f, 0.48f + y, 0.071f, 0.045f, 0.10f, 0.018f, 0xFFD5D5D0);
        part(c,  0.125f, 0.48f + y, 0.071f, 0.045f, 0.10f, 0.018f, 0xFFD5D5D0);
    } else if (c->special == 2) {
        /* Jaqueta mostarda, blusa branca e punhos claros da cliente mulher. */
        part(c, 0, 0.52f + y, 0, 0.18f, 0.60f, 0.115f, 0xFFE0A020);
        part(c, 0, 0.52f + y, 0.067f, 0.075f, 0.56f, 0.018f, 0xFFF4F0E8);
        part(c, -0.105f, 0.78f + y, 0.075f, 0.035f, 0.18f, 0.018f, 0xFFFFFFFF);
        part(c,  0.105f, 0.78f + y, 0.075f, 0.035f, 0.18f, 0.018f, 0xFFFFFFFF);
    } else {
        part(c, 0, 0.52f + y, 0, tw, 0.60f, 0.10f, c->shirt);
    }
    for (int k = 0; k < 2; k++) {
        float lx = k ? tw + 0.055f : -tw - 0.055f, lz = k ? sw * 0.8f : -sw * 0.8f;
        part(c, lx, 0.58f + y, lz, 0.045f, 0.50f, 0.055f, c->special == 1 ? 0xFFE9E8E2 : (c->special == 2 ? 0xFFE0A020 : c->shirt));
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
    if (c->special == 1 || c->special == 2) {
        /* Oculos redondos escuros dos dois NPCs especiais. */
        if (c->special == 1)
            part(c, 0, 1.105f + y, 0.092f, 0.072f, 0.105f, 0.025f, 0xFF171313);
        part(c, -0.04f, 1.295f + y, 0.105f, 0.034f, 0.034f, 0.018f, 0xFF171313);
        part(c,  0.04f, 1.295f + y, 0.105f, 0.034f, 0.034f, 0.018f, 0xFF171313);
        part(c, 0, 1.295f + y, 0.116f, 0.012f, 0.009f, 0.012f, 0xFF171313);
        part(c, -0.04f, 1.295f + y, 0.124f, 0.021f, 0.021f, 0.008f, 0xFF8EC7E8);
        part(c,  0.04f, 1.295f + y, 0.124f, 0.021f, 0.021f, 0.008f, 0xFF8EC7E8);
    }
    /* olhos e boca */
    part(c, -0.04f, 1.3f + y, 0.1f, 0.016f, 0.026f, 0.01f, 0xFF101010);
    part(c, 0.04f, 1.3f + y, 0.1f, 0.016f, 0.026f, 0.01f, 0xFF101010);
    part(c, 0, 1.22f + y, 0.1f, 0.03f, 0.014f, 0.01f, 0xFF9A4A4A);
}

/* Personagem principal enviado pelo usuario: sprite frontal com transparencia,
   desenhado como billboard no mundo para o jogador remoto. O renderizador atual
   e 3D por software e nao importa GLB articulado em tempo de execucao. */
static void draw_jogador2_billboard(const Cust *c)
{
    float right_x = cosf(yaw), right_z = -sinf(yaw);
    const float half_w = 0.70f, height = 1.55f;
    float lx = c->x - right_x * half_w;
    float lz = c->z - right_z * half_w;
    float rx = c->x + right_x * half_w;
    float rz = c->z + right_z * half_w;
    V3 a = { lx, height, lz };
    V3 b = { rx, height, rz };
    V3 cc = { rx, 0.015f, rz };
    V3 d = { lx, 0.015f, lz };
    r_quad_tex(a, b, cc, d, &jogador2_texture, 1, 1.0f);
}

/* foto do produto no topo da caixa (yaw: o "alto" da foto aponta para onde a caixa esta virada) */
static void box_top(float cx, float ytop, float cz, float hw, float yaw, int prod)
{
    uint32_t back = prod < PROD_IMG_N ? 0xFFF4F0E6 : PROD[prod].cor;
    r_boxy(cx, ytop, cz, hw, 0.02f, hw, yaw, back);
    if (prod >= PROD_IMG_N) return;
    static Tex t; t.w = PROD_IMG_S; t.h = PROD_IMG_S; t.px = prod_img[prod];
    float c = cosf(yaw), s = sinf(yaw), y = ytop + 0.024f, q = hw * 0.94f;
#define TP(lx, lz) ((V3){ cx + c * (lx) + s * (lz), y, cz - s * (lx) + c * (lz) })
    r_quad_tex(TP(-q, q), TP(q, q), TP(q, -q), TP(-q, -q), &t, 1, 1.0f);
#undef TP
}

static V3 carton_pt(float cx, float cz, float yaw_, float lx, float y, float lz)
{
    float c = cosf(yaw_), sn = sinf(yaw_);
    V3 p = { cx + c * lx + sn * lz, y, cz - sn * lx + c * lz };
    return p;
}

/* Pequenas unidades individuais visiveis dentro da caixa aberta. Cada pacote usa
   a mesma arte do produto da prateleira, mas em escala de reposicao. */
static void carton_item(float cx, float y0, float cz, float yaw_, int prod)
{
    float hw=0.050f, hd=0.045f, h=0.17f;
    uint32_t base=PROD[prod].cor;
    Tex t={0,0,0};
    /* Cada unidade tem silhueta propria: caixa, saco, garrafa ou pacote. */
    switch (prod) {
    case 0: /* leite: caixinha retangular com tampa */
        hw=0.043f; hd=0.043f; h=0.19f; base=0xFF2867C2; t=milk_front[0]; break;
    case 1: /* pao: pacote baixo e largo */
        hw=0.052f; hd=0.045f; h=0.125f; base=0xFFFFB13B; t=(Tex){BREAD_TEX_S,BREAD_TEX_S,bread_tex}; break;
    case 2: /* refrigerante: corpo, gargalo e tampa */
        hw=0.038f; hd=0.038f; h=0.145f; base=0xFFD52D28; break;
    case 3: /* cereal: caixa alta */
        hw=0.047f; hd=0.034f; h=0.19f; base=0xFFFFB820; t=(Tex){CEREAL_TEX_S,CEREAL_TEX_S,cereal_tex}; break;
    case 4: /* ovos: bandeja */
        hw=0.052f; hd=0.045f; h=0.085f; base=0xFFE8D9B8; break;
    case 5: /* suco: garrafa */
        hw=0.039f; hd=0.039f; h=0.19f; base=0xFFFF9418; t=(Tex){JUICE_TEX_W,JUICE_TEX_H,juice_tex}; break;
    case 6: /* macarrao: caixa */
        hw=0.047f; hd=0.034f; h=0.19f; base=0xFF174AAB; t=(Tex){PASTA_TEX_S,PASTA_TEX_S,pasta_tex}; break;
    case 7: /* chocolate: barra achatada */
        hw=0.061f; hd=0.027f; h=0.065f; base=0xFF6B2414; t=(Tex){CHOCO_TEX_W,CHOCO_TEX_H,choco_tex}; break;
    case 8: /* arroz: saco */
        hw=0.052f; hd=0.042f; h=0.15f; base=0xFFF4F0E5; break;
    case 9: /* feijao: pacote */
        hw=0.050f; hd=0.040f; h=0.15f; base=0xFF8A4A2A; break;
    case 10: /* sabao em po: caixa */
        hw=0.050f; hd=0.038f; h=0.17f; base=0xFF36A9D8; break;
    default: /* cafe: pacote */
        hw=0.047f; hd=0.035f; h=0.16f; base=0xFF4A2A18; break;
    }
    r_boxy(cx,y0,cz,hw,h,hd,yaw_,base);
    if (prod==2 || prod==5) {
        /* gargalo e tampa das garrafas */
        float neck=hw*0.48f;
        r_boxy(cx,y0+h,cz,neck,h*0.12f,neck,yaw_,0xFFFFB34A);
        r_boxy(cx,y0+h+h*0.12f,cz,neck*1.08f,h*0.055f,neck*1.08f,yaw_,0xFFFF8A18);
    } else if (prod==0) {
        r_boxy(cx,y0+h,cz,hw*0.48f,h*0.07f,hd*0.48f,yaw_,0xFFF5F5F5);
    }
    if (t.px && t.w>0 && t.h>0) {
        float c=cosf(yaw_), sn=sinf(yaw_);
#define IP(lx,ly,lz) ((V3){cx+c*(lx)+sn*(lz), y0+(ly), cz-sn*(lx)+c*(lz)})
        r_quad_tex(IP(-hw*0.96f,h*0.96f,-hd-0.002f),IP(hw*0.96f,h*0.96f,-hd-0.002f),
                   IP(hw*0.96f,h*0.04f,-hd-0.002f),IP(-hw*0.96f,h*0.04f,-hd-0.002f),&t,1,1.0f);
#undef IP
    }
}

static void draw_carton_contents(float cx,float y0,float cz,float yaw_,int prod)
{
    /* Oito unidades do MESMO produto em duas fileiras de quatro. */
    const float off[8][2]={{-0.125f,-0.105f},{-0.042f,-0.105f},{0.042f,-0.105f},{0.125f,-0.105f},
                           {-0.125f,0.015f},{-0.042f,0.015f},{0.042f,0.015f},{0.125f,0.015f}};
    float c=cosf(yaw_),sn=sinf(yaw_);
    for(int i=0;i<8;i++) {
        float lx=off[i][0],lz=off[i][1];
        carton_item(cx+c*lx+sn*lz,y0+0.025f,cz-sn*lx+c*lz,yaw_,prod);
    }
}

static void draw_open_carton(float cx, float y0, float cz, float yaw_, int prod, float amount)
{
    const float hw = 0.22f, hd = 0.22f, h = 0.34f;
    float top = y0 + h, flap = 0.23f * amount, rise = 0.20f * amount;
    uint32_t kraft = 0xFFB58A55, edge = 0xFF8C633B;
    r_boxy(cx, y0, cz, hw, h, hd, yaw_, kraft);
    /* Faixa impressa identifica a caixa de transporte sem misturar categorias. */
    {
        uint32_t ink = (uint32_t[]){0xFF2867C2,0xFFD98B27,0xFFB52A25,0xFFFFB820,
            0xFF8B6A45,0xFFEA8A18,0xFF174AAB,0xFF6B2414,
            0xFFB8B5A8,0xFF8A4A2A,0xFF36A9D8,0xFF4A2A18}[prod % NPROD];
        V3 a=carton_pt(cx,cz,yaw_,-hw+0.012f, y0+0.07f, hd+0.003f);
        V3 b=carton_pt(cx,cz,yaw_, hw-0.012f, y0+0.07f, hd+0.003f);
        V3 c=carton_pt(cx,cz,yaw_, hw-0.012f, y0+0.27f, hd+0.003f);
        V3 d=carton_pt(cx,cz,yaw_,-hw+0.012f, y0+0.27f, hd+0.003f);
        r_quad(a,b,c,d,ink,0.95f);
    }
    /* fundo e unidades reais do produto aparecem quando as abas comecam a abrir */
    r_boxy(cx, top - 0.012f, cz, 0.185f, 0.012f, 0.185f, yaw_, 0xFF80603E);
    if (amount > 0.01f) draw_carton_contents(cx, y0 + 0.025f, cz, yaw_, prod);
    else box_top(cx, top + 0.004f, cz, 0.17f, yaw_, prod);
    if (amount <= 0.01f) return;
#define Q(a,b,c,d) do { V3 _a=(a),_b=(b),_c=(c),_d=(d); r_quad(_a,_b,_c,_d,kraft,0.92f); r_quad(_d,_c,_b,_a,edge,0.72f); } while(0)
    /* abas laterais articuladas: dobram para fora e para cima */
    Q(carton_pt(cx,cz,yaw_,-hw,top,-hd), carton_pt(cx,cz,yaw_,-hw,top,hd), carton_pt(cx,cz,yaw_,-hw-flap,top+rise,hd), carton_pt(cx,cz,yaw_,-hw-flap,top+rise,-hd));
    Q(carton_pt(cx,cz,yaw_, hw,top, hd), carton_pt(cx,cz,yaw_, hw,top,-hd), carton_pt(cx,cz,yaw_, hw+flap,top+rise,-hd), carton_pt(cx,cz,yaw_, hw+flap,top+rise,hd));
    Q(carton_pt(cx,cz,yaw_,-hw,top,-hd), carton_pt(cx,cz,yaw_, hw,top,-hd), carton_pt(cx,cz,yaw_, hw,top+rise,-hd-flap), carton_pt(cx,cz,yaw_,-hw,top+rise,-hd-flap));
    Q(carton_pt(cx,cz,yaw_, hw,top, hd), carton_pt(cx,cz,yaw_,-hw,top, hd), carton_pt(cx,cz,yaw_,-hw,top+rise, hd+flap), carton_pt(cx,cz,yaw_, hw,top+rise, hd+flap));
#undef Q
}

static void draw_price_digit(float cx, float cy, float z, int digit)
{
    static const unsigned char seg[10] = {
        0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f
    };
    unsigned char m = seg[digit % 10];
    const float w = 0.075f, h = 0.012f, v = 0.050f, th = 0.012f;
    /* a, b, c, d, e, f, g */
    if (m & 0x01) r_box(cx-w, cy+v, z, cx+w, cy+v+th, z+0.012f, 0xFF26313A);
    if (m & 0x02) r_box(cx+w-th, cy, z, cx+w, cy+v, z+0.012f, 0xFF26313A);
    if (m & 0x04) r_box(cx+w-th, cy-v, z, cx+w, cy, z+0.012f, 0xFF26313A);
    if (m & 0x08) r_box(cx-w, cy-v-th, z, cx+w, cy-v, z+0.012f, 0xFF26313A);
    if (m & 0x10) r_box(cx-w, cy-v, z, cx-w+th, cy, z+0.012f, 0xFF26313A);
    if (m & 0x20) r_box(cx-w, cy, z, cx-w+th, cy+v, z+0.012f, 0xFF26313A);
    if (m & 0x40) r_box(cx-w, cy-h/2, z, cx+w, cy+h/2, z+0.012f, 0xFF26313A);
}

static void draw_price_tag(float cx, float cy, float front_z, int price, int editing)
{
    /* Etiqueta branca presa na frente da prateleira, com valor em sete segmentos. */
    r_box(cx-0.48f, cy-0.105f, front_z-0.012f, cx+0.48f, cy+0.105f, front_z+0.018f,
          editing ? 0xFFFFD36A : 0xFFF4F5F2);
    int whole = price / 100, cents = price % 100;
    int d[4] = { (whole / 10) % 10, whole % 10, cents / 10, cents % 10 };
    float start = cx - 0.31f;
    for (int i=0; i<4; i++) {
        draw_price_digit(start + i*0.19f, cy, front_z-0.030f, d[i]);
        if (i==1) r_box(start+0.19f*i+0.085f, cy-0.067f, front_z-0.031f,
                        start+0.19f*i+0.105f, cy-0.047f, front_z-0.018f, 0xFF26313A);
    }
}

static void draw_world(void)
{
    V3 eye = { px, EYE, pz };
    float cy = yaw, cp = pitch;
    if (gs == GS_TITLE) { eye = (V3){ 8.0f, 1.9f, 1.2f }; cy = sinf(tsec * 0.4f) * 0.7f; cp = -0.05f; }
    r_camera(eye, cy, cp);
    r_clear(0xFF8EC8F0);
    /* Cenario externo: calcada, rua asfaltada e bairro ao redor da loja. */
    r_quad((V3){ -40, -0.025f, -0.2f }, (V3){ 56, -0.025f, -0.2f }, (V3){ 56, -0.025f, -40 }, (V3){ -40, -0.025f, -40 }, 0xFF707478, 1.0f);
    /* calcada em frente a fachada */
    r_quad((V3){ -3, 0.005f, -0.25f }, (V3){ 19, 0.005f, -0.25f }, (V3){ 19, 0.005f, -3.2f }, (V3){ -3, 0.005f, -3.2f }, 0xFFB9B8B0, 1.0f);
    for (int sx=-3; sx<19; sx++)
        r_box((float)sx, 0.012f, -3.18f, sx+0.035f, 0.025f, -0.28f, 0xFFA6A59E);
    /* meio-fio e rua */
    r_box(-3.0f, 0.02f, -3.45f, 19.0f, 0.16f, -3.20f, 0xFF8C8D89);
    r_quad((V3){ -40, 0.002f, -3.48f }, (V3){ 56, 0.002f, -3.48f }, (V3){ 56, 0.002f, -12.5f }, (V3){ -40, 0.002f, -12.5f }, 0xFF45494D, 1.0f);
    /* faixas tracejadas da pista */
    for (int sx=-24; sx<40; sx+=5)
        r_box((float)sx, 0.012f, -8.05f, sx+2.4f, 0.022f, -7.92f, 0xFFE8E5D8);
    /* calcada do outro lado da rua */
    r_quad((V3){ -40, 0.006f, -12.6f }, (V3){ 56, 0.006f, -12.6f }, (V3){ 56, 0.006f, -14.0f }, (V3){ -40, 0.006f, -14.0f }, 0xFFB9B8B0, 1.0f);
    /* casas e pequenos comercios do outro lado da rua */
    r_box(-1.0f, 0.0f, -18.2f, 4.2f, 3.4f, -14.2f, 0xFFD8C6A7);
    r_box(-1.25f, 3.25f, -18.45f, 4.45f, 3.75f, -13.95f, 0xFF8D5140);
    r_box(0.0f, 0.75f, -14.12f, 1.25f, 2.35f, -14.02f, 0xFF6B4938);
    r_box(2.2f, 1.45f, -14.10f, 3.25f, 2.35f, -14.01f, 0xFF8ED4E8);
    r_box(7.0f, 0.0f, -18.0f, 11.6f, 3.0f, -14.2f, 0xFFB9C9B2);
    r_box(6.75f, 2.9f, -18.25f, 11.85f, 3.45f, -13.95f, 0xFF555D66);
    r_box(8.0f, 0.65f, -14.10f, 9.15f, 2.15f, -14.00f, 0xFF6C5140);
    r_box(10.0f, 1.2f, -14.10f, 10.95f, 2.15f, -14.00f, 0xFF9BD8E8);
    r_box(14.0f, 0.0f, -18.4f, 19.0f, 3.6f, -14.2f, 0xFFD5B8A8);
    r_box(13.75f, 3.4f, -18.65f, 19.25f, 3.9f, -13.95f, 0xFF3F596F);
    r_box(15.0f, 0.7f, -14.10f, 16.2f, 2.35f, -14.00f, 0xFF6A4938);
    r_box(17.0f, 1.3f, -14.10f, 18.1f, 2.35f, -14.00f, 0xFF9BD8E8);
    /* postes de luz na calcada e arvores */
    for (int i=0; i<3; i++) {
        float lx=1.0f+i*7.0f;
        r_box(lx,0.0f,-3.0f,lx+0.10f,4.1f,-2.9f,0xFF34383B);
        r_box(lx,4.0f,-3.05f,lx+0.85f,4.12f,-2.85f,0xFFFFF1C8);
    }
    r_box(5.0f,0.0f,-13.2f,5.25f,1.8f,-12.95f,0xFF765033);
    r_box(4.35f,1.5f,-13.75f,5.9f,3.2f,-12.45f,0xFF397C43);
    r_box(12.0f,0.0f,-13.2f,12.25f,1.8f,-12.95f,0xFF765033);
    r_box(11.35f,1.5f,-13.75f,12.9f,3.2f,-12.45f,0xFF397C43);
    /* Piso interno continuo em cinza, combinando com o teto. Uma unica
       superficie elimina frestas entre os antigos quadrados do piso. */
    r_quad((V3){ 0, 0.008f, 0 }, (V3){ 16, 0.008f, 0 },
           (V3){ 16, 0.008f, 12 }, (V3){ 0, 0.008f, 12 }, 0xFFBFC2C5, 1.0f);
    /* Soleira nivelada ligando o piso da loja diretamente a calcada/rua. */
    r_quad((V3){ 7, 0.009f, -0.28f }, (V3){ 9, 0.009f, -0.28f },
           (V3){ 9, 0.009f, 0.04f }, (V3){ 7, 0.009f, 0.04f }, 0xFFBFC2C5, 1.0f);
    /* zona de entrega */
    r_quad((V3){ 14.15f, 0.01f, 4.7f }, (V3){ 15.95f, 0.01f, 4.7f }, (V3){ 15.95f, 0.01f, 9.8f }, (V3){ 14.15f, 0.01f, 9.8f }, 0xFFE8C020, 0.95f);
    r_quad((V3){ 13.4f, 0.01f, 9.9f }, (V3){ 14.5f, 0.01f, 9.9f }, (V3){ 14.5f, 0.01f, 11.1f }, (V3){ 13.4f, 0.01f, 11.1f }, 0xFF2A7FD0, 0.95f);
    /* Lixeira grande do lado de fora, em frente a entrada da loja. */
    r_box(7.25f, 0.0f, -3.25f, 8.75f, 1.05f, -1.65f, 0xFF176B32);
    r_box(7.18f, 0.82f, -3.32f, 8.82f, 0.96f, -1.58f, 0xFF0D4F27);
    /* tampa articulada levantada */
    r_box(7.18f, 1.02f, -3.35f, 8.82f, 1.13f, -1.58f, 0xFF238B43);
    r_box(7.25f, 1.12f, -3.30f, 8.75f, 1.20f, -1.65f, 0xFF176B32);
    r_box(7.38f, 0.28f, -1.62f, 8.62f, 0.72f, -1.54f, 0xFF0D4F27);
    /* Fachada comercial: moldura, vitrines, marquise e letreiro.
       A frente fica no plano z=0; os detalhes avancam um pouco para a calcada. */
    /* faixa superior e acabamento do telhado */
    r_box(-0.28f, 2.92f, -0.30f, 16.28f, 3.28f, 0.22f, 0xFF263746);
    r_box(-0.18f, 2.78f, -0.34f, 16.18f, 2.96f, 0.24f, 0xFFF4F0E5);
    r_box(-0.10f, 2.62f, -0.38f, 16.10f, 2.82f, 0.26f, 0xFFCE3333);
    /* letreiro principal sobre a entrada */
    r_box(3.35f, 2.12f, -0.43f, 12.65f, 2.62f, -0.20f, 0xFF174F86);
    r_box(3.48f, 2.18f, -0.455f, 12.52f, 2.24f, -0.19f, 0xFFFFD34F);
    r_box(3.48f, 2.50f, -0.455f, 12.52f, 2.56f, -0.19f, 0xFFFFD34F);
    /* vitrines amplas com vidro azulado e caixilhos */
    r_box(0.62f, 0.48f, -0.29f, 6.55f, 2.28f, -0.17f, 0xFF263746);
    r_box(0.78f, 0.64f, -0.315f, 6.39f, 2.12f, -0.285f, 0xFF72B8CC);
    r_box(0.92f, 0.78f, -0.33f, 6.25f, 1.98f, -0.31f, 0xFF9BD8E8);
    r_box(3.48f, 0.62f, -0.35f, 3.60f, 2.12f, -0.29f, 0xFF31536A);
    r_box(0.72f, 0.48f, -0.35f, 6.45f, 0.60f, -0.22f, 0xFFE8E4D9);
    r_box(9.45f, 0.48f, -0.29f, 15.38f, 2.28f, -0.17f, 0xFF263746);
    r_box(9.61f, 0.64f, -0.315f, 15.22f, 2.12f, -0.285f, 0xFF72B8CC);
    r_box(9.75f, 0.78f, -0.33f, 15.08f, 1.98f, -0.31f, 0xFF9BD8E8);
    r_box(12.35f, 0.62f, -0.35f, 12.47f, 2.12f, -0.29f, 0xFF31536A);
    r_box(9.52f, 0.48f, -0.35f, 15.31f, 0.60f, -0.22f, 0xFFE8E4D9);
    /* pilares da entrada e marquise vermelha */
    r_box(6.72f, 0.0f, -0.42f, 7.02f, 2.72f, -0.12f, 0xFFF4F0E5);
    r_box(8.98f, 0.0f, -0.42f, 9.28f, 2.72f, -0.12f, 0xFFF4F0E5);
    r_box(6.55f, 2.48f, -0.62f, 9.45f, 2.70f, -0.08f, 0xFFCE3333);
    r_box(6.55f, 2.30f, -0.60f, 9.45f, 2.42f, -0.08f, 0xFFFFD34F);
    /* rodape escuro da fachada */
    r_box(0.0f, 0.0f, -0.24f, 7.0f, 0.24f, 0.02f, 0xFF34424C);
    r_box(9.0f, 0.0f, -0.24f, 16.0f, 0.24f, 0.02f, 0xFF34424C);

    /* paredes: amarelo uniforme em todas as faces, inclusive acima da entrada */
    r_box(-0.2f, 0, 0, 0, 3, 12, 0xFFF0C943);
    r_box(16, 0, 0, 16.2f, 3, 12, 0xFFF0C943);
    r_box(0, 0, 12, 16, 3, 12.2f, 0xFFF0C943);
    r_box(0, 0, -0.2f, 7, 3, 0, 0xFFF0C943);
    r_box(9, 0, -0.2f, 16, 3, 0, 0xFFF0C943);
    r_box(7, 2.4f, -0.2f, 9, 3, 0, 0xFFF0C943);
    r_quad((V3){ 0, 3, 0 }, (V3){ 16, 3, 0 }, (V3){ 16, 3, 12 }, (V3){ 0, 3, 12 }, 0xFFD0D3D6, 0.92f);
    /* Luminarias fluorescentes montadas no teto, inspiradas no GLB fornecido.
       O renderer atual nao importa GLB em tempo de execucao; as pecas abaixo
       sao geometria low-poly nativa para aparecerem corretamente no jogo. */
    for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) {
        float lx = 2.65f + i * 3.6f, lz = 1.55f + j * 4.0f;
        /* corpo metalico fino */
        r_box(lx, 2.865f, lz, lx + 1.45f, 2.965f, lz + 0.34f, 0xFFB9BEC4);
        /* difusor branco luminoso */
        r_box(lx + 0.055f, 2.855f, lz + 0.045f, lx + 1.395f, 2.875f, lz + 0.295f, 0xFFFFFBE8);
        /* duas linhas de tubo visiveis */
        r_box(lx + 0.12f, 2.848f, lz + 0.085f, lx + 1.33f, 2.858f, lz + 0.135f, 0xFFFFFFFF);
        r_box(lx + 0.12f, 2.848f, lz + 0.205f, lx + 1.33f, 2.858f, lz + 0.255f, 0xFFFFFFFF);
    }
    /* placa ABERTO / FECHADO */
    r_box(9.1f, 1.35f, 0.0f, 10.1f, 1.85f, 0.08f, is_open ? 0xFF30C040 : 0xFFD03030);
    /* Prateleiras so aparecem depois da compra no computador. */
    if (shelf_license) for (int u = 0; u < 12; u++) if (shelf_placed[u]) {
        float x0 = shelf_x[u], z0 = shelf_z[u];
        r_box(x0, 0, z0 + 0.52f, x0 + 2.4f, 1.95f, z0 + 0.6f, 0xFF8A8F98);
        r_box(x0, 0, z0, x0 + 0.05f, 1.95f, z0 + 0.6f, 0xFF6C727C);
        r_box(x0 + 2.35f, 0, z0, x0 + 2.4f, 1.95f, z0 + 0.6f, 0xFF6C727C);
        r_box(x0, 1.9f, z0, x0 + 2.4f, 1.95f, z0 + 0.6f, 0xFF6C727C);
        for (int t = 0; t < 3; t++) {
            float yb = 0.06f + t * 0.62f;
            r_box(x0 + 0.05f, yb, z0, x0 + 2.35f, yb + 0.06f, z0 + 0.6f, 0xFFB8BCC4);
            r_box(x0 + 0.05f, yb, z0 - 0.02f, x0 + 2.35f, yb + 0.05f, z0, 0xFFFFE070);
            Slot *s = &slot[u * 3 + t];
            if (s->prod >= 0 && s->count > 0)
                draw_price_tag(x0 + 1.2f, yb + 0.10f, z0 - 0.025f, s->price, price_edit_slot == u*3+t);
            for (int k = 0; k < s->count; k++) {
                if (s->prod == 0) {            /* leite: modelo 3D com a arte do produto */
                    milk3d_draw(x0 + 0.2f + k * 0.28f, yb + 0.06f, z0 + 0.2f, 0.0f);
                    continue;
                }
                if (s->prod == 1) {            /* pao: saco 3D com a embalagem enviada */
                    bread3d_draw(x0 + 0.2f + k * 0.28f, yb + 0.06f, z0 + 0.2f, 0.0f);
                    continue;
                }
                if (s->prod == 3) {            /* cereal: caixa 3D com a embalagem enviada */
                    cereal3d_draw(x0 + 0.2f + k * 0.28f, yb + 0.06f, z0 + 0.2f, 0.0f);
                    continue;
                }
                if (s->prod == 5) {            /* suco: garrafa 3D com a embalagem enviada */
                    juice3d_draw(x0 + 0.2f + k * 0.28f, yb + 0.06f, z0 + 0.2f, 0.0f);
                    continue;
                }
                if (s->prod == 6) {            /* macarrao: caixa 3D com a embalagem enviada */
                    pasta3d_draw(x0 + 0.2f + k * 0.28f, yb + 0.06f, z0 + 0.2f, 0.0f);
                    continue;
                }
                if (s->prod == 7) {            /* chocolate: barra 3D com a embalagem enviada */
                    choco3d_draw(x0 + 0.2f + k * 0.28f, yb + 0.06f, z0 + 0.2f, 0.0f);
                    continue;
                }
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
    if (shelf_carried >= 0) {
        uint32_t gc=0xA040FF60;
        r_quad((V3){preview_x,0.025f,preview_z},(V3){preview_x+2.4f,0.025f,preview_z},(V3){preview_x+2.4f,0.025f,preview_z+0.6f},(V3){preview_x,0.025f,preview_z+0.6f},gc,0.88f);
    }
    /* caixas empacotadas de prateleira no chao */
    for (int u=0; u<12; u++) if (shelf_package_on[u]) {
        float x=shelf_package_x[u], z=shelf_package_z[u];
        r_box(x,0.02f,z,x+0.9f,0.48f,z+0.5f,0xFFB58A54);
        r_box(x+0.42f,0.48f,z,x+0.48f,0.50f,z+0.5f,0xFFE5C28A);
    }
    /* caixas no chao */
    for (int i = 0; i < MAXBOX; i++)
        if (box[i].on && i != carry) {
            draw_open_carton(box[i].x, box[i].y, box[i].z, box[i].yaw, box[i].prod, 0.0f);
        }
    for (int i = 0; i < MAXCUST; i++) if (cust[i].on) draw_person(&cust[i]);
    if (remote_player_valid && gs != GS_TITLE && !avatares_remoto_pronto()) draw_jogador2_billboard(&remote_player);
    if (shelf_carried >= 0 && gs != GS_TITLE) {
        float bx=px+sinf(yaw)*0.75f+cosf(yaw)*0.32f, bz=pz+cosf(yaw)*0.75f-sinf(yaw)*0.32f;
        r_box(bx-0.22f,0.82f,bz-0.16f,bx+0.22f,1.25f,bz+0.16f,0xFFB58A54);
        r_box(bx-0.03f,1.25f,bz-0.16f,bx+0.03f,1.27f,bz+0.16f,0xFFE5C28A);
    }
    /* caixa na mao */
    if (carry >= 0 && gs != GS_TITLE) {
        /* Caixa carregada fica um pouco mais alta e mais perto do campo de
           visao; aberta por completo para que o interior seja visivel ao olhar
           de cima, sem as abas atravessarem a camera. */
        float bx = px + sinf(yaw) * 0.68f + cosf(yaw) * 0.22f;
        float bz = pz + cosf(yaw) * 0.68f - sinf(yaw) * 0.22f;
        draw_open_carton(bx, 1.16f, bz, yaw, box[carry].prod, 1.0f);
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
    if (shelf_carried >= 0) { text_c(640,y,1,0xFF8DFF8D,"Caixa de prateleira na mao - area verde indica a posicao"); text_c(640,y+24,1,0xFFC0C0C0,"[LB] Esquerda   [RB] Direita   [A] Montar   [B] Soltar"); }
    else if (aim_k == IK_SHELF_PACKAGE) { text_c(640,y,1,0xFFFFFFFF,"Caixa de prateleira"); text_c(640,y+24,1,0xFFC0C0C0,"[A] Pegar caixa"); }
    else if (aim_k == IK_SHELF) { text_c(640,y,1,0xFFFFFFFF,"Prateleira"); text_c(640,y+24,1,0xFFC0C0C0,"[X] Retirar e empacotar"); }
    else if (aim_k == IK_PRICE) {
        Slot *s = &slot[aim_i];
        if (s->prod >= 0 && s->count > 0) {
            snprintf(b, sizeof b, "ETIQUETA: %s  |  PRECO %s", PROD[s->prod].nome, rs(s->price));
            text_c(640, y, 1, 0xFFFFFFFF, b);
            if (price_edit_slot == aim_i)
                text_c(640, y+24, 1, 0xFFFFD36A, "ALTERANDO: esquerda/direita 10 centavos  |  [A] ou [B] confirmar");
            else
                text_c(640, y+24, 1, 0xFFC0C0C0, "[A] Alterar preco da etiqueta");
        } else {
            text_c(640, y, 1, 0xFFFFFFFF, "Etiqueta de preco vazia");
            text_c(640, y+24, 1, 0xFFC0C0C0, "Abasteca este nivel primeiro");
        }
    } else if (aim_k == IK_SLOT) {
        Slot *s = &slot[aim_i];
        if (s->prod >= 0 && s->count > 0) {
            snprintf(b, sizeof b, "%s  x%d/%d   Preco %s   (mercado %s)", PROD[s->prod].nome, s->count, TIER_MAX, rs(s->price), rs(PROD[s->prod].mercado));
            text_c(640, y, 1, 0xFFFFFFFF, b);
            text_c(640, y + 24, 1, 0xFFC0C0C0, carry >= 0 ? "[A] Colocar item" : "<  >  mudar preco");
        } else {
            text_c(640, y, 1, 0xFFFFFFFF, "Prateleira vazia");
            text_c(640, y + 24, 1, 0xFFC0C0C0, carry >= 0 ? "[A] Colocar item" : "Pegue uma caixa para abastecer");
        }
    } else if (aim_k == IK_BOX) {
        snprintf(b, sizeof b, "Caixa de %s (%d itens)", PROD[box[aim_i].prod].nome, box[aim_i].n);
        text_c(640, y, 1, 0xFFFFFFFF, b);
        text_c(640, y + 24, 1, 0xFFC0C0C0, carry >= 0 ? "Solte a caixa atual primeiro (B)" : "[A] Pegar caixa");
    } else if (aim_k == IK_TERM) {
        text_c(640, y, 1, 0xFFFFFFFF, "Computador de pedidos");
        text_c(640, y + 24, 1, 0xFFC0C0C0, "[A] Comprar produtos");
    } else if (aim_k == IK_SIGN) {
        text_c(640, y, 1, 0xFFFFFFFF, is_open ? "A: FECHAR a loja" : "A: ABRIR a loja");
    } else if (aim_k == IK_TRASH) {
        text_c(640, y, 1, 0xFFFFFFFF, "Lixeira externa");
        text_c(640, y + 24, 1, 0xFFC0C0C0, carry >= 0 ? "A: jogar caixa fora" : "Pegue uma caixa para descartar");
    } else if (aim_k == IK_COUNTER) {
        Cust *c = served_customer();
        if (c) {
            snprintf(b, sizeof b, "A: passar item no caixa (%d/%d)   Total: %s", c->scanned, c->cn, rs(c->total));
            text_c(640, y, 1, 0xFFFFFFFF, b);
            text_c(640, y + 24, 1, 0xFFC0C0C0, "A: passar um item por vez");
        } else text_c(640, y, 1, 0xFFC0C0C0, "Caixa registradora (sem cliente)");
    }
    if (carry >= 0) {
        snprintf(b, sizeof b, "Carregando: %s (%d)   B: soltar", PROD[box[carry].prod].nome, box[carry].n);
        plat_text(28, 690, 1, 0xFFFFE070, b);
    }
    if (msg_t > 0) text_c(640, 560, 1, 0xFFFFFF80, msg);
}

static uint32_t col_dim(uint32_t c, int dim)
{
    uint32_t r = (c >> 16 & 255) * (uint32_t)dim >> 8, g = (c >> 8 & 255) * (uint32_t)dim >> 8, b = (c & 255) * (uint32_t)dim >> 8;
    return 0xFF000000u | (r > 255 ? 255 : r) << 16 | (g > 255 ? 255 : g) << 8 | (b > 255 ? 255 : b);
}

/* produtos sem foto: pacote simples na cor do produto (area de 128x128 virtuais) */
static void draw_icon(int prod, int x, int y, int dim)
{
    uint32_t c = PROD[prod].cor;
    if (prod >= 12) {
        r_rect(x + 42, y + 36, 42, 42, col_dim(c, dim));
        r_rect(x + 48, y + 28, 30, 12, col_dim(c, dim));
        r_rect(x + 60, y + 20, 8, 12, col_dim(0xFF477A36, dim));
        r_rect(x + 70, y + 22, 18, 8, col_dim(0xFF63A847, dim));
        r_rect(x + 48, y + 80, 30, 6, col_dim(0xFF000000, dim / 3));
        return;
    }
    r_rect(x + 30, y + 22, 68, 90, col_dim(c, dim * 3 / 4));
    r_rect(x + 30, y + 22, 68, 16, col_dim(c, dim));
    r_rect(x + 38, y + 56, 52, 34, col_dim(0xFFF4F4F4, dim));
    r_rect(x + 46, y + 64, 36, 18, col_dim(c, dim));
}

static void draw_frame(int x, int y, int w, int h, int t, uint32_t c)
{
    r_rect(x, y, w, t, c); r_rect(x, y + h - t, w, t, c);
    r_rect(x, y, t, h, c); r_rect(x + w - t, y, t, h, c);
}

static void text_r(int rx, int y, int sc, uint32_t col, const char *s)
{
    plat_text(rx - (int)strlen(s) * 10 * sc, y, sc, col, s);
}

/* carrinho de compras desenhado com retangulos (icone do titulo) */
static void draw_cart_icon(int x, int y, uint32_t c)
{
    r_rect(x, y + 4, 14, 4, c);
    r_rect(x + 12, y + 4, 4, 8, c);
    r_rect(x + 14, y + 12, 36, 4, c);
    r_rect(x + 18, y + 16, 28, 4, c);
    r_rect(x + 20, y + 20, 24, 4, c);
    r_rect(x + 46, y + 4, 4, 12, c);
    r_rect(x + 22, y + 30, 8, 8, c); r_rect(x + 38, y + 30, 8, 8, c);
}

/* tela de compras (estilo loja): cartoes de produtos a esquerda, carrinho a direita */
static void draw_term(void)
{
    char b[160];
    int n = unlocked(), total = 0, ncart = 0;
    for (int i = 0; i < NPROD; i++) { total += cart_n[i] * PROD[i].custo * BOX_ITEMS; ncart += cart_n[i] > 0; }

    r_rect(0, 0, 1280, 720, 0xB0000000);                       /* escurece a loja ao fundo */
    r_rect(24, 14, 1232, 692, 0xFF0A0F18);                     /* moldura do monitor */
    r_rect(34, 22, 1212, 676, 0xFF0B1B3A);                     /* tela */
    r_rect(34, 22, 1212, 62, 0xFF0F4FB8);                      /* barra azul do titulo */
    r_rect(34, 82, 1212, 3, 0xFF2F7BEF);
    draw_cart_icon(56, 34, 0xFFFFFFFF);
    plat_text(124, 36, 3, 0xFFFFFFFF, term_tab == 1 ? "LICENCAS" : term_tab == 2 ? "MOVEIS" : term_tab == 3 ? "LOJA" : "COMPRAS");
    r_rect(1184, 32, 50, 44, 0xFFE02828);                      /* botao fechar (B) */
    plat_text(1196, 42, 2, 0xFFFFFFFF, "B");

    {
        static const char *const tab_nome[4] = { "Compras", "Licencas", "Moveis", "Loja" };
        for (int t = 0; t < 4; t++) {
            int tx = 54 + t * 204;
            r_rect(tx, 94, 194, 38, t == term_tab ? 0xFF1E88FF : 0xFF182C50);
            draw_frame(tx, 94, 194, 38, 2, t == term_tab ? 0xFF7CC0FF : 0xFF2A4A80);
            text_c(tx + 97, 103, 1, t == term_tab ? 0xFFFFFFFF : 0xFFB0C8E0, tab_nome[t]);
        }
    }
    if (term_tab == 1) {
        const int lx[3] = { 54, 444, 834 };
        const int owned[3] = { fruit_license, fridge_license, equipment_license };
        const char *titles[3] = { "LICENCA 1 - HORTIFRUTI", "LICENCA 2 - GELADEIRA", "LICENCA 3 - EQUIPAMENTOS" };
        const char *line1[3] = { "8 frutas para vender", "Geladeira com 3 portas", "Prateleira dupla" };
        const char *line2[3] = { "Maca, laranja, pera, limao", "Refrigerador e vidro", "Carrinho de compras" };
        const char *line3[3] = { "Kiwi, abacate, manga, banana", "Arquivo GLB incluido", "Arquivo GLB incluido" };
        const char *cost[3] = { "R$ 150,00", "R$ 250,00", "R$ 350,00" };
        const char *req[3] = { "Requisito: nivel 2", "Requisito: nivel 3", "Requisito: nivel 4" };
        text_c(643, 166, 2, 0xFFFFFFFF, "LICENCAS DA LOJA - SETAS ESQ/DIR PARA SELECIONAR");
        for (int i = 0; i < 3; i++) {
            int x = lx[i], selected = term_sel == i;
            r_rect(x, 220, 360, 300, owned[i] ? 0xFF123D32 : 0xFF152C4C);
            draw_frame(x, 220, 360, 300, selected ? 4 : 2,
                       owned[i] ? 0xFF42C879 : selected ? 0xFFFFD36A : 0xFF4A8BE0);
            text_c(x + 180, 244, 1, 0xFFFFFFFF, titles[i]);
            text_c(x + 180, 292, 1, 0xFFE7F2FF, line1[i]);
            text_c(x + 180, 322, 1, 0xFFE7F2FF, line2[i]);
            text_c(x + 180, 350, 1, 0xFFE7F2FF, line3[i]);
            text_c(x + 180, 402, 1, 0xFFFFFFFF, owned[i] ? "STATUS: COMPRADA" : "DISPONIVEL PARA COMPRA");
            text_c(x + 180, 444, 1, owned[i] ? 0xFF71E59B : 0xFFFFD36A,
                   owned[i] ? "LIBERADA" : cost[i]);
            text_c(x + 180, 480, 1, 0xFFB8CBE0, req[i]);
            if (selected) text_c(x + 180, 504, 1, 0xFFFFE070, owned[i] ? "JA DESBLOQUEADA" : "APERTE A PARA COMPRAR");
        }
    } else if (term_tab == 2) {
        r_rect(54, 142, 1178, 482, 0xFF0A1E44);
        draw_frame(54, 142, 1178, 482, 3, 0xFF2F7BEF);
        text_c(643, 166, 2, 0xFFFFFFFF, "MOVEIS E EQUIPAMENTOS");
        text_c(643, 210, 1, 0xFFE7F2FF, shelf_license ? "PRATELEIRAS: COMPRADAS E INSTALADAS" : "PRATELEIRAS: 12 modulos para a loja");
        text_c(643, 246, 1, shelf_license ? 0xFF71E59B : 0xFFFFD36A, shelf_license ? "STATUS: DISPONIVEIS NA LOJA" : "PRECO: R$ 200,00 - APERTE A PARA COMPRAR");
        text_c(643, 286, 1, 0xFFE7F2FF, "HORTIFRUTI: expositor e caixas de madeira (pacote anterior)");
        text_c(643, 266, 1, 0xFFE7F2FF, fridge_license ? "GELADEIRA: LIBERADA" : "GELADEIRA: bloqueada - Licenca 2");
        text_c(643, 304, 1, 0xFFE7F2FF, equipment_license ? "PRATELEIRA DUPLA: LIBERADA" : "PRATELEIRA DUPLA: bloqueada - Licenca 3");
        text_c(643, 342, 1, 0xFFE7F2FF, equipment_license ? "CARRINHO DE COMPRAS: LIBERADO" : "CARRINHO DE COMPRAS: bloqueado - Licenca 3");
        text_c(643, 404, 1, 0xFF91A8C2, "Os modelos GLB originais estao em assets/licencas.");
        text_c(643, 454, 1, 0xFFFFD36A, "Use A para comprar as prateleiras. B para voltar.");
    } else if (term_tab == 3) {
        r_rect(54, 142, 1178, 482, 0xFF0A1E44);
        draw_frame(54, 142, 1178, 482, 3, 0xFF2F7BEF);
        text_c(643, 340, 2, 0xFFFFFFFF, "LOJA");
        text_c(643, 396, 1, 0xFF9DB6D8, "Novas opcoes em breve");
    } else {
        const int GX = 54, GY = 142, CW = 180, CH = 90, GAP = 12, ROWGAP = 6;
        for (int i = 0; i < NSHOP; i++) {
            int col = i % 4, row = i / 4, ok = i < n, sel = ok && i == term_sel;
            int cx = GX + col * (CW + GAP), cy = GY + row * (CH + ROWGAP);
            r_rect(cx, cy, CW, CH, sel ? 0xFF1A3E78 : ok ? 0xFF102A52 : 0xFF0D1A30);
            draw_frame(cx, cy, CW, CH, sel ? 3 : 1, sel ? 0xFFFFE070 : ok ? 0xFF2A5AA0 : 0xFF1A2A44);
            if (i < PROD_IMG_N) r_blit_scaled(prod_img[i], PROD_IMG_S, PROD_IMG_S, cx + 2, cy + 3, 52, 52, ok ? 256 : 60);
            else draw_icon(i, cx - 22, cy - 12, ok ? 256 : 60);
            plat_text(cx + 76, cy + 7, 1, ok ? 0xFFFFFFFF : 0xFF707880, PROD[i].nome);
            if (ok) {
                snprintf(b, sizeof b, "%s", rs(PROD[i].custo * BOX_ITEMS));
                plat_text(cx + 76, cy + 28, 1, 0xFFDCE9F8, b);
                snprintf(b, sizeof b, "x%d", cart_n[i]);
                plat_text(cx + 76, cy + 49, 1, 0xFFFFFFFF, b);
                plat_text(cx + 120, cy + 49, 1, 0xFF9DB6D8, "A +");
                plat_text(cx + 150, cy + 49, 1, 0xFF9DB6D8, "X -");
            } else {
                snprintf(b, sizeof b, "Nivel %d", level_need(i < 12 ? i : 11));
                plat_text(cx + 76, cy + 49, 1, 0xFF8090A0, i >= 12 ? "Licenca 1" : b);
            }
        }
    }
    if (term_tab != 0) {
        r_rect(34, 640, 1212, 3, 0xFF1A3A70);
        r_rect(56, 656, 44, 28, 0xFF30B040); r_rect(62, 662, 32, 16, 0xFF68E070);
        plat_text(112, 656, 2, 0xFFFFFFFF, rs(money));
        snprintf(b, sizeof b, "Dia %d   %02d:%02d", day, (int)clock_min / 60, (int)clock_min % 60);
        text_r(1222, 656, 2, 0xFFFFFFFF, b);
        return;
    }

    /* painel do carrinho */
    const int PX = 836, PY = 142, PW = 396, PH = 482;
    r_rect(PX, PY, PW, PH, 0xFF0A1E44);
    draw_frame(PX, PY, PW, PH, 3, 0xFF2F7BEF);
    r_rect(PX + 3, PY + 3, PW - 6, 52, 0xFF123F86);
    draw_cart_icon(PX + 14, PY + 10, 0xFFFFFFFF);
    plat_text(PX + 76, PY + 16, 1, 0xFFFFFFFF, "Carrinho de Compras");
    int ly = PY + 66, shown = 0;
    for (int i = 0; i < NPROD; i++) {
        if (cart_n[i] <= 0) continue;
        if (i < PROD_IMG_N) r_blit_scaled(prod_img[i], PROD_IMG_S, PROD_IMG_S, PX + 14, ly, 28, 28, 256);
        else r_rect(PX + 16, ly + 2, 24, 24, PROD[i].cor);
        plat_text(PX + 52, ly + 4, 1, 0xFFFFFFFF, PROD[i].nome);
        snprintf(b, sizeof b, "x%d", cart_n[i]);
        plat_text(PX + 196, ly + 4, 1, 0xFFFFFFFF, b);
        text_r(PX + PW - 14, ly + 4, 1, 0xFFFFFFFF, rs(cart_n[i] * PROD[i].custo * BOX_ITEMS));
        ly += 32; shown++;
    }
    if (!shown) text_c(PX + PW / 2, PY + 200, 1, 0xFF7088A8, "Carrinho vazio");
    r_rect(PX + 14, PY + PH - 150, PW - 28, 3, 0xFFFFFFFF);
    plat_text(PX + 14, PY + PH - 134, 2, 0xFFFFFFFF, "Total:");
    text_r(PX + PW - 14, PY + PH - 134, 2, total > money ? 0xFFFF7070 : 0xFFFFFFFF, rs(total));
    r_rect(PX + 14, PY + PH - 84, PW - 28, 60, ncart ? 0xFF22C020 : 0xFF2A6A2A);
    text_c(PX + PW / 2, PY + PH - 66, 1, 0xFFFFFFFF, "Confirmar Pedido  (Y)");

    /* rodape: dinheiro e hora */
    r_rect(34, 640, 1212, 3, 0xFF1A3A70);
    r_rect(56, 656, 44, 28, 0xFF30B040); r_rect(62, 662, 32, 16, 0xFF68E070);
    snprintf(b, sizeof b, "%s", rs(money));
    plat_text(112, 656, 2, 0xFFFFFFFF, b);
    snprintf(b, sizeof b, "Dia %d   %02d:%02d", day, (int)clock_min / 60, (int)clock_min % 60);
    text_r(1222, 656, 2, 0xFFFFFFFF, b);
    if (msg_t > 0) text_c(PX + PW / 2, PY + PH + 8, 1, 0xFFFFFF80, msg);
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
        text_c(640, 380, 1, 0xFFC0C0C0, "Troco correto calculado automaticamente");
        text_c(640, 410, 1, 0xFFC0C0C0, "Cima/Baixo: +/- R$ 1,00  Esq/Dir: +/- R$ 0,10");
        text_c(640, 440, 1, 0xFFFFFF80, "A: confirmar somente quando o troco estiver correto");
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
    if (gs == GS_MAPS) {
        r_rect(0,0,1280,720,0xFF101B2B);
        r_rect(250,95,780,530,0xF0182B43);
        draw_frame(250,95,780,530,4,0xFF4A8BE0);
        text_c(640,135,2,0xFFFFD36A,"MINHAS LOJAS");
        const char *opts[2] = { "CRIAR NOVA LOJA", "ENTRAR NA MINHA LOJA" };
        for (int i=0;i<2;i++) {
            int y=245+i*125; r_rect(340,y,600,88,i==maps_sel?0xFF315B86:0xFF20364F);
            draw_frame(340,y,600,88,i==maps_sel?4:2,i==maps_sel?0xFFFFD36A:0xFF52769B);
            text_c(640,y+25,2,0xFFFFFFFF,opts[i]);
        }
        text_c(640,555,1,0xFFC6D6E8,"A: selecionar     B: voltar");
        if(msg_t>0) text_c(640,610,1,0xFFFFFF80,msg);
        return;
    }
    if (gs == GS_TITLE) {
        static const int BTN[4][4] = { { 423, 285, 438, 95 }, { 429, 396, 427, 90 }, { 429, 501, 427, 84 }, { 429, 597, 427, 84 } };
        memcpy(r_fb, lobby_img, sizeof lobby_img);
        const int *k = BTN[menu_sel];
        uint32_t al = (uint32_t)(190.0f + 65.0f * sinf(tsec * 6.0f));
        uint32_t cb = al << 24 | 0x00FFE070;
        r_rect(k[0], k[1], k[2], k[3], 0x38FFFFFF);
        r_rect(k[0] - 6, k[1] - 6, k[2] + 12, 6, cb);
        r_rect(k[0] - 6, k[1] + k[3], k[2] + 12, 6, cb);
        r_rect(k[0] - 6, k[1], 6, k[3], cb);
        r_rect(k[0] + k[2], k[1], 6, k[3], cb);
        r_rect(0, 692, 1280, 28, 0xA0000000);
        text_c(640, 696, 1, 0xFFFFFFFF, "Cima/Baixo: escolher     A: selecionar");
        if (msg_t > 0) text_c(640, 650, 1, 0xFFFFFF80, msg);
        return;
    }
    if (gs != GS_TERM && gs != GS_CONTROLS && gs != GS_SETTINGS) draw_hud();
    if (gs == GS_PAUSE) {
        static const char *opts[4] = { "AMIGOS", "ONLINE", "SALVAR JOGO", "SAIR PARA O MENU PRINCIPAL" };
        r_rect(0,0,1280,720,0x99000000);
        r_rect(300,85,680,550,0xF0182B43);
        draw_frame(300,85,680,550,4,0xFFFFD36A);
        text_c(640,120,2,0xFFFFD36A,"PAUSADO");
        for (int i=0;i<4;i++) {
            int y=205+i*92;
            r_rect(365,y,550,66,i==pause_sel?0xFF416F99:0xFF243B55);
            draw_frame(365,y,550,66,i==pause_sel?4:2,i==pause_sel?0xFFFFD36A:0xFF52769B);
            text_c(640,y+20,1,0xFFFFFFFF,opts[i]);
        }
        text_c(640,590,1,0xFFC6D6E8,"A: selecionar    B/START: voltar ao jogo");
        return;
    }
    if (gs == GS_FRIENDS) {
        char linha[128];
        r_rect(0,0,1280,720,0x99000000);
        r_rect(180,55,920,620,0xF0182B43);
        draw_frame(180,55,920,620,4,0xFF4A8BE0);
        text_c(640,82,2,0xFFFFD36A,"AMIGOS DO SUPERMARKET360");
        if (friend_mode == 0 || friend_mode == 2) {
            text_c(640,170,1,0xFFFFFFFF,friend_mode==0?"CRIE SEU APELIDO ONLINE":"ADICIONAR AMIGO PELO APELIDO");
            snprintf(linha,sizeof linha,"Apelido: %s_",friend_input); text_c(640,265,2,0xFFFFD36A,linha);
            text_c(640,345,1,0xFFC6D6E8,"Cima/Baixo: escolher letra | A: adicionar letra | X: apagar");
            text_c(640,390,1,0xFFC6D6E8,"Y: confirmar | B: voltar");
        } else if (friend_mode == 5) {
            text_c(640,200,1,0xFFFF8080,friend_msg);
            text_c(640,290,1,0xFFFFFFFF,"Coloque amigos_server.txt na pasta do jogo.");
            text_c(640,340,1,0xFFC6D6E8,"Conteudo: endereco-do-servidor:porta");
        } else if (friend_mode == 1) {
            snprintf(linha,sizeof linha,"Perfil: %s",friend_nome); text_c(640,130,1,0xFFFFD36A,linha);
            text_c(640,180,1,0xFFFFFFFF,"A: convidar selecionado | X: adicionar | Y: atualizar");
            text_c(640,215,1,0xFFC6D6E8,"LB: pedidos recebidos | RB: convites recebidos");
            for(int i=0;i<friend_count && i<8;i++){
                int y=260+i*38; r_rect(300,y-5,680,32,i==friend_sel?0xFF416F99:0x70243B55);
                snprintf(linha,sizeof linha,"%.20s   [%s]",friend_list[i].nome,friend_list[i].online?"ONLINE":"OFFLINE");
                text_c(640,y,1,friend_list[i].online?0xFF80E0A0:0xFFB0B8C4,linha);
            }
            if(!friend_count) text_c(640,315,1,0xFFC6D6E8,"Sua lista esta vazia. Use X para adicionar um amigo.");
        } else if (friend_mode == 3) {
            text_c(640,160,1,0xFFFFFFFF,"PEDIDOS DE AMIZADE");
            for(int i=0;i<friend_request_count && i<8;i++){ snprintf(linha,sizeof linha,"%s",friend_requests[i].nome); text_c(640,240+i*45,1,i==friend_sel?0xFFFFD36A:0xFFFFFFFF,linha); }
            if(!friend_request_count) text_c(640,280,1,0xFFC6D6E8,"Nenhum pedido recebido.");
            text_c(640,560,1,0xFFC6D6E8,"A: aceitar | X: recusar | Y: atualizar");
        } else if (friend_mode == 4) {
            text_c(640,160,1,0xFFFFFFFF,"CONVITES PARA JOGAR");
            for(int i=0;i<friend_invite_count && i<8;i++){ snprintf(linha,sizeof linha,"%s - sala %06u",friend_invites[i].nome,friend_invite_codes[i]); text_c(640,240+i*45,1,i==friend_sel?0xFFFFD36A:0xFFFFFFFF,linha); }
            if(!friend_invite_count) text_c(640,280,1,0xFFC6D6E8,"Nenhum convite recebido.");
            text_c(640,560,1,0xFFC6D6E8,"A: entrar na sala | X: remover convite");
        }
        text_c(640,610,1,0xFFFFD36A,friend_msg);
        text_c(640,650,1,0xFFC6D6E8,"B/START: voltar");
        return;
    }
    if (gs == GS_ONLINE) {
        char linha[128];
        r_rect(0,0,1280,720,0x99000000);
        r_rect(220,75,840,570,0xF0182B43);
        draw_frame(220,75,840,570,4,0xFF4A8BE0);
        text_c(640,112,2,0xFFFFD36A,"ONLINE COM AMIGOS");
        if (online_editing_code) {
            text_c(640,190,1,0xFFFFFFFF,"DIGITE O CODIGO DE 6 NUMEROS");
            snprintf(linha, sizeof linha, "%c %c %c %c %c %c", online_code[0], online_code[1], online_code[2], online_code[3], online_code[4], online_code[5]);
            text_c(640,275,3,0xFFFFD36A,linha);
            snprintf(linha, sizeof linha, "Posicao: %d   Numero selecionado: %c", online_digit + 1, online_code[online_digit]);
            text_c(640,350,1,0xFFFFFFFF,linha);
            text_c(640,420,1,0xFFC6D6E8,"Esquerda/Direita: posicao | Cima/Baixo: numero");
            text_c(640,470,1,0xFFC6D6E8,"A: conectar | B: cancelar");
        } else {
            static const char *opcoes[3] = { "CRIAR SALA E CONVIDAR AMIGO", "ENTRAR COM CODIGO", "VOLTAR" };
            for (int i=0;i<3;i++) {
                int y=190+i*82;
                r_rect(310,y,660,58,i==online_sel?0xFF416F99:0xFF243B55);
                draw_frame(310,y,660,58,i==online_sel?3:1,i==online_sel?0xFFFFD36A:0xFF52769B);
                text_c(640,y+17,1,0xFFFFFFFF,opcoes[i]);
            }
            snprintf(linha, sizeof linha, "Codigo da sua sala: %s", online_code);
            text_c(640,455,1,0xFFFFD36A,linha);
            if (rede_estado() == R_ESPERANDO && !rede_servidor_ok()) text_c(640,490,1,0xFFFFFFFF,"Conectando ao servidor online...");
            else if (rede_estado() == R_ESPERANDO) text_c(640,490,1,0xFFFFFFFF,"Sala pronta. Aguardando seu amigo entrar...");
            else if (rede_estado() == R_BUSCANDO || rede_estado() == R_ENTRANDO) text_c(640,490,1,0xFFFFFFFF,"Procurando sala do amigo...");
            else if (rede_estado() == R_JOGANDO) text_c(640,490,1,0xFF80E0A0,"Conectado! Entrando na loja...");
            else if (rede_estado() == R_ERRO) text_c(640,490,1,0xFFFF8080,"Falha na conexao. Cancele e tente novamente.");
            text_c(640,545,1,0xFFC6D6E8,"A: confirmar | B: voltar | Compartilhe o codigo com seu amigo");
        }
        text_c(640,615,1,0xFFC6D6E8,online_msg);
        return;
    }
    if (gs == GS_CONTROLS) {
        r_rect(250,130,780,470,0xEE101D30);
        text_c(640,160,2,0xFFFFFFFF,"CONFIGURACOES - CONTROLES");
        text_c(640,235,1,0xFFFFFFFF,"A  Confirmar / interagir");
        text_c(640,275,1,0xFFFFFFFF,"B  Guardar caixa / cancelar posicionamento");
        text_c(640,315,1,0xFFFFFFFF,"X  Retirar prateleira (empacota automaticamente)");
        text_c(640,355,1,0xFFFFFFFF,"A  Pegar caixa empacotada / montar prateleira");
        text_c(640,395,1,0xFFFFFFFF,"B  Soltar caixa empacotada no chao");
        text_c(640,435,1,0xFFFFFFFF,"START  Abrir menu de pausa");
        text_c(640,520,1,0xFFFFD36A,controls_return_settings ? "B ou START: voltar as configuracoes" : "B ou START: voltar ao jogo");
    }
    if (gs == GS_SETTINGS) {
        char b[96];
        r_rect(270,105,740,530,0xF0102030);
        text_c(640,135,2,0xFFFFD36A,"CONFIGURACOES");
        r_rect(350,190 + settings_sel * 105,580,72,0x7050A0D0);
        snprintf(b,sizeof b,"Sensibilidade da camera: %.2fx",look_sensitivity);
        text_c(640,215,1,0xFFFFFFFF,b);
        text_c(640,245,1,0xFFC0C0C0,"Esquerda/Direita: diminuir/aumentar");
        snprintf(b,sizeof b,"Inverter camera vertical: %s",invert_look_y ? "SIM" : "NAO");
        text_c(640,320,1,0xFFFFFFFF,b);
        text_c(640,350,1,0xFFC0C0C0,"Esquerda/Direita ou A: alternar");
        text_c(640,425,1,0xFFFFFFFF,"Controles do Xbox 360");
        text_c(640,455,1,0xFFC0C0C0,"A: abrir lista de comandos");
        text_c(640,510,1,0xFFFFD36A,"Cima/Baixo: selecionar   A: abrir   B: voltar");
    }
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
void game_test_fill(int prod) { for (int i = 0; i < NSLOT; i++) { slot[i].prod = prod; slot[i].count = TIER_MAX; slot[i].price = PROD[prod].mercado; } }
void game_test_cheat_clock(float m) { clock_min = m; }
void game_test_term(int lv) { level = lv; gs = GS_TERM; term_sel = 4; term_tab = 0; }
#endif

int game_camera(float *x, float *y, float *z, float *yw, float *pt)
{
    if (gs == GS_TITLE) return 0;
    *x = px; *y = EYE; *z = pz; *yw = yaw; *pt = pitch;
    return 1;
}

int game_remote(float *x, float *z, float *face)
{
    if (!remote_player_valid || gs == GS_TITLE) return 0;
    *x = remote_player.x; *z = remote_player.z; *face = remote_player.face;
    return 1;
}
