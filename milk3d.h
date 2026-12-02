#ifndef MILK3D_H_
#define MILK3D_H_
/* Caixa de leite 3D (corpo + telhado de duas aguas), com a arte do produto. Centro (cx,cz) na base y0; yaw 0 = frente para -z */
void milk3d_draw(float cx, float y0, float cz, float yaw);
#define MILK3D_W 0.075f   /* meia-largura */
#define MILK3D_D 0.072f   /* meia-profundidade */
#endif
