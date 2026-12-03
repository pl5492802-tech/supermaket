#ifndef AMIGOS_H
#define AMIGOS_H
#include <stddef.h>
#define AMIGOS_MAX 16
#define AMIGOS_NOME 24
#define AMIGOS_TOKEN 65

typedef struct { char nome[AMIGOS_NOME]; int online; } AmigosPessoa;
typedef struct { char id[40]; char nome[AMIGOS_NOME]; } AmigosPedido;

int amigos_configurar(void); /* le amigos_server.txt: host:porta */
int amigos_perfil_carregar(char *nome, size_t nome_n, char *token, size_t token_n);
int amigos_perfil_salvar(const char *nome, const char *token);
int amigos_registrar(const char *nome, char *token, size_t token_n);
int amigos_heartbeat(const char *token);
int amigos_buscar(const char *token, const char *nome, char *resultado, size_t resultado_n);
int amigos_pedir(const char *token, const char *nome);
int amigos_listar(const char *token, AmigosPessoa *lista, int max);
int amigos_pedidos(const char *token, AmigosPedido *lista, int max);
int amigos_responder(const char *token, const char *id, int aceitar);
int amigos_convidar(const char *token, const char *nome, unsigned codigo);
int amigos_convites(const char *token, AmigosPedido *lista, unsigned *codigos, int max);
int amigos_convite_responder(const char *token, const char *id, int aceitar);
const char *amigos_erro(void);
#endif
