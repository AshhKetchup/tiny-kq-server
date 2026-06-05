#include "Logger.cpp"
#include <arpa/inet.h>
#include <fcntl.h>
#include <iostream>
#include <map>
#include <netinet/in.h>
#include <sys/event.h>
#include <sys/socket.h>
#include <unistd.h>

class Connection {
  int fd;

  std::string read_buffer;
  std::string write_buffer;
  bool close = false;
  sockaddr_in addr;

public:
  Connection(int fd, sockaddr_in addr) : fd(fd), addr(addr) {}
};

class Server {
private:
  int server_fd;
  sockaddr_in addr{};
  sockaddr_in clientaddr;
  map<int, Connection> conn;

  void Event_loop() {
    fcntl(server_fd, F_SETFL, O_NONBLOCK);
    int kq = kqueue();
    struct kevent change;
    EV_SET(&change, server_fd, EVFILT_READ, EV_ADD, 0, 0, nullptr);
    kevent(kq, &change, 1, nullptr, 0, nullptr);

    while (true) {
      struct kevent events[128];
      int nev = kevent(kq, nullptr, 0, events, 128, nullptr);
      for (int i = 0; i < nev; i++) {
        if (events[i].ident == server_fd) {
          socklen_t len = sizeof(addr);
          int clientfd =
              accept(server_fd, (struct sockaddr *)&clientaddr, &len);
          Connection *conn = static_cast<Connection *>(events[i].udata);
          EV_SET(&change, clientfd, EVFILT_READ, EV_ADD | EV_CLEAR, 0, 0,
                 nullptr);
          kevent(kq, &change, 1, nullptr, 0, nullptr);

        } else if (events[i].ident != server_fd) {
          int clientfd = events[i].ident;
          char buffer[1024];
          recv(clientfd, buffer, 1024, 0);
        }
      }
    }
  }

public:
  Server(int listenconn) {
    this->server_fd = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);

    bind(server_fd, (sockaddr *)&addr, sizeof(addr));
    listen(server_fd, listenconn);

    Logger::Instance().info("server started listening...");
    Event_loop();
  }
};

int main() { Server *s = new Server(5); }
