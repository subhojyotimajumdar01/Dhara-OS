#include "fs.h"
#include "disk.h"
#define FS_MAGIC 0x44484152
#define FS_LBA 2048
static struct fs_file files[FS_MAX_FILES];
static int streq(const char *a,const char *b){while(*a&&*b){if(*a++!=*b++)return 0;}return *a==*b;}
static void scopy(char *d,const char *s){int i=0;while(s[i]&&i<FS_NAME_LEN-1){d[i]=s[i];i++;}d[i]=0;}
static struct fs_file *find(const char *name){
 for(int i=0;i<FS_MAX_FILES;i++)if(files[i].used&&streq(files[i].name,name))return &files[i];
 return 0;
}
void fs_init(void){
 for(int i=0;i<FS_MAX_FILES;i++)files[i].used=0;
 if(disk_present()){
  static uint8_t buf[512];
  if(disk_read(FS_LBA,1,buf)==0&&*(uint32_t*)buf==FS_MAGIC){
   uint32_t sectors=(sizeof(files)+511)/512;
   static uint8_t big[sizeof(files)+512];
   for(uint32_t s=0;s<sectors;s++)disk_read(FS_LBA+1+s,1,big+s*512);
   uint8_t *d=(uint8_t*)files;for(uint32_t i=0;i<sizeof(files);i++)d[i]=big[i];
   return;
  }
 }
 fs_write("hello.txt","Hello from DharaOS!",19);
 fs_write("readme.txt","DharaFS is working.",19);
}
int fs_create(const char *name){
 if(find(name))return 0;
 for(int i=0;i<FS_MAX_FILES;i++)if(!files[i].used){
  files[i].used=1;files[i].size=0;scopy(files[i].name,name);return 0;
 }
 return -1;
}
int fs_write(const char *name,const void *data,uint32_t size){
 if(fs_create(name))return -1;
 struct fs_file *f=find(name);
 if(size>FS_FILE_SIZE)size=FS_FILE_SIZE;
 const uint8_t *d=data;for(uint32_t i=0;i<size;i++)f->data[i]=d[i];
 f->size=size;
 return fs_sync();
}
int fs_read(const char *name,void *buf,uint32_t max){
 struct fs_file *f=find(name);if(!f)return -1;
 uint32_t n=f->size<max?f->size:max;
 uint8_t *d=buf;for(uint32_t i=0;i<n;i++)d[i]=f->data[i];
 return n;
}
int fs_delete(const char *name){
 struct fs_file *f=find(name);if(!f)return -1;
 f->used=0;f->size=0;return fs_sync();
}
struct fs_file *fs_list(int index){
 if(index<0||index>=FS_MAX_FILES)return 0;
 return files[index].used?&files[index]:0;
}
int fs_sync(void){
 if(!disk_present())return 0;
 static uint8_t buf[512];
 for(int i=0;i<512;i++)buf[i]=0;
 *(uint32_t*)buf=FS_MAGIC;
 uint32_t count=0;for(int i=0;i<FS_MAX_FILES;i++)if(files[i].used)count++;
 *(uint32_t*)(buf+4)=count;
 if(disk_write(FS_LBA,1,buf))return -1;
 uint32_t sectors=(sizeof(files)+511)/512;
 static uint8_t big[sizeof(files)+512];
 uint8_t *d=(uint8_t*)files;for(uint32_t i=0;i<sizeof(files);i++)big[i]=d[i];
 for(uint32_t s=0;s<sectors;s++)if(disk_write(FS_LBA+1+s,1,big+s*512))return -1;
 return 0;
}
