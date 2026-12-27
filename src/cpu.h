#pragma once
#include <stdint.h>
void cpu_init(void);
uint32_t timer_ticks(void);
void idt_set(int i,uint32_t base);
void idt_set_user(int i,uint32_t base);
int user_test(const char *arg);
void user_exit(void);
extern char user_msg[256];
