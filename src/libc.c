#include "libc.h"
void *memset(void *d,int v,size_t n){uint8_t *p=d;while(n--)*p++=v;return d;}
void *memcpy(void *d,const void *s,size_t n){uint8_t *p=d;const uint8_t *q=s;while(n--)*p++=*q++;return d;}
void *memmove(void *d,const void *s,size_t n){
 uint8_t *p=d;const uint8_t *q=s;
 if(p<q)while(n--)*p++=*q++;
 else{p+=n;q+=n;while(n--)*--p=*--q;}
 return d;
}
int memcmp(const void *a,const void *b,size_t n){
 const uint8_t *p=a,*q=b;
 while(n--){if(*p!=*q)return *p-*q;p++;q++;}
 return 0;
}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
int strcmp(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return (uint8_t)*a-(uint8_t)*b;}
int strncmp(const char *a,const char *b,size_t n){
 while(n&&*a&&*a==*b){a++;b++;n--;}
 return n?(uint8_t)*a-(uint8_t)*b:0;
}
char *strcpy(char *d,const char *s){char *p=d;while((*p++=*s++));return d;}
char *strncpy(char *d,const char *s,size_t n){
 size_t i=0;while(i<n&&s[i]){d[i]=s[i];i++;}
 while(i<n)d[i++]=0;
 return d;
}
char *strcat(char *d,const char *s){strcpy(d+strlen(d),s);return d;}
char *strchr(const char *s,int c){while(*s&&*s!=c)s++;return *s==(char)c?(char*)s:0;}
int atoi(const char *s){
 int sign=1,v=0;
 while(*s==' ')s++;
 if(*s=='-'){sign=-1;s++;}
 while(*s>='0'&&*s<='9')v=v*10+(*s++-'0');
 return v*sign;
}
char *itoa(int v,char *buf,int base){
 char tmp[33];int i=0,neg=0;
 uint32_t u=v;
 if(v<0&&base==10){neg=1;u=-v;}
 if(!u)tmp[i++]='0';
 while(u){int d=u%base;tmp[i++]=d<10?'0'+d:'a'+d-10;u/=base;}
 int j=0;
 if(neg)buf[j++]='-';
 while(i)buf[j++]=tmp[--i];
 buf[j]=0;
 return buf;
}
