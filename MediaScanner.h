#pragma once

#include <string>
#include <vector>
#include <filesystem>

struct MediaFiles {
  std::vector<std::string> audio;
  std::vector<std::string> video;
  std::vector<std::string> images;
};

class MediaScanner {
public:
  explicit MediaScanner(const std::string& path);
  MediaFiles Scan() const;

private:
  std::filesystem::path root_path_;
  static std::string DetectCategory(const std::string& extension);
};