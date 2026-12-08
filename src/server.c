#include "server.h"
#include "client.h"
#include "cons.h"
#include "http.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

static void set_nonblocking(int fd) {
  int flags = fcntl(fd, F_GETFL, 0);
  fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int create(Server *server, uint port, char *path) {
  server->port = port;
  char tmp[PATH_MAX];
  if (!realpath(path, tmp)) { // path = "wwwroot", the folder you pass in
    perror("realpath");
    return FALSE;
  }
  server->path = strdup(tmp);
  printf("root-path: %s\n", server->path);

  server->listen_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server->listen_fd < 0) {
    perror("socket");
    return FALSE;
  }

  int opt = 1;
  setsockopt(server->listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  struct sockaddr_in addr = {0};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(server->port);

  if (bind(server->listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    perror("bind");
    return FALSE;
  }
  if (listen(server->listen_fd, SOMAXCONN) < 0) {
    perror("listen");
    return FALSE;
  }
  set_nonblocking(server->listen_fd);

  return TRUE;
}

int initialize_events(Server *server) {

  server->epfd = epoll_create1(0);
  if (server->epfd < 0) {
    perror("Failed to create a epolls");
    return FALSE;
  }

  struct epoll_event ev = {0};
  ev.events = EPOLLIN;
  ev.data.fd = server->listen_fd;

  epoll_ctl(server->epfd, EPOLL_CTL_ADD, server->listen_fd, &ev);

  printf("Echo server listening on `http://localhost:%d`\n", server->port);

  return TRUE;
}

int close_connection(int fd, int epfd) {
  // Closing Connection to any other `REQUEST` method
  printf("client %d disconnected\n", fd);
  epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
  close(fd);
  memset(&clients[fd], 0, sizeof(Client));
  return TRUE;
}

static void reject(Server *s, int fd) {
  size_t n;
  char *err = http_error(400, &n);
  if (err) {
    send(fd, err, n, MSG_NOSIGNAL);
    free(err);
  }
  close_connection(fd, s->epfd);
}

int event_loop(Server *server) {

  struct epoll_event events[MAX_EVENTS];

  while (1) {
    int n = epoll_wait(server->epfd, events, MAX_EVENTS, -1);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      perror("Fail to wait for an event!!");
      return FALSE;
    }

    for (int i = 0; i < n; i++) {
      int fd = events[i].data.fd;

      if (fd == server->listen_fd) {
        while (1) {
          int client_fd = accept(server->listen_fd, NULL, NULL);
          if (client_fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
              break;
            perror("accept");
            break;
          }
          if (client_fd >= MAX_CLIENTS) {
            close(client_fd);
            continue;
          }
          memset(&clients[client_fd], 0, sizeof(Client));
          clients[client_fd].active = 1;

          set_nonblocking(client_fd);

          struct epoll_event cev = {0};
          cev.events = EPOLLIN;
          cev.data.fd = client_fd;
          epoll_ctl(server->epfd, EPOLL_CTL_ADD, client_fd, &cev);
          printf("New  client!\n");
        }
      } else {
        Client *c = &clients[fd];

        char buf[1024];

        ssize_t len = read(fd, buf, sizeof(buf));

        if (len > 0) {
          if ((size_t)len + c->in_len > sizeof c->in) {
            reject(server, fd);
            continue;
          }
          memcpy(c->in + c->in_len, buf, len);
          c->in_len += len;

          HttpRequest req;
          HttpParseResult r = http_parse(c->in, c->in_len, &req);

          if (r == HTTP_INCOMPLETE)
            continue;
          if (r == HTTP_BAD) {
            reject(server, fd);
            continue;
          }

          size_t resp_len = 0;
          char *resp = http_respond(&req, server->path, &resp_len);
          if (resp == NULL) {
            resp = http_error(404, &resp_len);
          }
          if (resp) {
            send(fd, resp, resp_len, MSG_NOSIGNAL);
            free(resp);
          }

          close_connection(fd, server->epfd);

        } else if (len == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) {

          close_connection(fd, server->epfd);
        }
      }
    }
  }
  close(server->epfd);
  close(server->listen_fd);
  return TRUE;
}
