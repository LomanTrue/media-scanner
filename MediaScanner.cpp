#include "MediaScanner.h"

#include <algorithm>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

MediaScanner::MediaScanner(const std::string& path) : root_path_(path) {}

std::string MediaScanner::DetectCategory(const std::string& extension) {
  std::string ext = extension;
  std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });

  if (ext == ".mp3" || ext == ".wav" || ext == ".flac" ||
      ext == ".ogg" || ext == ".aac" || ext == ".m4a" ||
      ext == ".wma") {
    return "audio";
  }

  if (ext == ".mp4" || ext == ".avi" || ext == ".mkv" ||
      ext == ".mov" || ext == ".wmv" || ext == ".flv" ||
      ext == ".mpg" || ext == ".mpeg" || ext == ".webm") {
    return "video";
  }

  if (ext == ".jpg" || ext == ".jpeg" || ext == ".png" ||
      ext == ".gif" || ext == ".bmp" || ext == ".tiff" ||
      ext == ".tif" || ext == ".webp" || ext == ".svg") {
    return "images";
  }

  return "";
}

MediaFiles MediaScanner::Scan() const {
  MediaFiles result;

  if (!fs::exists(root_path_)) {
    std::cerr << "Warning: directory does not exist: " << root_path_ << std::endl;
    return result;
  }

  if (!fs::is_directory(root_path_)) {
    std::cerr << "Warning: path is not a directory: " << root_path_ << std::endl;
    return result;
  }

  std::error_code ec;
  auto options = fs::directory_options::skip_permission_denied;

  for (auto it = fs::recursive_directory_iterator(root_path_, options, ec);
     it != fs::recursive_directory_iterator();
     it.increment(ec)) {

    if (ec) {
      std::cerr << "Warning: error while iterating: " << ec.message() << std::endl;
      ec.clear();
      continue;
    }

    if (!it->is_regular_file(ec) || ec) {
      ec.clear();
      continue;
    }

    const fs::path& filepath = it->path();
    std::string extension = filepath.extension().string();
    std::string category = DetectCategory(extension);

    if (category.empty()) {
      continue;
    }

    std::string filename = filepath.filename().string();

    if (category == "audio") {
      result.audio.push_back(filename);
    } else if (category == "video") {
      result.video.push_back(filename);
    } else if (category == "images") {
      result.images.push_back(filename);
    }
  }

  return result;
}