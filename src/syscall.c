#include "syscall.h"
#include "cpu.h"
#include "process.h"
#include "scheduler.h"
char user_msg[64];
int syscall_handler(int n,int a,int b,int c){
 (void)a;(void)b;(void)c;
 switch(n){
  case SYS_YIELD:sched_yield();return 0;
  case SYS_GETPID:{struct task *t=process_current();return t?t->pid:-1;}
  case SYS_TICKS:return timer_ticks();
  case SYS_TASKCOUNT:return sched_task_count();
  case SYS_WRITE:{
   if(a<0x08000000||a>=0x08400000||b<0||b>63)return -1;
   for(int i=0;i<b;i++)user_msg[i]=((char*)a)[i];
   user_msg[b]=0;return b;}
  case SYS_EXIT:user_exit();return 0;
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
