#pragma once
#include <stdint.h>
#define MAX_TASKS 16
#define TASK_STACK 8192
enum task_state{TASK_UNUSED,TASK_READY,TASK_RUNNING,TASK_DONE};
struct task{
 int pid;
 char name[32];
 enum task_state state;
 uint32_t esp;
 uint8_t stack[TASK_STACK];
 void (*entry)(void);
};
struct task *process_table(void);
struct task *process_current(void);
void process_set_current(struct task *t);
int process_create(const char *name,void (*entry)(void));
void process_exit(void);
