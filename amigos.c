/* Cliente HTTP simples para o servico de amigos do Supermarket360.
 * Configure amigos_server.txt na pasta do jogo com host:porta (ex.: exemplo.onrender.com:80).
 * O servidor usa HTTP simples; use apenas em servidor de teste, nunca envie dados sensiveis. */
#include "amigos.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <sys/time.h>
#include <unistd.h>

static char host[128] = "127.0.0.1";
static char porta[8] = "8080";
static char erro_txt[96] = "Servidor de amigos nao configurado.";
static char resposta[4096];

const char *amigos_erro(void) { return erro_txt; }

int amigos_configurar(void)
{
    FILE *f = fopen("amigos_server.txt", "rb");
    char linha[180];
    if (!f) { snprintf(erro_txt,sizeof erro_txt,"Crie amigos_server.txt com host:porta."); return 0; }
    if (!fgets(linha,sizeof linha,f)) { fclose(f); return 0; }
    fclose(f);
    linha[strcspn(linha,"\r\n")] = 0;
    char *sep = strrchr(linha, ':');
    if (!sep || sep == linha || strlen(sep+1) > 7) { snprintf(erro_txt,sizeof erro_txt,"Formato do servidor invalido."); return 0; }
    *sep++ = 0;
    if (strlen(linha) >= sizeof host || !*sep) return 0;
    strcpy(host,linha); strcpy(porta,sep);
    snprintf(erro_txt,sizeof erro_txt,"OK");
    return 1;
}

static int mandar_tudo(int s, const char *p, int n)
{
    while (n > 0) { int k=(int)send(s,p,(size_t)n,0); if(k<=0)return 0; p+=k; n-=k; }
    return 1;
}
static void url_encode(const char *in, char *out, size_t cap)
{
    static const char hx[]="0123456789ABCDEF"; size_t n=0;
    while(*in && n+4<cap) { unsigned char c=(unsigned char)*in++;
        if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~') out[n++]=(char)c;
        else if(c==' ') out[n++]='+';
        else { out[n++]='%'; out[n++]=hx[c>>4]; out[n++]=hx[c&15]; }
    } out[n]=0;
}
static int http(const char *method,const char *path,const char *body,const char *token)
{
    struct addrinfo hints,*ai=0; memset(&hints,0,sizeof hints); hints.ai_family=AF_INET; hints.ai_socktype=SOCK_STREAM;
    if(getaddrinfo(host,porta,&hints,&ai)!=0||!ai){snprintf(erro_txt,sizeof erro_txt,"Servidor nao encontrado.");return 0;}
    int s=socket(AF_INET,SOCK_STREAM,0); if(s<0){freeaddrinfo(ai);snprintf(erro_txt,sizeof erro_txt,"Falha no socket.");return 0;}
    struct timeval tv={5,0}; setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv); setsockopt(s,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);
    if(connect(s,ai->ai_addr,ai->ai_addrlen)<0){freeaddrinfo(ai);close(s);snprintf(erro_txt,sizeof erro_txt,"Nao conectou ao servidor.");return 0;} freeaddrinfo(ai);
    char req[2048]; int bl=body?(int)strlen(body):0; int n;
    if(token) { /* inclui token no header sem depender de concatenacao condicional */
        n=snprintf(req,sizeof req,"%s %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: %d\r\nAuthorization: Bearer %s\r\n\r\n%s",method,path,host,bl,token,body?body:"");
    } else {
        n=snprintf(req,sizeof req,"%s %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: %d\r\n\r\n%s",method,path,host,bl,body?body:"");
    }
    if(n<0||n>=(int)sizeof req||!mandar_tudo(s,req,n)){close(s);snprintf(erro_txt,sizeof erro_txt,"Falha enviando requisicao.");return 0;}
    int used=0,k; while(used<(int)sizeof resposta-1 && (k=(int)recv(s,resposta+used,sizeof resposta-1-(size_t)used,0))>0) used+=k;
    close(s); resposta[used]=0;
    char *p=strstr(resposta,"\r\n\r\n"); if(!p){snprintf(erro_txt,sizeof erro_txt,"Resposta HTTP invalida.");return 0;} p+=4;
    if(strncmp(resposta,"HTTP/1.0 200",12)&&strncmp(resposta,"HTTP/1.1 200",12)){snprintf(erro_txt,sizeof erro_txt,"Servidor: %.75s",p);return 0;}
    memmove(resposta,p,strlen(p)+1); return 1;
}
static int post(const char *path,const char *body,const char *token){return http("POST",path,body,token);}
static int get(const char *path,const char *token){return http("GET",path,0,token);}
int amigos_perfil_carregar(char *nome,size_t nn,char *token,size_t tn)
{ FILE *f=fopen("supermarket360_online.dat","rb"); if(!f)return 0; char a[64],b[96]; int ok=fgets(a,sizeof a,f)&&fgets(b,sizeof b,f); fclose(f); if(!ok)return 0; a[strcspn(a,"\r\n")]=0;b[strcspn(b,"\r\n")]=0; if(strlen(a)>=nn||strlen(b)>=tn)return 0;strcpy(nome,a);strcpy(token,b);return *token!=0; }
int amigos_perfil_salvar(const char *nome,const char *token)
{ FILE *f=fopen("supermarket360_online.dat","wb"); if(!f)return 0; int ok=fprintf(f,"%s\n%s\n",nome,token)>0; fclose(f);return ok; }
int amigos_registrar(const char *nome,char *token,size_t tn)
{ char e[80],body[160];url_encode(nome,e,sizeof e);snprintf(body,sizeof body,"nickname=%s",e);if(!post("/x360/register",body,0))return 0; if(strncmp(resposta,"OK|",3))return 0; char *p=strchr(resposta+3,'|'); if(!p)return 0;*p=0;if(strlen(resposta+3)>=tn)return 0;strcpy(token,resposta+3);return 1; }
int amigos_heartbeat(const char *t){return post("/x360/heartbeat","",t);}
int amigos_buscar(const char *t,const char *nome,char *out,size_t cap){char e[96],path[180];url_encode(nome,e,sizeof e);snprintf(path,sizeof path,"/x360/search?name=%s",e);if(!get(path,t))return 0;if(strncmp(resposta,"OK|",3))return 0;snprintf(out,cap,"%s",resposta+3);return 1;}
int amigos_pedir(const char *t,const char *nome){char e[96],b[128];url_encode(nome,e,sizeof e);snprintf(b,sizeof b,"nickname=%s",e);return post("/x360/request",b,t)&&!strncmp(resposta,"OK",2);}
int amigos_listar(const char *t,AmigosPessoa *v,int max){if(!get("/x360/friends",t)||strncmp(resposta,"OK\n",3))return -1;int n=0;char *ln=resposta+3;while(*ln&&n<max){char *end=strchr(ln,'\n');if(end)*end=0;char *bar=strchr(ln,'|');if(bar){*bar++=0;snprintf(v[n].nome,sizeof v[n].nome,"%.23s",ln);v[n].online=atoi(bar);n++;}if(!end)break;ln=end+1;}return n;}
int amigos_pedidos(const char *t,AmigosPedido *v,int max){if(!get("/x360/requests",t)||strncmp(resposta,"OK\n",3))return -1;int n=0;char *ln=resposta+3;while(*ln&&n<max){char *end=strchr(ln,'\n');if(end)*end=0;char *bar=strchr(ln,'|');if(bar){*bar++=0;snprintf(v[n].id,sizeof v[n].id,"%.39s",ln);snprintf(v[n].nome,sizeof v[n].nome,"%.23s",bar);n++;}if(!end)break;ln=end+1;}return n;}
int amigos_responder(const char *t,const char *id,int aceitar){char b[100];snprintf(b,sizeof b,"id=%s&accept=%d",id,aceitar?1:0);return post("/x360/respond",b,t)&&!strncmp(resposta,"OK",2);}
int amigos_convidar(const char *t,const char *nome,unsigned codigo){char e[96],b[160];url_encode(nome,e,sizeof e);snprintf(b,sizeof b,"nickname=%s&code=%06u",e,codigo);return post("/x360/invite",b,t)&&!strncmp(resposta,"OK",2);}
int amigos_convites(const char *t,AmigosPedido *v,unsigned *codes,int max){if(!get("/x360/invites",t)||strncmp(resposta,"OK\n",3))return -1;int n=0;char *ln=resposta+3;while(*ln&&n<max){char *end=strchr(ln,'\n');if(end)*end=0;char *a=strchr(ln,'|');if(a){*a++=0;char *b=strchr(a,'|');if(b){*b++=0;snprintf(v[n].id,sizeof v[n].id,"%.39s",ln);snprintf(v[n].nome,sizeof v[n].nome,"%.23s",a);codes[n]=(unsigned)strtoul(b,0,10);n++;}}if(!end)break;ln=end+1;}return n;}

int amigos_convite_responder(const char *t,const char *id,int aceitar){char b[100];snprintf(b,sizeof b,"id=%s&accept=%d",id,aceitar?1:0);return post("/x360/invite/respond",b,t)&&!strncmp(resposta,"OK",2);}
