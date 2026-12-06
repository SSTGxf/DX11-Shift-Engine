// Runtime XML schema index & VFS loader for Forza Horizon 2 (Xbox 360, 4D530AA4)
// covering track/ToD, VFX effects, gamemode activities, physics/surfaces, UI,
// and car-challenge XML configurations.
#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace shift::vfs {
class VirtualFileSystem;
}

namespace shift::games::fh2 {

struct Fh2XmlCategorySpec {
  std::string_view category;
  std::span<const std::string_view> vfs_prefixes;
  std::span<const std::string_view> tags;
  std::span<const std::string_view> attributes;
};

struct Fh2XmlCategoryStats {
  std::string category;
  size_t files_parsed = 0;
  size_t tags_matched = 0;
  size_t attrs_matched = 0;
};

struct Fh2XmlSchemaSummary {
  size_t categories_loaded = 0;
  size_t files_parsed = 0;
  size_t tags_matched = 0;
  size_t attrs_matched = 0;
};

// Returns typed FH2 XML schema specs split by subsystem domain.
const Fh2XmlCategorySpec& fh2_track_xml_spec();
const Fh2XmlCategorySpec& fh2_effects_xml_spec();
const Fh2XmlCategorySpec& fh2_gamemodes_xml_spec();
const Fh2XmlCategorySpec& fh2_physics_xml_spec();
const Fh2XmlCategorySpec& fh2_ui_xml_spec();
const Fh2XmlCategorySpec& fh2_carchallenges_xml_spec();

class Fh2XmlSchemaRuntime {
 public:
  // Scans and parses retail FH2 XML files from VFS across all 6 schema domains.
  bool load(const shift::vfs::VirtualFileSystem& vfs);

  // Parses a single XML text payload against a category schema (also used by unit tests).
  bool parse_xml_text(const Fh2XmlCategorySpec& spec, std::string_view xml_text, Fh2XmlCategoryStats& stats);

  const Fh2XmlSchemaSummary& summary() const { return summary_; }
  const Fh2XmlCategoryStats* category_stats(std::string_view category) const;

 private:
  Fh2XmlSchemaSummary summary_{};
  std::unordered_map<std::string, Fh2XmlCategoryStats> by_category_;
};

}  // namespace shift::games::fh2
