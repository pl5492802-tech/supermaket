#include "pasta3d.h"
#include "pasta_tex.h"
#include "render.h"
#include <math.h>

void pasta3d_draw(float cx, float y0, float cz, float yaw)
{
    const float hw=0.125f, hd=0.065f, h=0.34f;
    float c=cosf(yaw), s=sinf(yaw);
    r_boxy(cx,y0,cz,hw,h,hd,yaw,0xFF174AAB);
    static Tex tex; tex.w=PASTA_TEX_S; tex.h=PASTA_TEX_S; tex.px=pasta_tex;
#define P(lx,ly,lz) ((V3){cx+c*(lx)+s*(lz),y0+(ly),cz-s*(lx)+c*(lz)})
    r_quad_tex(P(-hw*0.99f,h*0.99f,-hd-0.002f),P(hw*0.99f,h*0.99f,-hd-0.002f),
               P(hw*0.99f,h*0.01f,-hd-0.002f),P(-hw*0.99f,h*0.01f,-hd-0.002f),&tex,1,1.0f);
#undef P
}
