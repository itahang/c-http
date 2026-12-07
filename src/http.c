#include "http.h"
#include "cons.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string.h>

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

  return HTTP_OK;
}

char *http_respond(const HttpRequest *req, const char *root, size_t *out_len) {

  FILE *fptr = fopen(root, "rb");
  if (fptr == NULL) {
    return NULL; // Or handle 404 Not Found
  }

  fseek(fptr, 0, SEEK_END);
  long file_size = ftell(fptr);
  rewind(fptr);

  if (file_size < 0) {
    fclose(fptr);
    return NULL;
  }

  const char *header_fmt = "HTTP/1.1 200 OK\r\n"
                           "Content-Type: text/html\r\n"
                           "Content-Length: %ld\r\n"
                           "\r\n";

  int header_len = snprintf(NULL, 0, header_fmt, file_size);

  char *response = malloc(header_len + file_size + 1);
  if (response == NULL) {
    fclose(fptr);
    return NULL;
  }

  snprintf(response, header_len + 1, header_fmt, file_size);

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

  const char *format = "HTTP/1.1 %d %s\r\n"
                       "Content-Type: text/plain\r\n"
                       "Content-Length: %zu\r\n"
                       "Connection: close\r\n"
                       "\r\n"
                       "%s";

  const char *reason, *content;
  switch (status) {

  case 400:
    reason = "Bad Request";
    content = "BAD REQUEST";
    break;
  default:
    status = 404;
    reason = "Not Found";
    content = "NOT FOUND";
  }

  snprintf(response, buf_size, format, status, reason, strlen(content),
           content);

  if (out_len != NULL) {
    *out_len = strlen(response);
  }

  return response;
}