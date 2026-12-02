#include "milk3d.h"
#include "milk_tex.h"
#include "render.h"
#include <math.h>

void milk3d_draw(float cx, float y0, float cz, float yaw)
{
    const float hw = MILK3D_W, hd = MILK3D_D, hb = 0.28f, hg = 0.075f;
    float c = cosf(yaw), s = sinf(yaw);
#define P(lx, ly, lz) ((V3){ cx + c * (lx) + s * (lz), y0 + (ly), cz - s * (lx) + c * (lz) })
    /* faces vistas de fora: a=sup-esq b=sup-dir c=inf-dir d=inf-esq */
    r_quad_tex(P(-hw, hb, -hd), P(hw, hb, -hd), P(hw, 0, -hd), P(-hw, 0, -hd), milk_front, 3, 0.96f);   /* frente (-z) */
    r_quad_tex(P(hw, hb, hd), P(-hw, hb, hd), P(-hw, 0, hd), P(hw, 0, hd), milk_front, 3, 0.80f);       /* costas (+z) */
    r_quad_tex(P(hw, hb, -hd), P(hw, hb, hd), P(hw, 0, hd), P(hw, 0, -hd), milk_side, 3, 0.80f);        /* lado +x */
    r_quad_tex(P(-hw, hb, hd), P(-hw, hb, -hd), P(-hw, 0, -hd), P(-hw, 0, hd), milk_side, 3, 0.74f);    /* lado -x */
    /* telhado: duas aguas com a arte do topo (tampa e aba) */
    r_quad_tex(P(-hw, hb + hg, 0), P(hw, hb + hg, 0), P(hw, hb, -hd), P(-hw, hb, -hd), milk_roof, 3, 1.0f);
    r_quad_tex(P(hw, hb + hg, 0), P(-hw, hb + hg, 0), P(-hw, hb, hd), P(hw, hb, hd), milk_roof, 3, 0.85f);
    /* empenas (triangulos) nas laterais */
    r_quad(P(hw, hb, -hd), P(hw, hb, hd), P(hw, hb + hg, 0), P(hw, hb + hg, 0), 0xFF2A63B8, 0.8f);
    r_quad(P(-hw, hb, hd), P(-hw, hb, -hd), P(-hw, hb + hg, 0), P(-hw, hb + hg, 0), 0xFF2A63B8, 0.7f);
#undef P
}
