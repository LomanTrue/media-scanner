#include "JsonBuilder.h"

#include <sstream>

  std::string JsonBuilder::EscapeString(const std::string& s) {
  std::string result;
  result.reserve(s.size());

  for (char c : s) {
    switch (c) {
      case '"':  result += "\\\""; break;
      case '\\': result += "\\\\"; break;
      case '\n': result += "\\n";  break;
      case '\r': result += "\\r";  break;
      case '\t': result += "\\t";  break;
      case '\b': result += "\\b";  break;
      case '\f': result += "\\f";  break;
      default:
        if (static_cast<unsigned char>(c) < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
          result += buf;
        } else {
          result += c;
        }
    }
  }

  return result;
}

std::string JsonBuilder::Build(const MediaFiles& files) {
  std::ostringstream out;
  out << "{\n";

  out << "  \"audio\": [";
  for (size_t i = 0; i < files.audio.size(); ++i) {
    if (i > 0) out << ",";
    out << "\n    \"" << EscapeString(files.audio[i]) << "\"";
  }
  if (!files.audio.empty()) out << "\n  ";
  out << "],\n";

  out << "  \"video\": [";
  for (size_t i = 0; i < files.video.size(); ++i) {
    if (i > 0) out << ",";
    out << "\n    \"" << EscapeString(files.video[i]) << "\"";
  }
  if (!files.video.empty()) out << "\n  ";
  out << "],\n";

  out << "  \"images\": [";
  for (size_t i = 0; i < files.images.size(); ++i) {
    if (i > 0) out << ",";
    out << "\n    \"" << EscapeString(files.images[i]) << "\"";
  }
  if (!files.images.empty()) out << "\n  ";
  out << "]\n";

  out << "}\n";
  return out.str();
}