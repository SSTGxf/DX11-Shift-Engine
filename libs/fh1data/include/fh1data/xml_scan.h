// Lightweight comment-skipping XML tag/attribute scanner shared by FH1 XML
// schema parsers (`xml_surface_physics`, `xml_effects`, `xml_gamemode_flow`,
// `xml_audio_tuning`).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fh1 {

struct XmlTag {
  std::string name;
  bool closing = false;
  bool self_closing = false;
  std::vector<std::pair<std::string, std::string>> attrs;
};

// Advances `pos` past the next XML start/end/self-closing tag, skipping
// `<!-- ... -->` comments, `<?...?>` processing instructions, and `<!...>`
// declarations. Returns false when no more tags remain.
bool next_xml_tag(std::string_view xml, size_t& pos, XmlTag& out);

// Returns the value of attribute `key`, or empty string_view when absent.
std::string_view xml_attr(const XmlTag& tok, std::string_view key);

// Returns true when attribute `key` is present on `tok`.
bool xml_has_attr(const XmlTag& tok, std::string_view key);

int32_t xml_attr_i32(const XmlTag& tok, std::string_view key, int32_t def = 0);
float xml_attr_f32(const XmlTag& tok, std::string_view key, float def = 0.0f);
bool xml_attr_bool(const XmlTag& tok, std::string_view key, bool def = false);

}  // namespace fh1
