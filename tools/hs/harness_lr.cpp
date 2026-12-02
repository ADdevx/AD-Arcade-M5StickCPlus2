// Banc de test du firmware COMPLET (main.cpp + tous les jeux) avec boutons scriptes.
// script : "<frame> A|B|P" appui d'une image ; "<frame> hold A|B|P <n>" maintenu n images ; "<frame> shot nom" ; "<frame> pref ns key val" ; "<frame> rtc y m d"
#include <M5Unified.h>
#include <Preferences.h>
#include <fstream>
#include <sstream>
#include "../../src/main.cpp"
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
static const char* OUT;
void M5Canvas::pushSprite(int,int) {}
static void dump(const char* name) {
  std::string base = std::string(OUT)+"/"+name;
  FILE* f=fopen((base+".ppm").c_str(),"wb"); fprintf(f,"P6\n240 135\n255\n");
  for (int i=0;i<240*135;i++){ uint16_t c=canvas.fb[i]; fputc(((c>>11)&31)<<3,f);fputc(((c>>5)&63)<<2,f);fputc((c&31)<<3,f);} fclose(f);
  FILE* t=fopen((base+".txt").c_str(),"w"); for (auto &r:g_texts) fprintf(t,"%d\t%d\t%d\t%g\t%d\t%d\t%s\n",r.x,r.y,r.font,r.size,r.datum,r.col,r.s.c_str()); fclose(t);
}
void lr_frame(bool aWp,bool aHeld,bool bWp,bool bHeld){ M5.BtnA.wp=aWp; M5.BtnA.held=aHeld; M5.BtnB.wp=bWp; M5.BtnB.held=bHeld; M5.BtnPWR.wp=M5.BtnPWR.held=false; M5.BtnA.tick(); M5.BtnB.tick(); M5.BtnPWR.tick(); g_us+=20000; }
int lr_tetris(bool); int lr_snake(bool);
int main(){ setup();
  printf("tetris A held, normal: dx=%d (attendu <0 : A a gauche sur Plus2)\n", lr_tetris(false));
  printf("tetris A held, flip  : dx=%d (attendu >0)\n", lr_tetris(true));
  int s=lr_snake(false); printf("snake A, normal: dir %d -> %d (attendu 0 -> 3 = haut, virage a gauche)\n", s/10, s%10);
  s=lr_snake(true); printf("snake A, flip  : dir %d -> %d (attendu 0 -> 1 = bas, virage a droite)\n", s/10, s%10);
  return 0; }
