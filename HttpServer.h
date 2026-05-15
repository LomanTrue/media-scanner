#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

class HttpServer {
public:
  HttpServer(const std::string& endpoint, int port);
  ~HttpServer();

  HttpServer(const HttpServer&) = delete;
  HttpServer& operator=(const HttpServer&) = delete;

  bool Start();
  void Stop();
  void SetResponseBody(const std::string& body);

private:
  void Run();
  void HandleClient(int client_fd);

  std::string endpoint_;
  int port_;
  int server_fd_;

  std::thread worker_;
  std::atomic<bool> running_;

  std::mutex body_mutex_;
  std::string response_body_;
};