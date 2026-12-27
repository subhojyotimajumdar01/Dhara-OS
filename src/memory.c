#include "memory.h"
#define PAGE_SIZE 4096
#define MAX_PAGES 1048576
static uint8_t page_bitmap[MAX_PAGES/8];
static uint32_t total_pages=0;
extern uint8_t _kernel_end;
static void bit_set(uint32_t i){page_bitmap[i/8]|=(1<<(i%8));}
static void bit_clear(uint32_t i){page_bitmap[i/8]&=~(1<<(i%8));}
static int bit_test(uint32_t i){return page_bitmap[i/8]&(1<<(i%8));}
void mem_init(uint32_t mem_upper_kb){
 total_pages=((mem_upper_kb+1024)*1024)/PAGE_SIZE;
 if(total_pages>MAX_PAGES)total_pages=MAX_PAGES;
 for(uint32_t i=0;i<MAX_PAGES/8;i++)page_bitmap[i]=0xFF;
 for(uint32_t i=0;i<total_pages;i++)bit_clear(i);
 uint32_t end_page=((uint32_t)&_kernel_end+PAGE_SIZE-1)/PAGE_SIZE;
 for(uint32_t i=0;i<end_page&&i<total_pages;i++)bit_set(i);
}
void *pmm_alloc_page(void){
 for(uint32_t i=0;i<total_pages;i++)if(!bit_test(i)){bit_set(i);return (void*)(i*PAGE_SIZE);}
 return 0;
}
void pmm_free_page(void *page){
 uint32_t i=(uint32_t)page/PAGE_SIZE;
 if(i<total_pages)bit_clear(i);
}
uint32_t pmm_free_pages(void){
 uint32_t n=0;for(uint32_t i=0;i<total_pages;i++)if(!bit_test(i))n++;return n;
}
struct block{size_t size;int free;struct block *next;};
static uint8_t heap[16*1024*1024] __attribute__((aligned(16)));
static struct block *heap_head=0;
void *kmalloc(size_t size){
 if(!heap_head){
  heap_head=(struct block*)heap;
  heap_head->size=sizeof(heap)-sizeof(struct block);
  heap_head->free=1;heap_head->next=0;
 }
 size=(size+15)&~15;
 for(struct block *b=heap_head;b;b=b->next){
  if(b->free&&b->size>=size){
   if(b->size>size+sizeof(struct block)+16){
    struct block *nb=(struct block*)((uint8_t*)b+sizeof(struct block)+size);
    nb->size=b->size-size-sizeof(struct block);nb->free=1;nb->next=b->next;
    b->size=size;b->next=nb;
   }
   b->free=0;
   return (uint8_t*)b+sizeof(struct block);
  }
 }
 return 0;
}
void *kcalloc(size_t n,size_t size){
 void *p=kmalloc(n*size);
 if(p){uint8_t *c=p;for(size_t i=0;i<n*size;i++)c[i]=0;}
 return p;
}
void kfree(void *ptr){
 if(!ptr)return;
 struct block *b=(struct block*)((uint8_t*)ptr-sizeof(struct block));
 b->free=1;
 for(struct block *c=heap_head;c&&c->next;c=c->next)
  if(c->free&&c->next->free){c->size+=sizeof(struct block)+c->next->size;c->next=c->next->next;}
}
static uint32_t page_dir[1024] __attribute__((aligned(4096)));
void paging_init(void){
 for(int i=0;i<1024;i++)
  page_dir[i]=(i*0x400000)|(i==32?0x87:0x83);
 uint32_t cr4;
 __asm__ volatile("mov %%cr4,%0":"=r"(cr4));
 cr4|=0x10;
 __asm__ volatile("mov %0,%%cr4"::"r"(cr4));
 __asm__ volatile("mov %0,%%cr3"::"r"((uint32_t)page_dir));
 uint32_t cr0;
 __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
 cr0|=0x80000000;
 __asm__ volatile("mov %0,%%cr0"::"r"(cr0));
}
