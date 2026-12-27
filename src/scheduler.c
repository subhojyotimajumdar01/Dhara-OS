#include "scheduler.h"
#include "process.h"
#include "libc.h"
__attribute__((naked)) static void context_switch(uint32_t *old_esp,uint32_t new_esp){
 __asm__ volatile(
  "mov 4(%esp),%eax\n"
  "mov 8(%esp),%edx\n"
  "push %ebx\n push %esi\n push %edi\n push %ebp\n"
  "mov %esp,(%eax)\n"
  "mov %edx,%esp\n"
  "pop %ebp\n pop %edi\n pop %esi\n pop %ebx\n"
  "ret\n"
 );
}
void sched_init(void){
 struct task *tasks=process_table();
 memset(tasks,0,sizeof(struct task)*MAX_TASKS);
 tasks[0].pid=0;tasks[0].state=TASK_RUNNING;
 strcpy(tasks[0].name,"kernel");
 process_set_current(&tasks[0]);
}
int sched_task_count(void){
 struct task *tasks=process_table();int n=0;
 for(int i=0;i<MAX_TASKS;i++)if(tasks[i].state==TASK_READY||tasks[i].state==TASK_RUNNING)n++;
 return n;
}
void sched_yield(void){
 struct task *tasks=process_table();
 struct task *cur=process_current();
 if(!cur)return;
 struct task *next=0;
 for(int i=1;i<=MAX_TASKS;i++){
  struct task *t=&tasks[(cur->pid+i)%MAX_TASKS];
  if(t->state==TASK_READY){next=t;break;}
 }
 if(!next){
  if(cur->state==TASK_DONE&&tasks[0].state!=TASK_DONE)next=&tasks[0];
  else return;
 }
 if(cur->state==TASK_RUNNING)cur->state=TASK_READY;
 next->state=TASK_RUNNING;
 process_set_current(next);
 context_switch(&cur->esp,next->esp);
}
