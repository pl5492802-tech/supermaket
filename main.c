/* Supermercado 360 - plataforma Xbox 360 (xsdk): video, controle e tempo.
 * O jogo 3D e desenhado por software em um buffer 640x360 (render.c); aqui ele vira textura
 * e a GPU o estica na tela inteira usando o mesmo shader de sprite do xsdk. */
#include <stdint.h>
#include <string.h>

#include "avatares.h"
#include "game.h"
#include "render.h"
#include "sprite_shaders.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/text.h"
#include "xsdk/texture.h"

enum { CANTOS = 6, FLOATS = 4, PASSO = FLOATS * 4, QUAD_BYTES = CANTOS * PASSO, ANEL = 4, MAX_TEXTOS = 96 };

static XsdkTexture tex[2];
static XsdkSamplerState amostra;
static XsdkShader vs, ps;
static XsdkBlendState mistura;
static XsdkDepthStencilState profundidade;
static XsdkRasterState raster;
static volatile uint32_t *anel;
static uint32_t cerca[ANEL], cerca_tex[2];

static struct { int x, y, esc; uint32_t cor; char s[112]; } textos[MAX_TEXTOS];
static int ntextos;

void plat_text(int x, int y, int scale, uint32_t argb, const char *s)
{
    if (ntextos >= MAX_TEXTOS) return;
    textos[ntextos].x = x; textos[ntextos].y = y; textos[ntextos].esc = scale; textos[ntextos].cor = argb;
    strncpy(textos[ntextos].s, s, sizeof textos[ntextos].s - 1);
    textos[ntextos].s[sizeof textos[ntextos].s - 1] = 0;
    ntextos++;
}

static const XsdkVertexElement formato[] = {
    { .usage = XSDK_USAGE_POSITION, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 0 },
    { .usage = XSDK_USAGE_TEXCOORD, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 8 },
};

static int gfx_open(void)
{
    for (int i = 0; i < 2; i++)
        if (!NT_SUCCESS(xsdk_texture_create(&tex[i], XSDK_FORMAT_A8R8G8B8, RW, RH, 1, true))) return 0;
    const XsdkSampler s = { .mag_filter = XSDK_FILTER_LINEAR, .min_filter = XSDK_FILTER_LINEAR,
        .mip_filter = XSDK_FILTER_POINT, .address_u = XSDK_ADDRESS_CLAMP,
        .address_v = XSDK_ADDRESS_CLAMP, .address_w = XSDK_ADDRESS_CLAMP };
    xsdk_texture_sampler_state(&amostra, &s);
    if (!NT_SUCCESS(xsdk_shader_load(&vs, sprite_vert.container, sprite_vert.container_bytes)) ||
        !NT_SUCCESS(xsdk_shader_load(&ps, sprite_frag.container, sprite_frag.container_bytes)) ||
        !NT_SUCCESS(xsdk_shader_set_vertex_layout(&vs, formato, 2, (const uint32_t[]){ PASSO })))
        return 0;
    anel = xsdk_gpu_alloc(ANEL * QUAD_BYTES);
    if (!anel) return 0;
    const XsdkBlend b = { .color_source = XSDK_BLEND_SRC_ALPHA, .color_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA,
        .color_op = XSDK_BLEND_OP_ADD, .alpha_source = XSDK_BLEND_ONE,
        .alpha_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA, .alpha_op = XSDK_BLEND_OP_ADD,
        .write_mask = XSDK_WRITE_ALL };
    xsdk_gpu_blend_state(&mistura, &b);
    xsdk_gpu_depth_stencil_state(&profundidade, &(const XsdkDepthStencil){ .depth_test = false });
    xsdk_gpu_raster_state(&raster, &(const XsdkRaster){ .cull = XSDK_CULL_NONE });
    return 1;
}

/* devolve a GPU ao estado que o quadro do jogo usa (os avatares mudam depth e blend) */
static void gfx_restaurar_estado(void)
{
    xsdk_gpu_set_blend(&mistura);
    xsdk_gpu_set_depth_stencil(&profundidade);
    xsdk_gpu_set_raster(&raster);
}

/* sobe o buffer do jogo para a textura e o desenha cobrindo a tela toda */
static void gfx_present_fb(uint32_t frame, uint32_t w, uint32_t h)
{
    uint32_t t = frame & 1, bloco = frame % ANEL;
    if (cerca_tex[t] && !NT_SUCCESS(xsdk_gpu_wait(cerca_tex[t], 1000))) xsdk_log_write("supermercado: GPU demorou (textura)");
    xsdk_texture_upload(&tex[t], 0, r_fb, RW * 4);
    xsdk_gpu_invalidate(tex[t].address, tex[t].size_bytes);
    if (cerca[bloco] && !NT_SUCCESS(xsdk_gpu_wait(cerca[bloco], 1000))) xsdk_log_write("supermercado: GPU demorou (vertices)");

    const float l = -0.5f, tp = -0.5f, r = l + (float)w, bt = tp + (float)h;
    const float qd[CANTOS][FLOATS] = {
        { l, tp, 0, 0 }, { r, tp, 1, 0 }, { l, bt, 0, 1 },
        { l, bt, 0, 1 }, { r, tp, 1, 0 }, { r, bt, 1, 1 } };
    uint32_t palavras[CANTOS * FLOATS];
    memcpy(palavras, qd, sizeof qd);
    volatile uint32_t *dst = anel + bloco * (QUAD_BYTES / 4);
    for (int i = 0; i < CANTOS * FLOATS; i++) dst[i] = palavras[i];

    const float clip[4] = { 2.0f / (float)w, -2.0f / (float)h, -1.0f, 1.0f };
    const float cor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    xsdk_gpu_set_shaders(&vs, &ps);
    xsdk_built_shader_set_literals(&sprite_vert);
    xsdk_built_shader_set_literals(&sprite_frag);
    xsdk_gpu_set_vertex_constants(SPRITE_VERT_PUSH, clip, SPRITE_VERT_PUSH_REGISTERS);
    xsdk_gpu_set_pixel_constants(SPRITE_FRAG_PUSH, cor, SPRITE_FRAG_PUSH_REGISTERS);
    xsdk_gpu_set_texture(SPRITE_FRAG_SAMPLER_0_0, &tex[t], &amostra);
    xsdk_gpu_set_blend(&mistura);
    xsdk_gpu_set_depth_stencil(&profundidade);
    xsdk_gpu_set_raster(&raster);
    uint32_t endereco = xsdk_gpu_address(dst);
    xsdk_gpu_invalidate(endereco, QUAD_BYTES);
    xsdk_gpu_set_vertices(0, endereco, QUAD_BYTES);
    xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, CANTOS);
    cerca[bloco] = cerca_tex[t] = xsdk_gpu_fence();
}

static float analog(int16_t v, int16_t zona)
{
    int a = v < 0 ? -v : v;
    if (a <= zona) return 0.0f;
    float f = (float)(a - zona) / (float)(32767 - zona);
    if (f > 1.0f) f = 1.0f;
    return v < 0 ? -f : f;
}

static void ler_controle(PadIn *in)
{
    INPUT_STATE c = { 0 };
    memset(in, 0, sizeof *in);
    if (XamInputGetState(0, 0, &c) != ERROR_SUCCESS) return;
    in->held = c.gamepad.buttons;
    in->lx = analog(c.gamepad.thumb_lx, 7849);
    in->ly = analog(c.gamepad.thumb_ly, 7849);
    in->rx = analog(c.gamepad.thumb_rx, 8689);
    in->ry = analog(c.gamepad.thumb_ry, 8689);
    in->rt = c.gamepad.right_trigger / 255.0f;
}

int main(void)
{
    uint32_t largura = 0, altura = 0;
    if (!NT_SUCCESS(xsdk_gpu_open())) return 1;
    if (!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &largura, &altura))) return 1;
    if (!NT_SUCCESS(xsdk_text_open()) || !gfx_open()) {
        xsdk_log_write("supermercado: falha ao carregar os graficos");
        return 1;
    }
    game_init();
    avatares_init();
    uint64_t antes = 0;
    KeQuerySystemTime(&antes);
    for (uint32_t quadro = 0;; quadro++) {
        uint64_t agora;
        KeQuerySystemTime(&agora);
        float dt = (float)(agora - antes) / 10000000.0f;
        antes = agora;
        PadIn in;
        ler_controle(&in);
        if (!game_update(&in, dt)) break;
        avatares_update(dt);

        uint32_t endereco;
        if (!NT_SUCCESS(xsdk_present_begin(&endereco, 5000))) break;
        xsdk_gpu_set_target(largura, altura);
        ntextos = 0;
        game_draw();
        gfx_present_fb(quadro, largura, altura);
        avatares_draw();
        gfx_restaurar_estado();
        for (int i = 0; i < ntextos; i++)
            xsdk_text_draw(textos[i].x + ((int)largura - 1280) / 2, textos[i].y + ((int)altura - 720) / 2,
                           (uint32_t)textos[i].esc, textos[i].cor, textos[i].s);
        xsdk_gpu_resolve(endereco, largura, altura, 0xFF000000);
        xsdk_present_end();
    }
    xsdk_present_close();
    avatares_shutdown();
    xsdk_text_close();
    xsdk_gpu_close();
    return 0;
}
