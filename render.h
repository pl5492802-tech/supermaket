/* Renderizador 3D por software: desenha num buffer 640x360 (ARGB) que a GPU depois estica na tela. */
#ifndef RENDER_H
#define RENDER_H
#include <stdint.h>

#define RW 640
#define RH 360

typedef struct { float x, y, z; } V3;

extern uint32_t r_fb[RW * RH];

void r_camera(V3 pos, float yaw, float pitch);        /* yaw 0 = olhando para +z */
void r_clear(uint32_t argb);
void r_quad(V3 a, V3 b, V3 c, V3 d, uint32_t argb, float shade);
/* caixa girada em torno do eixo Y: centro (cx,cz), base y0, meia-largura hw, altura h, meia-profundidade hd */
void r_boxy(float cx, float y0, float cz, float hw, float h, float hd, float yaw, uint32_t argb);
void r_box(float x0, float y0, float z0, float x1, float y1, float z1, uint32_t argb);
/* retangulo 2D em coordenadas virtuais 1280x720, com alfa */
void r_rect(int x, int y, int w, int h, uint32_t argb);
#endif
