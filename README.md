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
| A | usar, pegar caixa, colocar item (segure), passar item no caixa |
| B | soltar caixa |
| Esquerda/Direita na prateleira | mudar o preco |
| BACK | sair |

1. Va ao **computador** (fundo, lado direito), compre caixas de produtos (A / Y para finalizar).
2. As caixas chegam na **faixa amarela** (direita). Pegue uma (A), mire numa prateleira e **segure A** para abastecer.
3. Ao pegar qualquer caixa de produto, as abas de papelao abrem gradualmente enquanto ela fica na mao; ao soltar, a caixa volta a ficar fechada. Dentro da caixa aberta aparecem quatro unidades individuais do produto (leites, paes, cereais, sucos, macarrao, chocolates e os demais itens), em miniatura e com as texturas disponiveis.
4. Mire na **placa** ao lado da porta e aperte A para abrir a loja.
5. Atenda no **caixa** (atras do balcao): segure A para passar os itens e, se for dinheiro, devolva o troco certo.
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
