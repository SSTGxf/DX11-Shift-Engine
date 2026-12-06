#include "fh1data/pgeo_header.h"

#include <algorithm>

#include "fh1data/bytes.h"

namespace fh1 {
namespace {

bool is_printable_name_at(std::span<const uint8_t> d, size_t off, uint32_t name_size) {
  if (name_size == 0u || off + name_size > d.size()) return false;
  const uint8_t c = d[off];
  return c >= 32u && c <= 126u;
}

bool all_zero(std::span<const uint8_t> d, size_t start, size_t end) {
  if (end > d.size() || start > end) return false;
  for (size_t i = start; i < end; ++i) {
    if (d[i] != 0u) return false;
  }
  return true;
}

}  // namespace

bool parse_pgeo_header_layout(std::span<const uint8_t> d, uint32_t name_size, size_t& out_header_size,
                              bool& out_has_routes, std::vector<uint8_t>& out_routes, bool strict_routes) {
  out_header_size = 0x60u;
  out_has_routes = false;
  out_routes.clear();
  if (d.size() < 0x60u) return false;
  if (load_be32(&d[0x58]) == 0u) return true;
  if (d.size() < 0x98u) return false;

  // FH2 (FPVS 0x33) long .pgeo headers extend to 0xAC bytes to hold u16 route IDs at +0x86..+0xAB,
  // leaving bytes 0x98..0xAB zero-padded before the ASCII tile name at 0xAC.
  const bool is_fh2_long = d.size() >= 0xACu && !is_printable_name_at(d, 0x98u, name_size) &&
                           all_zero(d, 0x98u, 0xACu) && (name_size == 0u || is_printable_name_at(d, 0xACu, name_size));
  if (is_fh2_long) {
    out_header_size = 0xACu;
    const uint8_t n = d[0x84];
    if (0x86u + size_t(n) * 2u <= 0xACu) {
      out_has_routes = true;
      out_routes.reserve(n);
      for (uint8_t i = 0; i < n; ++i) {
        const uint16_t rid = load_be16(&d[0x86u + size_t(i) * 2u]);
        out_routes.push_back(static_cast<uint8_t>(std::min<uint16_t>(rid, 255u)));
      }
    } else if (strict_routes) {
      return false;
    }
    return true;
  }

  out_header_size = 0x98u;
  const uint8_t n = d[0x84];
  if (0x85u + size_t(n) > 0x98u) {
    return !strict_routes;
  }
  out_has_routes = true;
  out_routes.assign(d.begin() + 0x85, d.begin() + 0x85 + n);
  return true;
}

}  // namespace fh1
