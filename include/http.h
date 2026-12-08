#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>

typedef enum { HTTP_INCOMPLETE, HTTP_OK, HTTP_BAD } HttpParseResult;

typedef struct {
  char is_get;
  char path[1024];
  char content_type[512];
  int errors;

} HttpRequest;

HttpParseResult http_parse(const char *buf, size_t len, HttpRequest *req);

char *http_respond( HttpRequest *req, const char *root, size_t *out_len);

char *http_error(int status, size_t *out_len);

void send_http(int fd, char *resp, int resp_len);


int check_get(const char *buf);


int get_uri(const char *buf,
    size_t buf_size,
    char *uri,
    size_t uri_size);

#endif // HTTP_H