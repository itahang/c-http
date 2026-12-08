#include "http.h"
#include "cons.h"
#include <fcntl.h>
#include <linux/limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <errno.h>
#include <string.h>
#include <sys/socket.h>

static const char *mime_for(const char *path) {
  const char *dot = strrchr(path, '.');
  if (!dot)
    return "application/octet-stream";

  if (!strcmp(dot, ".html") || !strcmp(dot, ".htm"))
    return "text/html; charset=utf-8";
  if (!strcmp(dot, ".css"))
    return "text/css; charset=utf-8";
  if (!strcmp(dot, ".js"))
    return "text/javascript; charset=utf-8";
  if (!strcmp(dot, ".json"))
    return "application/json";
  if (!strcmp(dot, ".txt"))
    return "text/plain; charset=utf-8";
  if (!strcmp(dot, ".png"))
    return "image/png";
  if (!strcmp(dot, ".jpg") || !strcmp(dot, ".jpeg"))
    return "image/jpeg";
  if (!strcmp(dot, ".gif"))
    return "image/gif";
  if (!strcmp(dot, ".svg"))
    return "image/svg+xml";
  if (!strcmp(dot, ".ico"))
    return "image/x-icon";
  return "application/octet-stream";
}

int check_get(const char *buf) { return strncmp(buf, "GET ", 4) == 0 ? 3 : -1; }

int get_uri(const char *buf, size_t buf_size, char *uri, size_t uri_size) {
  size_t i = 0;

  while (i < buf_size && buf[i] != ' ') {
    if (i >= uri_size - 1) {
      return FALSE;
    }

    uri[i] = buf[i];
    i++;
  }

  if (i == buf_size || i == 0) {
    return FALSE;
  }

  uri[i] = '\0';
  return TRUE;
}

HttpParseResult http_parse(const char *buf, size_t len, HttpRequest *req) {
  if (!memmem(buf, len, "\r\n\r\n", 4))
    return HTTP_INCOMPLETE;

  if (check_get(buf) == -1) {
    req->is_get = FALSE;
    return HTTP_BAD;
  }
  req->is_get = TRUE;

  const char *eol = memmem(buf, len, "\r\n", 2);
  size_t line_len = eol - buf;

  if (get_uri(buf + 4, line_len - 4, req->path, sizeof req->path) == FALSE) {
    req->errors = BAD_URI;
    return HTTP_BAD;
  }
  return HTTP_OK;
}

char *http_respond(HttpRequest *req, const char *root_real, size_t *out_len) {
  if (req->path[0] != '/')
    return http_error(404, out_len);

  size_t n = strcspn(req->path, "?");
  int add_index = (n > 0 && req->path[n - 1] == '/');

  char joined[PATH_MAX];
  char root[PATH_MAX];

  int w = snprintf(joined, sizeof joined, "%s%.*s%s", root_real, (int)n,
                   req->path, add_index ? "index.html" : "");
  if (w < 0 || (size_t)w >= sizeof joined)
    return http_error(404, out_len);

  if (!realpath(joined, root))
    return http_error(404, out_len);

  size_t rl = strlen(root_real);
  if (strncmp(root, root_real, rl) != 0 || root[rl] != '/')
    return http_error(404, out_len);

  struct stat st;
  if (stat(root, &st) != 0 || !S_ISREG(st.st_mode))
    return http_error(404, out_len);

  FILE *fptr = fopen(root, "rb");
  if (fptr == NULL)
    return http_error(404, out_len);

  fseek(fptr, 0, SEEK_END);
  long file_size = ftell(fptr);
  rewind(fptr);

  if (file_size < 0) {
    fclose(fptr);
    return NULL;
  }

  const char *header_fmt = "HTTP/1.1 200 OK\r\n"
                           "Content-Type: %s\r\n"
                           "Content-Length: %ld\r\n"
                           "Connection: close\r\n"
                           "\r\n";

  const char *mime = mime_for(root);
  int header_len = snprintf(NULL, 0, header_fmt, mime, file_size);

  char *response = malloc(header_len + file_size + 1);
  if (response == NULL) {
    fclose(fptr);
    return NULL;
  }

  snprintf(response, header_len + 1, header_fmt, mime, file_size);

  size_t bytes_read = fread(response + header_len, 1, file_size, fptr);
  response[header_len + bytes_read] = '\0';

  fclose(fptr);

  if (out_len != NULL) {
    *out_len = header_len + bytes_read;
  }

  return response;
}

char *http_error(int status, size_t *out_len) {
  size_t buf_size = 1024;
  char *response = malloc(buf_size);
  if (!response)
    return NULL;

  const char *format = "HTTP/1.1 %d %s\r\n"
                       "Content-Type: text/plain\r\n"
                       "Content-Length: %zu\r\n"
                       "Connection: close\r\n"
                       "\r\n"
                       "%s";

  const char *reason, *content;
  switch (status) {

  case 404:
    reason = "Not Found";
    content = "NOT FOUND";
    break;
  case 405:
    reason = "Method Not Allowed";
    content = "METHOD NOT ALLOWED";
    break;
  default:
    status = 500;
    reason = "Internal Server Error";
    content = "INTERNAL SERVER ERROR";
  }

  int n = snprintf(response, buf_size, format, status, reason, strlen(content),
                   content);
  if (n < 0 || (size_t)n >= buf_size) {
    free(response);
    return NULL;
  }
  if (out_len)
    *out_len = (size_t)n;
  return response;
}

void send_http(int fd, char *resp, int resp_len) {
  if (resp == NULL) {
    size_t size;
    const char *nf = http_error(404, &size);
    send(fd, nf, strlen(nf), MSG_NOSIGNAL);
  } else {
    ssize_t sent = send(fd, resp, resp_len, MSG_NOSIGNAL);
    if (sent < 0 && errno != EAGAIN && errno != EWOULDBLOCK)
      perror("send");
    free(resp);
  }
}