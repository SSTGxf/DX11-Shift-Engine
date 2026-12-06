// Lockstep retail Forza Horizon 2 (4D530AA4) audio render session backed by
// Shift's shared libs/audio stack (AudioEngine, EnginePlayer + 5.1 Focus DSP,
// SfxEngine FEV1/FSB4 banks, and Anthem Southern Europe acoustics/ambience).
#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "audio/audio_engine.h"
#include "audio/bake.h"
#include "audio/world_acoustics.h"
#include "drive/vehicle.h"
#include "games/fh2/fh2_profile_export.h"

namespace shift::games::fh2 {

class Fh2RetailAudioSession {
 public:
  static constexpr int kSampleRate = 48000;
  static constexpr double kEngineMaster = 0.60;
  // Exact Xbox 360 XAudio2 hardware preroll latency (~30.0 ms @ 48 kHz).
  static constexpr int kPrerollFrames = 1440;

  Fh2RetailAudioSession();
  ~Fh2RetailAudioSession();

  bool open(const std::filesystem::path& disc_root, const std::filesystem::path& cache_dir,
            const std::string& car_media, const Fh2ActiveCarUpgrades& upgrades, const drive::Vehicle& vehicle,
            std::string* note = nullptr);

  void step(const drive::Vehicle& vehicle, double dt_s);

  bool write_wav(const std::filesystem::path& wav_path, std::string* summary = nullptr) const;
  bool active() const { return active_; }

 private:
  void load_anthem_acoustics(const std::filesystem::path& disc_root, const std::filesystem::path& cache_dir,
                             const drive::Vec3& spawn_pos);
  audio::EnginePlayer::Update build_engine_update(const drive::Vehicle& v) const;
  audio::VehicleAudioState build_vehicle_state(const drive::Vehicle& v, const audio::EnginePlayer::Update& u) const;

  audio::AudioEngine engine_{kSampleRate};
  audio::WorldAcousticsData acoustics_{};
  std::shared_ptr<audio::BakedSound> baked_;
  Fh2ActiveCarUpgrades upgrades_{};
  audio::EnginePlayer* engine_ptr_ = nullptr;
  int prev_gear_ = 1;
  bool prev_shifting_ = false;
  bool active_ = false;
  std::vector<float> quad_amb_stereo_;  // 48 kHz stereo folded Anthem Rural Arid quad bed
  size_t quad_amb_cursor_ = 0u;
  std::vector<float> pcm_stereo_;
};

}  // namespace shift::games::fh2
