#ifndef SERVER_C
#define SERVER_C

#include <netinet/in.h>
#include <sys/epoll.h>
#include <sys/types.h>


typedef struct Server {
  uint port;
  struct in_addr addr;
  int listen_fd;
  char *path;

  // EventPool FD
  int epfd;
  
} Server;

int create(Server *, uint, char *);
int initialize_events(Server *);

int event_loop(Server *);

#endif