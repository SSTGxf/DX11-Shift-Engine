// FH1 car loader (.shiftbake + Fh1DiscCarCache + CarAttribs.xml + CarAnimationEvents.xml)
// feeding into Showroom::assemble_loaded_bakes.
#include "showroom_internal.h"
#include "titles/fh1/fh1_disc_car_cache.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "cars/bake.h"
#include "cars/mods.h"
#include "cars/sources.h"
#include "fh1data/xds.h"
#include "shift/core/string_utils.h"

namespace carview {
namespace {

using shift::core::iends_with_ascii;
using shift::core::istarts_with_ascii;
using shift::core::lower_ascii;

struct CarAnimEventsFlags {
  bool has_rear_wing = false;
  bool has_headlight = false;
  bool has_engine_vent = false;
};

struct ParsedCarAttribs {
  std::array<float, 3> driver_hands_offset{0.0f, 0.0f, 0.0f};
  float driver_hands_scale = 1.0f;
  std::array<float, 3> wheel_pos_offset{0.0f, 0.0f, 0.0f};
  float wheel_rot_offset_deg = 0.0f;
  bool has_wheel_pos = false;
  bool has_wheel_rot = false;
  drive::CockpitGaugeCalibration gauges;
};

CarAnimEventsFlags parse_car_anim_events_xml(const std::string& xml) {
  CarAnimEventsFlags out;
  const std::string lx = lower_ascii(xml);
  size_t pos = 0;
  while ((pos = lx.find('<', pos)) != std::string::npos) {
    const size_t end = lx.find('>', pos + 1);
    if (end == std::string::npos) break;
    const std::string tag = lx.substr(pos + 1, end - pos - 1);
    pos = end + 1;
    if (!istarts_with_ascii(tag, "part") && !istarts_with_ascii(tag, "physicspart")) continue;
    const size_t np = tag.find("name=\"");
    if (np == std::string::npos) continue;
    const size_t v0 = np + 6;
    const size_t v1 = tag.find('"', v0);
    if (v1 == std::string::npos) continue;
    const std::string name = tag.substr(v0, v1 - v0);
    if (name.find("headlight") != std::string::npos)
      out.has_headlight = true;
    else if (name.find("wing") != std::string::npos || name.find("spoiler") != std::string::npos)
      out.has_rear_wing = true;
    else if (name.find("vent") != std::string::npos)
      out.has_engine_vent = true;
  }
  return out;
}

bool read_xml_attr_f(const std::string& tag, const char* key, float& dst) {
  const std::string k = std::string(key) + "=\"";
  size_t p = 0;
  while ((p = tag.find(k, p)) != std::string::npos) {
    if (p == 0 || std::isspace(static_cast<unsigned char>(tag[p - 1]))) {
      char* stop = nullptr;
      const float v = std::strtof(tag.c_str() + p + k.size(), &stop);
      if (stop != tag.c_str() + p + k.size() && std::isfinite(v)) {
        dst = v;
        return true;
      }
      return false;
    }
    ++p;
  }
  return false;
}

bool read_xml_tag_scalar(const std::string& lx, const char* tag_name, float& dst) {
  const std::string open = std::string("<") + tag_name;
  size_t p = 0;
  while ((p = lx.find(open, p)) != std::string::npos) {
    const size_t after = p + open.size();
    p = after;
    if (after >= lx.size()) continue;
    if (!std::isspace(static_cast<unsigned char>(lx[after])) && lx[after] != '/' && lx[after] != '>') continue;
    const size_t gt = lx.find('>', after);
    if (gt == std::string::npos) break;
    const std::string attrs = lx.substr(after, gt - after);
    if (read_xml_attr_f(attrs, "value", dst) || read_xml_attr_f(attrs, "val", dst)) return true;
    if (gt > after && lx[gt - 1] == '/') continue;
    const size_t close = lx.find('<', gt + 1);
    if (close == std::string::npos || close <= gt + 1) continue;
    char* stop = nullptr;
    const std::string body = lx.substr(gt + 1, close - (gt + 1));
    const float v = std::strtof(body.c_str(), &stop);
    if (stop != body.c_str() && std::isfinite(v)) {
      dst = v;
      return true;
    }
  }
  return false;
}

bool read_xml_tag_vec3(const std::string& lx, const char* tag_name, std::array<float, 3>& dst) {
  const std::string open = std::string("<") + tag_name;
  size_t p = 0;
  while ((p = lx.find(open, p)) != std::string::npos) {
    const size_t after = p + open.size();
    p = after;
    if (after >= lx.size()) continue;
    if (!std::isspace(static_cast<unsigned char>(lx[after])) && lx[after] != '/' && lx[after] != '>') continue;
    const size_t gt = lx.find('>', after);
    if (gt == std::string::npos) break;
    const std::string attrs = lx.substr(after, gt - after);
    bool got = false;
    got |= read_xml_attr_f(attrs, "x", dst[0]);
    got |= read_xml_attr_f(attrs, "y", dst[1]);
    got |= read_xml_attr_f(attrs, "z", dst[2]);
    if (got) return true;
    const size_t vp = attrs.find("value=\"");
    if (vp == std::string::npos) continue;
    float vx = 0, vy = 0, vz = 0;
    if (std::sscanf(attrs.c_str() + vp + 7, "%f , %f , %f", &vx, &vy, &vz) == 3 ||
        std::sscanf(attrs.c_str() + vp + 7, "%f %f %f", &vx, &vy, &vz) == 3) {
      dst = {vx, vy, vz};
      return true;
    }
  }
  return false;
}

void parse_gauge_xml_block(std::string_view scope, std::initializer_list<const char*> names, drive::GaugeConfig& cfg,
                           bool& has_flag) {
  for (const char* nm : names) {
    const std::string open = std::string("<") + nm;
    const std::string close = std::string("</") + nm + ">";
    size_t p = 0;
    while ((p = scope.find(open, p)) != std::string_view::npos) {
      const size_t after = p + open.size();
      if (after >= scope.size() || (!std::isspace(static_cast<unsigned char>(scope[after])) && scope[after] != '>')) {
        p = after;
        continue;
      }
      const size_t end = scope.find(close, after);
      if (end == std::string_view::npos) break;
      const std::string_view blk = scope.substr(p, end - p + close.size());
      if (drive::parse_gauge_tick_marks_xml(blk, cfg)) {
        const size_t gt = blk.find('>');
        const std::string head = gt != std::string_view::npos ? std::string(blk.substr(0, gt)) : std::string();
        float mn = cfg.cal_points.front().second;
        float mx = cfg.cal_points.back().second;
        (void)read_xml_attr_f(head, "min", mn);
        (void)read_xml_attr_f(head, "minval", mn);
        (void)read_xml_attr_f(head, "max", mx);
        (void)read_xml_attr_f(head, "maxval", mx);
        cfg.min_val = mn;
        cfg.max_val = mx;
        has_flag = true;
        return;
      }
      p = end + close.size();
    }
  }
}

ParsedCarAttribs parse_car_attribs_xml(const std::string& xml) {
  ParsedCarAttribs out;
  const std::string lx = lower_ascii(xml);
  read_xml_tag_vec3(lx, "driverhandsoffset", out.driver_hands_offset);
  read_xml_tag_scalar(lx, "driverhandsoffsetx", out.driver_hands_offset[0]);
  read_xml_tag_scalar(lx, "driverhandsoffsety", out.driver_hands_offset[1]);
  read_xml_tag_scalar(lx, "driverhandsoffsetz", out.driver_hands_offset[2]);
  std::array<float, 3> hs{1.0f, 1.0f, 1.0f};
  if (read_xml_tag_scalar(lx, "driverhandsscale", out.driver_hands_scale)) {
    out.driver_hands_scale = std::clamp(out.driver_hands_scale, 0.5f, 1.6f);
  } else if (read_xml_tag_vec3(lx, "driverhandsscale", hs)) {
    out.driver_hands_scale = std::clamp((hs[0] + hs[1] + hs[2]) / 3.0f, 0.5f, 1.6f);
  }
  out.has_wheel_pos |= read_xml_tag_vec3(lx, "cockpitwheelpositionoffset", out.wheel_pos_offset);
  out.has_wheel_pos |= read_xml_tag_scalar(lx, "cockpitwheelpositionoffsetx", out.wheel_pos_offset[0]);
  out.has_wheel_pos |= read_xml_tag_scalar(lx, "cockpitwheelpositionoffsety", out.wheel_pos_offset[1]);
  out.has_wheel_pos |= read_xml_tag_scalar(lx, "cockpitwheelpositionoffsetz", out.wheel_pos_offset[2]);
  out.has_wheel_rot |= read_xml_tag_scalar(lx, "cockpitwheelrotationoffset", out.wheel_rot_offset_deg);

  std::string_view gauge_scope = lx;
  if (const size_t g0 = lx.find("<gauges"); g0 != std::string::npos) {
    const size_t g1 = lx.find("</gauges>", g0);
    if (g1 != std::string::npos) gauge_scope = std::string_view(lx).substr(g0, g1 - g0 + 9);
  }
  parse_gauge_xml_block(gauge_scope, {"speed", "speedometer", "speedgauge"}, out.gauges.speed, out.gauges.has_speed);
  parse_gauge_xml_block(gauge_scope, {"tach", "tachometer", "rpm", "tachgauge"}, out.gauges.tach, out.gauges.has_tach);
  parse_gauge_xml_block(gauge_scope, {"fuel", "fuelgauge"}, out.gauges.fuel, out.gauges.has_fuel);
  parse_gauge_xml_block(gauge_scope, {"boost", "boostgauge"}, out.gauges.boost, out.gauges.has_boost);
  parse_gauge_xml_block(gauge_scope, {"power", "powergauge"}, out.gauges.power, out.gauges.has_power);
  return out;
}

bool try_read_shiftbake(const std::filesystem::path& bake_dir, const std::filesystem::path& rel, bake::Bake& dst,
                        std::string& out_err) {
  const auto resolved = bake_dir.empty() ? cars::mods::resolve_bake(rel) : cars::mods::resolve(bake_dir / rel);
  if (resolved.empty()) return false;
  std::error_code ec;
  if (!std::filesystem::is_regular_file(resolved, ec)) return false;
  return bake::read_file(resolved, dst, &out_err);
}

bool cached_read_shiftbake(const std::filesystem::path& bake_dir, const std::filesystem::path& rel, bake::Bake& dst,
                           std::string& err) {
  if (bake_dir.empty()) return false;
  static std::mutex s_pkg_cache_mu;
  static std::unordered_map<std::string, std::shared_ptr<const bake::Bake>> s_pkg_cache;
  const std::string pkey = (bake_dir / rel).string();
  std::shared_ptr<const bake::Bake> cached_sp;
  {
    std::lock_guard<std::mutex> lk(s_pkg_cache_mu);
    if (auto it = s_pkg_cache.find(pkey); it != s_pkg_cache.end() && it->second) cached_sp = it->second;
  }
  if (cached_sp) {
    dst = *cached_sp;
    return true;
  }
  bake::Bake loaded;
  if (!try_read_shiftbake(bake_dir, rel, loaded, err)) return false;
  auto sp = std::make_shared<bake::Bake>(std::move(loaded));
  {
    std::lock_guard<std::mutex> lk(s_pkg_cache_mu);
    s_pkg_cache[pkey] = sp;
  }
  dst = *sp;
  return true;
}

void extract_stock_rim_rgb(const bake::Bake& wheel, float out_rgb[3], bool& out_has) {
  const bake::Texture* wtex = nullptr;
  for (const auto& tx : wheel.textures) {
    const std::string tn = lower_ascii(tx.name);
    if (tn == "wheel_lod0.xds") {
      wtex = &tx;
      break;
    }
    if (!wtex && tn == "wheel.xds") wtex = &tx;
  }
  if (!wtex || wtex->levels.empty()) return;
  const auto& lvl = wtex->levels.back();
  double sr = 0.0, sg = 0.0, sb = 0.0;
  size_t cnt = 0;
  auto acc_565 = [&](uint16_t c) {
    sr += double((c >> 11) & 31u) / 31.0;
    sg += double((c >> 5) & 63u) / 63.0;
    sb += double(c & 31u) / 31.0;
    ++cnt;
  };
  if (wtex->format == bake::TextureFormat::kRgba8) {
    const size_t n = lvl.data.size() / 4u;
    for (size_t i = 0; i < n; ++i) {
      sr += double(lvl.data[i * 4u + 0]) / 255.0;
      sg += double(lvl.data[i * 4u + 1]) / 255.0;
      sb += double(lvl.data[i * 4u + 2]) / 255.0;
      ++cnt;
    }
  } else if (wtex->format == bake::TextureFormat::kBc1) {
    for (size_t off = 0; off + 8u <= lvl.data.size(); off += 8u) {
      acc_565(uint16_t(lvl.data[off] | (uint16_t(lvl.data[off + 1u]) << 8)));
      acc_565(uint16_t(lvl.data[off + 2u] | (uint16_t(lvl.data[off + 3u]) << 8)));
    }
  } else if (wtex->format == bake::TextureFormat::kBc2 || wtex->format == bake::TextureFormat::kBc3) {
    for (size_t off = 0; off + 16u <= lvl.data.size(); off += 16u) {
      acc_565(uint16_t(lvl.data[off + 8u] | (uint16_t(lvl.data[off + 9u]) << 8)));
      acc_565(uint16_t(lvl.data[off + 10u] | (uint16_t(lvl.data[off + 11u]) << 8)));
    }
  }
  if (cnt == 0) return;
  float mr = float(sr / double(cnt)), mg = float(sg / double(cnt)), mb = float(sb / double(cnt));
  if (wtex->srgb) {
    mr = srgb_to_linear(mr);
    mg = srgb_to_linear(mg);
    mb = srgb_to_linear(mb);
  }
  out_rgb[0] = std::clamp(mr, 0.02f, 0.90f);
  out_rgb[1] = std::clamp(mg, 0.02f, 0.90f);
  out_rgb[2] = std::clamp(mb, 0.02f, 0.90f);
  out_has = true;
}

void apply_visual_setup_overrides(bake::CarInfo& info, const cars::VisualSetup& vis,
                                  const std::array<int64_t, 2>& stock_rim_in,
                                  const std::array<int64_t, 2>& stock_width_mm,
                                  const std::array<int64_t, 2>& stock_aspect) {
  if (!vis.active) return;
  for (size_t a = 0; a < 2; ++a) {
    if (vis.tyre_width_mm[a] > 0) info.tyre_width_mm[a] = vis.tyre_width_mm[a];
    if (vis.rim_inches[a] > 0) info.rim_inches[a] = vis.rim_inches[a];
    if (vis.ride_height_m[a] >= 0.0f) info.ride_height[a] = vis.ride_height_m[a];
    if (vis.has_caliper_angle_override) info.caliper_angle[a] = vis.caliper_angle_deg[a];
  }
  if (!vis.wheel_media.empty()) info.wheel_media = lower_ascii(vis.wheel_media);
  if (!info.has_body || info.wheelbase <= 0.0f) return;
  info.lift = (info.ride_height[0] + info.ride_height[1]) * 0.5f - info.body_bottom_y;
  info.pitch = std::atan((info.ride_height[1] - info.ride_height[0]) / info.wheelbase);
  const float cs = std::cos(info.pitch), sn = std::sin(info.pitch);
  const size_t wheel_rows[4] = {5, 6, 8, 7};
  for (size_t w = 0; w < 4; ++w) {
    const size_t axle = w < 2 ? 0 : 1;
    const float width = float(info.tyre_width_mm[axle]) / 1000.0f;
    const float outer = cars::compute_tire_outer_radius_m(stock_rim_in[axle], stock_width_mm[axle], stock_aspect[axle],
                                                          info.rim_inches[axle], info.tyre_width_mm[axle]);
    const float side = (w % 2 == 0) ? -1.0f : 1.0f;
    const float bx = side * ((info.track_outer[axle] - width) * 0.5f + vis.track_offset_m[axle]);
    const float by = outer;
    const float bz = info.part_positions[wheel_rows[w]][2];
    info.wheel_centres_body[w] = {bx, by, bz};
    const float y = by - info.lift;
    info.wheel_centres[w] = {bx, cs * y + sn * bz, sn * y - cs * bz};
  }
}

void parse_folder_shader_overrides(cars::Folder& folder, const cars::ShaderSettingsSet& shader_settings,
                                   const std::map<int, bool>& metallic_by_seq, cars::CarShaderOverrides& out) {
  const cars::ShaderFinishParams& base_fp = shader_settings.normal;
  std::vector<uint8_t> bytes;
  for (const auto& mname : folder.names()) {
    const std::string ml = lower_ascii(mname);
    if (!iends_with_ascii(ml, ".xml")) continue;
    bytes.clear();
    if (!folder.read(mname, bytes, nullptr) || bytes.empty()) continue;
    const std::string_view xml_sv(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    if (ml == "rimshadersettings.xml") {
      if (cars::parse_rim_shader_settings_xml(xml_sv, out.rim)) out.loaded_any = true;
    } else if (ml == "brakeshadersettings.xml") {
      cars::ShaderFinishParams bp = base_fp;
      if (cars::parse_shader_settings_xml_technique(xml_sv, "caliper", bp) ||
          cars::parse_shader_settings_xml_technique(xml_sv, "brake", bp) ||
          cars::parse_shader_settings_xml(xml_sv, bp)) {
        out.brake.params = bp;
        out.brake.has_override = true;
        out.loaded_any = true;
      }
    } else if (istarts_with_ascii(ml, "colorshadersettings") && ml.size() > 23) {
      const std::string num_s = ml.substr(19, ml.size() - 23);
      char* stop = nullptr;
      const long idx = std::strtol(num_s.c_str(), &stop, 10);
      if (stop == num_s.c_str() + num_s.size() && idx >= 0 && idx <= 256) {
        auto mit = metallic_by_seq.find(int(idx));
        const bool use_met = (mit != metallic_by_seq.end() && mit->second);
        cars::ShaderFinishParams fp = use_met ? shader_settings.metallic : base_fp;
        if (cars::parse_shader_settings_xml(xml_sv, fp)) {
          out.color_overrides[int(idx)] = fp;
          out.loaded_any = true;
        }
      }
    } else if (ml == "shadersettings.xml") {
      (void)cars::parse_car_shader_settings_xml(xml_sv, out);
    }
  }
}

void load_disc_car_extras(const std::filesystem::path& disc_root, const bake::CarInfo& info, bool guest,
                          const cars::ShaderSettingsSet& shader_settings, bake::Bake& car_bake,
                          cars::CarShaderOverrides& overrides, std::array<float, 3>& driver_hands_offset,
                          float& driver_hands_scale, std::array<float, 3>& attribs_wheel_pos,
                          float& attribs_wheel_rot_rad, std::array<float, 3>& cockpit_wheel_pos,
                          float& cockpit_wheel_rot_rad, drive::CockpitGaugeCalibration& gauge_cal) {
  if (disc_root.empty()) return;
  bool has_emissive = false, has_dirt_mask = false;
  for (const auto& tx : car_bake.textures) {
    const std::string tn = lower_ascii(tx.name);
    if (tn == "interior_emissive_lod0.xds") has_emissive = true;
    if (tn == "dirt_mask.xds" || tn == "dirt_mask_lod0.xds") has_dirt_mask = true;
  }
  std::map<int, bool> metallic_by_seq;
  for (size_t ci = 0; ci < info.colours.size(); ++ci) {
    metallic_by_seq[int(info.colours[ci].sequence)] = info.colours[ci].metallic;
    metallic_by_seq.emplace(int(ci + 1), info.colours[ci].metallic);
  }
  cars::FolderRef ref;
  if (Fh1DiscCarCache::instance().find_car_ref(disc_root, info.media_name, ref) &&
      (ref.kind == cars::FolderRef::Kind::kArchive || ref.kind == cars::FolderRef::Kind::kDirectory)) {
    cars::load_car_shader_overrides(ref.path, overrides, &shader_settings.normal, nullptr, &shader_settings.metallic,
                                    &metallic_by_seq);
  }
  cars::Folder folder;
  if (guest || !open_disc_car_folder(disc_root, info.media_name, folder)) return;
  std::vector<uint8_t> bytes;
  if (!has_emissive && folder.read("interior_emissive_lod0.xds", bytes, nullptr)) {
    auto xds = fh1::decode_xds(bytes);
    if (!xds.levels.empty() && !xds.levels[0].rgba.empty()) {
      bake::Texture bt;
      bt.name = "interior_emissive_lod0.xds";
      bt.format = bake::TextureFormat::kRgba8;
      bt.levels.push_back({xds.levels[0].width, xds.levels[0].height, std::move(xds.levels[0].rgba)});
      car_bake.textures.push_back(std::move(bt));
    }
  }
  if (!has_dirt_mask) {
    for (const char* dm_name : {"dirt_mask.xds", "dirt_mask_lod0.xds"}) {
      bytes.clear();
      if (!folder.read(dm_name, bytes, nullptr) || bytes.empty()) continue;
      fh1::XdsBlocks blocks;
      if (fh1::extract_xds_blocks(bytes, blocks, nullptr) && !blocks.levels.empty()) {
        bake::Texture bt;
        bt.name = dm_name;
        bt.format = bake::TextureFormat(uint32_t(blocks.format));
        bt.swizzle = blocks.swizzle;
        for (auto& l : blocks.levels) bt.levels.push_back({l.width, l.height, std::move(l.blocks)});
        car_bake.textures.push_back(std::move(bt));
        break;
      }
    }
  }
  bytes.clear();
  if (folder.read("carattribs.xml", bytes, nullptr) && !bytes.empty()) {
    const ParsedCarAttribs ca =
        parse_car_attribs_xml(std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
    driver_hands_offset = ca.driver_hands_offset;
    driver_hands_scale = ca.driver_hands_scale;
    if (ca.has_wheel_pos) attribs_wheel_pos = cockpit_wheel_pos = ca.wheel_pos_offset;
    if (ca.has_wheel_rot)
      attribs_wheel_rot_rad = cockpit_wheel_rot_rad = ca.wheel_rot_offset_deg * (3.14159265358979323846f / 180.0f);
    gauge_cal = ca.gauges;
  }
  if (!overrides.loaded_any) parse_folder_shader_overrides(folder, shader_settings, metallic_by_seq, overrides);
}

CarAnimEventsFlags load_cached_car_anim_events(const std::filesystem::path& disc_root, const std::string& media_name) {
  CarAnimEventsFlags anim_flags;
  if (disc_root.empty() || media_name.empty()) return anim_flags;
  static std::mutex s_anim_cache_mtx;
  static std::unordered_map<std::string, CarAnimEventsFlags> s_anim_events_cache;
  const std::string cache_key = lower_ascii(disc_root.string() + "|" + media_name);
  {
    std::lock_guard<std::mutex> lock(s_anim_cache_mtx);
    if (auto it = s_anim_events_cache.find(cache_key); it != s_anim_events_cache.end()) return it->second;
  }
  cars::Folder folder;
  if (open_disc_car_folder(disc_root, media_name, folder)) {
    std::vector<uint8_t> xml_bytes;
    if (folder.read("caranimationevents.xml", xml_bytes, nullptr) && !xml_bytes.empty()) {
      anim_flags = parse_car_anim_events_xml(std::string(xml_bytes.begin(), xml_bytes.end()));
    }
  }
  std::lock_guard<std::mutex> lock(s_anim_cache_mtx);
  s_anim_events_cache[cache_key] = anim_flags;
  return anim_flags;
}

void ensure_shared_shader_settings(const std::filesystem::path& disc_root, cars::ShaderSettingsSet& shader_settings) {
  if (shader_settings.loaded_from_xml || disc_root.empty()) return;
  static std::mutex s_shader_settings_mu;
  static std::unordered_map<std::string, cars::ShaderSettingsSet> s_shader_settings_cache;
  const std::string dkey = disc_root.string();
  {
    std::lock_guard<std::mutex> lk(s_shader_settings_mu);
    if (auto it = s_shader_settings_cache.find(dkey); it != s_shader_settings_cache.end()) {
      shader_settings = it->second;
      return;
    }
  }
  const auto shared_zip = disc_root / "media" / "cars" / "Shared.zip";
  std::error_code sec;
  if (std::filesystem::is_regular_file(shared_zip, sec)) {
    cars::load_shader_settings(shared_zip, shader_settings, nullptr);
  }
  std::lock_guard<std::mutex> lk(s_shader_settings_mu);
  s_shader_settings_cache[dkey] = shader_settings;
}

void select_car_colour_option(const bake::CarInfo& info, ShowroomOptions& options, std::vector<std::string>& notes) {
  if (options.match_rgb >= 0) {
    bool found = false;
    for (size_t i = 0; i < info.colours.size() && !found; ++i) {
      if (int64_t(info.colours[i].rgb) == options.match_rgb) {
        options.colour = i;
        found = true;
      }
    }
    if (!found)
      notes.push_back("no colour row with the requested sRGB: drawing colour " + std::to_string(options.colour));
  }
  if (options.match_sequence >= 0) {
    bool found = false;
    for (size_t i = 0; i < info.colours.size() && !found; ++i) {
      if (info.colours[i].sequence == options.match_sequence) {
        options.colour = i;
        found = true;
      }
    }
    if (!found) {
      options.colour = 0;
      notes.push_back("no colour with Sequence " + std::to_string(options.match_sequence) + ": the lowest");
    }
  }
}

void resolve_tyre_media_selection(const std::filesystem::path& bake_dir, const std::filesystem::path& disc_root,
                                  const cars::VisualSetup& vis, bake::CarInfo& info, bake::Bake& tyre,
                                  bake::Bake& tyre_textures) {
  std::string want_tyre = vis.active && !vis.tyre_media_override.empty() ? lower_ascii(vis.tyre_media_override)
                                                                         : cars::per_car_tyre_media(info.media_name);
  auto try_load_tyre_tex = [&](const std::string& media) -> bool {
    if (media.empty()) return false;
    std::error_code tec;
    if (!bake_dir.empty() &&
        std::filesystem::exists(cars::mods::resolve(bake_dir / "wheels" / (media + ".shiftbake")), tec)) {
      info.tyre_texture_media = media;
      return true;
    }
    if (!disc_root.empty() && Fh1DiscCarCache::instance().load_wheel(disc_root, media, true, tyre_textures, nullptr)) {
      info.tyre_texture_media = media;
      return true;
    }
    return false;
  };
  if (!want_tyre.empty()) {
    if (info.tyre_media == cars::kTyreModel) {
      std::error_code tec;
      if (!bake_dir.empty() &&
          std::filesystem::exists(cars::mods::resolve(bake_dir / "wheels" / (want_tyre + ".shiftbake")), tec)) {
        info.tyre_media = info.tyre_texture_media = want_tyre;
      } else if (!disc_root.empty() &&
                 Fh1DiscCarCache::instance().load_wheel(disc_root, want_tyre, true, tyre, nullptr)) {
        info.tyre_media = info.tyre_texture_media = want_tyre;
      }
    }
    if (vis.active && want_tyre.size() > 5 && istarts_with_ascii(want_tyre, "tirea")) {
      const char letter = cars::tire_compound_texture_letter(vis.tire_compound_level);
      if (letter == 'a' || !try_load_tyre_tex(std::string("tire") + letter + want_tyre.substr(5))) {
        info.tyre_texture_media = want_tyre;
      }
    }
  } else if (vis.active) {
    if (!(vis.has_rally_tires || vis.tire_compound_level >= 5) ||
        (!try_load_tyre_tex("tirerally") && !try_load_tyre_tex("tired"))) {
      info.tyre_texture_media = std::string("tire") + cars::tire_compound_texture_letter(vis.tire_compound_level);
    }
  }
}

bool load_wheel_tyre_shared_packs(const std::filesystem::path& bake_dir, const std::filesystem::path& disc_root,
                                  const bake::CarInfo& info, bake::Bake& wheel, bake::Bake& tyre,
                                  bake::Bake& tyre_textures, bake::Bake& shared, std::string& error) {
  std::string err;
  if (!try_read_shiftbake(bake_dir, std::filesystem::path("wheels") / (info.wheel_media + ".shiftbake"), wheel, err)) {
    std::string disc_err;
    if (disc_root.empty() ||
        !Fh1DiscCarCache::instance().load_wheel(disc_root, info.wheel_media, false, wheel, &disc_err)) {
      error = "wheel " + info.wheel_media + ": " + err + (disc_err.empty() ? "" : " (" + disc_err + ")");
      return false;
    }
  }
  if (tyre.models.empty()) {
    if (!cached_read_shiftbake(bake_dir, std::filesystem::path("wheels") / (info.tyre_media + ".shiftbake"), tyre,
                               err)) {
      std::string disc_err;
      if (disc_root.empty() ||
          !Fh1DiscCarCache::instance().load_wheel(disc_root, info.tyre_media, true, tyre, &disc_err)) {
        error = !err.empty() ? err : disc_err;
        return false;
      }
    }
  }
  if (tyre_textures.textures.empty()) {
    if (info.tyre_texture_media == info.tyre_media && !tyre.textures.empty()) {
      tyre_textures = tyre;
    } else if (!cached_read_shiftbake(bake_dir,
                                      std::filesystem::path("wheels") / (info.tyre_texture_media + ".shiftbake"),
                                      tyre_textures, err) &&
               !cached_read_shiftbake(
                   bake_dir, std::filesystem::path("wheels") / (std::string(cars::kTyreTextures) + ".shiftbake"),
                   tyre_textures, err)) {
      std::string disc_err;
      const bool ok_own = !disc_root.empty() && Fh1DiscCarCache::instance().load_wheel(
                                                    disc_root, info.tyre_texture_media, true, tyre_textures, &disc_err);
      const bool ok_shared =
          ok_own || (!disc_root.empty() && Fh1DiscCarCache::instance().load_wheel(disc_root, cars::kTyreTextures, true,
                                                                                  tyre_textures, &disc_err));
      if (!ok_shared) {
        error = !err.empty() ? err : disc_err;
        return false;
      }
    }
  }
  if (shared.textures.empty()) {
    if (!cached_read_shiftbake(bake_dir, "shared.shiftbake", shared, err)) {
      std::string disc_err;
      if (disc_root.empty() || !Fh1DiscCarCache::instance().load_shared(disc_root, shared, &disc_err)) {
        error = !err.empty() ? err : disc_err;
        return false;
      }
    }
  }
  return true;
}

}  // namespace

bool Showroom::load(const std::filesystem::path& bake_dir, const std::string& car, const ShowroomOptions& options,
                    std::string& error) {
  car_ = {};
  wheel_ = {};
  tyre_ = {};
  tyre_textures_ = {};
  options_ = options;
  const std::filesystem::path disc_root =
      !options_.game_root.empty() ? options_.game_root : Fh1DiscCarCache::instance().configured_game_root();
  if (options_.game_root.empty() && !disc_root.empty()) options_.game_root = disc_root;
  const std::filesystem::path shared_key = !bake_dir.empty() ? bake_dir : disc_root;
  if (shared_bake_dir_ != shared_key) {
    shared_ = {};
    shader_settings_ = {};
    shared_bake_dir_.clear();
  }
  ensure_shared_shader_settings(disc_root, shader_settings_);
  reset_car_load_state();

  std::string err;
  const std::string car_name = lower_ascii(car);
  const bool loaded_bake =
      try_read_shiftbake(bake_dir, std::filesystem::path("cars") / (car_name + ".shiftbake"), car_, err);
  const bool bake_id_mismatch = loaded_bake && options_.car_id > 0 && car_.car.car_id > 0 &&
                                car_.car.car_id != options_.car_id && !disc_root.empty();
  if (!loaded_bake || bake_id_mismatch) {
    std::string disc_err;
    if (disc_root.empty() ||
        !Fh1DiscCarCache::instance().load_car(disc_root, car_name, options_.car_id, car_, &disc_err)) {
      if (!loaded_bake) {
        error = car_name + ": " + (!err.empty() ? err : (!disc_err.empty() ? disc_err : "not found"));
        return false;
      }
    }
  }

  bake::CarInfo& info = car_.car;
  select_car_colour_option(info, options_, notes_);
  const cars::VisualSetup& vis = options_.visual;
  const std::array<int64_t, 2> stock_rim_in = {
      (vis.active && vis.stock_rim_inches[0] > 0) ? vis.stock_rim_inches[0] : info.rim_inches[0],
      (vis.active && vis.stock_rim_inches[1] > 0) ? vis.stock_rim_inches[1] : info.rim_inches[1]};
  const std::array<int64_t, 2> stock_width_mm = {
      (vis.active && vis.stock_tyre_width_mm[0] > 0) ? vis.stock_tyre_width_mm[0] : info.tyre_width_mm[0],
      (vis.active && vis.stock_tyre_width_mm[1] > 0) ? vis.stock_tyre_width_mm[1] : info.tyre_width_mm[1]};
  const std::array<int64_t, 2> stock_aspect = {
      (vis.active && vis.stock_tyre_aspect[0] > 0) ? vis.stock_tyre_aspect[0] : info.tyre_aspect[0],
      (vis.active && vis.stock_tyre_aspect[1] > 0) ? vis.stock_tyre_aspect[1] : info.tyre_aspect[1]};
  apply_visual_setup_overrides(info, vis, stock_rim_in, stock_width_mm, stock_aspect);
  resolve_tyre_media_selection(bake_dir, disc_root, vis, info, tyre_, tyre_textures_);
  if (!load_wheel_tyre_shared_packs(bake_dir, disc_root, info, wheel_, tyre_, tyre_textures_, shared_, error)) {
    return false;
  }
  shared_bake_dir_ = shared_key;
  extract_stock_rim_rgb(wheel_, stock_rim_rgb_, has_stock_rim_rgb_);
  load_disc_car_extras(disc_root, info, guest_, shader_settings_, car_, car_shader_overrides_, driver_hands_offset_,
                       driver_hands_scale_, car_attribs_wheel_pos_, car_attribs_wheel_rot_rad_,
                       cockpit_wheel_pos_offset_, cockpit_wheel_rot_offset_rad_, gauge_calibration_);

  const CarAnimEventsFlags anim_flags = load_cached_car_anim_events(disc_root, info.media_name);
  std::array<bake::Model, 2> upg_rotor, upg_caliper;
  std::array<bool, 2> has_upg_rotor{false, false}, has_upg_caliper{false, false};
  if (vis.active && !options_.game_root.empty()) {
    for (int a = 0; a < 2; ++a) {
      if (vis.brakes[size_t(a)].level >= 1 && vis.brakes[size_t(a)].size_in > 0) {
        has_upg_rotor[size_t(a)] =
            cars::load_brake_model(options_.game_root, vis.brakes[size_t(a)].size_in, vis.brakes[size_t(a)].type_id,
                                   vis.brakes[size_t(a)].pistons, true, upg_rotor[size_t(a)], nullptr);
        has_upg_caliper[size_t(a)] =
            cars::load_brake_model(options_.game_root, vis.brakes[size_t(a)].size_in, vis.brakes[size_t(a)].type_id,
                                   vis.brakes[size_t(a)].pistons, false, upg_caliper[size_t(a)], nullptr);
      }
    }
  }
  return assemble_loaded_bakes(car_name, anim_flags.has_rear_wing, anim_flags.has_headlight, anim_flags.has_engine_vent,
                               upg_rotor, has_upg_rotor, upg_caliper, has_upg_caliper, stock_rim_in, stock_width_mm,
                               stock_aspect, error);
}

}  // namespace carview
