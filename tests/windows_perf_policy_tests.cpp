#include "windows_perf_policy.h"

#include <cmath>
#include <cstdio>

namespace {

int g_failures = 0;

void check(bool ok, const char* expr, int line) {
  if (!ok) {
    std::fprintf(stderr, "FAIL line %d: %s\n", line, expr);
    ++g_failures;
  }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

bool near(double a, double b, double eps = 1e-6) {
  return std::fabs(a - b) <= eps;
}

void test_vsync_and_pacer_policy() {
  using namespace carview::modern;
  const uint32_t all = vsync_bit(VSync::kFifo) | vsync_bit(VSync::kMailbox) | vsync_bit(VSync::kImmediate);
  const uint32_t fifo_only = vsync_bit(VSync::kFifo);

  // Windows/Android tear-free Mailbox promotion when FIFO is requested and Mailbox exists.
  CHECK(choose_present_vsync(VSync::kFifo, all, true) == VSync::kMailbox);
  CHECK(choose_present_vsync(VSync::kFifo, fifo_only, true) == VSync::kFifo);
  CHECK(choose_present_vsync(VSync::kFifo, all, false) == VSync::kFifo);
  CHECK(choose_present_vsync(VSync::kImmediate, all, true) == VSync::kImmediate);
  CHECK(choose_present_vsync(VSync::kMailbox, all, true) == VSync::kMailbox);

  // Promoted FIFO->Mailbox must lock FramePacer to display_hz (or lower fps_cap), never faster.
  CHECK(near(effective_frame_pacer_interval(0, 120.0, VSync::kFifo, VSync::kMailbox), 1.0 / 120.0));
  CHECK(near(effective_frame_pacer_interval(240, 120.0, VSync::kFifo, VSync::kMailbox), 1.0 / 120.0));
  CHECK(near(effective_frame_pacer_interval(120, 120.0, VSync::kFifo, VSync::kMailbox), 1.0 / 120.0));
  CHECK(near(effective_frame_pacer_interval(60, 120.0, VSync::kFifo, VSync::kMailbox), 1.0 / 60.0));

  // Unpromoted Immediate/Mailbox respects fps_cap directly.
  CHECK(near(effective_frame_pacer_interval(240, 120.0, VSync::kImmediate, VSync::kImmediate), 1.0 / 240.0));

  // FramePacer must NOT skip when promoted to Mailbox (otherwise frames run uncapped).
  CHECK(!should_skip_cpu_pacer(VSync::kMailbox, 0, 120, false));
  CHECK(!should_skip_cpu_pacer(VSync::kMailbox, 120, 120, false));
  CHECK(should_skip_cpu_pacer(VSync::kFifo, 0, 120, false));
  CHECK(should_skip_cpu_pacer(VSync::kFifo, 120, 120, false));
  CHECK(!should_skip_cpu_pacer(VSync::kFifo, 60, 120, false));
}

void test_max_lod_world_radii() {
  using namespace carview::modern;
  GraphicsSettings g{};
  WorldLodInputs in{};

  // Default (max_lod OFF): preserves standard desktop radii and inner caps.
  g.max_lod = false;
  const WorldLodRadii def = compute_world_lod_radii(g, in);
  CHECK(def.radius <= 1400.0);
  CHECK(def.far_radius <= 5200.0);
  CHECK(def.far_inner <= 280.0);
  CHECK(def.far_inner_uberlod <= 720.0);
  CHECK(def.eff_lod0 < def.prop_radius);

  // max_lod ON (desktop): forces full-detail near terrain + full-basin MIDDIST hills/mountains.
  g.max_lod = true;
  const WorldLodRadii max_r = compute_world_lod_radii(g, in);
  CHECK(max_r.radius >= 2400.0);
  CHECK(max_r.far_radius == 16000.0);
  CHECK(max_r.uberlod_radius == 16000.0);
  CHECK(max_r.far_inner > 280.0);
  CHECK(max_r.far_inner_uberlod > 720.0);
  CHECK(max_r.prop_radius >= 1200.0);
  CHECK(max_r.tree_radius >= 4000.0);
  CHECK(near(max_r.eff_lod0, max_r.prop_radius));

  // max_lod ON (Android): scales aggressively while keeping mobile RAM headroom.
  in.is_android = true;
  const WorldLodRadii max_and = compute_world_lod_radii(g, in);
  CHECK(max_and.radius >= 1400.0 && max_and.radius <= 1600.0);
  CHECK(max_and.far_radius >= 12000.0);
  CHECK(near(max_and.eff_lod0, max_and.prop_radius));
}

}  // namespace

int main() {
  test_vsync_and_pacer_policy();
  test_max_lod_world_radii();
  if (g_failures) {
    std::printf("%d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("windows_perf_policy_tests: ok\n");
  return 0;
}
