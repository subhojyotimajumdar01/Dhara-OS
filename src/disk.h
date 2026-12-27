#pragma once
#include <stdint.h>
int disk_init(void);
int disk_read(uint32_t lba,uint8_t count,void *buf);
int disk_write(uint32_t lba,uint8_t count,const void *buf);
int disk_present(void);
