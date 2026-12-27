#include "libdhara.h"
#include <stdarg.h>
int sys3(int n,int a,int b){int r;__asm__ volatile("int $0x80":"=a"(r):"a"(n),"b"(a),"c"(b));return r;}
int strlen(const char *s){int n=0;while(s[n])n++;return n;}
int puts(const char *s){int n=strlen(s);if(n>63)n=63;return sys3(5,(int)s,n);}
void *malloc(unsigned n){int r=sys3(7,(int)n,0);return r==-1?0:(void*)r;}
static int putc_buf(char *buf,int pos,char c){if(pos<63)buf[pos]=c;return pos+1;}
int printf(const char *fmt,...){
 char buf[64];int pos=0;va_list ap;va_start(ap,fmt);
 for(int i=0;fmt[i];i++){
  if(fmt[i]!='%'){pos=putc_buf(buf,pos,fmt[i]);continue;}
  i++;
  if(fmt[i]=='s'){const char *s=va_arg(ap,const char*);while(*s)pos=putc_buf(buf,pos,*s++);}
  else if(fmt[i]=='d'){int v=va_arg(ap,int);char tmp[12];int t=0;
   if(v<0){pos=putc_buf(buf,pos,'-');v=-v;}
   if(!v)tmp[t++]='0';
   while(v){tmp[t++]='0'+v%10;v/=10;}
   while(t)pos=putc_buf(buf,pos,tmp[--t]);}
  else pos=putc_buf(buf,pos,fmt[i]);
 }
 va_end(ap);
 int n=pos>63?63:pos;
 return sys3(5,(int)buf,n);
}
