// Dependency-free C++20 binary and text file reading helpers.
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace shift::core {

inline bool read_binary_file(const std::filesystem::path& path, std::vector<uint8_t>& out) {
  out.clear();
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in.is_open()) return false;
  const std::streamoff size = in.tellg();
  if (size < 0) return false;
  if (size == 0) return true;
  out.resize(static_cast<size_t>(size));
  in.seekg(0, std::ios::beg);
  in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(size));
  if (!in || in.gcount() != static_cast<std::streamsize>(size)) {
    out.clear();
    return false;
  }
  return true;
}

inline bool read_text_file(const std::filesystem::path& path, std::string& out) {
  out.clear();
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in.is_open()) return false;
  const std::streamoff size = in.tellg();
  if (size < 0) return false;
  if (size == 0) return true;
  out.resize(static_cast<size_t>(size));
  in.seekg(0, std::ios::beg);
  in.read(out.data(), static_cast<std::streamsize>(size));
  if (!in || in.gcount() != static_cast<std::streamsize>(size)) {
    out.clear();
    return false;
  }
  return true;
}

}  // namespace shift::core
