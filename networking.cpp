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
public:
  int fd;
  std::string read_buffer;
  std::string write_buffer;
  bool close = false;
  sockaddr_in addr;

  Connection(int fd, sockaddr_in addr) : fd(fd), addr(addr) {}
  void process_request(int kq) {
    cout << "here's the request" << endl;
    cout << read_buffer << endl;
    cout << "here's the response send" << endl;
    write_buffer =
        "500 : sorry i am not in mood of handling requests right now";
    read_buffer.clear();
    struct kevent change;
    EV_SET(&change, this->fd, EVFILT_WRITE, EV_ADD, 0, 0, this);
    kevent(kq, &change, 1, nullptr, 0, nullptr);
  }
};

class Server {
private:
  int server_fd;
  sockaddr_in addr{};
  sockaddr_in clientaddr;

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
        int activefd = events[i].ident;
        Connection *conn = static_cast<Connection *>(events[i].udata);

        if (events[i].ident == server_fd) {
          socklen_t len = sizeof(addr);
          int clientfd =
              accept(server_fd, (struct sockaddr *)&clientaddr, &len);
          if (clientfd > 0) {
            fcntl(clientfd, F_SETFL, O_NONBLOCK);
            Connection *connptr = new Connection(clientfd, clientaddr);
            struct kevent changes;
            EV_SET(&changes, clientfd, EVFILT_READ, EV_ADD | EV_CLEAR, 0, 0,
                   connptr);
            kevent(kq, &changes, 1, nullptr, 0, nullptr);
          }
        } else if (events[i].filter == EVFILT_READ) {
          int clientfd = events[i].ident;
          char buffer[1024];
          size_t read_bytes = recv(clientfd, buffer, 1024, 0);
          if (read_bytes > 0) {
            conn->read_buffer.append(buffer, read_bytes);
            conn->process_request(kq);
            if (conn->close and conn->write_buffer.empty()) {
              close(clientfd);
              delete conn;
            }
          } else {
            close(clientfd);
            delete conn;
          }
        } else if (events[i].filter == EVFILT_WRITE) {
          if (conn->write_buffer.empty()) {
            struct kevent change;
            EV_SET(&change, activefd, EVFILT_WRITE, EV_DISABLE, 0, 0, nullptr);
            kevent(kq, &change, 1, nullptr, 0, nullptr);
            continue;
          }
          ssize_t sz = send(activefd, conn->write_buffer.data(),
                            sizeof(conn->write_buffer), 0);
          if (sz > 0) {
            conn->write_buffer.erase(0, sz);
            if (conn->write_buffer.empty()) {
              struct kevent change;
              EV_SET(&change, activefd, EVFILT_WRITE, EV_DELETE, 0, 0, nullptr);
              kevent(kq, &change, 1, nullptr, 0, nullptr);
            }
          } else if (sz == -1) {
            if (errno != EAGAIN && errno != EWOULDBLOCK) {
              close(activefd);
              delete conn;
            }
          }
        }
      }
    }
  }

public:
  Server(int listenconn, int port = 8080) {
    this->server_fd = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    bind(server_fd, (sockaddr *)&addr, sizeof(addr));
    listen(server_fd, listenconn);

    Logger::Instance().info("server started listening...");
    Event_loop();
  }
};

int main() { Server *s = new Server(5); }
