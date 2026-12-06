#pragma once
#include "font6x10.h"
static Mode holidayPrior=OFF;static uint8_t holidayPriorScene=0;
static void renderDigit(int x,int y,int n,CRGB c){if(n<0||n>9)return;for(int j=0;j<5;j++)for(int i=0;i<3;i++)if(digits[n][j]&(4>>i))box(x+2*i,y+2*j,2,2,c);}
static void renderFour(unsigned a,unsigned b,bool colon,CRGB c){renderDigit(0,11,a/10%10,c);renderDigit(8,11,a%10,c);renderDigit(18,11,b/10%10,c);renderDigit(26,11,b%10,c);if(colon){box(15,13,2,2,c);box(15,17,2,2,c);}}
static uint32_t nextCodepoint(const String &s,size_t &i){uint8_t a=s[i++];if(a<128)return a;unsigned n=a<0xe0?1:a<0xf0?2:3;uint32_t c=a&((1U<<(6-n))-1);while(n--&&i<s.length())c=(c<<6)|(uint8_t(s[i++])&63);return c;}
static unsigned glyphIndex(uint32_t c){if(c>=32&&c<=126)return c-32;if(c>=0x410&&c<0x450)return 95+c-0x410;if(c==0x401)return 159;if(c==0x451)return 160;return '?' - 32;}
static void textScroll(const String &s,uint32_t t,CRGB c,int y=11){int n=0;for(size_t i=0;i<s.length();){nextCodepoint(s,i);n++;}int period=32+n*7;int x=32-int((t/85)%period);for(size_t i=0;i<s.length();){unsigned g=glyphIndex(nextCodepoint(s,i));if(x>-6&&x<32)for(int j=0;j<10;j++)for(int k=0;k<6;k++)if(font6x10[g][j]&(1<<(5-k)))px(x+k,y+j,c);x+=7;}}
static uint32_t secondsToNewYear(time_t now){struct tm target{};localtime_r(&now,&target);target.tm_year++;target.tm_mon=0;target.tm_mday=1;target.tm_hour=target.tm_min=target.tm_sec=0;target.tm_isdst=-1;time_t at=mktime(&target);return at>now?uint32_t(at-now):0;}
static bool holidayAt(time_t now){struct tm tm{};localtime_r(&now,&tm);return (tm.tm_mon==11&&tm.tm_mday==31&&tm.tm_hour==23&&tm.tm_min==59)||(tm.tm_mon==0&&tm.tm_mday==1&&tm.tm_hour==0&&tm.tm_min<5);}
static void renderExtra(uint32_t t){
  if(mode==SCROLL){textScroll(scrollText,t,gold);return;}
  if(!clockValid()){textScroll(String("НЕТ ВРЕМЕНИ"),t,snow);return;}
  time_t now=time(nullptr);struct tm tm{};localtime_r(&now,&tm);
  if(mode==CLOCK){renderFour(tm.tm_hour,tm.tm_min,tm.tm_sec%2==0,gold);return;}
  uint32_t s=secondsToNewYear(now);
  if(mode==SPECIAL&&tm.tm_mon==0){if(tm.tm_min<1)fireworks(t);else if((t/4000)%2&&tm.tm_year==127)year(t);else textScroll(String("С НОВЫМ ГОДОМ!"),t,gold);return;}
  if(s<60){renderDigit(8,11,s/10,red);renderDigit(18,11,s%10,gold);}
  else if(s<3600){renderFour(s/60,s%60,true,gold);}
  else if(s<86400){renderFour(s/3600,(s/60)%60,true,gold);}
  else {char text[48];snprintf(text,sizeof(text),"%lu Д %02lu Ч",(unsigned long)(s/86400),(unsigned long)((s/3600)%24));textScroll(String(text),t,gold);}
}
static void holidayTick(){bool active=holidayEnabled&&clockValid()&&holidayAt(time(nullptr));
  if(!active){if(holidayWindow&&mode==SPECIAL){if(schedule.enabled){resetSchedule();}else select(holidayPrior,holidayPriorScene);}holidayWindow=false;holidayCanceled=false;return;}
  if(!holidayWindow){holidayWindow=true;holidayCanceled=false;holidayPrior=mode;holidayPriorScene=scene;}
  if(!holidayCanceled&&!outputLocked()&&mode!=SPECIAL)select(SPECIAL,scene);
}
