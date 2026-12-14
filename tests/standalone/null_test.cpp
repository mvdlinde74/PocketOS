// RC1 null smoke, REPL renamed CONSOLE.
#include "pocketos/pocket_os.h"
#include "pocketos/console.h"
#include <memory>
#include <cstring>
PocketOSPlatform pocket_os_platform_null();
int main(){
    auto os=std::make_unique<PocketOS>(pocket_os_platform_null());
    if(!os->init())return 1;
    const char* line=pocket_os_console_output_line(*os,0);
    if(!line||std::strcmp(line,"OK.")!=0)return 2;
    bool video=false,network=false;
    for(size_t i=0;i<pocket_os_console_command_count();++i){
        const auto* c=pocket_os_console_command(i);
        if(std::strcmp(c->name,"video status")==0)video=true;
        if(std::strcmp(c->name,"network status")==0)network=true;
    }
    if(!video||network)return 3;
    for(int i=0;i<100;++i)os->loop();
    return 0;
}
