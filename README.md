# Supermercado 360

Simulador de supermercado em **3D, primeira pessoa**, para Xbox 360 (RGH/JTAG com Aurora), feito com o
[xsdk](https://github.com/xenosworks/xsdk) (SDK livre; o workflow baixa e compila o compilador e o SDK sozinho).

## Como gerar o .xex
1. Suba tudo para o GitHub (mantenha `CMakeLists.txt` e a pasta `.github/`; os arquivos do jogo ficam direto na raiz).
2. Aba **Actions** -> **Gerar XEX** (roda a cada commit). A primeira vez demora (compila o compilador); depois usa cache.
3. Baixe o artefato **Supermercado360-Aurora** -> `default.xex` e copie para o HD do console.

## Como jogar
| Controle | Acao |
|---|---|
| Analogico esquerdo / direito | andar / olhar (RT corre) |
| A | interagir / confirmar posicionamento / abastecer |
| B | soltar no chão a caixa que está na mão |
| X | retirar prateleira mirando nela (vira caixa automaticamente) |
| Y | (sem função de prateleiras) |
| START | Abre o menu de pausa (Amigos, Online, Salvar jogo, Sair para o menu principal) |
| Online | Crie uma sala ou digite o codigo de 6 numeros do amigo |
| Menu inicial -> Configurações | Sensibilidade e inversão vertical da câmera |
| Esquerda/Direita na prateleira | mudar o preco |
| BACK | sem ação (não fecha o jogo) |

1. Va ao **computador** (fundo, lado direito), compre caixas de produtos (A / Y para finalizar).
2. As caixas chegam na **faixa amarela** (direita). No início, a loja fica sem prateleiras. Abra a aba **Moveis** no computador e aperte A para comprar o conjunto de 12 módulos por R$ 200,00. Depois, as caixas de prateleira ficam fisicamente no chão, perto da área de entrega. Mire em uma caixa e aperte A para pegá-la com as mãos. Com a caixa na mão, a área verde mostra onde a prateleira será montada: A instala a prateleira e B solta a caixa no chão onde você estiver.
3. Ao pegar qualquer caixa de produto, as abas de papelao abrem gradualmente enquanto ela fica na mao; ao soltar, a caixa volta a ficar fechada. Dentro da caixa aberta aparecem quatro unidades individuais do produto (leites, paes, cereais, sucos, macarrao, chocolates e os demais itens), em miniatura e com as texturas disponiveis.
4. Mire na **placa** ao lado da porta e aperte A para abrir a loja.
5. Atenda no **caixa** (atras do balcao): mire no caixa e aperte A uma vez para passar cada item. Quando todos forem registrados, a tela de pagamento mostra o valor recebido e calcula o troco automaticamente. Confira o valor e aperte A para finalizar. Se alterar o troco com as setas, o caixa só finaliza quando o valor estiver correto.
6. Ao subir de nivel, novos produtos aparecem no computador. No fim do dia aparece o resumo (lucro menos aluguel).

## Testar no PC (sem console)
`make && ./pc_test` simula uma partida com um robo e grava capturas em `/tmp/*.ppm`.

## Estrutura
- `cereal3d.c` / `cereal_tex.c` - caixa de cereal 3D com a embalagem enviada
- `pasta3d.c` / `pasta_tex.c` - caixa de macarrao 3D com a embalagem enviada
- `juice3d.c` / `juice_tex.c` - garrafa de suco 3D com a embalagem enviada
- `choco3d.c` / `choco_tex.c` - barra de chocolate 3D com a embalagem enviada
- `bread3d.c` / `bread_tex.c` - saco de pao 3D com a embalagem enviada
- `render.c` - renderizador 3D por software (640x360, z-buffer, recorte de plano proximo)
- `game.c` - toda a logica do jogo, incluindo animacao articulada das quatro abas e exibicao das unidades individuais dentro da caixa aberta ao carregar qualquer produto (prateleiras, clientes, caixa, pedidos, dias, niveis)
- `main.c` - Xbox 360: video, controle e tempo (xsdk); a GPU estica o buffer na tela
- `sprite_shaders.h` - shaders pre-compilados do xsdk (os mesmos dos seus outros jogos)


## Licencas e equipamentos
- No computador, use RB/LB para abrir **Licencas** e **Moveis**. Na tela **Moveis**, aperte A para comprar o conjunto de 12 prateleiras por R$ 200,00; elas só aparecem na loja depois da compra. Na tela de Licencas, use esquerda/direita para selecionar e A para comprar.
- **Licenca 1 - Hortifruti:** R$ 150,00, exige nivel 2 e libera maca, laranja, pera, limao, kiwi, abacate, manga e banana.
- **Licenca 2 - Geladeira:** R$ 250,00, exige nivel 3 e libera a geladeira com tres portas de vidro do novo pacote.
- **Licenca 3 - Equipamentos:** R$ 350,00, exige nivel 4 e libera a prateleira dupla e o carrinho de compras do novo pacote.
- O expositor de frutas que tambem aparece no novo GLB foi excluido das novas licencas para evitar duplicar o expositor que ja existe no pacote de hortifruti.
- O pacote GLB de hortifruti fica em `assets/licencas/pacote_hortifruti_original.glb`.
- O novo pacote GLB fica em `assets/licencas/pacote_equipamentos_loja.glb`; a lista de objetos e a regra de nao duplicidade estao em `assets/licencas/EQUIPAMENTOS.txt`.
- **Limitacao tecnica:** o renderizador C atual ainda nao importa GLB em tempo de jogo. As licencas e os estados de compra aparecem no computador, e os modelos originais estao incluidos como assets-fonte; exibir e posicionar os modelos 3D na loja ainda exige integrar um importador/renderizador GLB.


### Compra de prateleiras
- A loja começa sem as prateleiras de exposição.
- O conjunto de 12 módulos é comprado na aba Moveis do computador por R$ 200,00.
- Após a compra, as prateleiras aparecem na loja e podem receber produtos.

### Interior atualizado
- Todas as paredes internas agora usam amarelo uniforme, incluindo os trechos acima da entrada.
- O teto branco fechado e as luminárias foram mantidos.

### Iluminacao do teto
- Foram adicionadas 12 luminarias fluorescentes retangulares, com corpo metalico e dois tubos/difusores brancos, distribuídas em 4 x 3 no teto.
- O arquivo GLB original fornecido (`assets/iluminacao/polyhaven-mounted-fluorescent-lights.glb`) foi preservado como asset de origem; licença e origem estão em `assets/iluminacao/LICENCA.txt`.
- Importante: o renderizador software atual não carrega GLB em runtime. As luminárias visíveis no jogo são geometria low-poly nativa, modelada para combinar com o asset fornecido.


### Posicionamento livre de prateleiras
- As 12 prateleiras compradas chegam como caixas físicas no chão, perto da área de entrega.
- Mire em uma caixa e aperte A para pegá-la com as mãos.
- Com a caixa na mão, a área verde indica onde a prateleira será montada; A confirma a montagem.
- B solta a caixa no chão, na posição à frente do jogador.
- Ao mirar numa prateleira instalada, X a retira e cria automaticamente uma caixa no chão, no local dela.
- START abre o menu de pausa com **Amigos**, **Online**, **Salvar jogo** e **Sair para o menu principal**. B ou START volta ao jogo. BACK não fecha o jogo.
- O posicionamento usa a grade/área livre da loja e impede sobreposição com outras prateleiras.

## Cenario externo do bairro
- A area em frente a fachada agora tem calcada, meio-fio e rua asfaltada.
- A pista inclui faixas tracejadas, postes de iluminacao e arvores.
- Do outro lado da rua ha tres fachadas de casas/comercio com portas, janelas e telhados simples.
- A area caminhavel foi ampliada para permitir sair pela entrada principal e explorar a frente da loja.
- As fachadas externas bloqueiam a passagem para dentro das casas.


### Configuracoes
- O botao **Configuracoes** do menu inicial abre a tela de ajustes.
- **Sensibilidade da camera:** selecione com cima/baixo e ajuste com esquerda/direita, de 0,50x a 2,00x.
- **Inverter camera vertical:** selecione a opcao e use esquerda/direita ou A para alternar.
- **B** volta ao menu inicial.
- A tela de controles durante a partida continua disponivel pelo botao START.
- Volume e qualidade grafica avancada ainda nao aparecem como opcoes porque o audio nao esta integrado e o renderizador atual usa resolucao fixa.

## Etiquetas de preco nas prateleiras
- Cada nivel abastecido mostra uma etiqueta fisica na borda frontal da prateleira, com o valor em reais.
- Aponte para a etiqueta e aperte A para entrar no modo de alteracao.
- Use esquerda/direita para diminuir/aumentar o preco em R$ 0,10.
- Aperte A ou B para confirmar e sair do modo de alteracao.
- O preco continua limitado entre R$ 0,10 e tres vezes o preco medio de mercado.
- Ao carregar uma caixa, mirar na prateleira continua priorizando o abastecimento; a etiqueta nao atrapalha colocar produtos.


## Selecao de loja
- Ao escolher **Jogar** no menu principal, aparece a tela **Minhas Lojas**.
- **Criar nova loja** inicia um mapa novo.
- **Entrar na minha loja** carrega o mapa salvo em `supermarket360_save.dat`.
- O progresso e salvo pela opção **Salvar jogo**, ao sair para o menu principal e ao concluir o dia.
- O arquivo de salvamento fica na pasta de execucao do jogo; mantenha-o junto do jogo para continuar a mesma loja.


### Menu de pausa
- START durante a partida abre o menu **Pausado**.
- **Amigos** abre a tela da lista de amigos.
- **Online** abre a área de partidas online.
- **Salvar jogo** grava o mapa atual.
- **Sair para o menu principal** salva e retorna ao menu inicial.
- B ou START fecha o menu de pausa e retorna à loja.
- BACK não encerra o jogo.

### Amigos e convites online (integracao inicial)
- A tela **Amigos** agora tem cadastro de apelido, lista de amigos com status online/offline, envio de pedidos, aceite/recusa de pedidos e convites para salas.
- **A** em um amigo cria uma sala e envia o convite; **LB** abre pedidos recebidos; **RB** abre convites recebidos; **X** adiciona amigo; **Y** atualiza a lista.
- O primeiro cadastro salva apelido e token em `supermarket360_online.dat` na pasta de execucao do jogo.
- O jogo chama o serviço de amigos por HTTP. Configure `amigos_server.txt` com uma linha `host:porta`; há um modelo em `amigos_server.txt.example`.
- O servidor está em `../server/servidor.js` e não vem hospedado. É necessário publicar o servidor e configurar o endereço real nos dois consoles.
- O transporte de salas continua usando o relay MQTT público configurado em `rede.c` (`broker.hivemq.com:1883`). Os dois consoles precisam de internet e da mesma versão do jogo.

**Limites importantes:** o cliente HTTP atual não usa TLS e o relay MQTT público não tem autenticação de sala. Portanto, este pacote é para teste controlado, não para publicar com contas reais ou dados pessoais. O multiplayer também envia a posição e direção do segundo jogador para desenhar o avatar remoto, mas ainda não sincroniza caixas, prateleiras, estoque, clientes, caixa registradora, economia ou progresso. Isso exige transformar as interações do simulador em eventos de rede e definir uma autoridade única para o estado da loja.

### Verificacao desta versao
- `make -j2`: compilacao de teste para PC concluida sem avisos.
- `./pc_test`: teste de simulacao existente concluido.
- API de amigos testada localmente: cadastro de dois apelidos, pedido e aceite, lista/status online, convite e leitura de convite.
- A compilacao XEX no xsdk e a conexao entre dois Xbox 360 reais nao foram executadas neste ambiente.

### Personagem principal (Jogador 1)
A imagem enviada para o personagem principal foi adicionada em
`assets/personagens/jogador1_principal.png` e compilada como textura em
`jogador1_tex.c/.h`. Durante uma sala online, o jogador remoto e desenhado com
essa aparencia como um billboard frontal no mundo da loja. O renderizador atual
e 3D por software e nao importa GLB articulado em tempo de execucao; portanto,
esta integracao nao adiciona esqueleto nem animacoes 3D reais.

### Botao ONLINE - fluxo de conexao atualizado
- START > ONLINE abre as opcoes de sala.
- **Criar sala e convidar amigo** inicia o relay MQTT e mostra o codigo de seis digitos; compartilhe esse codigo com o outro jogador.
- **Entrar com codigo** permite digitar o codigo usando o controle e procurar a sala.
- Quando os dois consoles entram na mesma sala e o transporte confirma a conexao, o jogo sai automaticamente das telas Online/Amigos e retorna para a loja.
- A tela informa quando esta conectando ao servidor, aguardando o amigo, procurando a sala ou quando a conexao falha.
- O botao Online nao conecta sozinho: e necessario escolher criar sala ou entrar com codigo.

**Estado real desta integracao:** o transporte troca pacotes e o jogo transmite a posicao do jogador. O estado da loja (caixas, prateleiras, produtos, clientes, pagamentos e dinheiro) ainda nao e replicado entre consoles. O relay MQTT e publico e nao autenticado; o funcionamento depende de acesso a internet/DNS/TCP no Xbox e precisa ser validado em dois consoles reais. O cadastro/lista de amigos depende ainda do servidor HTTP externo configurado em `amigos_server.txt`.


## Avatares do Xbox 360 (open-avatar-lib)
- O outro jogador da sala online agora aparece com o **avatar do Xbox 360 dele** (corpo, roupas e rosto), com animacao
  de andar, correr e parado, no lugar do billboard. Cada console le o avatar do perfil logado (controle 0 a 3, o
  primeiro que tiver avatar) e o envia pela sala em segundo plano (167 mensagens de 6 bytes). Ate chegar, o billboard
  antigo continua aparecendo.
- A biblioteca fica em `open-avatar-lib/` (MIT, de github.com/F4b1-/open-avatar-lib, commit a84b971). Sem essa pasta o
  jogo compila como antes, sem avatares.
- O workflow agora baixa o xsdk com submodulos, usa o `glslang` do Linux (no lugar do `glslang.exe` do Windows) e gera
  `libxsc.so` para a lib compilar os shaders dos avatares.
- Como o jogo e em primeira pessoa, voce nao ve o proprio corpo, so o dos outros.
- Oclusao: o desenho por software nao escreve no depth da GPU; por isso o avatar e escondido quando a maior parte do
  corpo (5 alturas) esta atras de paredes/prateleiras (pode "aparecer/sumir" de uma vez em vez de ser cortado).
- `avatares.c` esta fora do `pc_test` (so console); o teste de PC continua igual.
- Nao verificado em console real nem no XEX: confira o log em `game:\` e a aba Actions.
