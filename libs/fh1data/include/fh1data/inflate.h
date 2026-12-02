// Raw deflate (RFC 1951) decoder for ZIP method 8 members: stored, fixed
// and dynamic Huffman blocks. Written from the RFC.
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace fh1 {

// Decodes a raw deflate stream that must produce exactly `size` bytes.
// When `bytes_consumed` is non-null, writes the exact compressed byte count
// consumed (byte-aligned after the final deflate block).
std::optional<std::vector<uint8_t>> inflate_raw(std::span<const uint8_t> data, size_t size,
                                                size_t* bytes_consumed = nullptr);

}  // namespace fh1
