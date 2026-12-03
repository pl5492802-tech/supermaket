#ifdef USE_AVATARES
#include "avatares.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "game.h"
#include "render.h"
#include "xsdk/avatar.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"

/* Funcao interna da open-avatar-lib: le a descricao (1000 bytes) do avatar do perfil logado em user_index. */
int avatar_content_read_profile(uint32_t user_index, uint8_t bytes[XSDK_AVATAR_DESCRIPTION_BYTES]);

enum { AV_BYTES = XSDK_AVATAR_DESCRIPTION_BYTES, AV_POR_MSG = 6, AV_MSGS = 167, AV_BASE = 32 };
/* 167 * 6 = 1002 >= 1000. A mensagem i usa tipo = AV_BASE + i; os 6 bytes vao em acao, slot e seed. */

static uint8_t meu[AV_MSGS * AV_POR_MSG];      /* avatar deste console (para enviar) */
static int tenho_meu, tx_prox;
static uint8_t rx[AV_MSGS * AV_POR_MSG];       /* avatar recebido do outro console */
static uint8_t rx_ok[AV_MSGS];
static int rx_n, rx_pronto, falhou, fechar_pendente;

static XsdkAvatar *remoto;
static XsdkAvatarLocomotion loc;
static XsdkDepthStencilState prof;
static int iniciado;

/* mesmo avatar de reserva da propria biblioteca, caso a descricao recebida nao possa ser lida */
static const XsdkAvatarStockPart reserva[] = {
    { "MaleBody", 0xFFDCAD8F }, { "Head", 0xFFDCAD8F }, { "High and Tight", 0xFF4D331F },
    { "Punk Jacket and Tee", 0xFF3359BF }, { "Black Skinny Fit Jeans", 0xFF26262E },
    { "Brown Formal Shoes", 0xFF663D1F },
};

void avatares_init(void)
{
    memset(meu, 0, sizeof meu);
    for (uint32_t u = 0; u < 4 && !tenho_meu; u++)
        if (avatar_content_read_profile(u, meu) == XSDK_AVATAR_OK) tenho_meu = 1;
    xsdk_log_write(tenho_meu ? "avatares: avatar do perfil lido" : "avatares: nenhum perfil com avatar logado");
    const XsdkDepthStencil d = { .depth_test = true, .depth_write = true, .depth_compare = XSDK_COMPARE_LESS_EQUAL };
    xsdk_gpu_depth_stencil_state(&prof, &d);
    xsdk_gpu_set_depth_clear(1.0f, 0);
    iniciado = 1;
}

static void fechar_remoto(void)
{
    if (remoto) {
        (void)xsdk_gpu_wait(xsdk_gpu_fence(), 2000);   /* a GPU precisa ter passado do ultimo quadro que o desenhou */
        xsdk_avatar_close(remoto);
        xsdk_avatar_locomotion_free(&loc);
        remoto = NULL;
    }
    fechar_pendente = 0;
}

void avatares_shutdown(void)
{
    if (!iniciado) return;
    fechar_remoto();
    xsdk_avatar_shutdown();
    iniciado = 0;
}

void avatares_rede_reset(void)
{
    tx_prox = 0; rx_n = 0; rx_pronto = 0; falhou = 0;
    memset(rx_ok, 0, sizeof rx_ok);
    if (remoto) fechar_pendente = 1;
}

void avatares_rede_update(void)
{
    if (!tenho_meu) return;
    /* deixa vagas na fila para a posicao do jogador, que tem prioridade */
    while (tx_prox < AV_MSGS && rede_fila_livre() > 8) {
        const uint8_t *b = meu + tx_prox * AV_POR_MSG;
        uint32_t seed = (uint32_t)b[2] << 24 | (uint32_t)b[3] << 16 | (uint32_t)b[4] << 8 | b[5];
        if (!rede_enviar(AV_BASE + tx_prox, b[0], b[1], seed)) break;
        tx_prox++;
    }
}

int avatares_rede_msg(const RedeMsg *m)
{
    if (m->tipo < AV_BASE || m->tipo >= AV_BASE + AV_MSGS) return 0;
    int i = m->tipo - AV_BASE;
    if (!rx_ok[i]) {
        uint8_t *d = rx + i * AV_POR_MSG;
        d[0] = (uint8_t)m->acao; d[1] = (uint8_t)m->slot;
        d[2] = (uint8_t)(m->seed >> 24); d[3] = (uint8_t)(m->seed >> 16);
        d[4] = (uint8_t)(m->seed >> 8);  d[5] = (uint8_t)m->seed;
        rx_ok[i] = 1;
        if (++rx_n == AV_MSGS) rx_pronto = 1;
    }
    return 1;
}

int avatares_remoto_pronto(void) { return remoto != NULL; }

static void carregar_remoto(float x, float z, float f)
{
    int r = xsdk_avatar_load_description(&remoto, rx, AV_BYTES);
    if (r != XSDK_AVATAR_OK) {
        xsdk_log_write("avatares: descricao recebida nao carregou (%d); usando avatar de reserva", r);
        remoto = NULL;
        r = xsdk_avatar_load_stock(&remoto, reserva, sizeof reserva / sizeof reserva[0]);
    }
    if (r != XSDK_AVATAR_OK) { remoto = NULL; falhou = 1; return; }
    if (xsdk_avatar_locomotion_load(&loc, remoto) != XSDK_AVATAR_OK) {
        xsdk_avatar_close(remoto);                      /* nunca foi desenhado: nao precisa de fence */
        remoto = NULL; falhou = 1;
        return;
    }
    /* o mundo do jogo tem o x espelhado em relacao ao da biblioteca (ver avatares_draw): X = -x, giro = -giro */
    loc.x = -x; loc.z = z; loc.heading = -f;
    (void)xsdk_avatar_play(remoto, XSDK_AVATAR_ANIMATION_STAND, XSDK_AVATAR_LOOP);
    xsdk_log_write("avatares: avatar do outro jogador carregado");
}

void avatares_update(float dt)
{
    if (!iniciado) return;
    if (dt > 0.1f) dt = 0.1f;
    if (fechar_pendente) fechar_remoto();
    float x, z, f;
    if (!game_remote(&x, &z, &f)) return;
    if (!remoto && rx_pronto && !falhou) carregar_remoto(x, z, f);
    if (!remoto) return;

    const float tx = -x, tz = z, th = -f;
    float dx = tx - loc.x, dz = tz - loc.z, d = sqrtf(dx * dx + dz * dz), sx = 0.0f, sz = 0.0f;
    int corre = 0;
    if (d > 4.0f) { loc.x = tx; loc.z = tz; d = 0.0f; }                 /* muito longe (teleporte): vai direto */
    if (d > 0.08f) {
        float k = d > 0.6f ? 1.0f : d / 0.6f;
        sx = dx / d * k; sz = dz / d * k; corre = d > 1.5f;
    } else {
        loc.heading = th;                                              /* parado: olha para onde o outro olha */
    }
    xsdk_avatar_locomotion_drive(remoto, &loc, sx, sz, corre, false, dt, NULL, NULL);
    xsdk_avatar_update(remoto, dt);
}

void avatares_draw(void)
{
    if (!remoto) return;
    float ex, ey, ez, yaw, pitch;
    if (!game_camera(&ex, &ey, &ez, &yaw, &pitch)) return;

    /* O renderizador por software nao escreve no depth da GPU. Para o avatar nao aparecer atras de paredes e
       prateleiras, amostra o z-buffer do software em 5 alturas do corpo e so desenha se a maioria esta visivel. */
    const float gx = -loc.x, gz = loc.z;                                /* posicao em coordenadas do jogo */
    if ((gx - ex) * (gx - ex) + (gz - ez) * (gz - ez) > 45.0f * 45.0f) return;
    static const float alturas[5] = { 0.15f, 0.5f, 0.9f, 1.3f, 1.65f };
    int visiveis = 0;
    for (int i = 0; i < 5; i++) {
        float sx, sy, iz;
        if (!r_project((V3){ gx, alturas[i], gz }, &sx, &sy, &iz)) continue;           /* atras da camera */
        if (sx < 0 || sy < 0 || sx >= RW || sy >= RH) { visiveis++; continue; }        /* fora da tela: a GPU recorta */
        if (r_depth_inv((int)sx, (int)sy) <= iz * 1.08f) visiveis++;
    }
    if (visiveis < 3) return;

    /* A camera do jogo olha para +z com +x a direita (mundo "espelhado" em relacao ao da biblioteca). Espelha-se o
       x das posicoes (X = -x, giro = -giro) e usa-se a camera da biblioteca: o avatar sai com a lateralidade certa. */
    const float cp = cosf(pitch);
    const float eye[3] = { -ex, ey, ez };
    const float alvo[3] = { eye[0] - sinf(yaw) * cp, eye[1] + sinf(pitch), eye[2] + cosf(yaw) * cp };
    float vp[16];
    /* FOCAL 400 sobre 360 linhas: tan(fov/2) = 180/400 -> fov vertical = 0,8461 rad */
    xsdk_avatar_camera(vp, eye, alvo, 0.8461f, (float)RW / (float)RH, 0.1f, 60.0f);
    xsdk_gpu_set_depth_stencil(&prof);
    xsdk_avatar_draw_shadow(remoto, vp);
    xsdk_avatar_draw(remoto, vp);
}
#endif
