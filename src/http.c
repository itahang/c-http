#include "http.h"
#include "cons.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <errno.h>
#include <string.h>
#include <sys/socket.h>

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

// HttpParseResult http_parse(const char *buf, size_t len, HttpRequest *req) {
//   int current = 0;

//   char ch = buf[current];
//   while (ch != '\r' && current < len) {
//     ++current;
//     if (current < len) {
//       ch = buf[current];
//     } else {
//       break;
//     }
//     if (ch == '\r' && current < len) {
//       if (current + 3 >= len) {
//         break;
//       }

//       if (buf[current + 1] == '\n' && buf[current + 2] == '\r' &&
//           buf[current + 3] == '\n') {
//         // HEADER COMPLETED

//         // Parsing it
//         if (check_get(buf) != -1) {
//           req->is_get = TRUE;
//         } else {
//           req->is_get = FALSE;

//           return HTTP_BAD;
//         }

//         if (get_uri(buf + 4, len - 4 - 1, req->path, sizeof req->path) ==
//             FALSE) {
//           perror("BAD URL");
//           req->errors = BAD_URI;
//           return HTTP_BAD;
//         }

//         return HTTP_OK;
//       } else {
//         ch = buf[++current];
//         continue;
//       }
//     }
//   }

//   return HTTP_BAD;
// }

HttpParseResult http_parse(const char *buf, size_t len, HttpRequest *req) {
  // 1. Headers complete? If not, wait for more bytes.
  if (!memmem(buf, len, "\r\n\r\n", 4))
    return HTTP_INCOMPLETE;

  // 2. Only GET is allowed
  if (check_get(buf) == -1) {
    req->is_get = FALSE;
    return HTTP_BAD;
  }
  req->is_get = TRUE;

  // 3. Limit the path search to the request line
  const char *eol = memmem(buf, len, "\r\n", 2);
  size_t line_len = eol - buf;

  // skip "GET " (4 bytes); line_len >= 4 is guaranteed by check_get
  if (get_uri(buf + 4, line_len - 4, req->path, sizeof req->path) == FALSE) {
    req->errors = BAD_URI;
    return HTTP_BAD;
  }
  return HTTP_OK;
}

char *http_respond(HttpRequest *req, const char *roots, size_t *out_len) {
  char root[2 * 1024];
  if (strcmp(req->path, "/") == 0) {
    strcpy(req->path, "index.html");
  }
  snprintf(root, sizeof root, "%s/%s", roots, req->path);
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