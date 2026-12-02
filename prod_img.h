#ifndef PROD_IMG_H_
#define PROD_IMG_H_
#include <stdint.h>
#define PROD_IMG_N 8
#define PROD_IMG_S 64
/* indice = produto: 0 Leite, 1 Pao, 2 Refrigerante, 3 Cereal, 4 Ovos, 5 Suco, 6 Macarrao, 7 Chocolate */
extern const uint32_t prod_img[PROD_IMG_N][PROD_IMG_S * PROD_IMG_S];
#endif
