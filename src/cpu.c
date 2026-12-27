#include "cpu.h"
static inline void outb_(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t inb_(uint16_t p){uint8_t r;__asm__ volatile("inb %1,%0":"=a"(r):"Nd"(p));return r;}
static inline void io_wait(void){outb_(0x80,0);}

struct gdt_entry{uint16_t limit_low,base_low;uint8_t base_mid,access,gran,base_high;}__attribute__((packed));
struct gdt_ptr{uint16_t limit;uint32_t base;}__attribute__((packed));
static struct gdt_entry gdt[6];
static struct gdt_ptr gp;
static void gdt_set(int i,uint32_t base,uint32_t limit,uint8_t access,uint8_t gran){
 gdt[i].base_low=base&0xFFFF;gdt[i].base_mid=(base>>16)&0xFF;gdt[i].base_high=(base>>24)&0xFF;
 gdt[i].limit_low=limit&0xFFFF;gdt[i].gran=((limit>>16)&0x0F)|(gran&0xF0);gdt[i].access=access;
}
static void gdt_init(void){
 gp.limit=sizeof(gdt)-1;gp.base=(uint32_t)gdt;
 gdt_set(0,0,0,0,0);
 gdt_set(1,0,0xFFFFFFFF,0x9A,0xCF); // kernel code
 gdt_set(2,0,0xFFFFFFFF,0x92,0xCF); // kernel data
 gdt_set(3,0,0xFFFFFFFF,0xFA,0xCF); // user code
 gdt_set(4,0,0xFFFFFFFF,0xF2,0xCF); // user data
 __asm__ volatile("lgdt %0"::"m"(gp));
 __asm__ volatile(
  "mov $0x10,%%ax\n mov %%ax,%%ds\n mov %%ax,%%es\n mov %%ax,%%fs\n mov %%ax,%%gs\n mov %%ax,%%ss\n"
  "push $0x08\n push $1f\n retf\n 1:\n":::"eax");
}

struct idt_entry{uint16_t base_low,sel;uint8_t always0,flags;uint16_t base_high;}__attribute__((packed));
struct idt_ptr{uint16_t limit;uint32_t base;}__attribute__((packed));
static struct idt_entry idt[256];
static struct idt_ptr ip;
extern void isr0(void),isr1(void),isr2(void),isr3(void),isr4(void),isr5(void),isr6(void),isr7(void);
extern void isr8(void),isr9(void),isr10(void),isr11(void),isr12(void),isr13(void),isr14(void),isr15(void);
extern void isr16(void),isr17(void),isr18(void),isr19(void),isr20(void),isr21(void),isr22(void),isr23(void);
extern void isr24(void),isr25(void),isr26(void),isr27(void),isr28(void),isr29(void),isr30(void),isr31(void);
extern void irq0(void),irq1(void),irq2(void),irq3(void),irq4(void),irq5(void),irq6(void),irq7(void);
extern void irq8(void),irq9(void),irq10(void),irq11(void),irq12(void),irq13(void),irq14(void),irq15(void);
void idt_set(int i,uint32_t base){
 idt[i].base_low=base&0xFFFF;idt[i].base_high=(base>>16)&0xFFFF;
 idt[i].sel=0x08;idt[i].always0=0;idt[i].flags=0x8E;
}
static void pic_remap(void){
 outb_(0x20,0x11);io_wait();outb_(0xA0,0x11);io_wait();
 outb_(0x21,0x20);io_wait();outb_(0xA1,0x28);io_wait();
 outb_(0x21,4);io_wait();outb_(0xA1,2);io_wait();
 outb_(0x21,1);io_wait();outb_(0xA1,1);io_wait();
 outb_(0x21,0xFE);outb_(0xA1,0xFF); // only timer IRQ0 on, keyboard/mouse stay polling
}
static volatile uint32_t ticks=0;
uint32_t timer_ticks(void){return ticks;}
struct regs{uint32_t gs,fs,es,ds,edi,esi,ebp,esp,ebx,edx,ecx,eax,int_no,err,eip,cs,eflags,useresp,ss;};
void interrupt_handler(struct regs *r){
 if(r->int_no>=32&&r->int_no<48){
  if(r->int_no==32)ticks++;
  if(r->int_no>=40)outb_(0xA0,0x20);
  outb_(0x20,0x20);
 }else{
  for(;;)__asm__ volatile("cli;hlt"); // exception: stop instead of triple fault loop
 }
}
static void idt_init(void){
 ip.limit=sizeof(idt)-1;ip.base=(uint32_t)idt;
 for(int i=0;i<256;i++)idt_set(i,0);
 void (*isrs[32])(void)={isr0,isr1,isr2,isr3,isr4,isr5,isr6,isr7,isr8,isr9,isr10,isr11,isr12,isr13,isr14,isr15,isr16,isr17,isr18,isr19,isr20,isr21,isr22,isr23,isr24,isr25,isr26,isr27,isr28,isr29,isr30,isr31};
 void (*irqs[16])(void)={irq0,irq1,irq2,irq3,irq4,irq5,irq6,irq7,irq8,irq9,irq10,irq11,irq12,irq13,irq14,irq15};
 for(int i=0;i<32;i++)idt_set(i,(uint32_t)isrs[i]);
 for(int i=0;i<16;i++)idt_set(32+i,(uint32_t)irqs[i]);
 pic_remap();
 __asm__ volatile("lidt %0"::"m"(ip));
}
static void timer_init(void){ // PIT 100 Hz
 uint16_t div=1193182/100;
 outb_(0x43,0x36);outb_(0x40,div&0xFF);outb_(0x40,(div>>8)&0xFF);
}
void cpu_init(void){gdt_init();idt_init();timer_init();__asm__ volatile("sti");}
void idt_set_user(int i,uint32_t base){idt_set(i,base);idt[i].flags=0xEE;}
struct tss{uint32_t prev,esp0,ss0,esp1,ss1,esp2,ss2,cr3,eip,eflags,eax,ecx,edx,ebx,esp,ebp,esi,edi,es,cs,ss,ds,fs,gs,ldt;uint16_t trap,iomap;}__attribute__((packed));
static struct tss tss;
uint32_t k_esp,k_ebp,k_eip;
static uint8_t user_stack[8192] __attribute__((aligned(16)));
volatile uint32_t user_result;
static void user_prog(void){
 int t;__asm__ volatile("int $0x80":"=a"(t):"a"(2));
 user_result=t;
 __asm__ volatile("int $0x80"::"a"(4));
 for(;;){}
}
void user_exit(void){
 __asm__ volatile("mov $0x10,%%ax\n mov %%ax,%%ds\n mov %%ax,%%es\n mov %%ax,%%fs\n mov %%ax,%%gs\n mov k_esp,%%esp\n pop %%ebp\n pop %%edi\n pop %%esi\n pop %%ebx\n mov k_ebp,%%ebp\n mov 0x08001FF0,%%eax\n sti\n jmp *k_eip":::"memory");
}

int disk_read(unsigned int lba,unsigned char count,void *buf);
static uint8_t elf_buf[65536];
static uint32_t user_entry=0x08000000;
static void poutb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static uint8_t pinb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static uint16_t pinw(uint16_t p){uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static int elf_load_disk(void){
 for(int sec=0;sec<32;sec++)if(disk_read(100000+sec,1,elf_buf+sec*512)<0)return -10;
 if(elf_buf[0]!=0x7F||elf_buf[1]!='E'||elf_buf[2]!='L'||elf_buf[3]!='F')return -11;
 user_entry=*(uint32_t*)(elf_buf+24);
 uint32_t phoff=*(uint32_t*)(elf_buf+28);
 uint16_t phentsize=*(uint16_t*)(elf_buf+42);
 uint16_t phnum=*(uint16_t*)(elf_buf+44);
 for(int i=0;i<phnum;i++){
  uint8_t *ph=elf_buf+phoff+i*phentsize;
  if(*(uint32_t*)ph!=1)continue;
  uint32_t off=*(uint32_t*)(ph+4),va=*(uint32_t*)(ph+8);
  uint32_t fsz=*(uint32_t*)(ph+16),msz=*(uint32_t*)(ph+20);
  if(va<0x08000000||va+msz>0x08400000)return -12;
  for(uint32_t j=0;j<msz;j++)((uint8_t*)va)[j]=j<fsz?elf_buf[off+j]:0;
 }
 return 0;
}
extern char user_msg[256];
void heap_reset(void);
int user_test(const char *arg){
 user_msg[0]=0;heap_reset();
 {const char *a=arg?arg:"";int i=0;while(i<63&&a[i]){((char*)0x08001F00)[i]=a[i];i++;}((char*)0x08001F00)[i]=0;
  *(uint32_t*)0x08001FF8=0;*(uint32_t*)0x08001FFC=0x08001F00;}
 int e=elf_load_disk(); if(e<0)return e;
 tss.ss0=0x10;tss.iomap=sizeof(tss);
 gdt_set(5,(uint32_t)&tss,sizeof(tss)-1,0x89,0x00);
 gp.limit=sizeof(gdt)-1;
 __asm__ volatile("lgdt %0"::"m"(gp));
 __asm__ volatile("mov $0x28,%%ax\n ltr %%ax":::"eax");
 __asm__ volatile(
  "mov (%%ebp),%%eax\n mov %%eax,k_ebp\n mov 4(%%ebp),%%eax\n mov %%eax,k_eip\n push %%ebx\n push %%esi\n push %%edi\n push %%ebp\n"
  "mov %%esp,k_esp\n"
  "mov %%esp,%0\n"
  "push $0x23\n push %1\n push $0x202\n push $0x1B\n push %2\n"
  "mov $0x23,%%ax\n mov %%ax,%%ds\n mov %%ax,%%es\n mov %%ax,%%fs\n mov %%ax,%%gs\n"
  "iret\n"
  :"=m"(tss.esp0):"r"(0x08001FF8),"r"(0x08000000):"eax","memory");
 return *(volatile uint32_t*)0x08001FF0;
}
