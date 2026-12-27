#include "libdhara.h"
void _start(char *arg){
 char *buf=malloc(512);
 int n=sys3(9,(int)arg,(int)buf);
 if(n>0){buf[n<511?n:511]=0;printf("%s %d bytes: %s",arg,n,buf);}
 else printf("read FAIL %s %d",arg,n);
 *(volatile int*)0x08001FF0=sys3(2,0,0);
 sys3(4,0,0);
 for(;;){}
}
