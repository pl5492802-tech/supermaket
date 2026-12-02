#include "choco3d.h"
#include "choco_tex.h"
#include "render.h"
#include <math.h>

void choco3d_draw(float cx, float y0, float cz, float yaw)
{
    const float hw=0.145f, hd=0.045f, h=0.15f;
    float c=cosf(yaw), s=sinf(yaw);
    r_boxy(cx,y0,cz,hw,h,hd,yaw,0xFF6B2414);
    static Tex tex={CHOCO_TEX_W,CHOCO_TEX_H,choco_tex};
#define P(lx,ly,lz) ((V3){cx+c*(lx)+s*(lz),y0+(ly),cz-s*(lx)+c*(lz)})
    r_quad_tex(P(-hw*0.99f,h*0.99f,-hd-0.002f),P(hw*0.99f,h*0.99f,-hd-0.002f),
               P(hw*0.99f,h*0.01f,-hd-0.002f),P(-hw*0.99f,h*0.01f,-hd-0.002f),&tex,1,1.0f);
#undef P
}
