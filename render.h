/* Renderizador 3D por software: desenha num buffer 640x360 (ARGB) que a GPU depois estica na tela. */
#ifndef RENDER_H
#define RENDER_H
#include <stdint.h>

#define RW 640
#define RH 360

typedef struct { float x, y, z; } V3;

extern uint32_t r_fb[RW * RH];

/* textura ARGB; um produto usa varios niveis (mips[0] = maior) */
typedef struct { int w, h; const uint32_t *px; } Tex;

int  r_project(V3 p, float *sx, float *sy, float *iz);   /* ponto do mundo -> pixel 640x360 (0 = atras da camera) */
float r_depth_inv(int x, int y);                           /* 1/z desenhado no pixel (maior = mais perto; 0 = nada) */
void r_camera(V3 pos, float yaw, float pitch);        /* yaw 0 = olhando para +z */
void r_clear(uint32_t argb);
void r_quad(V3 a, V3 b, V3 c, V3 d, uint32_t argb, float shade);
/* quad texturizado (perspectiva correta, escolhe o mip pelo tamanho na tela). a=canto sup-esq, b=sup-dir, c=inf-dir, d=inf-esq
   vistos de FORA; faces de costas sao descartadas. Texels com alfa < 128 sao transparentes. shade 0..1 */
void r_quad_tex(V3 a, V3 b, V3 c, V3 d, const Tex *mips, int nmip, float shade);
/* caixa girada em torno do eixo Y: centro (cx,cz), base y0, meia-largura hw, altura h, meia-profundidade hd */
void r_boxy(float cx, float y0, float cz, float hw, float h, float hd, float yaw, uint32_t argb);
void r_box(float x0, float y0, float z0, float x1, float y1, float z1, uint32_t argb);
/* retangulo 2D em coordenadas virtuais 1280x720, com alfa */
void r_rect(int x, int y, int w, int h, uint32_t argb);
/* desenha uma imagem ARGB (alfa direto) w x h pixels do buffer no ponto (x,y) em coordenadas virtuais 1280x720; dim 256 = normal */
void r_blit(const uint32_t *img, int w, int h, int x, int y, int dim);
/* igual a r_blit, mas encolhe para dw x dh (coordenadas virtuais) */
void r_blit_scaled(const uint32_t *img, int w, int h, int x, int y, int dw, int dh, int dim);
#endif
