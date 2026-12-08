#include "cons.h"
#include "http.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  char request[] = "GET /hello.css HTTP/1.1\r\nHost: localhost:9999\r\n\r\n";
  char request1[] = "GET /hello.css HTTP/1.1\r\nHost: localhost:9999\r\n";

  assert(check_get(request) == 3);

  char uri[50];

  assert(get_uri(request + 4, sizeof(request) - 5, uri, sizeof(uri)) == TRUE);

  assert(strcmp(uri, "/hello.css") == 0);

  size_t size;

  char *err = http_error(400, &size);
  HttpRequest req;

  HttpParseResult res = http_parse(request, sizeof(request), &req);
  assert(res == HTTP_OK);
   res = http_parse(request1, sizeof(request1), &req);
  assert(res == HTTP_INCOMPLETE);
  printf("%s\nsize:%zu\n", err, size);

  return 0;
}