#include "shift/ui/overlay_theme.h"

#include <cctype>
#include <string>

namespace shift::ui {
namespace {

constexpr uint32_t argb(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255u) {
  return (uint32_t(a) << 24) | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
}

std::string lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

}  // namespace

EngineOverlayTheme engine_overlay_theme(std::string_view game_id) {
  const std::string id = lower_ascii(game_id);

  if (id == "fh1") {
    EngineOverlayTheme t{};
    t.game_id = "fh1";
    t.display_name = "Forza Horizon";
    t.accent = argb(0xF9, 0x00, 0x64);            // hot pink #F90064
    t.accent_secondary = argb(0xDA, 0xFF, 0x00);  // festival lime-yellow #DAFF00
    t.surface = argb(0x16, 0x18, 0x1C, 236);      // charcoal card
    t.surface_alt = argb(0x21, 0x21, 0x21, 228);  // charcoal row
    t.surface_header = argb(0x0E, 0x0E, 0x0E, 242);
    t.border = argb(0xFF, 0xFF, 0xFF, 40);
    t.text_primary = argb(0xF8, 0xF9, 0xFC);
    t.text_secondary = argb(0xAE, 0xB4, 0xC0);
    t.text_on_accent = argb(0xF8, 0xF9, 0xFC);
    t.status_ok = argb(0x46, 0xDC, 0x6E);
    t.status_warn = argb(0xFF, 0xB8, 0x1C);
    t.status_err = argb(0xEC, 0x34, 0x2C);
    t.status_info = argb(0x2C, 0x8C, 0xE8);
    t.corner_radius_720p = 2.0f;
    t.panel_tilt_rad = -0.05236f;  // signature +3.0 deg FH1 UI4 blade tilt
    t.frosted_glass = false;
    t.use_fh1_dirt_masks = true;
    t.title_font = {OverlayFontRole::kTitle, 28.0f, 0.13f, 0.14f, true};
    t.heading_font = {OverlayFontRole::kHeading, 12.5f, 0.12f, 0.12f, true};
    t.body_font = {OverlayFontRole::kBody, 11.5f, 0.11f, 0.0f, false};
    t.mono_font = {OverlayFontRole::kMono, 10.5f, 0.11f, 0.0f, false};
    t.caption_font = {OverlayFontRole::kCaption, 9.5f, 0.10f, 0.0f, false};
    return t;
  }

  if (id == "fh2") {
    EngineOverlayTheme t{};
    t.game_id = "fh2";
    t.display_name = "Forza Horizon 2";
    t.accent = argb(0xFF, 0x5A, 0x4E);            // Mediterranean coral
    t.accent_secondary = argb(0x00, 0xD8, 0xE8);  // coastal cyan
    t.surface = argb(0x14, 0x20, 0x2E, 214);      // frosted glass slate
    t.surface_alt = argb(0x1E, 0x2E, 0x40, 206);
    t.surface_header = argb(0x10, 0x1A, 0x26, 228);
    t.border = argb(0x9A, 0xE6, 0xF4, 72);
    t.text_primary = argb(0xF6, 0xFA, 0xFF);
    t.text_secondary = argb(0xAE, 0xC6, 0xD8);
    t.text_on_accent = argb(0xFF, 0xFF, 0xFF);
    t.status_ok = argb(0x3E, 0xE0, 0x9C);
    t.status_warn = argb(0xFF, 0xC4, 0x48);
    t.status_err = argb(0xFF, 0x52, 0x52);
    t.status_info = argb(0x00, 0xD8, 0xE8);
    t.corner_radius_720p = 6.0f;
    t.panel_tilt_rad = 0.0f;
    t.frosted_glass = true;
    t.use_fh1_dirt_masks = false;
    t.title_font = {OverlayFontRole::kTitle, 26.0f, 0.12f, 0.0f, true};
    t.heading_font = {OverlayFontRole::kHeading, 12.5f, 0.11f, 0.0f, true};
    t.body_font = {OverlayFontRole::kBody, 11.5f, 0.10f, 0.0f, false};
    t.mono_font = {OverlayFontRole::kMono, 10.5f, 0.10f, 0.0f, false};
    t.caption_font = {OverlayFontRole::kCaption, 9.5f, 0.10f, 0.0f, false};
    return t;
  }

  if (id == "fm3") {
    EngineOverlayTheme t{};
    t.game_id = "fm3";
    t.display_name = "Forza Motorsport 3";
    t.accent = argb(0xDC, 0x2C, 0x28);            // crimson #DC2C28
    t.accent_secondary = argb(0xE4, 0xE8, 0xEE);  // brushed motorsport silver
    t.surface = argb(0x18, 0x1B, 0x20, 238);      // clean dark graphite
    t.surface_alt = argb(0x24, 0x28, 0x30, 230);
    t.surface_header = argb(0xE8, 0xEC, 0xF2, 242);  // crisp silver-white header bar
    t.border = argb(0xD8, 0xDE, 0xE8, 64);
    t.text_primary = argb(0xFA, 0xFB, 0xFD);
    t.text_secondary = argb(0xB8, 0xC0, 0xCC);
    t.text_on_accent = argb(0xFF, 0xFF, 0xFF);
    t.status_ok = argb(0x4C, 0xD8, 0x7A);
    t.status_warn = argb(0xF6, 0xB8, 0x28);
    t.status_err = argb(0xDC, 0x2C, 0x28);
    t.status_info = argb(0x52, 0xA8, 0xF0);
    t.corner_radius_720p = 3.0f;
    t.panel_tilt_rad = 0.0f;
    t.frosted_glass = false;
    t.use_fh1_dirt_masks = false;
    t.title_font = {OverlayFontRole::kTitle, 25.0f, 0.12f, 0.0f, true};
    t.heading_font = {OverlayFontRole::kHeading, 12.0f, 0.12f, 0.0f, true};
    t.body_font = {OverlayFontRole::kBody, 11.5f, 0.11f, 0.0f, false};
    t.mono_font = {OverlayFontRole::kMono, 10.5f, 0.11f, 0.0f, false};
    t.caption_font = {OverlayFontRole::kCaption, 9.5f, 0.10f, 0.0f, false};
    return t;
  }

  if (id == "fm4") {
    EngineOverlayTheme t{};
    t.game_id = "fm4";
    t.display_name = "Forza Motorsport 4";
    t.accent = argb(0xF2, 0x48, 0x22);            // red-orange telemetry accent
    t.accent_secondary = argb(0xD4, 0xDC, 0xE6);  // cool titanium slate
    t.surface = argb(0x1B, 0x22, 0x2C, 238);      // studio slate
    t.surface_alt = argb(0x26, 0x30, 0x3E, 232);
    t.surface_header = argb(0x12, 0x17, 0x1F, 244);
    t.border = argb(0x88, 0x9C, 0xB4, 62);
    t.text_primary = argb(0xF2, 0xF5, 0xF8);
    t.text_secondary = argb(0xA4, 0xB2, 0xC4);
    t.text_on_accent = argb(0xFF, 0xFF, 0xFF);
    t.status_ok = argb(0x4E, 0xDC, 0x7E);
    t.status_warn = argb(0xFF, 0xB0, 0x28);
    t.status_err = argb(0xF2, 0x48, 0x22);
    t.status_info = argb(0x4A, 0x9E, 0xEC);
    t.corner_radius_720p = 2.5f;
    t.panel_tilt_rad = 0.0f;
    t.frosted_glass = false;
    t.use_fh1_dirt_masks = false;
    t.title_font = {OverlayFontRole::kTitle, 25.0f, 0.12f, 0.0f, true};
    t.heading_font = {OverlayFontRole::kHeading, 12.0f, 0.12f, 0.0f, true};
    t.body_font = {OverlayFontRole::kBody, 11.5f, 0.11f, 0.0f, false};
    t.mono_font = {OverlayFontRole::kMono, 10.5f, 0.11f, 0.0f, false};
    t.caption_font = {OverlayFontRole::kCaption, 9.5f, 0.10f, 0.0f, false};
    return t;
  }

  // "demo_arcade" and default fallback: neon cyan + dark slate.
  EngineOverlayTheme t{};
  t.game_id = "demo_arcade";
  t.display_name = "Shift Arcade";
  t.accent = argb(0x00, 0xF0, 0xFF);            // neon cyan #00F0FF
  t.accent_secondary = argb(0xFF, 0x2A, 0x9D);  // electric arcade magenta
  t.surface = argb(0x10, 0x18, 0x24, 236);      // dark slate
  t.surface_alt = argb(0x18, 0x24, 0x36, 228);
  t.surface_header = argb(0x0B, 0x11, 0x1A, 244);
  t.border = argb(0x00, 0xF0, 0xFF, 76);
  t.text_primary = argb(0xF0, 0xFA, 0xFF);
  t.text_secondary = argb(0x90, 0xB8, 0xCE);
  t.text_on_accent = argb(0x0A, 0x14, 0x1E);  // dark ink on bright cyan
  t.status_ok = argb(0x3A, 0xF2, 0x9C);
  t.status_warn = argb(0xFF, 0xC8, 0x32);
  t.status_err = argb(0xFF, 0x42, 0x62);
  t.status_info = argb(0x00, 0xF0, 0xFF);
  t.corner_radius_720p = 4.0f;
  t.panel_tilt_rad = 0.0f;
  t.frosted_glass = false;
  t.use_fh1_dirt_masks = false;
  t.title_font = {OverlayFontRole::kTitle, 26.0f, 0.13f, 0.08f, true};
  t.heading_font = {OverlayFontRole::kHeading, 12.5f, 0.12f, 0.0f, true};
  t.body_font = {OverlayFontRole::kBody, 11.5f, 0.11f, 0.0f, false};
  t.mono_font = {OverlayFontRole::kMono, 10.5f, 0.11f, 0.0f, false};
  t.caption_font = {OverlayFontRole::kCaption, 9.5f, 0.10f, 0.0f, false};
  return t;
}

std::array<std::string_view, 5> supported_overlay_theme_games() {
  return {"fh1", "fh2", "fm3", "fm4", "demo_arcade"};
}

BackdropBlurProfile engine_overlay_backdrop(std::string_view game_id, BackdropOverlayKind kind) {
  return backdrop_blur_profile(game_id, kind);
}

float engine_overlay_hdr_scale(float paper_white_nits) {
  return HdrUiCalibration::scrgb_scale(paper_white_nits);
}

RichTextDocument format_overlay_rich_text(std::string_view raw, PromptGlyphFamily family, uint32_t default_rgba) {
  return parse_rich_str_markup(raw, {}, family, default_rgba);
}

}  // namespace shift::ui
