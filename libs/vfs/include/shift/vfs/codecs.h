// Pluggable Archive & Texture Codec Registries (ARCH-08).
//
// Keeps container/compression codecs (zip_store, zip_deflate, zip_xmem_lzx,
// xiso_gdfx, stfs, future xb1 .minizip / third-party) and texture codecs
// (xds_v3, dds, tga, future xb1 .swatchbin / .ktx2) decoupled from shift_vfs
// and shift_render.
#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace shift::vfs {

struct ArchiveCodecInfo {
  std::string id;
  std::string description;
  uint16_t zip_method = 0xFFFFu;  // 0/8/21 for ZIP methods; 0xFFFF for container formats
};

class IArchiveCodec {
 public:
  virtual ~IArchiveCodec() = default;
  virtual const ArchiveCodecInfo& info() const = 0;
  virtual bool probe(std::span<const uint8_t> header_bytes) const = 0;
  // Decompresses a payload stream (for compression codecs). Returns false if
  // container-only or decode fails.
  virtual bool decompress(std::span<const uint8_t> input, size_t expected_size, std::vector<uint8_t>& out,
                          std::string* error = nullptr) const = 0;
};

class ArchiveCodecRegistry {
 public:
  void register_codec(std::unique_ptr<IArchiveCodec> codec);
  const IArchiveCodec* find(std::string_view id) const;
  const IArchiveCodec* find_zip_method(uint16_t method) const;
  const IArchiveCodec* detect_container(std::span<const uint8_t> header_bytes) const;
  std::vector<std::string> ids() const;
  size_t size() const { return codecs_.size(); }

 private:
  std::vector<std::unique_ptr<IArchiveCodec>> codecs_;
};

enum class DecodedPixelFormat : uint8_t {
  kUnknown = 0,
  kRgba8 = 1,
  kBc1 = 2,
  kBc2 = 3,
  kBc3 = 4,
  kBc4 = 5,
  kBc5 = 6,
  kBc7 = 7,
};

struct DecodedTexture {
  uint32_t width = 0;
  uint32_t height = 0;
  uint32_t mip_count = 1;
  DecodedPixelFormat format = DecodedPixelFormat::kUnknown;
  bool srgb = true;
  std::vector<uint8_t> pixels;  // RGBA8 or linear block payload of base level
};

class ITextureCodec {
 public:
  virtual ~ITextureCodec() = default;
  virtual std::string_view id() const = 0;
  virtual bool probe(std::span<const uint8_t> data, std::string_view extension_hint = {}) const = 0;
  virtual bool decode(std::span<const uint8_t> data, DecodedTexture& out, std::string* error = nullptr) const = 0;
};

class TextureCodecRegistry {
 public:
  void register_codec(std::unique_ptr<ITextureCodec> codec);
  const ITextureCodec* find(std::string_view id) const;
  const ITextureCodec* detect(std::span<const uint8_t> data, std::string_view extension_hint = {}) const;
  bool decode(std::span<const uint8_t> data, DecodedTexture& out, std::string_view extension_hint = {},
              std::string* error = nullptr) const;
  std::vector<std::string> ids() const;
  size_t size() const { return codecs_.size(); }

 private:
  std::vector<std::unique_ptr<ITextureCodec>> codecs_;
};

// Registers built-in ForzaTech 360 + standard codecs into the registries.
void register_builtin_archive_codecs(ArchiveCodecRegistry& registry);
void register_builtin_texture_codecs(TextureCodecRegistry& registry);

}  // namespace shift::vfs
