#include "syscall.h"
#include "security.h"
#include "libc.h"
#include "memory.h"
#include "scheduler.h"
#include "process.h"
#include "fs.h"
#include "fs.h"
#include "memory.h"
#include "disk.h"
#include "cpu.h"
#include "net.h"
#include <stdint.h>
typedef struct {
  uint32_t flags, mem_lower, mem_upper, boot_device, cmdline;
  uint32_t mods_count, mods_addr, syms[4];
  uint32_t mmap_length, mmap_addr, drives_length, drives_addr;
  uint32_t config_table, bootloader_name, apm_table;
  uint32_t vbe_control_info, vbe_mode_info;
  uint16_t vbe_mode, vbe_interface_seg, vbe_interface_off, vbe_interface_len;
  uint64_t framebuffer_addr;
  uint32_t framebuffer_pitch, framebuffer_width, framebuffer_height;
  uint8_t framebuffer_bpp, framebuffer_type;
  uint8_t color_info[6];
} __attribute__((packed)) multiboot_info_t;
uint32_t *fb;
int width=0, height=0, pitch=0;
long click_cooldown=0;
int locked=1;
int old_cursor_x=0, old_cursor_y=0;
int mouse_x, mouse_y; int app_open=0; int start_open=0;
int win_x, win_y; int dragging=0; int drag_dx=0, drag_dy=0;
char notes_buf[512]; int notes_len=0;
char url_buf[64]; int url_len=0; int typing_in=0;
int bg_counter=0;
int boot_user_result=-1;
char term_buf[64]; int term_len=0; char term_out[12][64]; int term_lines=0; // 0=none, 1=notes, 2=url
int hover_icon=0;
int win_anim=10;
int wall_t=0; int wall_tick=0;
static uint32_t backbuf[3840*2160];
static uint32_t wallcache[3840*2160];
int wall_ready=0; // frame yaha banta hai, dikhta nahi
uint32_t *real_fb; uint32_t real_pitch; // wallpaper hilane ke liye
int start_anim=0;
int boot_done=0;
int boot_timer=0;
int clock_sec=0;
int clock_min=0;
int clock_hour=10;
int file_open=0; char *file_content="Hello from DharaOS!";
static uint32_t backbuf[3840*2160];
static inline uint8_t inb(uint16_t p){ uint8_t r; __asm__ volatile("inb %1,%0":"=a"(r):"Nd"(p)); return r; }
static inline void outb(uint16_t p, uint8_t v){ __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
void draw_clock();
void draw_boot();
void save_cursor_bg(int cx, int cy);
void restore_cursor_area(int ox, int oy);
void draw_cursor();
void put_pixel(int x,int y,uint32_t c){ if(x<0||y<0||x>=(int)width||y>=(int)height) return; fb[y*(pitch/4)+x]=c; }
void fill_rect(int x,int y,int w,int h,uint32_t c){
  if(x<0) { w+=x; x=0; } if(y<0) { h+=y; y=0; }
  if(x+w>(int)width) w=width-x; if(y+h>(int)height) h=height-y;
  if(w<=0||h<=0) return;
  for(int yy=y;yy<y+h;yy++){
    uint32_t *row = &fb[yy*(pitch/4)+x];
    for(int xx=0;xx<w;xx++) row[xx]=c;
  }
}
// Font - A-Z a-z 0-9 : . space
static const uint8_t G_A[12]={0x18,0x3C,0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_B[12]={0x7C,0x66,0x66,0x66,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x7C};
static const uint8_t G_C[12]={0x3C,0x66,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x66,0x66,0x3C};
static const uint8_t G_D[12]={0x7C,0x66,0x62,0x62,0x62,0x62,0x62,0x62,0x62,0x62,0x66,0x7C};
static const uint8_t G_E[12]={0x7E,0x60,0x60,0x60,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0x7E};
static const uint8_t G_F[12]={0x7E,0x60,0x60,0x60,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0x60};
static const uint8_t G_H[12]={0x66,0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_I[12]={0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C};
static const uint8_t G_L[12]={0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x7E};
static const uint8_t G_M[12]={0x66,0x7E,0x7E,0x7E,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_N[12]={0x66,0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_O[12]={0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C};
static const uint8_t G_P[12]={0x7C,0x66,0x66,0x66,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0x60};
static const uint8_t G_R[12]={0x7C,0x66,0x66,0x66,0x7C,0x6C,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_S[12]={0x3E,0x63,0x60,0x60,0x3C,0x06,0x03,0x03,0x63,0x63,0x63,0x3E};
static const uint8_t G_T[12]={0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18};
static const uint8_t G_U[12]={0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C};
static const uint8_t G_V[12]={0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0x18,0x18};
static const uint8_t G_W[12]={0x66,0x66,0x66,0x66,0x66,0x66,0x7E,0x7E,0x7E,0x66,0x66,0x66};
static const uint8_t G_X[12]={0x66,0x66,0x3C,0x18,0x18,0x3C,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_Y[12]={0x66,0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18};
static const uint8_t G_a[12]={0x00,0x00,0x00,0x7E,0x03,0x7F,0x63,0x63,0x63,0x63,0x7B,0x00};
static const uint8_t G_b[12]={0x60,0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x7C};
static const uint8_t G_c[12]={0x00,0x00,0x00,0x3C,0x66,0x60,0x60,0x60,0x60,0x60,0x66,0x3C};
static const uint8_t G_d[12]={0x06,0x06,0x06,0x3E,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3E};
static const uint8_t G_e[12]={0x00,0x00,0x00,0x7C,0x66,0x7E,0x60,0x60,0x60,0x66,0x7C,0x00};
static const uint8_t G_f[12]={0x1C,0x30,0x30,0x7C,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
static const uint8_t G_g[12]={0x00,0x00,0x00,0x3E,0x66,0x66,0x66,0x66,0x3E,0x06,0x06,0x3C};
static const uint8_t G_h[12]={0x60,0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_i[12]={0x18,0x00,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C};
static const uint8_t G_k[12]={0x60,0x60,0x60,0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x66,0x66};
static const uint8_t G_l[12]={0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x7C};
static const uint8_t G_m[12]={0x00,0x00,0x00,0x76,0x7E,0x6E,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_n[12]={0x00,0x00,0x00,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66};
static const uint8_t G_o[12]={0x00,0x00,0x00,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C};
static const uint8_t G_p[12]={0x00,0x00,0x00,0x7C,0x66,0x66,0x66,0x7C,0x60,0x60,0x60,0x60};
static const uint8_t G_r[12]={0x00,0x00,0x00,0x7C,0x66,0x60,0x60,0x60,0x60,0x60,0x60,0x60};
static const uint8_t G_s[12]={0x00,0x00,0x00,0x3E,0x60,0x60,0x3C,0x06,0x06,0x06,0x63,0x3E};
static const uint8_t G_t[12]={0x30,0x30,0x30,0x7C,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
static const uint8_t G_u[12]={0x00,0x00,0x00,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x7E};
static const uint8_t G_v[12]={0x00,0x00,0x00,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x18};
static const uint8_t G_w[12]={0x00,0x00,0x00,0x66,0x66,0x66,0x66,0x66,0x66,0x7E,0x7E,0x00};
static const uint8_t G_y[12]={0x00,0x00,0x00,0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x18,0x30};
static const uint8_t G_0[12]={0x3C,0x66,0x6E,0x76,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C};
static const uint8_t G_1[12]={0x18,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x7E};
static const uint8_t G_2[12]={0x3C,0x66,0x06,0x06,0x0C,0x18,0x30,0x60,0x60,0x60,0x66,0x7E};
static const uint8_t G_3[12]={0x3C,0x66,0x06,0x06,0x1C,0x06,0x06,0x06,0x06,0x06,0x66,0x3C};
static const uint8_t G_4[12]={0x0C,0x1C,0x2C,0x4C,0x6C,0x7E,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C};
static const uint8_t G_5[12]={0x7E,0x60,0x60,0x7C,0x06,0x06,0x06,0x06,0x06,0x66,0x66,0x3C};
static const uint8_t G_6[12]={0x3C,0x66,0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x3C};
static const uint8_t G_7[12]={0x7E,0x06,0x06,0x0C,0x0C,0x18,0x18,0x18,0x18,0x18,0x18,0x18};
static const uint8_t G_8[12]={0x3C,0x66,0x66,0x66,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x3C};
static const uint8_t G_9[12]={0x3C,0x66,0x66,0x66,0x66,0x66,0x3E,0x06,0x06,0x06,0x66,0x3C};
static const uint8_t G_COLON[12]={0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00};
static const uint8_t G_DOT[12]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00};
static const uint8_t G_SPACE[12]={0,0,0,0,0,0,0,0,0,0,0,0};
static const uint8_t G_K[12]={0x66,0x66,0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x66,0x66,0x66};
static const uint8_t G_J[12]={0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x6C,0x6C,0x6C,0x38};
const uint8_t* get_glyph(char ch){
  switch(ch){
    case 'A': return G_A; case 'B': return G_B; case 'C': return G_C; case 'D': return G_D; case 'E': return G_E; case 'F': return G_F;
    case 'H': return G_H; case 'I': return G_I; case 'L': return G_L; case 'M': return G_M; case 'N': return G_N; case 'O': return G_O;
    case 'P': return G_P; case 'R': return G_R; case 'S': return G_S; case 'T': return G_T; case 'U': return G_U; case 'V': return G_V;
    case 'W': return G_W; case 'X': return G_X; case 'Y': return G_Y; case 'K': return G_K; case 'J': return G_J;
    case 'a': return G_a; case 'b': return G_b; case 'c': return G_c; case 'd': return G_d; case 'e': return G_e; case 'f': return G_f;
    case 'g': return G_g; case 'h': return G_h; case 'i': return G_i; case 'k': return G_k; case 'l': return G_l; case 'm': return G_m;
    case 'n': return G_n; case 'o': return G_o; case 'p': return G_p; case 'r': return G_r; case 's': return G_s; case 't': return G_t;
    case 'u': return G_u; case 'v': return G_v; case 'w': return G_w; case 'y': return G_y;
    case '0': return G_0; case '1': return G_1; case '2': return G_2; case '3': return G_3; case '4': return G_4;
    case '5': return G_5; case '6': return G_6; case '7': return G_7; case '8': return G_8; case '9': return G_9;
    case ':': return G_COLON; case '.': return G_DOT; case ' ': return G_SPACE;
    default: return G_SPACE;
  }
}
extern uint8_t _binary_font_raw_start[];
extern uint8_t _binary_widths_raw_start[];
void draw_char(int x,int y,char ch,uint32_t c,int s){ int idx=(ch>=32&&ch<127)?ch-32:0; for(int yy=0;yy<24;yy++) for(int xx=0;xx<18;xx++){ int a=_binary_font_raw_start[yy*1710+idx*18+xx]; a=a*2; if(a>255)a=255; if(!a) continue; for(int dy=0;dy<s;dy++) for(int dx=0;dx<s;dx++){ int px=x+xx*s+dx, py=y+yy*s+dy; if(px<0||py<0||px>=(int)width||py>=(int)height) continue; uint32_t bg=fb[py*(pitch/4)+px]; int r=(((c>>16)&255)*a+((bg>>16)&255)*(255-a))/255; int g=(((c>>8)&255)*a+((bg>>8)&255)*(255-a))/255; int b=((c&255)*a+(bg&255)*(255-a))/255; fb[py*(pitch/4)+px]=(r<<16)|(g<<8)|b; } } }
void draw_text(int x,int y,const char *s,uint32_t c,int scale){ int cx=x; while(*s){ draw_char(cx,y,*s,c,scale); cx+=((_binary_widths_raw_start[(*s>=32&&*s<127)?*s-32:0]+1)*scale); s++; } }

int text_w(const char *t);
int rtc_day=26, rtc_mon=12, rtc_wday=6;
static int rtc_reg(int r){ __asm__ volatile("outb %0,$0x70"::"a"((uint8_t)r)); uint8_t v; __asm__ volatile("inb $0x71,%0":"=a"(v)); return v; }
static int bcd(int v){ return (v>>4)*10+(v&15); }
void read_rtc(){
  while(rtc_reg(0x0A)&0x80){}
  int sec=bcd(rtc_reg(0)), min=bcd(rtc_reg(2)), hr=bcd(rtc_reg(4));
  rtc_day=bcd(rtc_reg(7)); rtc_mon=bcd(rtc_reg(8)); rtc_wday=rtc_reg(6);
  min+=30; hr+=5; if(min>=60){min-=60;hr++;} if(hr>=24)hr-=24;
  clock_hour=hr; clock_min=min; clock_sec=sec;
}
extern uint8_t _binary_digits_raw_start[];
void draw_big(int cx,int y,const char *t){
  int total=0; for(int i=0;t[i];i++) total+=(t[i]==':')?42:84;
  int x=cx-total/2;
  for(int i=0;t[i];i++){
    int idx=(t[i]==':')?10:t[i]-'0';
    for(int yy=0;yy<260;yy++) for(int xx=0;xx<90;xx++){
      int a=_binary_digits_raw_start[yy*990+idx*90+xx]; if(!a) continue;
      int px=x+xx, py=y+yy;
      if(px<0||py<0||px>=(int)width||py>=(int)height) continue;
      uint32_t bg=fb[py*(pitch/4)+px];
      int r=(255*a+((bg>>16)&255)*(255-a))/255;
      int g=(255*a+((bg>>8)&255)*(255-a))/255;
      int b=(255*a+(bg&255)*(255-a))/255;
      fb[py*(pitch/4)+px]=(r<<16)|(g<<8)|b;
    }
    x+=(t[i]==':')?42:84;
  }
}
extern uint32_t _binary_wall_raw_start[]; // photo yaha hai, assets/wall.raw se aayi
void draw_wallpaper(){
  // asli photo, screen ke size pe phaila ke
  if(!wall_ready){ wall_ready=1;
    for(int y=0;y<(int)height;y++){ int sy=y*768/height;
      for(int x=0;x<(int)width;x++) wallcache[y*width+x]=_binary_wall_raw_start[sy*1024+x*1024/width];
    }
  }
  for(int y=0;y<(int)height;y++){ uint32_t *d=&fb[y*(pitch/4)]; uint32_t *src=&wallcache[y*width];
    for(int x=0;x<(int)width;x++) d[x]=src[x]; }
  read_rtc();
  char buf[6];
  buf[0]='0'+clock_hour/10; buf[1]='0'+clock_hour%10; buf[2]=':';
  buf[3]='0'+clock_min/10; buf[4]='0'+clock_min%10; buf[5]=0;
  if(locked){ draw_big(width/2, 75, buf);
  { const char *wd[]={"","Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    const char *mn[]={"","January","February","March","April","May","June","July","August","September","October","November","December"};
    char db[32]; int p=0; const char *t=wd[rtc_wday&7];
    while(*t) db[p++]=*t++; db[p++]=','; db[p++]=' ';
    if(rtc_day>=10) db[p++]='0'+rtc_day/10; db[p++]='0'+rtc_day%10; db[p++]=' ';
    t=mn[rtc_mon>12?12:rtc_mon]; while(*t) db[p++]=*t++; db[p]=0;
    draw_text(width/2-text_w(db)/2, 52, db, 0xFFFFFF, 1); } }
}
void draw_clock();
int text_w(const char *t){ int w=0; while(*t){ w+=_binary_widths_raw_start[(*t>=32&&*t<127)?*t-32:0]+1; t++; } return w; }
extern unsigned char _binary_icons_raw_start[];
void draw_icon(int x,int y,const char *label,unsigned col){
  (void)col;
  int idx=0;
  if(label[0]=='B')idx=1; else if(label[0]=='N')idx=2;
  else if(label[0]=='A')idx=3; else if(label[0]=='C')idx=4;
  else if(label[0]=='P')idx=5;
  for(int j=0;j<64;j++)for(int i=0;i<64;i++){
    int cx=i<12?12:(i>51?51:i), cy=j<12?12:(j>51?51:j);
    int dx=i-cx, dy=j-cy;
    if(dx*dx+dy*dy>144) continue;
    unsigned char *p=_binary_icons_raw_start+((j*96/64)*576+idx*96+i*96/64)*4;
    put_pixel(x+i,y+j,(p[2]<<16)|(p[1]<<8)|p[0]);
  }
  draw_text(x+32-text_w(label)/2,y+68,label,0xFFFFFF,1);
}
void draw_taskbar(){
  fill_rect(0,height-56,width,56,0x04102E);
  fill_rect(0,height-56,width,3,0x2E7CF6);
  fill_rect(12,height-46,110,36,0x1246B8); // Start button
  draw_text(38,height-34,"Start",0xFFFFFF,1);
  draw_clock();
}

void draw_desktop(){ draw_icon(40,40,"Files",0x2196F3); draw_icon(40,160,"Browser",0x4CAF50); draw_icon(40,280,"Notes",0xFFC107); draw_icon(40,400,"About",0x9C27B0); draw_icon(40,520,"Terminal",0x263238); draw_icon(40,640,"Paint",0xE91E63); }
void draw_cursor(){ draw_clock(); save_cursor_bg(mouse_x, mouse_y);
  int x=mouse_x, y=mouse_y;
  for(int i=0;i<20;i++){ for(int j=0;j<3;j++) put_pixel(x+j, y+i, 0x000000); put_pixel(x+1, y+i, 0xFFFFFF); }
  for(int i=0;i<14;i++) put_pixel(x+i, y+i, 0x000000);
  for(int i=1;i<13;i++) put_pixel(x+i, y+i, 0xFFFFFF);
  fill_rect(x+3, y+11, 8, 4, 0x000000); fill_rect(x+4, y+12, 6, 2, 0xFFFFFF);
}
void draw_start_menu(){
  if(!start_open) return;
  int mx=10, my=height-56-180, mw=220, mh=180;
  fill_rect(mx,my,mw,mh,0xFFFFFF); fill_rect(mx,my,mw,2,0xFF2E9E);
  draw_text(mx+15,my+15,"Files",0x000000,1);
  draw_text(mx+15,my+45,"Browser",0x000000,1);
  draw_text(mx+15,my+75,"Notes",0x000000,1);
  draw_text(mx+15,my+105,"About",0x000000,1);
  draw_text(mx+15,my+140,"Shutdown",0xFF0000,1);
}

void bg_task(void){
  for(;;){ bg_counter++; sched_yield(); }
}
void term_print(const char *t){
  if(term_lines>=12){ for(int i=1;i<12;i++) strcpy(term_out[i-1],term_out[i]); term_lines=11; }
  strncpy(term_out[term_lines],t,63); term_out[term_lines][63]=0; term_lines++;
}
void term_exec(void){
  char *c=term_buf;
  if(!strcmp(c,"help")) term_print("help ls cat ps mem ticks whoami clear");
  else if(!strcmp(c,"ls")){
    int n=0;
    for(int i=0;i<FS_MAX_FILES;i++){ struct fs_file *f=fs_list(i); if(f){ term_print(f->name); n++; } }
    if(!n) term_print("no files");
  }
  else if(!strncmp(c,"cat ",4)){
    static char buf[512]; int r=fs_read(c+4,buf,511);
    if(r<0) term_print("not found"); else { buf[r]=0; term_print(buf); }
  }
  else if(!strcmp(c,"ps")){
    struct task *t=process_table();
    for(int i=0;i<MAX_TASKS;i++) if(t[i].state==TASK_READY||t[i].state==TASK_RUNNING) term_print(t[i].name);
  }
  else if(!strcmp(c,"mem")){ char b[64]; strcpy(b,"free pages "); itoa(pmm_free_pages(),b+11,10); term_print(b); }
  else if(!strcmp(c,"ticks")){ char b[64]; strcpy(b,"ticks "); itoa(syscall0(SYS_TICKS),b+6,10); term_print(b); }
  else if(!strcmp(c,"whoami")) term_print(security_uid()<0?"not logged in":(security_uid()==0?"admin":"guest"));
  else if(!strcmp(c,"login")) term_print(security_login("admin","dhara")==0?"logged in as admin":"login failed");
  else if(!strcmp(c,"count")){ char b[64]; strcpy(b,"counter "); itoa(bg_counter,b+8,10); term_print(b); }
  else if(!strncmp(c,"user",4)){ char b[64]; strcpy(b,"ring3 ticks "); itoa(user_test(c[4]==32?c+5:"hello.txt"),b+12,10); term_print(b); term_print(user_msg); }
  else if(!strcmp(c,"clear")) term_lines=0;
  else if(c[0]) term_print("unknown command, type help");
  term_len=0; term_buf[0]=0;
}
void draw_window(){
  if(!app_open) return;
  int wx=win_x, wy=win_y, ww=500, wh=340;
  if(win_anim<10){
    // ease out - pehle tez, akhir me dheere, seedha badhna robot jaisa lagta hai
    int t=win_anim*10;
    int e=100-(100-t)*(100-t)/100;
    int nw=ww*e/100, nh=wh*e/100;
    if(nw<60) nw=60;
    if(nh<50) nh=50;
    wx=wx+(ww-nw)/2; wy=wy+(wh-nh)/2; ww=nw; wh=nh;
  }
  // Rounded look - shadow
  fill_rect(wx+10,wy+14,ww,wh,0x0A0A18);
  fill_rect(wx+6,wy+9,ww,wh,0x101024);
  fill_rect(wx+3,wy+5,ww,wh,0x181832);
  fill_rect(wx,wy,ww,wh,0xF7F7FA);
  fill_rect(wx,wy,ww,36,0x1E1E38);
  fill_rect(wx,wy+36,ww,1,0xFF2E9E);
  char *title="App"; if(app_open==1) title="Files"; if(app_open==2) title="Browser"; if(app_open==3) title="Notes"; if(app_open==4) title="About"; if(app_open==5) title="Terminal";
  draw_text(wx+15,wy+10,title,0xFFFFFF,1);
  draw_text(wx+ww-30,wy+10,"X",0xFFFFFF,1);
  if(win_anim<10) return; // khul raha hai abhi
  draw_text(wx+ww-60,wy+10,"-",0xFFFFFF,1);
  if(app_open==1){
    draw_text(wx+20,wy+60,"My Files - Click file",0x000000,1);
    fill_rect(wx+20,wy+90,460,30,0xE3F2FD); draw_text(wx+30,wy+98,"photo.png",0x000000,1);
    fill_rect(wx+20,wy+130,460,30,0xE3F2FD); draw_text(wx+30,wy+138,"notes.txt - SAVED",0x000000,1);
    fill_rect(wx+20,wy+170,460,30,0xE3F2FD); draw_text(wx+30,wy+178,"music.mp3",0x000000,1);
    if(file_open) { fill_rect(wx+20,wy+210,460,40,0xFFF9C4); draw_text(wx+30,wy+218,file_content,0x000000,1); }
  } else if(app_open==2){
    fill_rect(wx+20,wy+60,460,30,0xEEEEEE);
    if(url_len==0) draw_text(wx+30,wy+68,"www.dharaos.com",0x000000,1); else draw_text(wx+30,wy+68,url_buf,0x000000,1);
    draw_text(wx+20,wy+100,net_status(),0x666666,1);
    if(net_response[0]){
      // page ko chhoti line me todo warna screen se bahar jayega
      int p=0, line=0;
      while(net_response[p] && line<14){
        char buf[56]; int n=0;
        while(net_response[p] && net_response[p]!='\n' && n<55) buf[n++]=net_response[p++];
        if(net_response[p]=='\n') p++;
        buf[n]=0;
        if(n>0) draw_text(wx+20,wy+125+line*18,buf,0x000000,1);
        line++;
      }
    } else {
      draw_text(wx+20,wy+140,"Welcome to DharaOS",0x2196F3,2);
      draw_text(wx+20,wy+190,"URL likho, Enter dabao",0x000000,1);
      draw_text(wx+20,wy+215,"example.com chalega abhi",0x000000,1);
    }
  } else if(app_open==3){
    draw_text(wx+20,wy+60,"My Notes - Type here",0x000000,1);
    fill_rect(wx+20,wy+90,460,200,0xFFF9C4);
    if(notes_len==0) draw_text(wx+30,wy+100,"Click here and type...",0x9E9E9E,1); else draw_text(wx+30,wy+100,notes_buf,0x000000,1);
    draw_text(wx+20,wy+300,"Saved in memory",0x9E9E9E,1);
  } else if(app_open==4){
    draw_text(wx+20,wy+60,"About DharaOS",0x000000,2);
    draw_text(wx+20,wy+110,"Version 2.0 - All Phases",0x000000,1);
    draw_text(wx+20,wy+135,"Made by Subhojyoti",0x000000,1);
    draw_text(wx+20,wy+160,"C + Assembly, No Linux",0x000000,1);
    draw_text(wx+20,wy+185,"Mouse + Keyboard + Apps",0x000000,1);
  } else if(app_open==5){
    fill_rect(wx+20,wy+50,460,240,0x0A0A14);
    for(int i=0;i<term_lines;i++) draw_text(wx+30,wy+60+i*18,term_out[i],0x00FF88,1);
    char line[70]; strcpy(line,"> "); strcat(line,term_buf);
    draw_text(wx+30,wy+300,line,0x000000,1);
  }
}
void draw_top(){ fill_rect(0,0,width,30,0x04102E); draw_text(10,8,"DharaOS 2.0 - Mouse + Type + Drag",0xFFFFFF,1); }
void save_frame(){ for(int y=0;y<(int)height;y++){ uint32_t *s=&fb[y*(pitch/4)]; uint32_t *d=&backbuf[y*width]; for(int x=0;x<(int)width;x++) d[x]=s[x]; } }
void restore_frame(){ for(int y=0;y<(int)height;y++){ uint32_t *d=&fb[y*(pitch/4)]; uint32_t *s=&backbuf[y*width]; for(int x=0;x<(int)width;x++) d[x]=s[x]; } }
uint32_t cursor_saved[32*32];
int cursor_saved_x=-1, cursor_saved_y=-1;
void save_cursor_bg(int cx, int cy){
  cursor_saved_x=cx; cursor_saved_y=cy;
  for(int y=0;y<32;y++) for(int x=0;x<32;x++){
    int sx=cx+x, sy=cy+y;
    if(sx>=0 && sx<(int)width && sy>=0 && sy<(int)height)
      cursor_saved[y*32+x]=fb[sy*(pitch/4)+sx];
    else cursor_saved[y*32+x]=0;
  }
}
void restore_cursor_area(int ox, int oy){
  if(cursor_saved_x<0) return;
  // Restore EXACT pixels that were under cursor, not backbuf
  for(int y=0;y<32;y++) for(int x=0;x<32;x++){
    int sx=cursor_saved_x+x, sy=cursor_saved_y+y;
    if(sx>=0 && sx<(int)width && sy>=0 && sy<(int)height)
      fb[sy*(pitch/4)+sx]=cursor_saved[y*32+x];
  }
  cursor_saved_x=-1;
}
void draw_shadow(int x,int y,int w,int h){
  for(int sy=y+6;sy<y+h+6;sy++) for(int sx=x+6;sx<x+w+6;sx++)
    if(sx>=0 && sx<(int)width && sy>=0 && sy<(int)height)
      fb[sy*(pitch/4)+sx]=0x000000; // soft shadow, will be overdrawn by window
}
void draw_gradient(){
  for(int y=0;y<(int)height;y++){
    // Dark blue top -> light blue bottom gradient
    uint8_t r = 20 + (y*40)/height;
    uint8_t g = 60 + (y*80)/height;
    uint8_t b = 140 + (y*80)/height;
    uint32_t col = (r<<16)|(g<<8)|b;
    for(int x=0;x<(int)width;x++) fb[y*(pitch/4)+x]=col;
  }
}
// subho - window drawing, pack2
// i made corners round by not drawing 4 corner pixels, simple trick
void draw_win_box(int x,int y,int w,int h){
  // pack4 - pop anim, window grows
  if(win_anim<10){
    int nw = (w*win_anim)/10;
    int nh = (h*win_anim)/10;
    if(nw<50) nw=50;
    if(nh<50) nh=50;
    x = x + (w-nw)/2;
    y = y + (h-nh)/2;
    w = nw;
    h = nh;
  }
  // shadow first - just black rect offset
  for(int yy=y+5; yy<y+h+5; yy++){
    for(int xx=x+5; xx<x+w+5; xx++){
      if(xx>=0 && xx<(int)width && yy>=0 && yy<(int)height){
        fb[yy*(pitch/4)+xx]=0x111111;
      }
    }
  }
  // main window - white
  for(int yy=y; yy<y+h; yy++){
    for(int xx=x; xx<x+w; xx++){
      if(xx>=0 && xx<(int)width && yy>=0 && yy<(int)height){
        // skip corners for round look
        if((xx==x && yy==y) || (xx==x+w-1 && yy==y) || (xx==x && yy==y+h-1) || (xx==x+w-1 && yy==y+h-1)) continue;
        if((xx==x+1 && yy==y) || (xx==x+w-2 && yy==y) || (xx==x+1 && yy==y+h-1) || (xx==x+w-2 && yy==y+h-1)) continue;
        fb[yy*(pitch/4)+xx]=0xFFFFFF;
      }
    }
  }
  // title bar - dark blue, my fav color
  for(int yy=y; yy<y+36; yy++){
    for(int xx=x; xx<x+w; xx++){
      if(xx>=0 && xx<(int)width && yy>=0 && yy<(int)height){
        if((xx==x && yy==y) || (xx==x+w-1 && yy==y)) continue;
        fb[yy*(pitch/4)+xx]=0x1a3a8a;
      }
    }
  }
  // X button - red box top right
  for(int yy=y+6; yy<y+30; yy++){
    for(int xx=x+w-36; xx<x+w-6; xx++){
      if(xx>=0 && xx<(int)width && yy>=0 && yy<(int)height){
        fb[yy*(pitch/4)+xx]=0xE81123; // windows red
      }
    }
  }
  // X letter - white cross, i drew with 2 lines
  draw_text(x+w-28, y+10, "X", 0xFFFFFF, 2);
  // title text - left side
  if(app_open==1) draw_text(x+12, y+10, "Files - DharaOS", 0xFFFFFF, 1);
  if(app_open==2) draw_text(x+12, y+10, "Browser - DharaOS", 0xFFFFFF, 1);
  if(app_open==3) draw_text(x+12, y+10, "Notepad - DharaOS", 0xFFFFFF, 1);
  if(app_open==4) draw_text(x+12, y+10, "About - DharaOS", 0xFFFFFF, 1);
  // bottom border grey line
  for(int xx=x; xx<x+w; xx++){
    if(xx>=0 && xx<(int)width && y+h-1>=0 && y+h-1<(int)height) fb[(y+h-1)*(pitch/4)+xx]=0xCCCCCC;
  }
}

// pack3 - subho, boot screen
// i just fill black, draw logo, loading bar
extern uint8_t _binary_logo_raw_start[];
void draw_boot(){
  fb=backbuf; pitch=width*4;
  for(int y=0;y<(int)height;y++) for(int x=0;x<(int)width;x++) fb[y*(pitch/4)+x]=0x0a0a1a;
  // big text middle
  for(int yy=0;yy<320;yy++) for(int xx=0;xx<900;xx++){
      int a=_binary_logo_raw_start[yy*900+xx]; if(!a) continue;
      int px=width/2-450+xx, py=height/2-280+yy;
      uint32_t bg=fb[py*(pitch/4)+px];
      int r=(255*a+((bg>>16)&255)*(255-a))/255;
      int g=(255*a+((bg>>8)&255)*(255-a))/255;
      int b=(255*a+(bg&255)*(255-a))/255;
      fb[py*(pitch/4)+px]=(r<<16)|(g<<8)|b;
    }
  draw_text(width/2-text_w("Made by Subhojyoti")/2, height/2-5, "Made by Subhojyoti", 0x88AAFF, 1);
  // loading bar bg
  for(int y=height/2+40;y<height/2+60;y++) for(int x=width/2-300;x<width/2+300;x++) fb[y*(pitch/4)+x]=0x333333;
  // loading bar fill - grows with boot_timer
  int fill = (boot_timer*600)/200;
  if(fill>600) fill=600;
  for(int y=height/2+40;y<height/2+60;y++) for(int x=width/2-300;x<width/2-300+fill;x++) fb[y*(pitch/4)+x]=0x00AAFF;
  draw_text(width/2-text_w("Loading...")/2, height/2+85, "Loading...", 0xFFFFFF, 1);
  fb=real_fb; pitch=real_pitch;
  while(inb(0x3DA)&8); while(!(inb(0x3DA)&8));
  for(int y=0;y<(int)height;y++)
    for(int x=0;x<(int)width;x++)
      real_fb[y*(real_pitch/4)+x]=backbuf[y*width+x];
}

// clock - bottom right in taskbar
// i just count loops, not real time, good enough
void draw_clock(){
  char buf[16];
  // make hh:mm text by hand, no sprintf in kernel
  buf[0]='0'+(clock_hour/10); buf[1]='0'+(clock_hour%10); buf[2]=':';
  buf[3]='0'+(clock_min/10); buf[4]='0'+(clock_min%10); buf[5]=0;
  draw_text(width-110, height-44, buf, 0xFFFFFF, 1);
  // date small
  { const char *ms[]={"","Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    char db[8]; int p=0; if(rtc_day>=10) db[p++]='0'+rtc_day/10; db[p++]='0'+rtc_day%10; db[p++]=' ';
    const char *t=ms[rtc_mon>12?12:rtc_mon]; while(*t) db[p++]=*t++; db[p]=0;
    draw_text(width-110, height-24, db, 0xAAAAAA, 1); }
}

void draw_full_scene(){
  fb=backbuf; pitch=width*4;              // ab drawing chhupi screen me
  draw_wallpaper();
  if(locked){ draw_text(width/2-text_w("Click to unlock")/2, height-70, "Click to unlock", 0xFFFFFF, 1); }
  else { draw_desktop(); draw_taskbar(); draw_window(); draw_start_menu(); } draw_top();
  fb=real_fb; pitch=real_pitch;           // wapas asli screen
  for(int y=0;y<(int)height;y++)          // pura frame ek sath copy
    for(int x=0;x<(int)width;x++)
      real_fb[y*(real_pitch/4)+x]=backbuf[y*width+x];
  draw_cursor();            // cursor asli screen pe hi, warna save/restore tootega
}
int inside(int x,int y,int rx,int ry,int rw,int rh){ return x>=rx && x<=rx+rw && y>=ry && y<=ry+rh; }
void open_app(int id){ win_anim=0; start_anim=0; app_open=id; start_open=0; typing_in=0; win_x=width/2-250; win_y=height/2-170; file_open=0;
  for(win_anim=0; win_anim<=10; win_anim++){
    draw_full_scene();
    for(volatile int d=0; d<900000; d++); // chhota rukna, warna ek jhatke me khul jayega
  }
  win_anim=10; draw_full_scene();
} // full only on app open/close
void mouse_write(uint8_t v){ while(inb(0x64)&2); outb(0x64,0xD4); while(inb(0x64)&2); outb(0x60,v); }
uint8_t mouse_read(){ while(!(inb(0x64)&1)); return inb(0x60); }
void mouse_init(){ while(inb(0x64)&1) inb(0x60); outb(0x64,0xA8); outb(0x64,0x20); uint8_t s=mouse_read(); s|=2; outb(0x64,0x60); while(inb(0x64)&2); outb(0x60,s); mouse_write(0xF6); mouse_read(); mouse_write(0xF4); mouse_read(); }
char scancode_to_char(uint8_t sc, int shift){
  // PS/2 Set 1, simple map for letters + numbers + space + backspace
  if(sc==0x39) return ' ';
  if(sc==0x0E) return '\b';
  if(sc==0x1C) return '\n';
  if(sc==0x34) return '.';
  if(sc==0x33) return ',';
  if(sc==0x35) return '/';
  if(sc==0x0C) return '-';
  if(sc==0x0D) return '=';
  if(sc==0x27) return ';';
  if(sc==0x34) return '.';
  if(sc==0x33) return ',';
  if(sc==0x35) return '/';
  if(sc==0x0C) return '-';
  if(sc==0x0D) return '=';
  if(sc==0x27) return ';';
  const char *map="1234567890";
  if(sc>=0x02 && sc<=0x0B) return map[sc-0x02];
  const char *letters="qwertyuiopasdfghjklzxcvbnm";
  uint8_t codes[26]={0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1E,0x1F,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x2C,0x2D,0x2E,0x2F,0x30,0x31,0x32};
  for(int i=0;i<26;i++) if(sc==codes[i]){ char c=letters[i]; if(shift && c>='a' && c<='z') c-=32; return c; }
  return 0;
}
void ring3_task(void){for(;;){boot_user_result=user_test("hello.txt");for(volatile int i=0;i<8000000;i++);}}
void kmain(multiboot_info_t *mbi){ cpu_init(); mem_init(mbi->mem_upper); paging_init(); disk_init(); fs_init(); sched_init(); syscall_init(); security_init(); process_create("counter",bg_task); process_create("ring3",ring3_task);
  fb=(uint32_t*)(uintptr_t)mbi->framebuffer_addr; pitch=mbi->framebuffer_pitch; width=mbi->framebuffer_width; height=mbi->framebuffer_height;
  real_fb=fb; real_pitch=pitch;
  mouse_x=width/2; mouse_y=height/2; win_x=width/2-250; win_y=height/2-170;
  notes_buf[0]=0; url_buf[0]=0; net_init(); // e1000 chalu
  mouse_init();
  // --- boot screen, subho pack3 ---
  // show logo, loading bar grows
  for(boot_timer=0; boot_timer<150; boot_timer++){
    draw_boot();
    for(volatile int d=0; d<3000000; d++){} // delay, makes bar slow
  }
  boot_done=1;
  draw_full_scene();
  uint8_t packet[3]; int pkt_idx=0; int prev_left=0; int shift=0; long timer=0;
  for(;;){
    timer++; if(click_cooldown>0) click_cooldown--;
    wall_tick++;
    if(wall_tick>2500000 && !dragging){
      wall_tick=0; wall_t++;
      draw_full_scene(); // naya wallpaper frame
    }
    if(timer>20000000){ timer=0; clock_sec++; if(clock_sec>=60){ clock_sec=0; clock_min++; if(clock_min>=60){ clock_min=0; clock_hour++; if(clock_hour>12) clock_hour=1; } draw_full_scene(); } } //  full only on app open/close
    if(inb(0x64)&1){
      uint8_t status=inb(0x64);
      if(status & 0x20){ // MOUSE
        uint8_t data=inb(0x60); packet[pkt_idx++]=data;
        if(pkt_idx==3){
          pkt_idx=0; if(!(packet[0]&0x08)) continue;
          int dx=(int8_t)packet[1]; int dy=(int8_t)packet[2]; int left=packet[0]&0x01;
          int old_x=mouse_x, old_y=mouse_y;
          mouse_x+=dx; mouse_y-=dy;
          if(mouse_x<0) mouse_x=0; if(mouse_x>=(int)width-30) mouse_x=width-30;
          if(mouse_y<30) mouse_y=30; if(mouse_y>=(int)height-30) mouse_y=height-30;
          if(locked && left && !prev_left){ locked=0; draw_full_scene(); }
          else if(dragging && left && prev_left){
            // window ghaseet rahe hai, click wala kaam nahi karna
            win_x+=mouse_x-old_x; win_y+=mouse_y-old_y;
            if(win_x<0) win_x=0; if(win_y<30) win_y=30;
            draw_full_scene();
          } else if(left && !prev_left){
            // Click - pehle ye dragging ke andar fasa tha, isliye khulta nahi tha
            if(start_open){
              int my=height-56-180;
              if(inside(mouse_x,mouse_y,10,my,220,180)){
                if(inside(mouse_x,mouse_y,10,my+0,220,30)) open_app(1);
                else if(inside(mouse_x,mouse_y,10,my+30,220,30)) open_app(2);
                else if(inside(mouse_x,mouse_y,10,my+60,220,30)) open_app(3);
                else if(inside(mouse_x,mouse_y,10,my+90,220,30)) open_app(4);
                else if(inside(mouse_x,mouse_y,10,my+120,220,30)){ fill_rect(0,0,width,height,0x000000); draw_text(width/2-100,height/2,"Goodbye - Subhojyoti",0xFFFFFF,2); for(;;); }
                else start_open=0;
              } else start_open=0;
              draw_full_scene(); // full only on app open/close
            } else if(app_open){
              int wx=win_x, wy=win_y;
              if(inside(mouse_x,mouse_y,wx+434,wy,36,36)){ app_open=0; draw_full_scene(); } // full only on app open/close
              else if(inside(mouse_x,mouse_y,wx,wy,470,36)){ dragging=1; drag_dx=mouse_x-wx; drag_dy=mouse_y-wy; }
              else if(app_open==3 && inside(mouse_x,mouse_y,wx+20,wy+90,460,200)){ typing_in=1; draw_full_scene(); } // full only on app open/close
              else if(app_open==2 && inside(mouse_x,mouse_y,wx+20,wy+60,460,30)){ typing_in=2; draw_full_scene(); } // full only on app open/close
              else if(app_open==1 && inside(mouse_x,mouse_y,wx+20,wy+90,460,30)){ file_open=1; file_content="photo.png - Nice pic!"; draw_full_scene(); } // full only on app open/close
              else if(app_open==1 && inside(mouse_x,mouse_y,wx+20,wy+130,460,30)){ file_open=1; file_content=notes_buf; draw_full_scene(); } // full only on app open/close
              else { restore_cursor_area(old_cursor_x, old_cursor_y); old_cursor_x=mouse_x; old_cursor_y=mouse_y; draw_cursor(); }
            } else {
              if(inside(mouse_x,mouse_y,12,height-46,110,36)){ start_open=1; draw_full_scene(); }
              else if(inside(mouse_x,mouse_y,40,40,64,64)) open_app(1);
              else if(inside(mouse_x,mouse_y,40,160,64,64)) open_app(2);
              else if(inside(mouse_x,mouse_y,40,280,64,64)) open_app(3);
              else if(inside(mouse_x,mouse_y,40,400,64,64)) open_app(4);
              else if(inside(mouse_x,mouse_y,40,520,64,64)){ open_app(5); typing_in=3; }
              else { restore_cursor_area(old_cursor_x, old_cursor_y); old_cursor_x=mouse_x; old_cursor_y=mouse_y; draw_cursor(); }
            }
          } else if(!left && prev_left){
            if(dragging){ dragging=0; draw_full_scene(); } // full only on app open/close
          } else {
            if(!dragging && !app_open && !start_open){ restore_cursor_area(old_cursor_x, old_cursor_y); old_cursor_x=mouse_x; old_cursor_y=mouse_y; draw_cursor(); }
            else if(dragging){ /* already handled */ }
          }
          prev_left=left;
        }
      } else { // KEYBOARD
        uint8_t sc=inb(0x60);
        if(sc==0x2A || sc==0x36) shift=1;
        else if(sc==0xAA || sc==0xB6) shift=0;
        else if(!(sc&0x80)){
          char c=scancode_to_char(sc, shift);
          if(c=='\b'){
            if(typing_in==1 && notes_len>0){ notes_len--; notes_buf[notes_len]=0; draw_full_scene(); } // full only on app open/close
            if(typing_in==2 && url_len>0){ url_len--; url_buf[url_len]=0; draw_full_scene(); }
            if(typing_in==3 && term_len>0){ term_len--; term_buf[term_len]=0; draw_full_scene(); } // full only on app open/close
          } else if(c && typing_in==1 && notes_len<500){ notes_buf[notes_len++]=c; notes_buf[notes_len]=0; draw_full_scene(); } // full only on app open/close
          else if(c=='\n' && typing_in==3){ term_exec(); draw_full_scene(); }
          else if(c=='\n' && typing_in==2){ net_fetch_example(); draw_full_scene(); }
          else if(c && typing_in==2 && url_len<60){ url_buf[url_len++]=c; url_buf[url_len]=0; draw_full_scene(); }
          else if(c && c!=10 && typing_in==3 && term_len<60){ term_buf[term_len++]=c; term_buf[term_len]=0; draw_full_scene(); } // full only on app open/close
        }
      }
    }
  }
}
