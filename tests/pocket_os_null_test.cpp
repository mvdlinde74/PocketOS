#include "pocketos/pocket_os.h"
#include <memory>
int main(){auto os=std::make_unique<PocketOS>(pocket_os_platform_null());if(!os->init())return 1;for(int i=0;i<100;++i)os->loop();return 0;}
