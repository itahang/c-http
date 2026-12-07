#ifndef CLIENT_H
#define CLIENT_H



#include "cons.h"
#include <stddef.h>

typedef struct {
  int    active;     
  char   in[8192];
  size_t in_len;
} Client;



static Client clients[MAX_CLIENTS];

#endif