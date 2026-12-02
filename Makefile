# Teste rapido no PC: make && ./pc_test  (gera capturas em /tmp/*.ppm)
pc_test: pc_test.c game.c render.c lobby_img.c prod_img.c game.h render.h
	$(CC) -O2 -Wall -DGAME_TEST -o $@ pc_test.c game.c render.c lobby_img.c prod_img.c -lm
