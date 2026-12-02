#include "bread3d.h"
#include "bread_tex.h"
#include "render.h"
#include <math.h>

void bread3d_draw(float cx, float y0, float cz, float yaw)
{
    /* Volume arredondado aproximado do saco de pao. */
    const float hw = 0.105f, hd = 0.075f, h = 0.34f;
    float c = cosf(yaw), s = sinf(yaw);
    r_boxy(cx, y0, cz, hw, h, hd, yaw, 0xFFFFB33D);
    static Tex tex;
    tex.w = BREAD_TEX_S; tex.h = BREAD_TEX_S; tex.px = bread_tex;
    /* Frente (-z), com a embalagem inteira visivel. */
    #define P(lx,ly,lz) ((V3){cx + c*(lx) + s*(lz), y0+(ly), cz - s*(lx) + c*(lz)})
    r_quad_tex(P(-hw*0.98f, h*0.98f, -hd-0.002f), P(hw*0.98f, h*0.98f, -hd-0.002f),
               P(hw*0.98f, h*0.02f, -hd-0.002f), P(-hw*0.98f, h*0.02f, -hd-0.002f), &tex, 1, 1.0f);
    #undef P
}
