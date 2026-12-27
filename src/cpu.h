#pragma once
#include <stdint.h>
void cpu_init(void);
uint32_t timer_ticks(void);
void idt_set(int i,uint32_t base);
void idt_set_user(int i,uint32_t base);
int user_test(void);
void user_exit(void);
