#include "HttpServer.h"
#include "JsonBuilder.h"
#include "MediaScanner.h"

#include <atomic>
#include <chrono>
#include <csignal>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

std::atomic<bool> g_stop{false};

void signalHandler(int) {
  g_stop = true;
}

struct Config {
  std::string path;
  int interval_seconds = 10;
  bool use_http = false;
  int port = 1234;
};

bool ParseArgs(int argc, char* argv[], Config& config, bool& should_exit) {
  should_exit = false;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];

    if (arg == "-p" || arg == "--path") {
      if (i + 1 >= argc) {
        std::cerr << "Error: " << arg << " requires a value\n";
        return false;
      }
      config.path = argv[++i];
    } else if (arg == "-i" || arg == "--interval") {
      if (i + 1 >= argc) {
        std::cerr << "Error: " << arg << " requires a value\n";
        return false;
      }
      try {
        config.interval_seconds = std::stoi(argv[++i]);
      } catch (const std::exception& e) {
        std::cerr << "Error: invalid interval value\n";
        return false;
      }
      if (config.interval_seconds <= 0) {
        std::cerr << "Error: interval must be positive\n";
        return false;
      }
    } else if (arg == "-H" || arg == "--http") {
      config.use_http = true;
    } else if (arg == "--port") {
      if (i + 1 >= argc) {
        std::cerr << "Error: " << arg << " requires a value\n";
        return false;
      }
      try {
        config.port = std::stoi(argv[++i]);
      } catch (const std::exception& e) {
        std::cerr << "Error: invalid port value\n";
        return false;
      }
      if (config.port <= 0 || config.port > 65535) {
        std::cerr << "Error: port must be in range 1..65535\n";
        return false;
      }
    } else {
      std::cerr << "Error: unknown argument: " << arg << "\n";
      return false;
    }
  }

  if (config.path.empty()) {
    const char* home = std::getenv("HOME");
    if (home == nullptr) {
      std::cerr << "Error: HOME environment variable is not set and --path is not specified\n";
      return false;
    }
    config.path = home;
  }

  return true;
}

std::string getOutputFilePath() {
  const char* home = std::getenv("HOME");
  if (home == nullptr) {
    return ".media_files";
  }
  return std::string(home) + "/.media_files";
}

void writeJsonToFile(const std::string& json) {
  std::string path = getOutputFilePath();
  std::ofstream out(path, std::ios::trunc);
  if (!out) {
    std::cerr << "Error: cannot open file for writing: " << path << '\n';
    return;
  }
  out << json;
}

int main(int argc, char* argv[]) {
  Config config;
  bool should_exit = false;
  if (!ParseArgs(argc, argv, config, should_exit)) {
    return 1;
  }
  if (should_exit) {
    return 0;
  }

  std::signal(SIGINT, signalHandler);
  std::signal(SIGTERM, signalHandler);

  std::cout << "Scanning directory: " << config.path << '\n';
  std::cout << "Interval: " << config.interval_seconds << " seconds" << '\n';
  std::cout << "Output mode: " << (config.use_http ? "HTTP" : "file ~/.media_files") << '\n';

  HttpServer http_server("/media_files", config.port);
  if (config.use_http) {
    if (!http_server.Start()) {
      std::cerr << "Error: failed to start HTTP server" << '\n';
      return 1;
    }
  }

  MediaScanner scanner(config.path);

  while (!g_stop) {
    MediaFiles files = scanner.Scan();
    std::string json = JsonBuilder::Build(files);

    if (config.use_http) {
      http_server.SetResponseBody(json);
    } else {
      writeJsonToFile(json);
    }

    std::cout << "Scan complete: "
              << files.audio.size() << " audio, "
              << files.video.size() << " video, "
              << files.images.size() << " images"
              << '\n';

    for (int i = 0; i < config.interval_seconds * 10 && !g_stop; ++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  }

  if (config.use_http) {
    http_server.Stop();
  }

  return 0;
}