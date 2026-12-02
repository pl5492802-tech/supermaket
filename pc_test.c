/* Teste no PC (sem console): simula uma partida com um "robo" e grava capturas PPM. Uso: make -C tools */
#include "game.h"
#include "render.h"
#include <stdio.h>
#include <string.h>

void game_test_teleport(float x, float z, float yw, float pt);
void game_test_info(int *g, int *m, int *sv, int *car, int *due, int *chg, int *srv, int *card);
int game_test_slotcount(int s);
void game_test_cheat_clock(float m);
void game_test_lineup(void);
void game_test_term(int lv);

static FILE *tl;
void plat_text(int x, int y, int scale, uint32_t argb, const char *s) { if (tl) fprintf(tl, "[%d,%d,x%d] %s\n", x, y, scale, s); }

static void shot(const char *name)
{
    r_clear(0);
    game_draw();
    FILE *f = fopen(name, "wb");
    fprintf(f, "P6\n%d %d\n255\n", RW, RH);
    for (int i = 0; i < RW * RH; i++) { unsigned c = r_fb[i]; fputc(c >> 16 & 255, f); fputc(c >> 8 & 255, f); fputc(c & 255, f); }
    fclose(f);
}

static void frame(int held, float dt, const char *snap)
{
    PadIn in = { held, 0, 0, 0, 0, 0 };
    game_update(&in, dt);
    char tn[160]; if (snap) snprintf(tn, sizeof tn, "%s.txt", snap); tl = snap ? fopen(tn, "w") : NULL;
    if (snap) { game_draw(); shot(snap); fclose(tl); tl = NULL; }
}

int main(void)
{
    const float dt = 1.0f / 30.0f;
    game_init();
    remove("/tmp/text.log");
    frame(0, dt, "/tmp/s0_title.ppm");
    frame(K_DOWN, dt, NULL); frame(0, dt, NULL); frame(K_DOWN, dt, "/tmp/p_menu2.ppm"); frame(0, dt, NULL); frame(K_UP, dt, NULL); frame(0, dt, NULL); frame(K_UP, dt, NULL); frame(0, dt, NULL);
    frame(K_A, dt, NULL); frame(0, dt, NULL);
    game_test_teleport(14.0f, 10.5f, 1.5708f, -0.05f); frame(0, dt, NULL);
    frame(K_A, dt, NULL); frame(0, dt, NULL); frame(K_A, dt, NULL); frame(0, dt, NULL); frame(K_RIGHT, dt, NULL); frame(0, dt, NULL); frame(K_A, dt, NULL); frame(0, dt, NULL); frame(K_RIGHT, dt, NULL); frame(0, dt, NULL); frame(K_A, dt, NULL); frame(0, dt, "/tmp/p_term.ppm");
    frame(K_Y, dt, NULL); frame(0, dt, NULL);
    for (int i = 0; i < 12; i++) frame(0, dt, i == 3 ? "/tmp/p_buy1.ppm" : i == 11 ? "/tmp/p_buy2.ppm" : NULL);
    for (int i = 0; i < 60; i++) frame(0, dt, i == 59 ? "/tmp/p_buy3.ppm" : NULL);
    /* pega a caixa de leite (indice 0) */
    game_test_teleport(14.6f, 8.4f, 0, -0.95f); frame(0, dt, "/tmp/s1_aimbox.ppm");
    frame(K_A, dt, NULL); frame(0, dt, NULL);
    game_test_teleport(3.2f, 4.0f, 0, -0.93f);
    for (int i = 0; i < 90; i++) frame(K_A, dt, i == 30 ? "/tmp/s2_stock.ppm" : NULL);
    frame(0, dt, NULL);
    game_test_teleport(15.4f, 8.4f, 0, -0.95f); frame(0, dt, NULL);
    frame(K_A, dt, NULL); frame(0, dt, NULL);
    game_test_teleport(3.2f, 4.0f, 0, -0.62f);
    for (int i = 0; i < 90; i++) frame(K_A, dt, NULL);
    frame(0, dt, NULL);
    /* abre a loja */
    game_test_teleport(9.6f, 1.2f, 3.14159f, 0.0f); frame(0, dt, "/tmp/s3_sign.ppm");
    frame(K_A, dt, NULL); frame(0, dt, NULL);
    printf("slot0=%d slot1=%d\n", game_test_slotcount(0), game_test_slotcount(1));
    int g, m, sv, car, due, chg, srv, card, shots = 0;
    game_test_teleport(11.5f, 0.9f, 0, -0.53f);
    for (int i = 0; i < 30 * 200; i++) {
        game_test_info(&g, &m, &sv, &car, &due, &chg, &srv, &card);
        int held = 0;
        if (g == 1 && srv) held = (i & 1) ? K_A : 0;
        if (g == 3 && !card) {
            if (i & 1) held = 0;
            else if (chg < due) held = (due - chg >= 100) ? K_UP : K_RIGHT;
            else if (chg > due) held = K_DOWN;
            else held = K_A;
        }
        const char *snap = NULL;
        if (g == 1 && srv && shots == 0 && i > 200) {
            
            game_test_teleport(11.5f, 0.9f, 0, -0.53f);
            snap = "/tmp/s4_scan.ppm"; shots++; }
        if (g == 3 && shots == 1) { snap = "/tmp/s5_pay.ppm"; shots++; }
        if (i == 700) snap = "/tmp/s6_customers.ppm";
        if (i == 900 || i == 1500) {
            game_test_teleport(8.0f, 1.4f, i == 900 ? 0.0f : 0.35f, -0.12f);
            frame(0, dt, i == 900 ? "/tmp/p_store1.ppm" : "/tmp/p_store2.ppm");
            game_test_teleport(11.5f, 0.9f, 0, -0.53f);
        }
        if (g == 4 && shots < 3) { snap = "/tmp/s7_summary.ppm"; shots = 3; }
        frame(held, dt, snap);
        if (g == 4) break;
        if (i == 3000) game_test_cheat_clock(1190);
    }
    game_test_info(&g, &m, &sv, &car, &due, &chg, &srv, &card);
    printf("fim: gs=%d dinheiro=%d clientes=%d\n", g, m, sv);
    game_test_term(5); frame(0, dt, "/tmp/p_term_all.ppm");
    game_test_lineup(); game_test_teleport(7.4f, 0.6f, 0, -0.03f); tl = fopen("/tmp/p_cust.ppm.txt", "w"); shot("/tmp/p_cust.ppm"); fclose(tl); tl = NULL;
    return 0;
}
