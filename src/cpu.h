#pragma once
#include <stdint.h>
void cpu_init(void);
uint32_t timer_ticks(void);
void idt_set(int i,uint32_t base);
