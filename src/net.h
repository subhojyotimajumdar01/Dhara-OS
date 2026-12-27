#ifndef NET_H
#define NET_H
void net_init();
int net_ready();
char *net_status();
char *net_fetch_example();
extern char net_response[4096];
#endif
