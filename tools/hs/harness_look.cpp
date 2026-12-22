// Banc v1.10.5 : joue Invaders, Meteors et Stack en lisant leurs variables internes (vagues, etoiles, score apres 220 blocs).
// Compiler avec tools/hs/build_fix.sh ; code de sortie 0 = tout est bon.
#include <M5Unified.h>
#include <Preferences.h>
#include <fstream>
#include <sstream>
#include "../../src/main.cpp"
#include "../../src/invaders.cpp"
#include "../../src/space.cpp"
#include "../../src/stack.cpp"
#include "../../src/breakout.cpp"
#include "../../src/ski.cpp"
#include "../../src/maze.cpp"
#include <chrono>
lgfx::IFont fonts::Font0{0}, fonts::Font2{2}, fonts::Font4{4}, fonts::Font8{8}, fonts::Font8x8C64{9}, fonts::AsciiFont8x16{10};
std::vector<TextRec> g_texts; M5_ M5; Ser_ Serial;
std::map<std::string,int>& Preferences::store() { static std::map<std::string,int> m; return m; }
static uint32_t g_us = 1000000, g_rand = 12345;
uint32_t micros() { return g_us; } uint32_t millis() { return g_us/1000; } void delay(uint32_t ms) { }
uint32_t esp_random() { g_rand = g_rand*1664525u+1013904223u; return g_rand>>8; }
static float g_ax=0,g_ay=0,g_az=1;
void Imu_::getAccel(float* x,float* y,float* z) { *x=g_ax; *y=g_ay; *z=g_az; }
static m5::rtc_date_t g_rtc;
static m5::rtc_time_t g_rtt{10,30,0}; m5::rtc_time_t Rtc_::getTime(){return g_rtt;} void Rtc_::setTime(const m5::rtc_time_t& t){g_rtt=t; fprintf(stderr,"RTC time %d:%02d\n",t.hours,t.minutes);}
m5::rtc_date_t Rtc_::getDate() { return g_rtc; } void Rtc_::setDate(const m5::rtc_date_t& d) { g_rtc = d; fprintf(stderr, "RTC set %d-%d-%d\n", d.year, d.month, d.date); }
void M5Canvas::pushSprite(int,int) {}
static int bad = 0;
static void check(bool ok, const char* what) { printf("%s %s\n", ok ? "OK  " : "FAIL", what); if (!ok) bad++; }
static void tickF(void (*fn)(), bool a = false) { M5.BtnA.wp = a; g_us += 20000; g_texts.clear(); fn(); M5.BtnA.wp = false; }

static void ppm(const char* n) { FILE* f=fopen(n,"wb"); fprintf(f,"P6\n240 135\n255\n"); for(int i=0;i<240*135;i++){ uint16_t v=((uint16_t*)canvas.getBuffer())[i]; unsigned char c[3]={(unsigned char)((v>>11)*255/31),(unsigned char)(((v>>5)&63)*255/63),(unsigned char)((v&31)*255/31)}; fwrite(c,1,3,f);} fclose(f); }
template<class F> static void cost(const char* n, F r) { auto a=std::chrono::steady_clock::now(); for(int i=0;i<1500;i++) r(); auto b=std::chrono::steady_clock::now(); printf("%-9s %6.1f us\n",n,std::chrono::duration<double,std::micro>(b-a).count()/1500); }
int main(){ canvas.createSprite(240,135);
 { using namespace stack; begin(); tickF(stack::loop,true); int k=0; auto go=[&](int t){ for(;k<t;k++){ for(int q=0;q<30;q++) tickF(stack::loop); mx=LY[n-1].x+(k%4==2?3:0); mw=LY[n-1].w; if(mw<30&&k%4==2) mx=LY[n-1].x; drop(); } for(int q=0;q<8;q++) tickF(stack::loop);} ; go(5); ppm("tr4/k0.ppm"); go(20); ppm("tr4/k1.ppm"); go(40); ppm("tr4/k2.ppm"); cost("stack",stack::render);}
 { using namespace breakout; begin(); tickF(breakout::loop,true); level=3; buildLevel(); hp[0][3]=1; for(int q=0;q<30;q++) tickF(breakout::loop); ppm("tr4/k3.ppm"); cost("breakout",breakout::render);}
 { using namespace ski; begin(); tickF(ski::loop,true); for(int q=0;q<200;q++) tickF(ski::loop); cost("slalom",ski::render);}
 { using namespace maze; begin(); tickF(maze::loop,true); level=9; newLevel(); state=PLAY; for(int q=0;q<30;q++) tickF(maze::loop); ppm("tr4/k4.ppm"); cost("maze",maze::render);}
 { using namespace invaders; begin(); tickF(invaders::loop,true); cost("invaders",invaders::render);}
 { using namespace space; begin(); tickF(space::loop,true); for(int q=0;q<300;q++) tickF(space::loop); cost("meteors",space::render);}
}
