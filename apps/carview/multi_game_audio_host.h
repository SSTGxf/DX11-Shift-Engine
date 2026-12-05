// SDL3 live multi-title audio host for FH2, FM3, FH1, and FM4 (FH2-17, FH2-18,
// FM3-23, FM3-24). Discovers loose XMA (FM3/FM4) or MP3/radio bank (FH2/FH1)
// music from the layered VFS, lazily decodes tracks on the main thread, and
// feeds LiveMultiTitleMixer through a zero-allocation SDL3 playback callback.
#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace carview {

namespace detail {

inline std::string audio_host_lower_ascii(std::string_view s) {
  std::string out(s);
  for (char& c : out) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

inline bool audio_host_ends_with(std::string_view s, std::string_view suffix) {
  return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}

inline bool audio_host_is_all_digits(std::string_view s) {
  if (s.empty()) return false;
  for (char c : s) {
    if (!std::isdigit(static_cast<unsigned char>(c))) return false;
  }
  return true;
}

inline std::vector<std::string> audio_host_tokenize(std::string_view text) {
  std::vector<std::string> tokens;
  std::string cur;
  for (char raw_c : text) {
    const unsigned char uc = static_cast<unsigned char>(raw_c);
    if (std::isalnum(uc)) {
      cur.push_back(static_cast<char>(std::tolower(uc)));
    } else if (!cur.empty()) {
      if (cur.size() >= 2u) tokens.push_back(cur);
      cur.clear();
    }
  }
  if (cur.size() >= 2u) tokens.push_back(cur);
  return tokens;
}

struct Fh2EngineBankSignature {
  bool valid = false;
  bool is_traffic = false;
  int cylinders = 0;
  bool is_rotary = false;
  char aspiration = 'N';
  int variant_bonus = 0;
  std::string bank_code;
};

inline Fh2EngineBankSignature parse_fh2_engine_bank_signature(std::string_view low_vpath) {
  Fh2EngineBankSignature sig{};
  const size_t slash = low_vpath.find_last_of("/\\");
  std::string_view fname = (slash == std::string_view::npos) ? low_vpath : low_vpath.substr(slash + 1u);
  if (const size_t sep = fname.rfind("::"); sep != std::string_view::npos) {
    fname = fname.substr(sep + 2u);
  }

  sig.is_traffic = (fname.rfind("traffic_", 0) == 0u) ||
                   (low_vpath.find("/traffic/") != std::string_view::npos) ||
                   (low_vpath.find("\\traffic\\") != std::string_view::npos) ||
                   (low_vpath.find("_traffic_") != std::string_view::npos);

  std::string_view stem = fname;
  if (const size_t dot = stem.find_last_of('.'); dot != std::string_view::npos) {
    stem = stem.substr(0, dot);
  }

  std::string_view work = stem;
  if (work.rfind("traffic_", 0) == 0u) {
    work = work.substr(8u);
  }

  if (audio_host_ends_with(work, "_engamb")) {
    sig.variant_bonus = 45;
    work = work.substr(0, work.size() - 7u);
  } else if (audio_host_ends_with(work, "_exh")) {
    sig.variant_bonus = 40;
    work = work.substr(0, work.size() - 4u);
  } else if (audio_host_ends_with(work, "_int")) {
    sig.variant_bonus = 15;
    work = work.substr(0, work.size() - 4u);
  }

  // Parse ForzaTech engine signature prefix: <digits>[r]<n|t|s>[tier][_...]
  size_t pos = 0u;
  while (pos < work.size() && std::isdigit(static_cast<unsigned char>(work[pos]))) {
    ++pos;
  }
  if (pos >= 1u && pos <= 2u) {
    int cyl = 0;
    for (size_t i = 0u; i < pos; ++i) {
      cyl = cyl * 10 + (work[i] - '0');
    }
    bool rotary = false;
    size_t p = pos;
    if (p < work.size() && work[p] == 'r') {
      rotary = true;
      ++p;
    }
    if (cyl >= 1 && cyl <= 16 && p < work.size() &&
        (work[p] == 'n' || work[p] == 't' || work[p] == 's')) {
      const char asp = static_cast<char>(std::toupper(static_cast<unsigned char>(work[p])));
      ++p;
      size_t tier_digits = 0u;
      while (tier_digits < 2u && p < work.size() && std::isdigit(static_cast<unsigned char>(work[p]))) {
        ++p;
        ++tier_digits;
      }
      if (p == work.size() || work[p] == '_' || work[p] == '-') {
        sig.valid = true;
        sig.cylinders = cyl;
        sig.is_rotary = rotary;
        sig.aspiration = asp;
        if (p < work.size() && (work[p] == '_' || work[p] == '-')) {
          sig.bank_code = std::string(work.substr(p + 1u));
        }
        return sig;
      }
    }
  }

  sig.bank_code = std::string(work);
  return sig;
}

inline bool token_matches_car_triggers(const std::vector<std::string>& car_tokens,
                                       const char* const* triggers,
                                       size_t trigger_count) {
  for (const auto& tok : car_tokens) {
    for (size_t i = 0u; i < trigger_count; ++i) {
      const std::string_view trig(triggers[i]);
      if (tok == trig) return true;
      if (trig.size() >= 4u && tok.find(trig) != std::string::npos) return true;
    }
  }
  return false;
}

inline bool bank_code_matches_keywords(std::string_view bank_code,
                                       const std::vector<std::string>& bank_tokens,
                                       const char* const* keywords,
                                       size_t keyword_count) {
  for (size_t i = 0u; i < keyword_count; ++i) {
    const std::string_view kw(keywords[i]);
    if (kw.size() <= 2u) {
      for (const auto& bt : bank_tokens) {
        if (bt == kw) return true;
      }
      const size_t pos = bank_code.find(kw);
      if (pos != std::string_view::npos) {
        const bool left_ok = (pos == 0u) || !std::isalpha(static_cast<unsigned char>(bank_code[pos - 1u]));
        const bool right_ok = (pos + kw.size() == bank_code.size()) ||
                              !std::isalnum(static_cast<unsigned char>(bank_code[pos + kw.size()]));
        if (left_ok && right_ok) return true;
      }
    } else if (bank_code.find(kw) != std::string_view::npos) {
      return true;
    }
  }
  return false;
}

}  // namespace detail

inline int score_fh2_engine_bank_candidate(std::string_view candidate_vpath,
                                           std::string_view car_media_name,
                                           int cylinder_count,
                                           char aspiration_code,
                                           bool is_rotary) {
  const std::string low = detail::audio_host_lower_ascii(candidate_vpath);
  const auto sig = detail::parse_fh2_engine_bank_signature(low);
  const std::string low_car = detail::audio_host_lower_ascii(car_media_name);

  int score = 10;

  // Path & bank role scoring.
  if (low.find("/cars/engines/") != std::string::npos || low.find("cars/engines/") != std::string::npos) {
    score += 220;
  } else if (low.find("/cars/exhnoise/") != std::string::npos || low.find("cars/exhnoise/") != std::string::npos) {
    score += 140;
  } else if (low.find("/cars/") != std::string::npos || low.find("/engines/") != std::string::npos ||
             low.find("/vehicles/") != std::string::npos) {
    score += 25;
  }
  if (low.find("/superchargers/") != std::string::npos || low.find("/turbo/") != std::string::npos ||
      low.find("/gearbox/") != std::string::npos || low.find("/transmission/") != std::string::npos) {
    score -= 120;
  }

  // Prefer player _EngAmb (+45) and _Exh (+40) over _Int (+15), penalize Traffic_ (-400).
  score += sig.variant_bonus;
  if (sig.is_traffic && low_car.rfind("traffic", 0) != 0u) {
    score -= 400;
  }

  // Exact ForzaTech engine signature scoring (<Cyl>[R]<N|T|S>).
  char target_asp = static_cast<char>(std::toupper(static_cast<unsigned char>(aspiration_code)));
  if (target_asp != 'N' && target_asp != 'T' && target_asp != 'S') {
    target_asp = 'N';
  }
  if (cylinder_count > 0) {
    if (sig.valid) {
      if (sig.cylinders == cylinder_count && sig.is_rotary == is_rotary) {
        score += (sig.aspiration == target_asp) ? 600 : 220;
      } else {
        score -= 250;
      }
    } else {
      // Fallback for non-prefixed legacy banks (e.g. FM3/FM4/FH1 names with v8/v10/v12/i4/rotary).
      int inferred_cyl = 0;
      bool inferred_rotary = false;
      if (low.find("rotary") != std::string::npos) {
        inferred_rotary = true;
        inferred_cyl = 2;
      } else if (low.find("v12") != std::string::npos) {
        inferred_cyl = 12;
      } else if (low.find("v10") != std::string::npos) {
        inferred_cyl = 10;
      } else if (low.find("v8") != std::string::npos) {
        inferred_cyl = 8;
      } else if (low.find("v6") != std::string::npos || low.find("i6") != std::string::npos ||
                 low.find("flat6") != std::string::npos) {
        inferred_cyl = 6;
      } else if (low.find("i4") != std::string::npos || low.find("flat4") != std::string::npos) {
        inferred_cyl = 4;
      }
      if (inferred_cyl > 0) {
        if (inferred_cyl == cylinder_count && inferred_rotary == is_rotary) {
          score += 300;
        } else {
          score -= 150;
        }
      }
    }
  }

  // Legacy generic keyword boost for non-prefixed banks (does not bias between prefixed FH2 banks).
  if (!sig.valid) {
    static constexpr const char* kEngineKeywords[] = {
        "engine", "eng_", "exhaust", "car",  "veh",   "lmp",    "v8",    "v10",
        "v12",    "i4",   "i6",      "flat6", "muscle", "exotic", "race",
    };
    int kw_hits = 0;
    for (const char* kw : kEngineKeywords) {
      if (low.find(kw) != std::string::npos) ++kw_hits;
    }
    if (kw_hits > 0) {
      score += 140 + std::min(kw_hits - 1, 3) * 35;
    }
  }

  // Car / make / engine-code affinity bonus (+150..+350, plus +1000 for exact full media-name match).
  if (!low_car.empty()) {
    if (low_car.size() >= 4u && low.find(low_car) != std::string::npos) {
      score += 1000;
    }

    const auto car_tokens = detail::audio_host_tokenize(low_car);
    const std::string_view code_view = sig.bank_code;
    const auto bank_tokens = detail::audio_host_tokenize(code_view);
    int affinity = 0;

    for (const auto& tok : car_tokens) {
      if (tok == "car" || tok == "veh" || tok == "the" || tok == "forza") continue;
      if (detail::audio_host_is_all_digits(tok)) {
        if (tok.size() == 4u && low.find(tok) != std::string::npos) {
          score += 40;  // 4-digit model year match
        } else if (tok.size() == 3u && code_view.find(tok) != std::string_view::npos) {
          // 3-digit model number (e.g. 430, 458, 575, 250, 355, 360, 365, 599, 911).
          affinity = std::max(affinity, 300);
        }
        continue;
      }

      if (code_view == tok) {
        affinity = std::max(affinity, 350);
        continue;
      }

      bool exact_bank_tok = false;
      for (const auto& bt : bank_tokens) {
        if (bt == tok) {
          exact_bank_tok = true;
          break;
        }
      }
      if (exact_bank_tok) {
        affinity = std::max(affinity, 320);
        continue;
      }

      if (tok.size() >= 3u && code_view.find(tok) != std::string_view::npos) {
        affinity = std::max(affinity, 260);
      } else {
        // Reverse match: bank engine token inside a composite car token (e.g. "sti" in "imprezasti", "m5" in "e60m5").
        for (const auto& bt : bank_tokens) {
          if (bt.size() >= 3u && !detail::audio_host_is_all_digits(bt) &&
              bt != "v2" && bt != "v8" && bt != "v10" && bt != "v12" &&
              bt != "eng" && bt != "exh" && bt != "int" && bt != "amb" &&
              tok.find(bt) != std::string::npos) {
            affinity = std::max(affinity, 240);
          }
        }
      }
    }

    // Marque & engine-family affinity (+180) when exact model code is not shared verbatim
    // (e.g. FER_Enzo_02 -> 12N2_F365_Exh.fsb, MAZ_RX7_97 -> 2RN3_FBRX7_EngAmb.fsb).
    struct MarqueAffinityRule {
      const char* const* car_triggers;
      size_t car_count;
      const char* const* bank_keywords;
      size_t bank_count;
    };

    static constexpr const char* kCarFer[] = {
        "fer", "ferrari", "f40", "f50", "enzo", "430", "458", "575", "250",
        "355", "360", "365", "599", "f12", "scud", "italia", "laferrari", "testarossa",
    };
    static constexpr const char* kBankFer[] = {
        "fer", "f365", "f40", "f50", "f12", "enzo", "430", "458", "575", "250",
        "355", "360", "599", "scud", "italia", "modena", "maranello", "laferrari", "dino",
    };

    static constexpr const char* kCarLam[] = {
        "lam", "lamborghini", "gallardo", "huracan", "countach", "diablo",
        "murcielago", "aventador", "veneno", "miura",
    };
    static constexpr const char* kBankLam[] = {
        "lambo", "gallardo", "huracan", "countach", "diablo", "murc", "avent", "miura", "veneno",
    };

    static constexpr const char* kCarHonda[] = {
        "hon", "honda", "acu", "acura", "integra", "civic", "s2000", "nsx", "rsx", "crx", "prelude",
    };
    static constexpr const char* kBankHonda[] = {
        "honda", "acura", "nsx", "integra", "civic", "s2000", "k20", "b18", "b16", "f20", "vtec", "rsx",
    };

    static constexpr const char* kCarToyota[] = {
        "toy", "toyota", "lex", "lexus", "supra", "celica", "mr2", "ae86", "gt86", "lfa", "isf", "2zz", "2jz",
    };
    static constexpr const char* kBankToyota[] = {
        "toyota", "lexus", "supra", "2jz", "2zz", "4age", "3sgte", "1jz", "lfa", "isf", "celica", "mr2",
    };

    static constexpr const char* kCarNissan[] = {
        "nis", "nissan", "inf", "dat", "gtr", "skyline", "silvia", "350z", "370z", "240sx", "fairlady", "vq35",
    };
    static constexpr const char* kBankNissan[] = {
        "nissan", "gtr", "r32", "r33", "r34", "r35", "rb26", "sr20", "vq35", "vq37", "vr38", "350z", "370z", "skyline",
    };

    static constexpr const char* kCarMazda[] = {
        "maz", "mazda", "rx7", "rx8", "miata", "mx5", "cosmo", "rotary",
    };
    static constexpr const char* kBankMazda[] = {
        "mazda", "rx7", "rx8", "fbrx7", "fcrx7", "fdrx7", "13b", "20b", "26b", "rotary", "miata", "mx5",
    };

    static constexpr const char* kCarSubaru[] = {
        "sub", "subaru", "impreza", "wrx", "sti", "brz", "legacy",
    };
    static constexpr const char* kBankSubaru[] = {
        "subaru", "sti", "wrx", "impreza", "ej20", "ej25", "boxer", "brz",
    };

    static constexpr const char* kCarMitsu[] = {
        "mit", "mitsubishi", "evo", "lancer", "eclipse", "3000gt",
    };
    static constexpr const char* kBankMitsu[] = {
        "mitsu", "evo", "lancer", "4g63", "eclipse",
    };

    static constexpr const char* kCarBmw[] = {
        "bmw", "m1", "m3", "m4", "m5", "m6", "z4", "e30", "e36", "e46", "e60", "e92",
    };
    static constexpr const char* kBankBmw[] = {
        "bmw", "e60m5", "e46", "e92", "e36", "e30", "m3", "m5", "m6", "s54", "s65", "s85", "n54", "n55",
    };

    static constexpr const char* kCarAudi[] = {
        "aud", "audi", "r8", "rs4", "rs5", "rs6", "s4", "quattro", "ttrs",
    };
    static constexpr const char* kBankAudi[] = {
        "audi", "r8", "rs4", "rs5", "rs6", "s4v8", "quattro", "ttrs",
    };

    static constexpr const char* kCarPorsche[] = {
        "por", "porsche", "ruf", "911", "gt2", "gt3", "carrera", "cayman", "boxster", "918", "959",
    };
    static constexpr const char* kBankPorsche[] = {
        "porsche", "ruf", "911", "gt2", "gt3", "carrera", "cayman", "boxster", "918", "959", "flat6",
    };

    static constexpr const char* kCarMerc[] = {
        "mer", "merc", "mercedes", "amg", "sls", "slr", "c63", "e63", "clk", "190e",
    };
    static constexpr const char* kBankMerc[] = {
        "merc", "amg", "sls", "slr", "c63", "e63", "clk", "m156", "m159", "190e",
    };

    static constexpr const char* kCarAston[] = {
        "ast", "aston", "db5", "db7", "db9", "dbs", "vantage", "vanquish", "one77",
    };
    static constexpr const char* kBankAston[] = {
        "aston", "db5", "db7", "db9", "dbs", "vantage", "vanquish", "one77",
    };

    static constexpr const char* kCarAlfa[] = {
        "alf", "alfa", "gtv", "gtv6", "8c", "4c", "giulia", "montreal", "stradale",
    };
    static constexpr const char* kBankAlfa[] = {
        "alfa", "gtv6", "8c", "4c", "giulia", "busso", "montreal",
    };

    static constexpr const char* kCarDodge[] = {
        "dod", "dodge", "srt", "srt8", "viper", "charger", "challenger", "hemi", "cuda",
    };
    static constexpr const char* kBankDodge[] = {
        "dodge", "srt8", "srt", "viper", "vipergts", "charger", "challenger", "hemi", "cuda",
    };

    static constexpr const char* kCarFord[] = {
        "for", "ford", "she", "shelby", "mustang", "gt500", "cobra", "focus", "fiesta", "escort", "rs200", "fordgt",
    };
    static constexpr const char* kBankFord[] = {
        "ford", "shelby", "mustang", "gt500", "gt40", "cobra", "coyote", "focus", "fiesta", "escort", "cosworth", "rs200",
    };

    static constexpr const char* kCarChev[] = {
        "che", "chev", "chevrolet", "corvette", "camaro", "chevelle", "ls1", "ls2", "ls3", "ls7", "ls9", "z06", "zr1",
    };
    static constexpr const char* kBankChev[] = {
        "chev", "corvette", "camaro", "vette", "ls1", "ls2", "ls3", "ls7", "ls9", "lt1", "lt4", "z06", "zr1", "sbc",
    };

    static constexpr const char* kCarMclaren[] = {
        "mcl", "mclaren", "p1", "mp4", "12c", "650s",
    };
    static constexpr const char* kBankMclaren[] = {
        "mclaren", "mp4", "12c", "650s",
    };

    static constexpr MarqueAffinityRule kMarqueRules[] = {
        {kCarFer, sizeof(kCarFer) / sizeof(kCarFer[0]), kBankFer, sizeof(kBankFer) / sizeof(kBankFer[0])},
        {kCarLam, sizeof(kCarLam) / sizeof(kCarLam[0]), kBankLam, sizeof(kBankLam) / sizeof(kBankLam[0])},
        {kCarHonda, sizeof(kCarHonda) / sizeof(kCarHonda[0]), kBankHonda, sizeof(kBankHonda) / sizeof(kBankHonda[0])},
        {kCarToyota, sizeof(kCarToyota) / sizeof(kCarToyota[0]), kBankToyota, sizeof(kBankToyota) / sizeof(kBankToyota[0])},
        {kCarNissan, sizeof(kCarNissan) / sizeof(kCarNissan[0]), kBankNissan, sizeof(kBankNissan) / sizeof(kBankNissan[0])},
        {kCarMazda, sizeof(kCarMazda) / sizeof(kCarMazda[0]), kBankMazda, sizeof(kBankMazda) / sizeof(kBankMazda[0])},
        {kCarSubaru, sizeof(kCarSubaru) / sizeof(kCarSubaru[0]), kBankSubaru, sizeof(kBankSubaru) / sizeof(kBankSubaru[0])},
        {kCarMitsu, sizeof(kCarMitsu) / sizeof(kCarMitsu[0]), kBankMitsu, sizeof(kBankMitsu) / sizeof(kBankMitsu[0])},
        {kCarBmw, sizeof(kCarBmw) / sizeof(kCarBmw[0]), kBankBmw, sizeof(kBankBmw) / sizeof(kBankBmw[0])},
        {kCarAudi, sizeof(kCarAudi) / sizeof(kCarAudi[0]), kBankAudi, sizeof(kBankAudi) / sizeof(kBankAudi[0])},
        {kCarPorsche, sizeof(kCarPorsche) / sizeof(kCarPorsche[0]), kBankPorsche, sizeof(kBankPorsche) / sizeof(kBankPorsche[0])},
        {kCarMerc, sizeof(kCarMerc) / sizeof(kCarMerc[0]), kBankMerc, sizeof(kBankMerc) / sizeof(kBankMerc[0])},
        {kCarAston, sizeof(kCarAston) / sizeof(kCarAston[0]), kBankAston, sizeof(kBankAston) / sizeof(kBankAston[0])},
        {kCarAlfa, sizeof(kCarAlfa) / sizeof(kCarAlfa[0]), kBankAlfa, sizeof(kBankAlfa) / sizeof(kBankAlfa[0])},
        {kCarDodge, sizeof(kCarDodge) / sizeof(kCarDodge[0]), kBankDodge, sizeof(kBankDodge) / sizeof(kBankDodge[0])},
        {kCarFord, sizeof(kCarFord) / sizeof(kCarFord[0]), kBankFord, sizeof(kBankFord) / sizeof(kBankFord[0])},
        {kCarChev, sizeof(kCarChev) / sizeof(kCarChev[0]), kBankChev, sizeof(kBankChev) / sizeof(kBankChev[0])},
        {kCarMclaren, sizeof(kCarMclaren) / sizeof(kCarMclaren[0]), kBankMclaren, sizeof(kBankMclaren) / sizeof(kBankMclaren[0])},
    };

    for (const auto& rule : kMarqueRules) {
      if (detail::token_matches_car_triggers(car_tokens, rule.car_triggers, rule.car_count) &&
          detail::bank_code_matches_keywords(code_view, bank_tokens, rule.bank_keywords, rule.bank_count)) {
        affinity = std::max(affinity, 180);
        break;
      }
    }

    score += affinity;
  }

  return score;
}

}  // namespace carview

#if !defined(CARVIEW_AUDIO_HOST_SCORING_ONLY) && __has_include(<SDL3/SDL.h>) && __has_include("shift/vfs/vfs.h")

#include <SDL3/SDL.h>

#include <filesystem>
#include <memory>
#include <span>

#include "audio/fsb4.h"
#include "audio/live_multi_title_mixer.h"
#include "audio/multi_title_audio.h"
#include "shift/vfs/vfs.h"

namespace carview {

class MultiGameAudioHost {
 public:
  static constexpr int kSampleRate = 48000;

  MultiGameAudioHost() = default;
  ~MultiGameAudioHost();

  MultiGameAudioHost(const MultiGameAudioHost&) = delete;
  MultiGameAudioHost& operator=(const MultiGameAudioHost&) = delete;

  bool init(const shift::vfs::VirtualFileSystem& vfs,
            std::string_view game_id,
            bool start_muted,
            bool headless,
            std::string* error = nullptr);

  void update(const audio::LiveAudioTelemetry& tel, float dt);

  bool load_car_engine_bank(std::string_view car_media_name, double redline_rpm = 7500.0,
                            int cylinder_count = 0, char aspiration_code = 'N', bool is_rotary = false);
  bool using_real_xma_engine() const;
  std::string active_engine_bank_name() const;
  size_t loaded_engine_loops() const;
  bool render_wav_capture(const std::filesystem::path& wav_path,
                          std::span<const audio::LiveAudioTelemetry> frames,
                          double frame_dt_s,
                          audio::MultiTitleAudioStats* out_stats = nullptr,
                          std::string* error = nullptr);

  void next_station();
  void prev_station();
  void next_track();
  void prev_track();
  void toggle_mute();

  bool muted() const;
  bool device_active() const;
  std::string now_playing_label() const;
  std::string active_vo_subtitle() const;
  size_t discovered_track_count() const;

  audio::LiveMultiTitleMixer& mixer() { return mixer_; }
  const audio::LiveMultiTitleMixer& mixer() const { return mixer_; }
  audio::MultiTitleVoDirector& vo_director() { return vo_director_; }
  const audio::AudioTitleProfile& profile() const { return profile_; }

  void shutdown();

 private:
  enum class TrackFormat : uint8_t {
    kNone = 0,
    kLooseXma,
    kMp3,
    kFsb4Subsound,
    kBankMetadata,
  };

  struct DiscoveredTrack {
    audio::MusicTrackEntry meta;
    TrackFormat format = TrackFormat::kNone;
    int fsb_subsound_index = -1;
    bool decode_attempted = false;
    std::shared_ptr<const std::vector<float>> decoded_pcm;
    int decoded_rate = kSampleRate;
  };

  static void SDLCALL sdl_audio_callback(void* userdata,
                                         SDL_AudioStream* stream,
                                         int additional_amount,
                                         int total_amount);

  void discover_music_tracks(const shift::vfs::VirtualFileSystem& vfs);
  void activate_track(size_t index);
  void ensure_track_decoded(DiscoveredTrack& track);
  bool ensure_radio_fsb_headers_loaded(std::string_view fsb_vpath);
  void enqueue_station_switch_vo(std::string_view station);

  audio::AudioTitleProfile profile_{};
  audio::LiveMultiTitleMixer mixer_;
  audio::MultiTitleMusicDirector music_director_;
  audio::MultiTitleVoDirector vo_director_;

  const shift::vfs::VirtualFileSystem* vfs_ = nullptr;
  SDL_AudioStream* stream_ = nullptr;
  bool sdl_audio_inited_by_us_ = false;
  bool device_active_ = false;
  bool headless_ = true;

  std::vector<DiscoveredTrack> tracks_;
  std::vector<std::string> stations_;
  size_t current_track_index_ = 0;
  size_t current_station_index_ = 0;

  int prev_gear_ = 1;
  double prev_collision_ = 0.0;
  std::string last_vo_cue_id_;

  std::shared_ptr<const audio::EngineSampleBank> engine_bank_;
  size_t loaded_engine_loops_ = 0;

  // Lazily parsed FH2 radio_music.fsb header index + radio_vo_en.lst DJ stingers.
  std::string cached_radio_fsb_vpath_;
  uint64_t cached_radio_fsb_size_ = 0;
  std::vector<audio::FsbSample> cached_radio_fsb_samples_;
  bool radio_fsb_headers_loaded_ = false;
  std::vector<audio::Fh2RadioLstEntry> radio_vo_cues_;
  size_t radio_vo_rr_cursor_ = 0;
};

}  // namespace carview

#endif  // !CARVIEW_AUDIO_HOST_SCORING_ONLY && SDL3 && shift_vfs
