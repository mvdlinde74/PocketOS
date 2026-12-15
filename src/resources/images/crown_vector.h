#pragma once
#include <stdint.h>
// Native-size coverage of design/PocketOS_crown.svg; no heap or SVG runtime.
// The SVG's rotated polygon, band and round finials use the same coordinates.
namespace pocketos_crown {
struct Point {float x,y;};
inline bool inside(float x,float y,const Point* p,int n){
    bool result=false;
    for(int i=0,j=n-1;i<n;j=i++){
        if((p[i].y>y)!=(p[j].y>y) &&
           x<(p[j].x-p[i].x)*(y-p[i].y)/(p[j].y-p[i].y)+p[i].x)result=!result;
    }
    return result;
}
inline float distance2(float x,float y,Point a,Point b){
    const float dx=b.x-a.x,dy=b.y-a.y;
    const float len=dx*dx+dy*dy;
    float t=len>0?((x-a.x)*dx+(y-a.y)*dy)/len:0;
    if(t<0)t=0;
    if(t>1)t=1;
    const float xx=x-a.x-t*dx,yy=y-a.y-t*dy;
    return xx*xx+yy*yy;
}
inline int sample(float x,float y){
    const float dx=x-32,dy=y-32;
    x=32+0.848048f*dx+0.529919f*dy;
    y=32-0.529919f*dx+0.848048f*dy;
    constexpr Point body[]={{10,19},{23,30},{32,12},{41,30},{54,19},{49,47},{40.5f,48.5f},{32,49},{23.5f,48.5f},{15,47}};
    int color=inside(x,y,body,10)?1:0;
    for(int i=0;i<10;++i)if(distance2(x,y,body[i],body[(i+1)%10])<=1.5625f)color=2;
    constexpr Point band[]={{16,40},{24,41.5f},{32,42},{40,41.5f},{48,40}};
    for(int i=0;i<4;++i)if(distance2(x,y,band[i],band[i+1])<=1.0f)color=2;
    constexpr Point tips[]={{10,18},{32,11},{54,18}};
    for(auto p:tips){
        const float xx=x-p.x,yy=y-p.y,d=xx*xx+yy*yy;
        if(d<=20.25f)color=d<=6.25f?1:2;
    }
    return color;
}
struct Cache{
    static constexpr int limit=96;
    uint8_t gold[limit*limit]={},edge[limit*limit]={};
    int size=0;
    bool render(int n){
        if(n<1||n>limit)return false;
        if(n==size)return true;
        for(int y=0;y<n;++y)for(int x=0;x<n;++x){
            unsigned g=0,e=0;
            for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){
                const int c=sample((x+(sx+0.5f)/4)*64/n,(y+(sy+0.5f)/4)*64/n);
                g+=c==1;e+=c==2;
            }
            gold[y*n+x]=static_cast<uint8_t>((g+e)*255/16);
            edge[y*n+x]=static_cast<uint8_t>(g+e?e*255/(g+e):0);
        }
        size=n;return true;
    }
};
}
