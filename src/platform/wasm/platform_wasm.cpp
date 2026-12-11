#include "pocketos/pocket_os.h"
#include <new>

namespace {
constexpr int W=368,H=448;
uint16_t pixels[W*H]={};
uint32_t now=0;
uint16_t x=0,y=0;
bool down=false;
alignas(PocketOS) unsigned char storage[sizeof(PocketOS)]={};
PocketOS* os=nullptr;
char input[96]={};
bool init(void*,PocketOSPlatformState* s){s->video_ready=true;s->touch_ready=true;return true;}
void update(void*,PocketOSPlatformState* s){s->touch_x=x;s->touch_y=y;s->touching=down;}
uint32_t millis(void*){return now;}
uint16_t* fb(void*,size_t* n){if(n)*n=W*H;return pixels;}
void blit(void*,int,int,int,int,const uint16_t*,int){}
}
PocketOSPlatform pocket_os_platform_default(){PocketOSPlatform p;p.video_width=W;p.video_height=H;p.button_count=0;p.init=init;p.update=update;p.millis=millis;p.video_framebuffer=fb;p.video_blit_rgb565=blit;return p;}
extern "C" {
int boot(){if(os)return 0;os=new(storage) PocketOS(pocket_os_platform_default());if(!os->init()){os->~PocketOS();os=nullptr;return 0;}return 0x1337;}
void tick(uint32_t ms){now=ms;if(os)os->loop();}
uint16_t* framebuffer(){return pixels;}
int width(){return W;}
int height(){return H;}
void touch(int px,int py,int pressed){x=px<0?0:px>=W?W-1:px;y=py<0?0:py>=H?H-1:py;down=pressed!=0;}
char* command_buffer(){return input;}
int command(){input[95]=0;return os&&pocket_os_repl_execute(*os,input);}
int console_count(){return os?static_cast<int>(pocket_os_repl_output_count(*os)):0;}
const char* console_line(int i){return os&&i>=0&&i<console_count()?pocket_os_repl_output_line(*os,i):nullptr;}
}
