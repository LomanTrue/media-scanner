#pragma once

#include "MediaScanner.h"
#include <string>

class JsonBuilder {
public:
  static std::string Build(const MediaFiles& files);

private:
  static std::string EscapeString(const std::string& s);
};