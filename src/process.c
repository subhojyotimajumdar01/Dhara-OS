#include "process.h"
#include "libc.h"
static struct task tasks[MAX_TASKS];
static struct task *current=0;
struct task *process_table(void){return tasks;}
struct task *process_current(void){return current;}
void process_set_current(struct task *t){current=t;}
void process_exit(void){
 if(current)current->state=TASK_DONE;
 extern void sched_yield(void);
 sched_yield();
 for(;;)__asm__ volatile("hlt");
}
int process_create(const char *name,void (*entry)(void)){
 for(int i=1;i<MAX_TASKS;i++){
  if(tasks[i].state==TASK_UNUSED||tasks[i].state==TASK_DONE){
   struct task *t=&tasks[i];
   t->pid=i;t->entry=entry;t->state=TASK_READY;
   strncpy(t->name,name,31);t->name[31]=0;
   uint32_t *sp=(uint32_t*)(t->stack+TASK_STACK);
   *--sp=(uint32_t)process_exit;
   *--sp=(uint32_t)entry;
   *--sp=0;*--sp=0;*--sp=0;*--sp=0;
   t->esp=(uint32_t)sp;
   return i;
  }
 }
 return -1;
}
