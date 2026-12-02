#include "juice3d.h"
#include "juice_tex.h"
#include "render.h"
#include <math.h>

void juice3d_draw(float cx, float y0, float cz, float yaw)
{
    const float hw=0.090f, hd=0.070f, h=0.40f;
    float c=cosf(yaw), s=sinf(yaw);
    /* corpo laranja com gargalo e tampa dando profundidade */
    r_boxy(cx,y0,cz,hw,h*0.82f,hd,yaw,0xFFFF9418);
    r_boxy(cx,y0+h*0.82f,cz,hw*0.42f,h*0.18f,hd*0.48f,yaw,0xFFFF7810);
    static Tex tex={JUICE_TEX_W,JUICE_TEX_H,juice_tex};
#define P(lx,ly,lz) ((V3){cx+c*(lx)+s*(lz),y0+(ly),cz-s*(lx)+c*(lz)})
    r_quad_tex(P(-hw*1.02f,h,-hd-0.002f),P(hw*1.02f,h,-hd-0.002f),
               P(hw*1.02f,0,-hd-0.002f),P(-hw*1.02f,0,-hd-0.002f),&tex,1,1.0f);
#undef P
}
