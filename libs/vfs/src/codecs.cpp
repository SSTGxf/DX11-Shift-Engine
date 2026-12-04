#include "shift/vfs/codecs.h"

#include <algorithm>
#include <cctype>
#include <cstring>

#include "fh1data/inflate.h"
#include "fh1data/xds.h"
#include "fh1data/xmem.h"

namespace shift::vfs {
namespace {

bool eq_ci(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
      return false;
    }
  }
  return true;
}

uint16_t rd_u16_le(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
uint32_t rd_u32_le(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

// ---- Built-in Archive Codecs ----

class ZipStoreCodec final : public IArchiveCodec {
 public:
  const ArchiveCodecInfo& info() const override { return info_; }
  bool probe(std::span<const uint8_t> h) const override {
    return h.size() >= 4 && h[0] == 'P' && h[1] == 'K' && h[2] == 0x03 && h[3] == 0x04;
  }
  bool decompress(std::span<const uint8_t> input, size_t expected_size, std::vector<uint8_t>& out,
                  std::string* error) const override {
    if (expected_size != 0 && input.size() != expected_size) {
      if (error) *error = "zip_store size mismatch";
      return false;
    }
    out.assign(input.begin(), input.end());
    return true;
  }

 private:
  ArchiveCodecInfo info_{"zip_store", "Uncompressed ZIP payload (method 0)", 0};
};

class ZipDeflateCodec final : public IArchiveCodec {
 public:
  const ArchiveCodecInfo& info() const override { return info_; }
  bool probe(std::span<const uint8_t>) const override { return false; }
  bool decompress(std::span<const uint8_t> input, size_t expected_size, std::vector<uint8_t>& out,
                  std::string* error) const override {
    auto res = fh1::inflate_raw(input, expected_size);
    if (!res) {
      if (error) *error = "zip_deflate inflate_raw failed";
      return false;
    }
    out = std::move(*res);
    return true;
  }

 private:
  ArchiveCodecInfo info_{"zip_deflate", "RFC 1951 raw deflate ZIP payload (method 8)", 8};
};

class ZipXmemLzxCodec final : public IArchiveCodec {
 public:
  const ArchiveCodecInfo& info() const override { return info_; }
  bool probe(std::span<const uint8_t>) const override { return false; }
  bool decompress(std::span<const uint8_t> input, size_t expected_size, std::vector<uint8_t>& out,
                  std::string* error) const override {
    auto res = fh1::xmem_decompress(input, expected_size);
    if (!res) {
      if (error) *error = "zip_xmem_lzx xmem_decompress failed";
      return false;
    }
    out = std::move(*res);
    return true;
  }

 private:
  ArchiveCodecInfo info_{"zip_xmem_lzx", "Xbox 360 XMem framed LZX ZIP payload (method 21)", 21};
};

class XisoGdfxCodec final : public IArchiveCodec {
 public:
  const ArchiveCodecInfo& info() const override { return info_; }
  bool probe(std::span<const uint8_t> h) const override {
    constexpr char kMagic[] = "MICROSOFT*XBOX*MEDIA";
    if (h.size() >= 20 && std::memcmp(h.data(), kMagic, 20) == 0) return true;
    if (h.size() >= 32 * 2048 + 20 && std::memcmp(h.data() + 32 * 2048, kMagic, 20) == 0) return true;
    return false;
  }
  bool decompress(std::span<const uint8_t>, size_t, std::vector<uint8_t>&, std::string* error) const override {
    if (error) *error = "xiso_gdfx is a container format; mount via XisoMount";
    return false;
  }

 private:
  ArchiveCodecInfo info_{"xiso_gdfx", "Xbox 360 GDFX / XISO disc container", 0xFFFFu};
};

class StfsContainerCodec final : public IArchiveCodec {
 public:
  const ArchiveCodecInfo& info() const override { return info_; }
  bool probe(std::span<const uint8_t> h) const override {
    if (h.size() < 4) return false;
    return std::memcmp(h.data(), "CON ", 4) == 0 || std::memcmp(h.data(), "LIVE", 4) == 0 ||
           std::memcmp(h.data(), "PIRS", 4) == 0;
  }
  bool decompress(std::span<const uint8_t>, size_t, std::vector<uint8_t>&, std::string* error) const override {
    if (error) *error = "stfs is a container format; extract via setup::stfs";
    return false;
  }

 private:
  ArchiveCodecInfo info_{"stfs", "Xbox 360 STFS package container (CON/LIVE/PIRS)", 0xFFFFu};
};

// ---- Built-in Texture Codecs ----

class XdsV3TextureCodec final : public ITextureCodec {
 public:
  std::string_view id() const override { return "xds_v3"; }
  bool probe(std::span<const uint8_t> data, std::string_view ext) const override {
    if (data.size() >= 0x34 && data[0] == 0 && data[1] == 0 && data[2] == 0 && data[3] == 3) return true;
    return eq_ci(ext, ".xds") && data.size() >= 0x34;
  }
  bool decode(std::span<const uint8_t> data, DecodedTexture& out, std::string* error) const override {
    auto res = fh1::decode_xds(data, false);
    if (res.status == fh1::XdsStatus::kFailed || res.status == fh1::XdsStatus::kUnsupported || res.levels.empty()) {
      if (error) *error = res.error.empty() ? "xds decode failed" : res.error;
      return false;
    }
    out.width = res.levels[0].width;
    out.height = res.levels[0].height;
    out.mip_count = res.header.levels;
    out.format = DecodedPixelFormat::kRgba8;
    out.srgb = res.header.gamma;
    out.pixels = std::move(res.levels[0].rgba);
    return true;
  }
};

class DdsTextureCodec final : public ITextureCodec {
 public:
  std::string_view id() const override { return "dds"; }
  bool probe(std::span<const uint8_t> data, std::string_view ext) const override {
    if (data.size() >= 128 && std::memcmp(data.data(), "DDS ", 4) == 0) return true;
    return eq_ci(ext, ".dds") && data.size() >= 128;
  }
  bool decode(std::span<const uint8_t> data, DecodedTexture& out, std::string* error) const override {
    if (data.size() < 128 || std::memcmp(data.data(), "DDS ", 4) != 0) {
      if (error) *error = "invalid DDS header";
      return false;
    }
    const uint32_t height = rd_u32_le(data.data() + 12);
    const uint32_t width = rd_u32_le(data.data() + 16);
    const uint32_t mips = std::max<uint32_t>(1u, rd_u32_le(data.data() + 28));
    const uint32_t pf_flags = rd_u32_le(data.data() + 80);
    const uint32_t fourcc = rd_u32_le(data.data() + 84);
    const uint32_t rgb_bits = rd_u32_le(data.data() + 88);

    out.width = width;
    out.height = height;
    out.mip_count = mips;
    out.srgb = true;

    const size_t payload_off = 128;
    if (pf_flags & 0x4u) {  // DDPF_FOURCC
      size_t block_bytes = 0;
      if (fourcc == 0x31545844u) {  // DXT1
        out.format = DecodedPixelFormat::kBc1;
        block_bytes = 8;
      } else if (fourcc == 0x33545844u) {  // DXT3
        out.format = DecodedPixelFormat::kBc2;
        block_bytes = 16;
      } else if (fourcc == 0x35545844u) {  // DXT5
        out.format = DecodedPixelFormat::kBc3;
        block_bytes = 16;
      } else {
        if (error) *error = "unsupported DDS FourCC";
        return false;
      }
      const size_t bw = (width + 3u) / 4u;
      const size_t bh = (height + 3u) / 4u;
      const size_t need = bw * bh * block_bytes;
      if (payload_off + need > data.size()) {
        if (error) *error = "truncated DDS block payload";
        return false;
      }
      out.pixels.assign(data.begin() + payload_off, data.begin() + payload_off + need);
      return true;
    }
    if ((pf_flags & 0x40u) && rgb_bits == 32) {  // DDPF_RGB 32-bit
      const size_t need = size_t(width) * size_t(height) * 4u;
      if (payload_off + need > data.size()) {
        if (error) *error = "truncated DDS RGBA payload";
        return false;
      }
      out.format = DecodedPixelFormat::kRgba8;
      out.pixels.resize(need);
      const uint32_t rmask = rd_u32_le(data.data() + 92);
      const bool bgra = (rmask == 0x00FF0000u);
      const uint8_t* src = data.data() + payload_off;
      for (size_t i = 0; i < need; i += 4) {
        if (bgra) {
          out.pixels[i + 0] = src[i + 2];
          out.pixels[i + 1] = src[i + 1];
          out.pixels[i + 2] = src[i + 0];
          out.pixels[i + 3] = (pf_flags & 0x1u) ? src[i + 3] : 255u;
        } else {
          out.pixels[i + 0] = src[i + 0];
          out.pixels[i + 1] = src[i + 1];
          out.pixels[i + 2] = src[i + 2];
          out.pixels[i + 3] = (pf_flags & 0x1u) ? src[i + 3] : 255u;
        }
      }
      return true;
    }
    if (error) *error = "unsupported uncompressed DDS pixel format";
    return false;
  }
};

class TgaTextureCodec final : public ITextureCodec {
 public:
  std::string_view id() const override { return "tga"; }
  bool probe(std::span<const uint8_t> data, std::string_view ext) const override {
    if (!eq_ci(ext, ".tga")) return false;
    return data.size() >= 18 && data[2] == 2 && (data[16] == 24 || data[16] == 32);
  }
  bool decode(std::span<const uint8_t> data, DecodedTexture& out, std::string* error) const override {
    if (data.size() < 18 || data[2] != 2) {
      if (error) *error = "unsupported or truncated TGA (only uncompressed truecolor supported)";
      return false;
    }
    const uint8_t id_len = data[0];
    const uint16_t width = rd_u16_le(data.data() + 12);
    const uint16_t height = rd_u16_le(data.data() + 14);
    const uint8_t bpp = data[16];
    const uint8_t desc = data[17];
    if ((bpp != 24 && bpp != 32) || width == 0 || height == 0) {
      if (error) *error = "unsupported TGA dimensions or bit depth";
      return false;
    }
    const size_t stride = size_t(bpp / 8);
    const size_t off = 18u + id_len;
    const size_t need = size_t(width) * size_t(height) * stride;
    if (off + need > data.size()) {
      if (error) *error = "truncated TGA pixel payload";
      return false;
    }
    const bool top_origin = (desc & 0x20u) != 0;
    out.width = width;
    out.height = height;
    out.mip_count = 1;
    out.format = DecodedPixelFormat::kRgba8;
    out.srgb = true;
    out.pixels.resize(size_t(width) * size_t(height) * 4u);
    for (uint32_t y = 0; y < height; ++y) {
      const uint32_t src_y = top_origin ? y : (height - 1u - y);
      const uint8_t* row = data.data() + off + size_t(src_y) * size_t(width) * stride;
      uint8_t* dst = out.pixels.data() + size_t(y) * size_t(width) * 4u;
      for (uint32_t x = 0; x < width; ++x) {
        dst[x * 4 + 0] = row[x * stride + 2];
        dst[x * 4 + 1] = row[x * stride + 1];
        dst[x * 4 + 2] = row[x * stride + 0];
        dst[x * 4 + 3] = (stride == 4) ? row[x * stride + 3] : 255u;
      }
    }
    return true;
  }
};

}  // namespace

// ---- ArchiveCodecRegistry ----

void ArchiveCodecRegistry::register_codec(std::unique_ptr<IArchiveCodec> codec) {
  if (!codec) return;
  const std::string_view id = codec->info().id;
  for (auto& c : codecs_) {
    if (eq_ci(c->info().id, id)) {
      c = std::move(codec);
      return;
    }
  }
  codecs_.push_back(std::move(codec));
}

const IArchiveCodec* ArchiveCodecRegistry::find(std::string_view id) const {
  for (const auto& c : codecs_) {
    if (eq_ci(c->info().id, id)) return c.get();
  }
  return nullptr;
}

const IArchiveCodec* ArchiveCodecRegistry::find_zip_method(uint16_t method) const {
  for (const auto& c : codecs_) {
    if (c->info().zip_method == method) return c.get();
  }
  return nullptr;
}

const IArchiveCodec* ArchiveCodecRegistry::detect_container(std::span<const uint8_t> header_bytes) const {
  for (const auto& c : codecs_) {
    if (c->probe(header_bytes)) return c.get();
  }
  return nullptr;
}

std::vector<std::string> ArchiveCodecRegistry::ids() const {
  std::vector<std::string> out;
  out.reserve(codecs_.size());
  for (const auto& c : codecs_) out.push_back(c->info().id);
  std::sort(out.begin(), out.end());
  return out;
}

// ---- TextureCodecRegistry ----

void TextureCodecRegistry::register_codec(std::unique_ptr<ITextureCodec> codec) {
  if (!codec) return;
  const std::string_view id = codec->id();
  for (auto& c : codecs_) {
    if (eq_ci(c->id(), id)) {
      c = std::move(codec);
      return;
    }
  }
  codecs_.push_back(std::move(codec));
}

const ITextureCodec* TextureCodecRegistry::find(std::string_view id) const {
  for (const auto& c : codecs_) {
    if (eq_ci(c->id(), id)) return c.get();
  }
  return nullptr;
}

const ITextureCodec* TextureCodecRegistry::detect(std::span<const uint8_t> data,
                                                  std::string_view extension_hint) const {
  for (const auto& c : codecs_) {
    if (c->probe(data, extension_hint)) return c.get();
  }
  return nullptr;
}

bool TextureCodecRegistry::decode(std::span<const uint8_t> data, DecodedTexture& out, std::string_view extension_hint,
                                  std::string* error) const {
  const ITextureCodec* codec = detect(data, extension_hint);
  if (!codec) {
    if (error) *error = "no registered texture codec matched";
    return false;
  }
  return codec->decode(data, out, error);
}

std::vector<std::string> TextureCodecRegistry::ids() const {
  std::vector<std::string> out;
  out.reserve(codecs_.size());
  for (const auto& c : codecs_) out.emplace_back(c->id());
  std::sort(out.begin(), out.end());
  return out;
}

void register_builtin_archive_codecs(ArchiveCodecRegistry& registry) {
  registry.register_codec(std::make_unique<ZipStoreCodec>());
  registry.register_codec(std::make_unique<ZipDeflateCodec>());
  registry.register_codec(std::make_unique<ZipXmemLzxCodec>());
  registry.register_codec(std::make_unique<XisoGdfxCodec>());
  registry.register_codec(std::make_unique<StfsContainerCodec>());
}

void register_builtin_texture_codecs(TextureCodecRegistry& registry) {
  registry.register_codec(std::make_unique<XdsV3TextureCodec>());
  registry.register_codec(std::make_unique<DdsTextureCodec>());
  registry.register_codec(std::make_unique<TgaTextureCodec>());
}

}  // namespace shift::vfs
