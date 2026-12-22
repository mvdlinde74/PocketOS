#pragma once
#include <float.h>

// Shared KEHMRA finite-chord flattening, with an explicit caller-supplied
// depth/tolerance and bounded, allocation-free segment emission.
namespace pocketos_graphics { namespace native { namespace curves {
struct Point {float x,y;};
inline Point middle(Point a,Point b) {
    return {(a.x+b.x)*.5f,(a.y+b.y)*.5f};
}
inline bool flat(Point a,Point b,Point p,float tolerance=.125f) {
    const float limit=tolerance*tolerance;
    const float vx=b.x-a.x,vy=b.y-a.y,px=p.x-a.x,py=p.y-a.y;
    const float projection=px*vx+py*vy,length=vx*vx+vy*vy;
#if FLT_EVAL_METHOD == 2
    float t=length?projection/length:0;
    if(t<=0)t=0;
    if(t>=1)t=1;
    const float x=px-t*vx,y=py-t*vy;
    return x*x+y*y<=limit;
#else
    if(projection<=0)return px*px+py*py<=limit;
    if(projection>=length) {
        const float tx=p.x-b.x,ty=p.y-b.y;
        return tx*tx+ty*ty<=limit;
    }
    const float cross=vx*py-vy*px;
    return cross*cross<=limit*length;
#endif
}
// Return false on a rejected depth limit or emitter failure. The UI can
// choose to emit a best-effort final chord at its smaller fixed depth.
template<class Emit>
bool quadratic(Point a,Point c,Point b,float tolerance,unsigned limit,
               bool accept_limit,const Emit& emit,unsigned depth=0) {
    if(flat(a,b,c,tolerance))return emit(a,b);
    if(depth>=limit)return accept_limit&&emit(a,b);
    const Point ac=middle(a,c),cb=middle(c,b),mid=middle(ac,cb);
    return quadratic(a,ac,mid,tolerance,limit,accept_limit,emit,depth+1)&&
           quadratic(mid,cb,b,tolerance,limit,accept_limit,emit,depth+1);
}
template<class Emit>
bool cubic(Point a,Point c1,Point c2,Point b,float tolerance,unsigned limit,
           bool accept_limit,const Emit& emit,unsigned depth=0) {
    if(flat(a,b,c1,tolerance)&&flat(a,b,c2,tolerance))return emit(a,b);
    if(depth>=limit)return accept_limit&&emit(a,b);
    const Point ac=middle(a,c1),cc=middle(c1,c2),cb=middle(c2,b);
    const Point left=middle(ac,cc),right=middle(cc,cb),mid=middle(left,right);
    return cubic(a,ac,left,mid,tolerance,limit,accept_limit,emit,depth+1)&&
           cubic(mid,right,cb,b,tolerance,limit,accept_limit,emit,depth+1);
}
} } }
