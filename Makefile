# Teste rapido no PC: make && ./pc_test  (gera capturas em /tmp/*.ppm)
pc_test: pc_test.c game.c render.c lobby_img.c prod_img.c milk3d.c milk_tex.c bread3d.c bread_tex.c cereal3d.c cereal_tex.c pasta3d.c pasta_tex.c juice3d.c juice_tex.c choco3d.c choco_tex.c game.h render.h
	$(CC) -O2 -Wall -DGAME_TEST -o $@ pc_test.c game.c render.c lobby_img.c prod_img.c milk3d.c milk_tex.c bread3d.c bread_tex.c cereal3d.c cereal_tex.c pasta3d.c pasta_tex.c juice3d.c juice_tex.c choco3d.c choco_tex.c -lm
