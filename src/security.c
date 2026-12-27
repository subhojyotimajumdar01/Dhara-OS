#include "security.h"
#include "libc.h"
struct account{char name[32];uint32_t pass_hash;int uid;int perms;};
static struct account accounts[8];
static int current_uid=-1;
static int current_perms=0;
uint32_t security_hash(const char *s){
 uint32_t h=2166136261u;
 while(*s){h^=(uint8_t)*s++;h*=16777619u;}
 return h;
}
void security_init(void){
 memset(accounts,0,sizeof(accounts));
 strcpy(accounts[0].name,"admin");
 accounts[0].pass_hash=security_hash("dhara");
 accounts[0].uid=0;accounts[0].perms=PERM_READ|PERM_WRITE|PERM_ADMIN;
 strcpy(accounts[1].name,"guest");
 accounts[1].pass_hash=security_hash("guest");
 accounts[1].uid=1;accounts[1].perms=PERM_READ;
 current_uid=-1;current_perms=0;
}
int security_login(const char *user,const char *pass){
 for(int i=0;i<8;i++){
  if(accounts[i].name[0]&&strcmp(accounts[i].name,user)==0
     &&accounts[i].pass_hash==security_hash(pass)){
   current_uid=accounts[i].uid;current_perms=accounts[i].perms;return 0;
  }
 }
 return -1;
}
void security_logout(void){current_uid=-1;current_perms=0;}
int security_uid(void){return current_uid;}
int security_check(int perm){return (current_perms&perm)==perm;}
