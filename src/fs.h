#pragma once
#include <stdint.h>
#define FS_MAX_FILES 32
#define FS_NAME_LEN 32
#define FS_FILE_SIZE 4096
struct fs_file{char name[FS_NAME_LEN];uint32_t size;int used;uint8_t data[FS_FILE_SIZE];};
void fs_init(void);
int fs_create(const char *name);
int fs_write(const char *name,const void *data,uint32_t size);
int fs_read(const char *name,void *buf,uint32_t max);
int fs_delete(const char *name);
struct fs_file *fs_list(int index);
int fs_sync(void);
