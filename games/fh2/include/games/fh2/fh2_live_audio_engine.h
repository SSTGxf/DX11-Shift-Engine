// Unified real-time Forza Horizon 2 (4D530AA4) audio engine backed by Shift's
// shared libs/audio stack (AudioEngine, EnginePlayer + 5.1 Focus DSP, SfxEngine
// FEV1/FSB4 banks, Anthem Southern Europe reverb/ambience, and stateful
// HomeTheater mastering contour).
//
// Used identically by both the live SDL3 audio callback and deterministic
// headless/FTUE captures via the lock-free PCM tap so P6 parity scores the
// exact stereo PCM sent to the speakers.
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "audio/audio_engine.h"
#include "audio/bake.h"
#include "audio/live_multi_title_mixer.h"
#include "audio/world_acoustics.h"
#include "drive/vehicle.h"
#include "games/fh2/fh2_profile_export.h"

namespace shift::games::fh2 {

enum class Fh2FreeroamStinger : uint8_t {
  kNone = 0,
  kBoardSmash = 1,
  kSpeedTrapFlash = 2,
  kSpeedTrapPb = 3,
  kPerkUnlock = 4,
  kFastTravel = 5,
  kRewindTapeStart = 6,
  kSpeedZoneEnter = 7,
  kH2hStart = 8,
  kH2hVictory = 9,
  kH2hDefeat = 10,
};

struct Fh2RaceStingerRtState {
  uint32_t seen_seq = 0u;
  double t = 10.0;
  double phase = 0.0;
  double hi_phase = 0.0;
  bool is_go = false;
  uint32_t sub_rng = 0x9E3779B9u;
  double sub_lp1 = 0.0;
  double sub_lp2 = 0.0;
  double sub_hp = 0.0;
  double sub_prev = 0.0;
};

struct Fh2FreeroamStingerRtState {
  uint32_t seen_seq = 0u;
  uint8_t active_kind = 0u;
  double t = 10.0;
  double phase1 = 0.0;
  double phase2 = 0.0;
  uint32_t rng = 0x51A7BEEFu;
  double lp = 0.0;
};

struct Fh2MenuAudioRtState {
  double lpf_l = 0.0;
  double lpf_r = 0.0;
  uint32_t rng = 0x4D454E55u;
  double sub_lp1 = 0.0;
  double sub_lp2 = 0.0;
  double sub_hp = 0.0;
  double sub_prev = 0.0;
};

// Stateful real-time implementation of the Xbox 360 HomeTheater mastering
// contour (38 Hz 1st-order HPF + 68 Hz +3.2 dB Q=1.2 peak + 500 Hz -1.7 dB
// Q=1.0 scoop). Zero allocations; runs sample-by-sample in RT audio blocks.
class Fh2MasterContourFilter {
 public:
  explicit Fh2MasterContourFilter(int sample_rate = 48000);
  void configure(int sample_rate);
  void reset() { st_ = State{}; }
  void process_interleaved(float* stereo, size_t frames);

 private:
  struct State {
    double hpx[2] = {}, hpy[2] = {};
    double s1x1[2] = {}, s1x2[2] = {}, s1y1[2] = {}, s1y2[2] = {};
    double s2x1[2] = {}, s2x2[2] = {}, s2y1[2] = {}, s2y2[2] = {};
  };
  double hp_a_ = 0.0;
  std::array<double, 5> eq1_{};
  std::array<double, 5> eq2_{};
  State st_{};
};

class Fh2LiveAudioEngine {
 public:
  static constexpr int kSampleRate = 48000;
  static constexpr double kEngineMaster = 0.60;
  static constexpr int kPrerollFrames = 1440;  // ~30.0 ms @ 48 kHz

  Fh2LiveAudioEngine();
  ~Fh2LiveAudioEngine();

  Fh2LiveAudioEngine(const Fh2LiveAudioEngine&) = delete;
  Fh2LiveAudioEngine& operator=(const Fh2LiveAudioEngine&) = delete;

  // Initializes the full FH2 retail audio stack for `car_media`.
  // Set `wait_for_sfx_decode = true` for deterministic headless captures.
  bool open(const std::filesystem::path& disc_root, const std::filesystem::path& cache_dir,
            const std::string& car_media, const Fh2ActiveCarUpgrades& upgrades, double idle_rpm, double redline_rpm,
            const drive::Vec3& spawn_pos, bool wait_for_sfx_decode, std::string* note = nullptr);

  // Hot-swaps the active engine sound bank when switching cars in gameplay/garage.
  bool swap_car(const std::string& car_media, const Fh2ActiveCarUpgrades& upgrades, double idle_rpm, double redline_rpm,
                std::string* note = nullptr);

  // Main-thread lock-free telemetry push from either full drive::Vehicle or LiveAudioTelemetry.
  void push_vehicle(const drive::Vehicle& vehicle);
  void push_telemetry(const audio::LiveAudioTelemetry& tel, const drive::Vec3& pos, float heading_rad,
                      double idle_rpm = 850.0);

  void set_muted(bool muted);
  bool muted() const { return muted_.load(std::memory_order_acquire); }
  bool active() const { return active_.load(std::memory_order_acquire); }
  std::string active_car_media() const;

  // Attaches a pre-decoded stereo radio music PCM buffer for live mixing
  // (hazard-slot handoff, zero RT allocations).
  void set_music_pcm(std::shared_ptr<const std::vector<float>> stereo_pcm, int src_rate);
  void set_master_gain(float gain);
  float master_gain() const { return master_gain_.load(std::memory_order_relaxed); }
  void set_engine_gain(float gain);
  float engine_gain() const { return engine_gain_.load(std::memory_order_relaxed); }
  void set_sfx_gain(float gain);
  float sfx_gain() const { return sfx_gain_.load(std::memory_order_relaxed); }
  void set_music_gain(float gain);
  void set_music_duck_gain(float duck_gain);
  void set_race_audio_state(int mode, int countdown_stage);
  void set_menu_audio_mode(int mode);
  void set_rewind_audio_mode(int mode);
  void trigger_freeroam_stinger(Fh2FreeroamStinger kind);
  void set_fmv_audio(audio::AudioEngine::FmvAudioFn fn, void* ctx);

  // Pre-allocates a lock-free PCM tap buffer before playback begins so
  // `render_stereo_block` records the exact live speaker output with zero locks
  // or heap allocations on the RT callback.
  void enable_pcm_tap(const std::filesystem::path& wav_path, double max_seconds = 60.0, bool include_preroll = false);
  bool pcm_tap_enabled() const { return tap_enabled_.load(std::memory_order_acquire); }
  size_t pcm_tap_frames_recorded() const { return tap_write_frames_.load(std::memory_order_acquire); }
  bool flush_pcm_tap(std::string* summary = nullptr);

  // Real-time, zero-allocation stereo float32 block renderer called directly by
  // SDL3's audio callback and by deterministic headless/FTUE loops.
  void render_stereo_block(float* out_interleaved, size_t frames);

  void shutdown();

 private:
  struct MusicSlot {
    std::shared_ptr<const std::vector<float>> owner;
    const float* data = nullptr;
    size_t frames = 0;
    int src_rate = kSampleRate;
  };
  static constexpr size_t kMusicSlots = 8u;

  void load_anthem_acoustics(const std::filesystem::path& disc_root, const std::filesystem::path& cache_dir,
                             const drive::Vec3& spawn_pos);
  bool load_engine_player(const std::string& car_media, const Fh2ActiveCarUpgrades& upgrades, double idle_rpm,
                          double redline_rpm, std::string* note);
  audio::EnginePlayer::Update build_engine_update(const drive::Vehicle& v) const;
  audio::VehicleAudioState build_vehicle_state(const drive::Vehicle& v, const audio::EnginePlayer::Update& u) const;
  void mix_quad_ambience(float* out_interleaved, size_t frames);
  void mix_radio_music(float* out_interleaved, size_t frames);
  void mix_race_pack_and_stinger(float* out_interleaved, size_t frames);
  void record_tap_frames(const float* stereo, size_t frames);

  audio::AudioEngine engine_{kSampleRate};
  audio::WorldAcousticsData acoustics_{};
  std::filesystem::path disc_root_;
  std::filesystem::path cache_dir_;
  std::shared_ptr<audio::BakedSound> baked_;
  Fh2ActiveCarUpgrades upgrades_{};
  audio::EnginePlayer* engine_ptr_ = nullptr;
  Fh2MasterContourFilter contour_{kSampleRate};

  std::mutex control_mu_;
  std::string active_car_media_;
  int prev_gear_ = 1;
  std::atomic<bool> active_{false};
  std::atomic<bool> muted_{false};
  std::atomic<float> last_speed_mph_{0.0f};
  std::atomic<float> master_gain_{1.0f};
  std::atomic<float> engine_gain_{1.0f};
  std::atomic<float> sfx_gain_{1.0f};
  std::atomic<float> music_gain_{0.35f};
  std::atomic<float> music_duck_gain_{1.0f};

  std::vector<float> quad_amb_stereo_;
  size_t quad_amb_cursor_ = 0u;

  std::array<MusicSlot, kMusicSlots> music_slots_{};
  std::atomic<int> active_music_slot_{-1};
  int next_music_slot_ = 0;
  int rt_music_slot_ = -1;
  double rt_music_cursor_ = 0.0;

  std::filesystem::path tap_wav_path_;
  std::vector<float> tap_pcm_;
  size_t tap_capacity_frames_ = 0u;
  std::atomic<size_t> tap_write_frames_{0u};
  std::atomic<bool> tap_enabled_{false};
  bool tap_trim_preroll_ = false;

  std::atomic<int> race_audio_mode_{0};
  std::atomic<uint32_t> stinger_seq_{0u};
  std::atomic<bool> stinger_is_go_{false};
  std::atomic<float> rt_load_norm_{0.0f};
  int last_countdown_stage_ = 0;
  Fh2RaceStingerRtState rt_race_st_{};
  std::atomic<uint32_t> freeroam_stinger_seq_{0u};
  std::atomic<uint8_t> freeroam_stinger_kind_{0u};
  Fh2FreeroamStingerRtState rt_freeroam_st_{};
  std::atomic<int> menu_audio_mode_{0};
  Fh2MenuAudioRtState rt_menu_st_{};
  std::atomic<int> rewind_audio_mode_{0};
  Fh2MenuAudioRtState rt_rewind_st_{};
};

bool write_fh2_pcm16_stereo_wav(const std::filesystem::path& path, int rate, const float* stereo, size_t frames);

}  // namespace shift::games::fh2
