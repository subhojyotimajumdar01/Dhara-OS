#pragma once
#include <stdint.h>
#define PERM_READ 1
#define PERM_WRITE 2
#define PERM_ADMIN 4
void security_init(void);
int security_login(const char *user,const char *pass);
void security_logout(void);
int security_uid(void);
int security_check(int perm);
uint32_t security_hash(const char *s);
