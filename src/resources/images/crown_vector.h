#pragma once
#include <stdint.h>
// Geometry derived from KEHMRA design/crown.svg (blob 6ec5965fb0a8a7a5476573655b068220b73ebe9c).
// Original cubic path flattened into 16 subdivisions per segment, original transforms and colors.
namespace pocketos_crown {
struct Point{float x,y;};
inline constexpr Point outline[]={{47.26973f,16.73019f},
    {46.43269f,15.93102f},
    {45.54674f,15.33457f},
    {44.62809f,14.93090f},
    {43.69296f,14.71005f},
    {42.75758f,14.66209f},
    {41.83816f,14.77706f},
    {40.95093f,15.04502f},
    {40.11209f,15.45602f},
    {39.33788f,16.00011f},
    {38.64451f,16.66735f},
    {38.04820f,17.44778f},
    {37.56518f,18.33147f},
    {37.21165f,19.30846f},
    {37.00385f,20.36881f},
    {36.95799f,21.50258f},
    {37.09028f,22.69980f},
    {36.52646f,23.15508f},
    {35.84098f,23.60637f},
    {35.05000f,24.04656f},
    {34.16971f,24.46856f},
    {33.21627f,24.86523f},
    {32.20586f,25.22949f},
    {31.15465f,25.55422f},
    {30.07883f,25.83231f},
    {28.99455f,26.05665f},
    {27.91799f,26.22013f},
    {26.86534f,26.31565f},
    {25.85275f,26.33609f},
    {24.89641f,26.27435f},
    {24.01249f,26.12333f},
    {23.21717f,25.87590f},
    {22.52661f,25.52496f},
    {21.92999f,25.09451f},
    {21.40402f,24.61698f},
    {20.94617f,24.09791f},
    {20.55391f,23.54285f},
    {20.22473f,22.95731f},
    {19.95609f,22.34686f},
    {19.74546f,21.71702f},
    {19.59033f,21.07334f},
    {19.48816f,20.42136f},
    {19.43643f,19.76661f},
    {19.43262f,19.11464f},
    {19.47419f,18.47099f},
    {19.55862f,17.84119f},
    {19.68339f,17.23078f},
    {19.84597f,16.64531f},
    {20.04383f,16.09031f},
    {20.75015f,15.83881f},
    {21.36260f,15.49264f},
    {21.88075f,15.06674f},
    {22.30418f,14.57607f},
    {22.63244f,14.03555f},
    {22.86512f,13.46013f},
    {23.00178f,12.86475f},
    {23.04200f,12.26436f},
    {22.98534f,11.67390f},
    {22.83138f,11.10830f},
    {22.57969f,10.58252f},
    {22.22984f,10.11150f},
    {21.78140f,9.71017f},
    {21.23395f,9.39348f},
    {20.58704f,9.17637f},
    {19.84026f,9.07378f},
    {19.38212f,9.03706f},
    {18.92229f,9.08914f},
    {18.46926f,9.22398f},
    {18.03154f,9.43554f},
    {17.61762f,9.71779f},
    {17.23598f,10.06467f},
    {16.89513f,10.47014f},
    {16.60356f,10.92817f},
    {16.36977f,11.43272f},
    {16.20224f,11.97773f},
    {16.10948f,12.55717f},
    {16.09997f,13.16499f},
    {16.18221f,13.79517f},
    {16.36469f,14.44164f},
    {16.65592f,15.09837f},
    {17.06438f,15.75932f},
    {16.87377f,16.46134f},
    {16.60808f,17.22458f},
    {16.27450f,18.03936f},
    {15.88024f,18.89600f},
    {15.43250f,19.78482f},
    {14.93847f,20.69616f},
    {14.40536f,21.62032f},
    {13.84037f,22.54763f},
    {13.25070f,23.46841f},
    {12.64354f,24.37299f},
    {12.02609f,25.25169f},
    {11.40557f,26.09482f},
    {10.78916f,26.89271f},
    {10.18407f,27.63568f},
    {9.59749f,28.31405f},
    {9.03663f,28.91815f},
    {9.65927f,29.54823f},
    {10.37733f,30.25419f},
    {11.17642f,31.02445f},
    {12.04214f,31.84740f},
    {12.96011f,32.71143f},
    {13.91593f,33.60494f},
    {14.89522f,34.51635f},
    {15.88359f,35.43404f},
    {16.86663f,36.34641f},
    {17.82997f,37.24186f},
    {18.75922f,38.10880f},
    {19.63997f,38.93561f},
    {20.45785f,39.71071f},
    {21.19845f,40.42249f},
    {21.84740f,41.05934f},
    {22.39030f,41.60968f},
    {22.94063f,42.15257f},
    {23.57748f,42.80152f},
    {24.28926f,43.54213f},
    {25.06435f,44.36001f},
    {25.89117f,45.24076f},
    {26.75810f,46.17001f},
    {27.65356f,47.13335f},
    {28.56592f,48.11640f},
    {29.48361f,49.10477f},
    {30.39501f,50.08406f},
    {31.28853f,51.03988f},
    {32.15256f,51.95786f},
    {32.97550f,52.82358f},
    {33.74575f,53.62267f},
    {34.45172f,54.34073f},
    {35.08180f,54.96337f},
    {35.68590f,54.40251f},
    {36.36427f,53.81594f},
    {37.10724f,53.21085f},
    {37.90514f,52.59444f},
    {38.74828f,51.97393f},
    {39.62698f,51.35649f},
    {40.53156f,50.74934f},
    {41.45235f,50.15967f},
    {42.37967f,49.59469f},
    {43.30384f,49.06159f},
    {44.21518f,48.56757f},
    {45.10401f,48.11983f},
    {45.96066f,47.72558f},
    {46.77544f,47.39201f},
    {47.53868f,47.12632f},
    {48.24069f,46.93571f},
    {48.90164f,47.34417f},
    {49.55837f,47.63539f},
    {50.20485f,47.81788f},
    {50.83502f,47.90012f},
    {51.44284f,47.89061f},
    {52.02228f,47.79785f},
    {52.56729f,47.63032f},
    {53.07183f,47.39652f},
    {53.52986f,47.10495f},
    {53.93534f,46.76410f},
    {54.28222f,46.38247f},
    {54.56446f,45.96854f},
    {54.77602f,45.53082f},
    {54.91087f,45.07780f},
    {54.96295f,44.61796f},
    {54.92622f,44.15982f},
    {54.82363f,43.41303f},
    {54.60653f,42.76613f},
    {54.28984f,42.21867f},
    {53.88851f,41.77023f},
    {53.41748f,41.42038f},
    {52.89170f,41.16869f},
    {52.32611f,41.01473f},
    {51.73565f,40.95808f},
    {51.13526f,40.99829f},
    {50.53989f,41.13496f},
    {49.96447f,41.36763f},
    {49.42395f,41.69590f},
    {48.93327f,42.11932f},
    {48.50738f,42.63747f},
    {48.16121f,43.24992f},
    {47.90971f,43.95625f},
    {47.35471f,44.15411f},
    {46.76924f,44.31669f},
    {46.15883f,44.44146f},
    {45.52903f,44.52589f},
    {44.88538f,44.56746f},
    {44.23341f,44.56365f},
    {43.57867f,44.51192f},
    {42.92668f,44.40975f},
    {42.28301f,44.25462f},
    {41.65317f,44.04399f},
    {41.04272f,43.77535f},
    {40.45719f,43.44616f},
    {39.90212f,43.05391f},
    {39.38305f,42.59606f},
    {38.90553f,42.07009f},
    {38.47508f,41.47346f},
    {38.12414f,40.78290f},
    {37.87671f,39.98758f},
    {37.72569f,39.10365f},
    {37.66395f,38.14731f},
    {37.68439f,37.13473f},
    {37.77991f,36.08207f},
    {37.94339f,35.00551f},
    {38.16773f,33.92123f},
    {38.44582f,32.84540f},
    {38.77055f,31.79419f},
    {39.13480f,30.78378f},
    {39.53148f,29.83034f},
    {39.95347f,28.95004f},
    {40.39366f,28.15906f},
    {40.84495f,27.47358f},
    {41.30023f,26.90976f},
    {42.24948f,27.12774f},
    {43.19014f,27.14160f},
    {44.10759f,26.97066f},
    {44.98720f,26.63426f},
    {45.81436f,26.15175f},
    {46.57445f,25.54245f},
    {47.25284f,24.82570f},
    {47.83492f,24.02084f},
    {48.30606f,23.14720f},
    {48.65164f,22.22412f},
    {48.85705f,21.27093f},
    {48.90766f,20.30698f},
    {48.78885f,19.35159f},
    {48.48601f,18.42411f},
    {47.98451f,17.54386f},
    {47.26973f,16.73019f}};
struct Circle{float x,y,r;};
inline constexpr Circle jewels[]={{19.55638f,12.54692f,2.11267f},{43.11037f,20.65608f,3.85020f},{51.38255f,44.47565f,2.11267f}};
inline int sample(float x,float y){
    constexpr int n=sizeof(outline)/sizeof(outline[0]);
    bool inside=false;
    for(int i=0,j=n-1;i<n;j=i++){
        if((outline[i].y>y)!=(outline[j].y>y)&&
           x<(outline[j].x-outline[i].x)*(y-outline[i].y)/(outline[j].y-outline[i].y)+outline[i].x)inside=!inside;
    }
    for(int i=0;i<3;++i){
        const auto c=jewels[i];const float dx=x-c.x,dy=y-c.y;
        if(dx*dx+dy*dy<=c.r*c.r)return i+2;
    }
    return inside?1:0;
}
// The samples of one height. The outline is walked once, for the places
// where it crosses that height; a sample then counts the crossings to its
// right. That is sample() with the work of the row done once, and it gives
// the same answer for every x. A row with more crossings than it has room
// for leaves every sample to sample(). The outline crosses a height four
// times at most, so no Row does; a test with less room shows that it works.
template<int Room>class RowOf{
public:
    explicit RowOf(float y):y_(y){
        constexpr int n=sizeof(outline)/sizeof(outline[0]);
        for(int i=0,j=n-1;i<n;j=i++){
            if((outline[i].y>y)==(outline[j].y>y))continue;
            if(count_==Room){count_=-1;break;}
            crossings_[count_++]=(outline[j].x-outline[i].x)*(y-outline[i].y)/(outline[j].y-outline[i].y)+outline[i].x;
        }
    }
    bool fits()const{return count_>=0;}
    int sample(float x)const{
        if(!fits())return pocketos_crown::sample(x,y_);
        bool inside=false;
        for(int i=0;i<count_;++i)if(x<crossings_[i])inside=!inside;
        for(int i=0;i<3;++i){
            const auto c=jewels[i];const float dx=x-c.x,dy=y_-c.y;
            if(dx*dx+dy*dy<=c.r*c.r)return i+2;
        }
        return inside?1:0;
    }
private:
    float y_,crossings_[Room];
    int count_=0;
};
using Row=RowOf<8>;
template<int Limit> struct CacheOf{
    static constexpr int limit=Limit;
    uint8_t masks[4][limit*limit]={};
    int size=0;
    bool render(int n){
        if(n<1||n>limit)return false;
        if(n==size)return true;
        // Four samples a pixel each way; sample `sub` of pixel `cell` lies here.
        const auto at=[n](int cell,int sub){return (cell+(sub+0.5f)/4)*64/n;};
        for(int y=0;y<n;++y){
            const Row rows[4]={Row(at(y,0)),Row(at(y,1)),Row(at(y,2)),Row(at(y,3))};
            for(int x=0;x<n;++x){
                unsigned counts[5]={};
                for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx)
                    ++counts[rows[sy].sample(at(x,sx))];
                // Draw the silhouette first, then each original jewel color.
                unsigned total=16-counts[0];
                masks[0][y*n+x]=static_cast<uint8_t>(total*255/16);
                for(int k=1;k<4;++k){
                    masks[k][y*n+x]=static_cast<uint8_t>(total?counts[k+1]*255/total:0);
                    if(counts[k+1]>total)total=0;
                }
            }
        }
        size=n;return true;
    }
};
using Cache=CacheOf<96>;
}
