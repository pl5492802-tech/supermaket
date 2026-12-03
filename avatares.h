/* Avatares do Xbox 360 no Supermercado 360 (open-avatar-lib).
 * Cada console le o avatar do perfil logado e o envia ao outro pela sala online (167 mensagens de 6 bytes,
 * em segundo plano); quem recebe carrega o avatar 3D animado e o desenha no lugar do billboard.
 * Sem a biblioteca (USE_AVATARES indefinido, ex.: pc_test) tudo isto vira funcao vazia. */
#ifndef AVATARES_H
#define AVATARES_H
#include "rede.h"

#ifdef USE_AVATARES
void avatares_init(void);                  /* depois de game_init: le o avatar do perfil logado */
void avatares_shutdown(void);              /* depois de xsdk_present_close */
void avatares_update(float dt);            /* uma vez por quadro, antes de present_begin */
void avatares_draw(void);                  /* depois do desenho por software, dentro do passe */
void avatares_rede_update(void);           /* uma vez por quadro enquanto a sala esta R_JOGANDO */
int  avatares_rede_msg(const RedeMsg *m);  /* 1 se a mensagem era de avatar (e foi consumida) */
void avatares_rede_reset(void);            /* saiu da sala */
int  avatares_remoto_pronto(void);         /* 1 = avatar 3D do outro jogador carregado */
#else
static inline void avatares_init(void) {}
static inline void avatares_shutdown(void) {}
static inline void avatares_update(float dt) { (void)dt; }
static inline void avatares_draw(void) {}
static inline void avatares_rede_update(void) {}
static inline int  avatares_rede_msg(const RedeMsg *m) { (void)m; return 0; }
static inline void avatares_rede_reset(void) {}
static inline int  avatares_remoto_pronto(void) { return 0; }
#endif
#endif
