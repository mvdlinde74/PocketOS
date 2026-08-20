#include "pocketos/internal.h"
namespace pocketos {
void Graphics::attach(uint16_t*b,size_t cap,int w,int h){pixels_=b;capacity_=cap;width_=w;height_=h;damage_={};}
void Graphics::begin_frame(){damage_={};}
void Graphics::damage(int x,int y,int w,int h){if(w<=0||h<=0)return;int x2=x+w,y2=y+h;x=clamp_int(x,0,width_);y=clamp_int(y,0,height_);x2=clamp_int(x2,0,width_);y2=clamp_int(y2,0,height_);if(x2<=x||y2<=y)return;if(!damage_.valid){damage_={x,y,x2-x,y2-y,true};return;}int nx=x<damage_.x?x:damage_.x,ny=y<damage_.y?y:damage_.y;int ex=x2>damage_.x+damage_.w?x2:damage_.x+damage_.w,ey=y2>damage_.y+damage_.h?y2:damage_.y+damage_.h;damage_={nx,ny,ex-nx,ey-ny,true};}
void Graphics::clear(uint16_t c){if(!ready())return;for(size_t i=0,n=(size_t)width_*height_;i<n;++i)pixels_[i]=c;damage(0,0,width_,height_);}
void Graphics::pixel(int x,int y,uint16_t c){if(!ready()||x<0||y<0||x>=width_||y>=height_)return;pixels_[(size_t)y*width_+x]=c;damage(x,y,1,1);}
void Graphics::line(int x0,int y0,int x1,int y1,uint16_t c){int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy;for(;;){pixel(x0,y0,c);if(x0==x1&&y0==y1)break;int e2=2*err;if(e2>=dy){err+=dy;x0+=sx;}if(e2<=dx){err+=dx;y0+=sy;}}}
void Graphics::rect(int x,int y,int w,int h,uint16_t c){line(x,y,x+w-1,y,c);line(x,y+h-1,x+w-1,y+h-1,c);line(x,y,x,y+h-1,c);line(x+w-1,y,x+w-1,y+h-1,c);}
void Graphics::fill_rect(int x,int y,int w,int h,uint16_t c){if(!ready()||w<=0||h<=0)return;int x0=clamp_int(x,0,width_),y0=clamp_int(y,0,height_),x1=clamp_int(x+w,0,width_),y1=clamp_int(y+h,0,height_);for(int yy=y0;yy<y1;++yy)for(int xx=x0;xx<x1;++xx)pixels_[(size_t)yy*width_+xx]=c;damage(x0,y0,x1-x0,y1-y0);}
void Graphics::round_rect(int x,int y,int w,int h,int r,uint16_t c,bool fill){if(r<=0){fill?fill_rect(x,y,w,h,c):rect(x,y,w,h,c);return;}r=clamp_int(r,1,(w<h?w:h)/2);if(fill){fill_rect(x+r,y,w-2*r,h,c);fill_rect(x,y+r,r,h-2*r,c);fill_rect(x+w-r,y+r,r,h-2*r,c);for(int yy=-r;yy<=r;++yy){int xx=(int)sqrtf((float)(r*r-yy*yy));line(x+r-xx,y+r+yy,x+w-r+xx-1,y+r+yy,c);line(x+r-xx,y+h-r-1+yy,x+w-r+xx-1,y+h-r-1+yy,c);}}else{for(int a=0;a<=90;++a){float q=a*0.0174532925f;int dx=(int)(cosf(q)*r),dy=(int)(sinf(q)*r);pixel(x+r-dx,y+r-dy,c);pixel(x+w-r-1+dx,y+r-dy,c);pixel(x+r-dx,y+h-r-1+dy,c);pixel(x+w-r-1+dx,y+h-r-1+dy,c);}line(x+r,y,x+w-r-1,y,c);line(x+r,y+h-1,x+w-r-1,y+h-1,c);line(x,y+r,x,y+h-r-1,c);line(x+w-1,y+r,x+w-1,y+h-r-1,c);}}
void Graphics::circle(int cx,int cy,int r,uint16_t c){int x=r,y=0,err=0;while(x>=y){pixel(cx+x,cy+y,c);pixel(cx+y,cy+x,c);pixel(cx-y,cy+x,c);pixel(cx-x,cy+y,c);pixel(cx-x,cy-y,c);pixel(cx-y,cy-x,c);pixel(cx+y,cy-x,c);pixel(cx+x,cy-y,c);++y;if(err<=0)err+=2*y+1;if(err>0){--x;err-=2*x+1;}}}
void Graphics::fill_circle(int cx,int cy,int r,uint16_t c){for(int y=-r;y<=r;++y){int x=(int)sqrtf((float)(r*r-y*y));line(cx-x,cy+y,cx+x,cy+y,c);}}
void Graphics::triangle(int x0,int y0,int x1,int y1,int x2,int y2,uint16_t c){line(x0,y0,x1,y1,c);line(x1,y1,x2,y2,c);line(x2,y2,x0,y0,c);}
static int edge(int ax,int ay,int bx,int by,int cx,int cy){return (cx-ax)*(by-ay)-(cy-ay)*(bx-ax);}
void Graphics::fill_triangle(int x0,int y0,int x1,int y1,int x2,int y2,uint16_t c){int minx=x0<x1?(x0<x2?x0:x2):(x1<x2?x1:x2),maxx=x0>x1?(x0>x2?x0:x2):(x1>x2?x1:x2);int miny=y0<y1?(y0<y2?y0:y2):(y1<y2?y1:y2),maxy=y0>y1?(y0>y2?y0:y2):(y1>y2?y1:y2);int area=edge(x0,y0,x1,y1,x2,y2);for(int y=miny;y<=maxy;++y)for(int x=minx;x<=maxx;++x){int w0=edge(x1,y1,x2,y2,x,y),w1=edge(x2,y2,x0,y0,x,y),w2=edge(x0,y0,x1,y1,x,y);if((area>=0&&w0>=0&&w1>=0&&w2>=0)||(area<0&&w0<=0&&w1<=0&&w2<=0))pixel(x,y,c);}}

// Printable ASCII in the classic 5x7 column format. Keeping the font embedded
// preserves the freestanding target while avoiding placeholder boxes in values.
static const uint8_t ASCII_20_2F[16][5] = {
    {0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},
    {0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x14,8,0x3E,8,0x14},{8,8,0x3E,8,8},
    {0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2}
};
static const uint8_t DIGITS[10][5] = {
    {0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},
    {0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},
    {0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E}
};
static const uint8_t ASCII_3A_40[7][5] = {
    {0,0x36,0x36,0,0},{0,0x56,0x36,0,0},{8,0x14,0x22,0x41,0},
    {0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},{0x32,0x49,0x79,0x41,0x3E}
};
static const uint8_t UPPERCASE[26][5] = {
    {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},
    {0x3E,0x41,0x49,0x49,0x7A},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},
    {0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
    {0x7F,2,0x0C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},{0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},
    {7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}
};
static const uint8_t ASCII_5B_60[6][5] = {
    {0,0x7F,0x41,0x41,0},{2,4,8,0x10,0x20},{0,0x41,0x41,0x7F,0},
    {4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},{0,1,2,4,0}
};
static const uint8_t LOWERCASE[26][5] = {
    {0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},
    {0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},{8,0x7E,9,1,2},
    {0x0C,0x52,0x52,0x52,0x3E},{0x7F,8,4,4,0x78},{0,0x44,0x7D,0x40,0},
    {0x20,0x40,0x44,0x3D,0},{0x7F,0x10,0x28,0x44,0},{0,0x41,0x7F,0x40,0},
    {0x7C,4,0x18,4,0x78},{0x7C,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},
    {0x7C,0x14,0x14,0x14,8},{8,0x14,0x14,0x18,0x7C},{0x7C,8,4,4,8},
    {0x48,0x54,0x54,0x54,0x20},{4,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x20,0x7C},
    {0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},
    {0x0C,0x50,0x50,0x50,0x3C},{0x44,0x64,0x54,0x4C,0x44}
};
static const uint8_t ASCII_7B_7E[4][5] = {
    {0,8,0x36,0x41,0},{0,0,0x7F,0,0},{0,0x41,0x36,8,0},{8,4,8,0x10,8}
};

static const uint8_t* glyph_columns(char ch) {
    const uint8_t code = static_cast<uint8_t>(ch);
    if (code >= 0x20 && code <= 0x2F) return ASCII_20_2F[code - 0x20];
    if (code >= '0' && code <= '9') return DIGITS[code - '0'];
    if (code >= 0x3A && code <= 0x40) return ASCII_3A_40[code - 0x3A];
    if (code >= 'A' && code <= 'Z') return UPPERCASE[code - 'A'];
    if (code >= 0x5B && code <= 0x60) return ASCII_5B_60[code - 0x5B];
    if (code >= 'a' && code <= 'z') return LOWERCASE[code - 'a'];
    if (code >= 0x7B && code <= 0x7E) return ASCII_7B_7E[code - 0x7B];
    return ASCII_3A_40['?' - 0x3A];
}

void Graphics::glyph(int x,int y,int scale,uint16_t c,char ch){const uint8_t*cols=glyph_columns(ch);for(int xx=0;xx<5;++xx)for(int yy=0;yy<7;++yy)if(cols[xx]&(1u<<yy))fill_rect(x+xx*scale,y+yy*scale,scale,scale,c);}
void Graphics::text(int x,int y,int scale,uint16_t c,const char*t){if(scale<1)scale=1;for(;t&&*t;++t,x+=6*scale)glyph(x,y,scale,c,*t);}
void Graphics::image(const PocketOSImage&img,int x,int y,int scale,uint16_t mono){if(!img.pixels||!img.width||!img.height||scale<1)return;if(img.type==PocketOSImageType::Mono1Bpp){const uint32_t*rows=(const uint32_t*)img.pixels;for(int yy=0;yy<img.height;++yy){uint32_t row=rows[yy];for(int xx=0;xx<img.width&&xx<32;++xx)if(row&(1UL<<(31-xx)))fill_rect(x+xx*scale,y+yy*scale,scale,scale,mono);}}else if(img.type==PocketOSImageType::RGB565){const uint16_t*p=(const uint16_t*)img.pixels;for(int yy=0;yy<img.height;++yy)for(int xx=0;xx<img.width;++xx){uint16_t c=p[(size_t)yy*img.width+xx];fill_rect(x+xx*scale,y+yy*scale,scale,scale,c);}}}
}
