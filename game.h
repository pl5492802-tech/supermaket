#ifndef GAME_H
#define GAME_H
#include <stdint.h>

/* botoes: mesmos bits do XInput (INPUT_GAMEPAD_*) */
enum { K_UP = 1, K_DOWN = 2, K_LEFT = 4, K_RIGHT = 8, K_START = 0x10, K_BACK = 0x20,
       K_LB = 0x100, K_RB = 0x200, K_A = 0x1000, K_B = 0x2000, K_X = 0x4000, K_Y = 0x8000 };

typedef struct {
    int held;                 /* bits K_* */
    float lx, ly, rx, ry;     /* analogicos, -1..1 (y para cima = positivo) */
    float rt;                 /* gatilho direito 0..1 (correr) */
} PadIn;

void game_init(void);
int  game_update(const PadIn *in, float dt);   /* 0 = sair do jogo */
void game_draw(void);                          /* desenha em r_fb e pede os textos */

/* para os avatares 3D (avatares.c): camera do jogador local e posicao do jogador remoto.
   Ambos devolvem 0 se nao ha o que informar (menu inicial / sem jogador remoto). face = yaw do remoto. */
int game_camera(float *x, float *y, float *z, float *yaw, float *pitch);
int game_remote(float *x, float *z, float *face);

/* fornecido pela plataforma: texto em coordenadas 1280x720 (celula 10x20 * escala) */
void plat_text(int x, int y, int scale, uint32_t argb, const char *s);
#endif
