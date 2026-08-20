#pragma once
#include "pocketos/internal.h"
#include <memory>
struct TestPlatformState{uint32_t ms=0,us=0;int blits=0,last_x=0,last_y=0,last_w=0,last_h=0,last_stride=0;int tones=0,last_hz=0,last_ms=0;int brightness=-1;int scans=0;int serial=0;};
static TestPlatformState*TP=nullptr;
static uint32_t t_ms(void*){return TP?TP->ms:0;}static uint32_t t_us(void*){return TP?TP->us:0;}static void t_blit(void*,int x,int y,int w,int h,const uint16_t*,int stride){++TP->blits;TP->last_x=x;TP->last_y=y;TP->last_w=w;TP->last_h=h;TP->last_stride=stride;}static void t_tone(void*,int h,int m){++TP->tones;TP->last_hz=h;TP->last_ms=m;}static void t_bright(void*,int v){TP->brightness=v;}static void t_scan(void*){++TP->scans;}static void t_serial(void*,const char*){++TP->serial;}
static PocketOSPlatform make_platform(TestPlatformState&st){TP=&st;PocketOSGTestHooks h;h.millis=t_ms;h.micros=t_us;h.on_blit=t_blit;h.on_tone=t_tone;h.on_brightness=t_bright;h.on_network_scan=t_scan;h.on_serial=t_serial;pocket_os_platform_gtest_set_hooks(h);return pocket_os_platform_gtest();}
static std::unique_ptr<PocketOS> make_os(TestPlatformState&st){auto os=std::make_unique<PocketOS>(make_platform(st));EXPECT_TRUE(os->init());return os;}
