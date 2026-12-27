#pragma once
#include <stdint.h>
#include <stddef.h>
void mem_init(uint32_t mem_upper_kb);
void *pmm_alloc_page(void);
void pmm_free_page(void *page);
uint32_t pmm_free_pages(void);
void *kmalloc(size_t size);
void *kcalloc(size_t n,size_t size);
void kfree(void *ptr);
void paging_init(void);
