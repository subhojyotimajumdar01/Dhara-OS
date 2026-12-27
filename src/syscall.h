#pragma once
#include <stdint.h>
#define SYS_YIELD 0
#define SYS_GETPID 1
#define SYS_TICKS 2
#define SYS_TASKCOUNT 3
#define SYS_EXIT 4
#define SYS_WRITE 5
void syscall_init(void);
static inline int syscall0(int n){
 int r;__asm__ volatile("int $0x80":"=a"(r):"a"(n));return r;
}
#define SYS_SLEEP 6
