#include "server.h"
#include "client.h"
#include "cons.h"
#include "http.h"
#include <errno.h>
#include <fcntl.h>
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
  server->path = path;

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

  printf("Echo server listening on port %d\n", server->port);

  return TRUE;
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
          buf[len] = '\0';
          
          memcpy(c->in, buf, sizeof(buf));
          size_t resp_len = 0;
          HttpRequest req;
          char resource[200];

          int offset = 0;

          if ((offset = check_get(buf)) != -1) {
            memcpy(req.method, "GET", offset);
          } else if ((offset = check_post(buf)) != -1) {
            memcpy(req.method, "POST", offset);
          } else if ((offset = check_put(buf)) != -1) {
            memcpy(req.method, "PUT", offset);
          } else if ((offset = check_delete(buf)) != -1) {
            memcpy(req.method, "DELETE", offset);
          } else if ((offset = check_patch(buf)) != -1) {
            memcpy(req.method, "PATCH", offset);
          } else if ((offset = check_head(buf)) != -1) {
            memcpy(req.method, "HEAD", offset);
          } else if ((offset = check_options(buf)) != -1) {
            memcpy(req.method, "OPTIONS", offset);
          } else if ((offset = check_trace(buf)) != -1) {
            memcpy(req.method, "TRACE", offset);
          } else if ((offset = check_connect(buf)) != -1) {
            memcpy(req.method, "CONNECT", offset);
          } else {
            perror("WRONG INPUT!!");
            continue;
          }

          get_uri(buf + offset + 1, sizeof(buf) - offset - 1 - 1, resource,
                  sizeof(resource));
          printf("%s\n",resource);
  
          if(strcmp(resource, "/")==0){
            snprintf(resource, sizeof(resource) - 1, "%s", "/index.html");
          }

          snprintf(req.path, sizeof(req.path) - 1, "%s%s", server->path,
                   resource);

          printf("%s\n",req.path);

          char *resp = http_respond(&req, req.path, &resp_len);

          if (resp == NULL) {
            const char *nf = "HTTP/1.1 404 Not Found\r\n"
                             "Content-Type: text/plain\r\n"
                             "Content-Length: 9\r\n"
                             "Connection: close\r\n"
                             "\r\n"
                             "Not Found";
            send(fd, nf, strlen(nf), MSG_NOSIGNAL);
          } else {
            ssize_t sent = send(fd, resp, resp_len, MSG_NOSIGNAL);
            if (sent < 0 && errno != EAGAIN && errno != EWOULDBLOCK)
              perror("send");
            free(resp);
          }

        } else if (len == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) {

          printf("client %d disconnected\n", fd);
          epoll_ctl(server->epfd, EPOLL_CTL_DEL, fd, NULL);
          close(fd);
          memset(&clients[fd], 0, sizeof(Client));
        }
      }
    }
  }
  close(server->epfd);
  close(server->listen_fd);
  return TRUE;
}
