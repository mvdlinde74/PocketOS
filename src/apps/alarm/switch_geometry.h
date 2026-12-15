#pragma once

namespace pocketos_alarm {
// Visual dimensions only: the row's entire switch column remains tappable.
constexpr int visual_min(int a,int b){return a<b?a:b;}
constexpr int visual_max(int a,int b){return a>b?a:b;}
constexpr int row_radius(int w,int h){return visual_min(w,h)/5;}
struct SwitchGeometry {
    int x,y,w,h,radius,thumb_radius;
    constexpr int left()const{return x+radius;}
    constexpr int right()const{return x+w-1-radius;}
    constexpr int center_y()const{return y+radius;}
    constexpr int center_x()const{return x+w/2;}
};
constexpr SwitchGeometry switch_geometry(int x,int y,int w,int h){
    // Capsule about 7:4, thumb about 80% of its height. An odd height
    // puts both semicircular ends and the thumb on the same pixel centerline.
    const int limit=visual_min(h-4,(w-4)*4/7);
    int height=visual_min(visual_max(15,h*26/100),limit);
    if(height<7)return {x,y,0,0,0,0};
    if(height%2==0)--height;
    const int width=(height*7+2)/4;
    const int radius=height/2;
    const int thumb_radius=visual_min(radius-1,(height*4/5)/2);
    return {x+(w-width)/2,y+(h-height)/2,width,height,radius,thumb_radius};
}
}
