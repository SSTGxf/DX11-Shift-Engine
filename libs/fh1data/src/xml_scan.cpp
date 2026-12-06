#include "fh1data/xml_scan.h"

#include <cctype>
#include <cstdlib>

namespace fh1 {
namespace {

bool is_space_byte(char c) {
  return std::isspace(static_cast<unsigned char>(c)) != 0;
}

bool eq_bool_true(std::string_view v) {
  if (v == "1") return true;
  if (v.size() == 4) {
    return std::tolower(static_cast<unsigned char>(v[0])) == 't' &&
           std::tolower(static_cast<unsigned char>(v[1])) == 'r' &&
           std::tolower(static_cast<unsigned char>(v[2])) == 'u' &&
           std::tolower(static_cast<unsigned char>(v[3])) == 'e';
  }
  if (v.size() == 3) {
    return std::tolower(static_cast<unsigned char>(v[0])) == 'y' &&
           std::tolower(static_cast<unsigned char>(v[1])) == 'e' &&
           std::tolower(static_cast<unsigned char>(v[2])) == 's';
  }
  return false;
}

void parse_tag_attrs(std::string_view xml, size_t i, size_t tail, XmlTag& out) {
  while (i < tail) {
    while (i < tail && is_space_byte(xml[i])) ++i;
    const size_t ks = i;
    while (i < tail && xml[i] != '=' && !is_space_byte(xml[i])) ++i;
    if (i == ks) break;
    std::string key(xml.substr(ks, i - ks));
    while (i < tail && (is_space_byte(xml[i]) || xml[i] == '=')) ++i;
    static constexpr char kDoubleQuote = 0x22;
    if (i >= tail || (xml[i] != kDoubleQuote && xml[i] != '\'')) break;
    const char q = xml[i++];
    const size_t vs = i;
    while (i < tail && xml[i] != q) ++i;
    out.attrs.emplace_back(std::move(key), std::string(xml.substr(vs, i - vs)));
    if (i < tail) ++i;
  }
}

}  // namespace

bool next_xml_tag(std::string_view xml, size_t& pos, XmlTag& out) {
  out = XmlTag{};
  while (pos < xml.size()) {
    const size_t lt = xml.find('<', pos);
    if (lt == std::string_view::npos) return false;
    if (xml.compare(lt, 4, "<!--") == 0) {
      const size_t end_c = xml.find("-->", lt + 4);
      pos = (end_c == std::string_view::npos) ? xml.size() : (end_c + 3);
      continue;
    }
    if (lt + 1 < xml.size() && (xml[lt + 1] == '?' || xml[lt + 1] == '!')) {
      const size_t gt = xml.find('>', lt + 2);
      pos = (gt == std::string_view::npos) ? xml.size() : (gt + 1);
      continue;
    }
    const size_t gt = xml.find('>', lt + 1);
    if (gt == std::string_view::npos) return false;
    pos = gt + 1;
    size_t i = lt + 1;
    while (i < gt && is_space_byte(xml[i])) ++i;
    if (i < gt && xml[i] == '/') {
      out.closing = true;
      ++i;
    }
    const size_t ns = i;
    while (i < gt && !is_space_byte(xml[i]) && xml[i] != '/') ++i;
    out.name = std::string(xml.substr(ns, i - ns));
    size_t tail = gt;
    while (tail > i && is_space_byte(xml[tail - 1])) --tail;
    if (tail > i && xml[tail - 1] == '/') {
      out.self_closing = true;
      --tail;
    }
    if (!out.closing) parse_tag_attrs(xml, i, tail, out);
    return !out.name.empty();
  }
  return false;
}

std::string_view xml_attr(const XmlTag& tok, std::string_view key) {
  for (const auto& [k, v] : tok.attrs) {
    if (k == key) return v;
  }
  return {};
}

bool xml_has_attr(const XmlTag& tok, std::string_view key) {
  for (const auto& kv : tok.attrs) {
    if (kv.first == key) return true;
  }
  return false;
}

int32_t xml_attr_i32(const XmlTag& tok, std::string_view key, int32_t def) {
  const std::string_view v = xml_attr(tok, key);
  if (v.empty()) return def;
  return static_cast<int32_t>(std::strtol(std::string(v).c_str(), nullptr, 10));
}

float xml_attr_f32(const XmlTag& tok, std::string_view key, float def) {
  const std::string_view v = xml_attr(tok, key);
  if (v.empty()) return def;
  return std::strtof(std::string(v).c_str(), nullptr);
}

bool xml_attr_bool(const XmlTag& tok, std::string_view key, bool def) {
  const std::string_view v = xml_attr(tok, key);
  if (v.empty()) return def;
  return eq_bool_true(v);
}

}  // namespace fh1
