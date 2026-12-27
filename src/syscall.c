extern volatile unsigned int wall_tick;
#include "syscall.h"
#include "cpu.h"
#include "process.h"
#include "scheduler.h"
#include "fs.h"
char user_msg[256];
static uint32_t heap_ptr=0x08010000;
void heap_reset(void){heap_ptr=0x08010000;}
int syscall_handler(int n,int a,int b,int c){
 (void)a;(void)b;(void)c;
 switch(n){
  case SYS_YIELD:sched_yield();return 0;
  case SYS_GETPID:{struct task *t=process_current();return t?t->pid:-1;}
  case SYS_TICKS:return timer_ticks();
  case SYS_TASKCOUNT:return sched_task_count();
  case SYS_WRITE:{
   if(a<0x08000000||a>=0x08400000||b<0||b>63)return -1;
   int o=0;while(o<250&&user_msg[o])o++;
   if(o&&o<250)user_msg[o++]='\n';
   for(int i=0;i<b&&o<255;i++)user_msg[o++]=((char*)a)[i];
   user_msg[o]=0;return b;}
  case SYS_SLEEP:{
   uint32_t target=timer_ticks()+(uint32_t)a;
   __asm__ volatile("sti");
   while((int32_t)(timer_ticks()-target)<0)__asm__ volatile("hlt");
   __asm__ volatile("cli");
   return 0;}
  case SYS_EXIT:user_exit();return 0;
  case 7:{if(a<=0||a>65536)return -1;uint32_t r=heap_ptr;heap_ptr+=(a+15)&~15;return heap_ptr<=0x08020000?(int)r:-1;}
  case 8:return 0;
  case 9:{if(a<0x08000000||a>=0x08400000||b<0x08000000||b>=0x08400000)return -1;
   char name[32];int i=0;while(i<31&&((char*)a)[i]){name[i]=((char*)a)[i];i++;}name[i]=0;
   return fs_read(name,(void*)b,512);}
  default:return -1;
 }
}
__attribute__((naked)) static void syscall_stub(void){
 __asm__ volatile(
  "push %ebx\n push %ecx\n push %edx\n push %esi\n push %edi\n push %ebp\n"
  "push %edx\n push %ecx\n push %ebx\n push %eax\n"
  "call syscall_handler\n"
  "add $16,%esp\n"
  "pop %ebp\n pop %edi\n pop %esi\n pop %edx\n pop %ecx\n pop %ebx\n"
  "iret\n"
 );
}
void syscall_init(void){idt_set_user(0x80,(uint32_t)syscall_stub);}
