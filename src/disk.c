#include "disk.h"
#define ATA_DATA 0x1F0
#define ATA_SECCOUNT 0x1F2
#define ATA_LBA_LO 0x1F3
#define ATA_LBA_MID 0x1F4
#define ATA_LBA_HI 0x1F5
#define ATA_DRIVE 0x1F6
#define ATA_STATUS 0x1F7
#define ATA_CMD 0x1F7
static inline uint8_t inb_(uint16_t p){uint8_t r;__asm__ volatile("inb %1,%0":"=a"(r):"Nd"(p));return r;}
static inline void outb_(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint16_t inw_(uint16_t p){uint16_t r;__asm__ volatile("inw %1,%0":"=a"(r):"Nd"(p));return r;}
static inline void outw_(uint16_t p,uint16_t v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p));}
static int present=0;
static int ata_wait_bsy(void){
 for(int i=0;i<100000;i++)if(!(inb_(ATA_STATUS)&0x80))return 0;
 return -1;
}
static int ata_wait_drq(void){
 for(int i=0;i<100000;i++){
  uint8_t s=inb_(ATA_STATUS);
  if(s&0x01)return -1;
  if(!(s&0x80)&&(s&0x08))return 0;
 }
 return -1;
}
int disk_present(void){return present;}
int disk_init(void){
 outb_(ATA_DRIVE,0xA0);
 for(int i=0;i<4;i++)inb_(ATA_STATUS);
 outb_(ATA_SECCOUNT,0);outb_(ATA_LBA_LO,0);outb_(ATA_LBA_MID,0);outb_(ATA_LBA_HI,0);
 outb_(ATA_CMD,0xEC);
 if(inb_(ATA_STATUS)==0)return present=0;
 if(ata_wait_bsy())return present=0;
 if(inb_(ATA_LBA_MID)||inb_(ATA_LBA_HI))return present=0;
 if(ata_wait_drq())return present=0;
 for(int i=0;i<256;i++)inw_(ATA_DATA);
 return present=1;
}
static int ata_setup(uint32_t lba,uint8_t count){
 if(!present)return -1;
 if(ata_wait_bsy())return -1;
 outb_(ATA_DRIVE,0xE0|((lba>>24)&0x0F));
 outb_(ATA_SECCOUNT,count);
 outb_(ATA_LBA_LO,lba&0xFF);
 outb_(ATA_LBA_MID,(lba>>8)&0xFF);
 outb_(ATA_LBA_HI,(lba>>16)&0xFF);
 return 0;
}
int disk_read(uint32_t lba,uint8_t count,void *buf){
 uint16_t *b=buf;
 if(ata_setup(lba,count))return -1;
 outb_(ATA_CMD,0x20);
 for(int s=0;s<count;s++){
  if(ata_wait_drq())return -1;
  for(int i=0;i<256;i++)*b++=inw_(ATA_DATA);
 }
 return 0;
}
int disk_write(uint32_t lba,uint8_t count,const void *buf){
 const uint16_t *b=buf;
 if(ata_setup(lba,count))return -1;
 outb_(ATA_CMD,0x30);
 for(int s=0;s<count;s++){
  if(ata_wait_drq())return -1;
  for(int i=0;i<256;i++)outw_(ATA_DATA,*b++);
 }
 outb_(ATA_CMD,0xE7);
 return ata_wait_bsy();
}
