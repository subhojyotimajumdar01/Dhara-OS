static int sys3(int n,int a,int b){int r;__asm__ volatile("int $0x80":"=a"(r):"a"(n),"b"(a),"c"(b));return r;}
void _start(void){
 const char *msg="hello from ring3";
 sys3(5,(int)msg,16);
 int t=sys3(2,0,0);
 *(volatile int*)0x08000100=t;
 sys3(4,0,0);
 for(;;){}
}
