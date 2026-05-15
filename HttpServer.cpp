#include "HttpServer.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <sstream>

HttpServer::HttpServer(const std::string& endpoint, int port)
  : endpoint_(endpoint),
    port_(port),
    server_fd_(-1),
    running_(false) {
}

HttpServer::~HttpServer() {
  Stop();
}

void HttpServer::SetResponseBody(const std::string& body) {
  std::lock_guard<std::mutex> lock(body_mutex_);
  response_body_ = body;
}

bool HttpServer::Start() {
  server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd_ < 0) {
    std::cerr << "Error: failed to create socket: " << std::strerror(errno) << std::endl;
    return false;
  }

  int opt = 1;
  if (setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    std::cerr << "Warning: setsockopt failed: " << std::strerror(errno) << std::endl;
  }

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = htons(static_cast<uint16_t>(port_));

  if (bind(server_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    std::cerr << "Error: bind on port " << port_ << " failed: " << std::strerror(errno) << std::endl;
    close(server_fd_);
    server_fd_ = -1;
    return false;
  }

  if (listen(server_fd_, 8) < 0) {
    std::cerr << "Error: listen failed: " << std::strerror(errno) << std::endl;
    close(server_fd_);
    server_fd_ = -1;
    return false;
  }

  running_ = true;
  worker_ = std::thread(&HttpServer::Run, this);

  std::cout << "HTTP server started on http://localhost:" << port_ << endpoint_ << std::endl;
  return true;
}

void HttpServer::Stop() {
  if (!running_) {
    return;
  }
  running_ = false;

  if (server_fd_ >= 0) {
    shutdown(server_fd_, SHUT_RDWR);
    close(server_fd_);
    server_fd_ = -1;
  }

  if (worker_.joinable()) {
    worker_.join();
  }
}

void HttpServer::Run() {
  while (running_) {
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);

    int client_fd = accept(server_fd_, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
    if (client_fd < 0) {
      if (!running_) {
        break;
      }
      std::cerr << "Warning: accept failed: " << std::strerror(errno) << std::endl;
      continue;
    }

    HandleClient(client_fd);
    close(client_fd);
  }
}

void HttpServer::HandleClient(int client_fd) {
  char buffer[4096];
  ssize_t n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
  if (n <= 0) {
    return;
  }
  buffer[n] = '\0';

  std::istringstream request_stream(buffer);
  std::string method, path, version;
  request_stream >> method >> path >> version;

  std::string body;
  std::string status;
  std::string content_type = "application/json; charset=utf-8";

  if (method != "GET") {
    status = "405 Method Not Allowed";
    body = "{\"error\": \"Method Not Allowed\"}";
  } else if (path != endpoint_) {
    status = "404 Not Found";
    body = "{\"error\": \"Not Found\"}";
  } else {
    status = "200 OK";
    std::lock_guard<std::mutex> lock(body_mutex_);
    body = response_body_;
  }

  std::ostringstream response;
  response << "HTTP/1.1 " << status << "\r\n"
           << "Content-Type: " << content_type << "\r\n"
           << "Content-Length: " << body.size() << "\r\n"
           << "Connection: close\r\n"
           << "\r\n"
           << body;

  std::string response_str = response.str();

  const char* data = response_str.data();
  size_t remaining = response_str.size();
  while (remaining > 0) {
    ssize_t sent = send(client_fd, data, remaining, 0);
    if (sent <= 0) {
      break;
    }
    data += sent;
    remaining -= static_cast<size_t>(sent);
  }
}