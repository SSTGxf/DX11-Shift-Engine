// Multi-title `.str` localization table loader and catalog text resolver (FM3-37, FH2-33, FH2-34, UI-11).
//
// Discovers and loads ForzaTech LSB2 `.str` string tables from layered VFS mounts
// (base disc `<lang>.zip` / `stringtables.zip`, Disc 2 / DLC `stringtables_pri_*.zip`,
// and loose `<lang>/*.str` overlays) across FM3, FH2, FH1, and FM4.
// Resolves packed `_&<N>` catalog references and `IDS_*` keys to UI-sanitized UTF-8
// strings, falling back to cleanly formatted media names only when a key is absent
// from the loaded tables.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "fh1data/stringtables.h"
#include "shift/vfs/vfs.h"

namespace shift::catalog {

class StringTableResolver {
 public:
  // Discovers and loads `.str` tables case-insensitively from VFS directories
  // and `.zip` archives matching ForzaTech string table paths:
  //   - `media/stringtables/<lang>.zip`, `media/ui/stringtables/<lang>.zip`,
  //     `stringtables/<lang>.zip`
  //   - `media/stringtables/stringtables.zip`, `media/ui/stringtables/stringtables.zip`,
  //     `stringtables/stringtables.zip`
  //   - `*stringtables_pri_<N>.zip` (sorted ascending by priority `N`)
  //   - Loose `.str` files under `media/stringtables/`, `media/stringtables/<lang>/`,
  //     `media/ui/stringtables/`, `media/ui/stringtables/<lang>/`,
  //     `stringtables/`, `stringtables/<lang>/`
  //
  // Normalizes BCP-47 / ISO-639 / regional language tags (e.g., "ja", "ja-JP",
  // "pt-BR", "zh-TW", "en-GB", "es-MX") to the lowercase canonical ForzaTech
  // string table archive code ("en", "gb", "jp", "fr", "de", "es", "mx", "it",
  // "br", "cht", "pl", "ru").
  static std::string canonical_locale_code(std::string_view lang);

  // When `lang` (after canonical normalization) is not `"en"`, `"en"` is loaded
  // first as a fallback layer and the canonical locale is overlaid on top.
  // Returns the number of `.str` table payloads successfully parsed and loaded.
  size_t load_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view lang = "EN");

  // Parses one `.str` binary table (big-endian LSB2 or little-endian variant)
  // and merges its entries into `table_name` (directory prefix and `.str` suffix
  // are stripped automatically; newer keys override existing keys while keeping
  // non-overlapping keys from earlier layers).
  bool add_table(std::string_view table_name, std::span<const uint8_t> bytes, std::string* error = nullptr);

  // Resolves a `_&<N>` packed reference, qualified `Table:IDS_*` / `Table/IDS_*`
  // key, or bare `IDS_*` key across loaded tables. Returns UI-sanitized UTF-8
  // text, or std::nullopt if `raw` is not a localization key or is absent.
  std::optional<std::string> resolve(std::string_view raw) const;

  // Resolves a string ID directly within a specific named table.
  std::optional<std::string> resolve_in_table(std::string_view table_name, std::string_view string_id) const;

  // Resolves a vehicle display name. When `make_display` is supplied (raw key or
  // plain text) and the resolved model name does not already include the make,
  // prepends the resolved make. Falls back to a cleanly formatted `media_name`
  // only when `raw_display` is empty or missing from loaded tables; never
  // returns raw `_&<N>` or `IDS_*`.
  std::string resolve_car_name(std::string_view raw_display, std::string_view media_name,
                               std::string_view make_display = {}) const;

  // Resolves a manufacturer display name, falling back to a formatted
  // manufacturer name derived from `media_name` when missing; never returns raw
  // `_&<N>` or `IDS_*`.
  std::string resolve_make_name(std::string_view raw_display, std::string_view media_name) const;

  // Resolves a track or event display name, falling back to a cleanly formatted
  // `fallback` string when missing; never returns raw `_&<N>` or `IDS_*`.
  std::string resolve_track_or_event_name(std::string_view raw_display, std::string_view fallback) const;

  // Registers a manufacturer entry from the title's catalog (`List_CarMake`)
  // so make codes (e.g. "FOR" -> "Ford") and icon paths resolve from disc DB
  // metadata instead of hardcoded brand tables.
  void register_make(std::string_view manufacturer_code, std::string_view display_name,
                     std::string_view icon_path = {});
  std::optional<std::string> lookup_make_name(std::string_view manufacturer_code) const;
  std::optional<std::string> lookup_make_icon(std::string_view manufacturer_code) const;

  void clear();
  bool has_table(std::string_view table_name) const;
  size_t table_count() const;
  size_t entry_count() const;

  // Sanitizes resolved text for HUD/UI rendering: trims whitespace, collapses
  // control/newline runs, normalizes typographic smart quotes/dashes/ellipsis/NBSP
  // while preserving readable UTF-8 names.
  static std::string sanitize_for_ui(std::string_view text);

  // Returns true if `text` has the shape of a `_&<N>` reference or `IDS_*` key.
  static bool is_unresolved_key(std::string_view text);

 private:
  size_t load_language_layer(const shift::vfs::VirtualFileSystem& vfs, const std::vector<std::string>& all_files,
                             std::string_view lang_lo);
  size_t load_zip_archive(const shift::vfs::VirtualFileSystem& vfs, std::string_view archive_vpath,
                          std::string_view lang_lo, bool is_lang_specific_zip);
  std::optional<std::string> lookup_packed(uint16_t table_hash, uint16_t key_hash) const;
  void rebuild_lookup_order();

  struct MakeEntry {
    std::string display_name;
    std::string icon_path;
  };

  fh1::StringTables tables_;
  std::unordered_map<uint16_t, std::string> table_names_by_hash_;
  std::vector<uint16_t> ordered_table_hashes_;
  std::unordered_map<std::string, MakeEntry> makes_by_code_;
  size_t entry_count_ = 0;
};

}  // namespace shift::catalog
