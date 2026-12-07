#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>

typedef enum { HTTP_INCOMPLETE, HTTP_OK, HTTP_BAD } HttpParseResult;

typedef struct {
  char method[8];
  char path[1024];
} HttpRequest;

HttpParseResult http_parse(const char *buf, size_t len, HttpRequest *req);

char *http_respond(const HttpRequest *req, const char *root, size_t *out_len);

char *http_error(int status, size_t *out_len);

// Type of Request

int check_get(const char *buf);
int check_post(const char *buf);
int check_put(const char *buf);
int check_delete(const char *buf);
int check_patch(const char *buf);
int check_head(const char *buf);
int check_options(const char *buf);
int check_trace(const char *buf);
int check_connect(const char *buf);

int get_uri(const char *buf,
    size_t buf_size,
    char *uri,
    size_t uri_size);

#endif // HTTP_H