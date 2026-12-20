// SPDX-License-Identifier: MIT
// RGL HDD Optimizer PS3 - experimental APM control.
// ATA transport based on public PS3 Health and Linux ps3disk documentation.
#include <ppu-lv2.h>
#include <sys/file.h>
#include <sys/process.h>
#include <sysutil/sysutil.h>
#include <sysutil/msg.h>
#include <rsx/rsx.h>
#include <sysutil/video.h>
#include <malloc.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstddef>
#include <chrono>
SYS_PROCESS_PARAM(1001, 0x100000);
using Clock=std::chrono::steady_clock;
static constexpr const char* logpath="/dev_hdd0/game/RGLHD0003/USRDIR/optimizer.log";
static constexpr const char* pending="/dev_hdd0/game/RGLHD0003/USRDIR/pending.lock";
static constexpr const char* original="/dev_hdd0/game/RGLHD0003/USRDIR/original.bin";
static constexpr u64 disk=0x0101000000000007ULL;
struct __attribute__((packed)) Ata {
 uint16_t features,count,low,mid,high; uint8_t device,command;
 uint32_t ext,proto,direction,size,pad;
};
static_assert(sizeof(Ata)==32);
alignas(128) static uint8_t data[512];
extern "C" {
#include "ui.h"
}
static bool display_ready=false;
static bool smart_safe=false;
struct Metrics {uint64_t hours,loads,crc,bad,waiting,unc,temp;};
static Metrics metrics={};
static constexpr u32 navy=0x071321ff, tile=0x14283eff, border=0x254967ff, cyan=0x53c9faff;
static void backdrop(){begin_frame();rect_v(0,0,SW,SH,navy,0x102e4cff);title();}
static void metric(float x,float y,float w,const char* name,uint64_t value,const char* unit,u32 color){
 round_rect(x,y,w,126,16,tile);round_frame(x,y,w,126,16,2,border);
 text_fit(x+20,y+14,F_SMALL,GREY,w-40,"%s",name);
 text_fit(x+20,y+51,F_LARGE,color,w-40,"%llu%s",(unsigned long long)value,unit);
}

static bool put(const char* path,const void* bytes,size_t size,int flags) {
 s32 fd=-1; u64 count=0;
 if(sysLv2FsOpen(path,SYS_O_WRONLY|SYS_O_CREAT|flags,&fd,0666,nullptr,0)) return false;
 bool ok=sysLv2FsWrite(fd,bytes,size,&count)==0 && count==size && sysLv2FsFsync(fd)==0;
 return sysLv2FsClose(fd)==0 && ok;
}
static bool log(const char* s){return put(logpath,s,strlen(s),SYS_O_APPEND);}
static bool read_exact(const char* path,void* dst,size_t n) {
 s32 fd=-1; u64 got=0; sysFSStat st={};
 if(sysLv2FsOpen(path,SYS_O_RDONLY,&fd,0,nullptr,0)) return false;
 bool ok=!sysLv2FsFStat(fd,&st) && st.st_size==n && !sysLv2FsRead(fd,dst,n,&got) && got==n;
 return sysLv2FsClose(fd)==0 && ok;
}
static bool lock(const char* stage) {return put(pending,stage,strlen(stage),SYS_O_EXCL);}
static bool unlock(){return sysLv2FsUnlink(pending)==0;}
static bool show_screen(){
 static const ui_app app={"RGL HDD Optimizer PS3","0.1.3","/dev_hdd0/game/RGLHD0003/USRDIR"};
 ui_init(&app);return true;
}
static int dialog(const char* message,bool yn=false){
 if(!display_ready||quit)return -1;
 auto deadline=Clock::now()+std::chrono::seconds(180);
 bool released=false;
 while(!quit && Clock::now()<deadline){
  read_pad();
  if(!held)released=true;
  if(released && (pressed&(BTN_CIRCLE|BTN_START)))return MSG_DIALOG_BTN_NO;
  if(released && (pressed&BTN_CROSS))return yn?MSG_DIALOG_BTN_YES:MSG_DIALOG_BTN_OK;
  backdrop();
  round_rect(MG,TOP+12,SW-2*MG,SH-TOP-170,20,tile);round_frame(MG,TOP+12,SW-2*MG,SH-TOP-170,20,2,border);
  rect(MG+2,TOP+38,5,72,cyan);
  float y=TOP+40;const char* q=message;
  while(*q && y<SH-200){char linebuf[320];size_t n=strcspn(q,"\n");size_t m=n<sizeof(linebuf)-1?n:sizeof(linebuf)-1;memcpy(linebuf,q,m);linebuf[m]=0;
   int lines=text_wrap(MG+24,y,F_BODY,WHITE,SW-2*MG-48,3,linebuf);y+=wrap_step(F_BODY)*(lines>0?lines:1)+10;q+=n;if(*q)q++;}
  footer(yn?"CROSS confirm  CIRCLE cancel  START exit":"CROSS OK  CIRCLE exit  START exit");ui_flip();
 }
 return -1;
}
static s32 open_disk(u32* h){lv2syscall4(600,disk,0,(u64)h,0);return_to_user_prog(s32);}
static s32 close_disk(u32 h){lv2syscall1(601,h);return_to_user_prog(s32);}
static s32 command(u32 h,Ata& a,u64& status){
 memset(data,0,sizeof data); status=0;
 lv2syscall7(616,h,2,(u64)&a,sizeof a,(u64)data,a.size,(u64)&status);
 return_to_user_prog(s32);
}
static uint16_t word(unsigned n){return uint16_t(data[2*n])|uint16_t(data[2*n+1])<<8;}
static bool checksum(bool identify){
 unsigned sum=0; for(auto c:data)sum+=c;
 return (sum&255)==0 && (!identify||data[510]==0xa5);
}
static void model(char (&out)[41]) {
 for(int i=0;i<20;i++){uint16_t w=word(27+i);out[2*i]=char(w>>8);out[2*i+1]=char(w);}
 out[40]=0; for(int i=39;i>=0&&out[i]==' ';i--)out[i]=0;
}
static uint64_t identity(){
 uint64_t h=14695981039346656037ULL;
 for(unsigned i=20;i<40;i++){h^=data[i];h*=1099511628211ULL;}
 for(unsigned i=54;i<94;i++){h^=data[i];h*=1099511628211ULL;}
 return h;
}
struct Info {unsigned level;uint64_t id;char name[41];};
static bool identify(u32 h,Info& out){
 Ata a={};a.count=1;a.command=0xec;a.proto=1;a.direction=1;a.size=512;u64 status;
 s32 rc=command(h,a,status);
 if(rc||!checksum(true))return false;
 if((word(83)&0xc000)!=0x4000||!(word(83)&8)||!(word(86)&8)||word(217)<=1||word(217)>=0xffff)return false;
 out.level=word(91)&255;out.id=identity();model(out.name);
 for(const char* c=out.name;*c;c++)if(*c<32||*c>126)return false;
 return out.name[0]&&out.level>=1&&out.level<=254;
}
static bool smart(u32 h,char* out,size_t len) {
 Ata a={};a.features=0xd0;a.count=1;a.mid=0x4f;a.high=0xc2;a.command=0xb0;a.proto=1;a.direction=1;a.size=512;u64 status;
 if(command(h,a,status)||!checksum(false))return false;
 uint64_t hours=0,loads=0,crc=0,bad=0,pending_count=0,unc=0,temp=0; unsigned seen=0;
 for(unsigned i=0;i<30;i++){
  const auto* p=data+2+i*12; uint64_t v=0; for(unsigned j=0;j<6;j++)v|=uint64_t(p[5+j])<<(8*j);
  switch(p[0]){case 9:hours=v;seen|=1;break;case 193:loads=v;seen|=2;break;case 199:crc=v;seen|=4;break;case 5:bad=v;seen|=8;break;case 197:pending_count=v;seen|=16;break;case 198:unc=v;seen|=32;break;case 194:temp=v&255;seen|=64;break;}
 }
 if(seen!=127)return false;
 metrics={hours,loads,crc,bad,pending_count,unc,temp};
 smart_safe=(bad==0 && pending_count==0 && unc==0 && temp>0 && temp<55);
 snprintf(out,len,"Hours=%llu LCC=%llu CRC=%llu 05=%llu C5=%llu C6=%llu Temp=%llu C\n",(unsigned long long)hours,(unsigned long long)loads,(unsigned long long)crc,(unsigned long long)bad,(unsigned long long)pending_count,(unsigned long long)unc,(unsigned long long)temp);
 return log(out);
}
// Live dashboard; no action is armed by default. Exit is selected on entry.
static bool dashboard(const Info& info,unsigned target,bool eligible){
 unsigned selected=1;bool released=false;auto end=Clock::now()+std::chrono::seconds(180);
 while(!quit&&Clock::now()<end){
  read_pad();if(!held)released=true;
  if(released&&(pressed&(BTN_CIRCLE|BTN_START)))return false;
  if(released&&(pressed&(BTN_UP|BTN_DOWN|BTN_LEFT|BTN_RIGHT)))selected=eligible?1-selected:1;
  if(released&&(pressed&BTN_CROSS))return selected==0&&eligible;
  backdrop();float w=SW-2*MG;float left=w*.57f,right=w-left-20;float y=TOP+10,x=MG+left+20;
  text_fit(MG,y,F_SMALL,cyan,left,"INTERNAL SATA  /  LIVE DRIVE STATUS");
  text_fit(MG,y+39,F_MED,WHITE,left,"%s",info.name);
  float cw=(left-12)/2;float my=y+100;
  metric(MG,my,cw,"CURRENT APM",info.level,"",info.level==254?GREEN:cyan);
  metric(MG+cw+12,my,cw,"TEMPERATURE",metrics.temp," C",metrics.temp<55?GREEN:YELLOW);
  metric(MG,my+138,cw,"HEAD PARKINGS",metrics.loads,"",WHITE);
  metric(MG+cw+12,my+138,cw,"POWER-ON HOURS",metrics.hours," h",WHITE);
  metric(MG,my+276,cw,"SATA CRC ERRORS",metrics.crc,"",metrics.crc?YELLOW:GREEN);
  metric(MG+cw+12,my+276,cw,"05 / C5 / C6 TOTAL",metrics.bad+metrics.waiting+metrics.unc,"",(metrics.bad+metrics.waiting+metrics.unc)?RED:GREEN);
  round_rect(x,y,right,502,20,tile);round_frame(x,y,right,502,20,2,border);
  text_fit(x+22,y+20,F_SMALL,cyan,right-44,"POWER MANAGEMENT");
  text_fit(x+22,y+67,F_MED,WHITE,right-44,info.level==254?"Performance profile":"Current drive profile");
  text_wrap(x+22,y+126,F_SMALL,GREY,right-44,3,"Changes require two separate confirmations. No automatic APM writes.");
  for(unsigned i=0;i<2;i++){
   float ay=y+235+i*100;bool active=selected==i;u32 fill=active?0x22577aff:0x102135ff;
   round_rect(x+18,ay,right-36,84,12,fill);round_frame(x+18,ay,right-36,84,12,2,active?cyan:border);
   text_fit(x+36,ay+20,F_BODY,i==0&&!eligible?DIM:WHITE,right-72,i==1?"Keep current / Exit":(!eligible?"Change unavailable":(target==254?"Optimize to APM 254":"Restore saved APM")));
  }
  text_fit(MG,my+420,F_SMALL,GREY,left,"SMART counters are cumulative; compare change over time.");
  footer("UP/DOWN select  CROSS confirm  CIRCLE exit  START exit");ui_flip();
 }
 return false;
}
struct Saved {uint64_t id;uint32_t level;uint32_t magic;};
static int work(){
 if(!log("BEGIN RGL HDD Optimizer 0.1.3\n"))return 1;
 sysFSStat st={};
 if(sysLv2FsStat(pending,&st)==0){dialog("Previous ATA operation is unresolved. No ATA calls will be issued. See pending.lock and optimizer.log.");return 1;}
 if(!log("UI first prompt begin\n"))return 1;
 if(dialog("RGL HDD Optimizer - EXPERIMENTAL\nRead internal HDD IDENTIFY and SMART?\nNo data sectors are written. Raw ATA access can freeze a PS3.\nCROSS = read; CIRCLE = exit.",true)!=MSG_DIALOG_BTN_YES)return 0;
 if(!log("UI first prompt accepted\n"))return 1;
 if(!lock("probe pending\n")){dialog("Cannot create durable journal. No ATA operation.");return 1;}
 u32 h=0;
 if(open_disk(&h)){log("OPEN refused; locked\n");dialog("Drive access refused. No change.");return 1;}
 Info before={}; char report[256]={};
 if(!log("PROBE IDENTIFY begin\n")||!identify(h,before)||!log("PROBE SMART begin\n")||!smart(h,report,sizeof report)){
  close_disk(h);log("PROBE invalid or unsupported; locked\n");dialog("Unsupported or invalid HDD data. No change.");return 1;
 }
 char line[512];snprintf(line,sizeof line,"%s\nAPM=%u\n%s",before.name,before.level,report);
 if(!log(line)||close_disk(h)||!unlock())return 1;
#ifndef ENABLE_APM_WRITE
 log("READ ONLY QUALIFICATION: no SET FEATURES compiled in\n");dialog(line);return 0;
#else
 if(!smart_safe){dashboard(before,254,false);return 1;}
 if(strcmp(before.name,"HGST HTS721010A9E630")!=0){dashboard(before,254,false);return 0;}
 Saved saved={};bool exists=sysLv2FsStat(original,&st)==0;
 if(exists&&(!read_exact(original,&saved,sizeof saved)||saved.magic!=0x52474c31||saved.id!=before.id||saved.level<1||saved.level>254)){
  dialog("Saved original profile belongs to another HDD or is invalid. No change.");return 1;
 }
 if(exists && before.level!=saved.level && before.level!=254){dialog("Current APM differs from saved baseline and 254. No change.");return 1;}
 unsigned target=254;
 if(before.level==254){
  if(!exists||saved.level==254){dashboard(before,254,false);return 0;}
  target=saved.level;
 }
 if(!dashboard(before,target,true))return 0;
 char prompt[700];snprintf(prompt,sizeof prompt,"%s\n%s APM %u -> %u?\nExperimental SET FEATURES. No automatic retry.\nBackup important data first. CIRCLE = read-only exit.",line,target==254?"Optimize":"Restore saved",before.level,target);
 if(dialog(prompt,true)!=MSG_DIALOG_BTN_YES)return 0;
 if(dialog("Confirm one ATA SET FEATURES operation?\nA system freeze is possible.\nCROSS = apply once; CIRCLE = exit.",true)!=MSG_DIALOG_BTN_YES)return 0;
 if(!exists){saved={before.id,before.level,0x52474c31};if(!put(original,&saved,sizeof saved,SYS_O_EXCL)){dialog("Cannot save original profile. No change.");return 1;}}
 Saved durable={};if(!read_exact(original,&durable,sizeof durable)||durable.id!=saved.id||durable.level!=saved.level||durable.magic!=saved.magic){dialog("Cannot verify saved original profile. No change.");return 1;}
 if(quit)return 0;
 if(!lock("SET FEATURES pending; do not retry\n"))return 1;
 if(open_disk(&h)){log("APPLY open refused; locked\n");return 1;}
 Info check={};
 if(!identify(h,check)||check.id!=before.id||check.level!=before.level){close_disk(h);log("Preflight changed; locked\n");return 1;}
 snprintf(line,sizeof line,"SET FEATURES attempt %u -> %u\n",before.level,target);
 if(!log(line)){close_disk(h);return 1;}
 begin_frame();background();title();text(MG,TOP+50,F_BODY,WHITE,"Applying APM once. Do not disconnect power.");ui_flip();
 if(quit){close_disk(h);log("Cancelled before command; locked\n");return 1;}
 Ata a={};a.features=0x05;a.count=uint16_t(target);a.command=0xef;a.proto=0;a.direction=1;a.size=0;u64 status=0;
 s32 rc=command(h,a,status);
 snprintf(line,sizeof line,"SET FEATURES rc=0x%08x status=0x%llx\n",unsigned(rc),(unsigned long long)status);log(line);
 Info after={};bool verified=rc==0 && log("VERIFY IDENTIFY begin\n") && identify(h,after) && after.id==before.id && after.level==target;
 s32 closed=close_disk(h);
 if(!verified||closed){log("UNVERIFIED; locked; do not retry\n");dialog("APM not verified. Further ATA operations blocked. See optimizer.log.");return 1;}
 snprintf(line,sizeof line,"VERIFIED APM=%u\n",after.level);
 if(!log(line)||!unlock())return 1;
 snprintf(prompt,sizeof prompt,"APM verified: %u -> %u.\nChanges may reset on reboot. Re-read SMART after normal use.\nRestart app to restore saved profile if still 254.",before.level,after.level);
 dialog(prompt);return 0;
#endif
}
int main(){
 if(!log("START ps3gfx UI initialization\n"))return 1;
 display_ready=show_screen();
 if(!log("UI initialized\n")){ui_end();return 1;}
 int result=work();
 log("EXIT begin\n");ui_end();log("EXIT complete\n");return result;
}
