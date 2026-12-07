#include "rt_pipeline.h"

#ifdef SHIFT_ENABLE_RAY_TRACING

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "rt_scene.h"
#include "showroom.h"
#include "world_gpu.h"

namespace carview {

namespace {

bool invert_mat4(const float m[16], float out[16]) {
  float inv[16];
  inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] +
           m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
  inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] -
           m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
  inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] +
           m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
  inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] -
            m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
  inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] -
           m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
  inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] +
           m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
  inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] -
           m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
  inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] +
            m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
  inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] -
           m[13] * m[3] * m[6];
  inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] -
           m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
  inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] +
            m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
  inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] -
            m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
  inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] +
           m[9] * m[3] * m[6];
  inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] -
           m[8] * m[3] * m[6];
  inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] +
            m[8] * m[3] * m[5];
  inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] -
            m[8] * m[2] * m[5];
  const float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
  if (std::fabs(det) < 1e-12f) return false;
  const float inv_det = 1.0f / det;
  for (int i = 0; i < 16; ++i) out[i] = inv[i] * inv_det;
  return true;
}

void compute_barrier(VkCommandBuffer cmd) {
  VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
  mb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
  mb.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
  mb.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
  mb.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
  VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
  dep.memoryBarrierCount = 1;
  dep.pMemoryBarriers = &mb;
  vkCmdPipelineBarrier2(cmd, &dep);
}

void dispatch_compute(VkCommandBuffer cmd, VkPipelineLayout layout, VkPipeline pipe, uint32_t gx, uint32_t gy,
                      int32_t p0, int32_t p1 = 0) {
  const int32_t pc[4] = {p0, p1, 0, 0};
  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
  vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), pc);
  vkCmdDispatch(cmd, std::max(gx, 1u), std::max(gy, 1u), 1);
}

struct RtDescBindings {
  const VkWriteDescriptorSetAccelerationStructureKHR* as_write;
  const VkDescriptorBufferInfo* buffers[6];   // inst, geom, light, ubo, res_prev, res_curr
  const VkDescriptorImageInfo* samplers[3];   // env, depth, motion
  const VkDescriptorImageInfo* storage_imgs;  // 11 entries
};

void write_rt_descriptor_set(VkDevice device, VkDescriptorSet dst_set, const RtDescBindings& b,
                             const VkDescriptorImageInfo* bind15_img) {
  VkWriteDescriptorSet w[21]{};
  for (uint32_t i = 0; i < 21; ++i) {
    w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w[i].dstSet = dst_set;
    w[i].dstBinding = i;
    w[i].descriptorCount = 1;
  }
  w[0].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
  w[0].pNext = b.as_write;
  w[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  w[1].pBufferInfo = b.buffers[0];
  w[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  w[2].pBufferInfo = b.buffers[1];
  w[3].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  w[3].pBufferInfo = b.buffers[2];
  w[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  w[4].pBufferInfo = b.buffers[3];
  for (uint32_t i = 0; i < 3; ++i) {
    w[5 + i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    w[5 + i].pImageInfo = b.samplers[i];
  }
  for (uint32_t i = 0; i < 11; ++i) {
    w[8 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    w[8 + i].pImageInfo = (i == 7) ? bind15_img : &b.storage_imgs[i];
  }
  w[19].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  w[19].pBufferInfo = b.buffers[4];
  w[20].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  w[20].pBufferInfo = b.buffers[5];
  vkUpdateDescriptorSets(device, 21, w, 0, nullptr);
}

}  // namespace

void RtPipeline::fill_frame_ubo(const Showroom& host, const RtScene& scene, rt::RtMode mode, uint32_t width,
                                uint32_t height, uint32_t slot) {
  const auto& gfx = r_.graphics_settings();
  const float* active_vp =
      (mode == rt::RtMode::kPhotoModePt && r_.cam_vp_set_) ? r_.cam_vp_ : host.frame_.view_projection;

  const bool explicit_reset = r_.consume_photo_pt_reset();
  if (mode == rt::RtMode::kPhotoModePt) {
    bool cam_moved = explicit_reset || !have_last_vp_;
    if (!cam_moved) {
      float diff = 0.0f;
      for (int i = 0; i < 16; ++i) diff = std::max(diff, std::fabs(active_vp[i] - last_vp_[i]));
      if (diff > 1e-4f) cam_moved = true;
    }
    if (cam_moved) photo_accum_count_ = 0;
    photo_accum_count_ = std::min(photo_accum_count_ + 1u, 256u);
  } else {
    photo_accum_count_ = 0;
  }

  RtFrameUboGpu u{};
  std::memcpy(u.view_proj, active_vp, sizeof(u.view_proj));
  if (!invert_mat4(u.view_proj, u.inv_view_proj)) {
    std::memset(u.inv_view_proj, 0, sizeof(u.inv_view_proj));
    u.inv_view_proj[0] = u.inv_view_proj[5] = u.inv_view_proj[10] = u.inv_view_proj[15] = 1.0f;
  }
  std::memcpy(u.prev_view_proj, have_last_vp_ ? last_vp_ : u.view_proj, sizeof(u.prev_view_proj));
  std::memcpy(last_vp_, active_vp, sizeof(last_vp_));
  have_last_vp_ = true;

  ++frame_index_;
  u.eye_frame[0] = host.frame_.eye[0];
  u.eye_frame[1] = host.frame_.eye[1];
  u.eye_frame[2] = host.frame_.eye[2];
  u.eye_frame[3] = float(history_valid_ ? frame_index_ : 1u);

  const float* kl = host.frame_.key_light;
  const float klen = std::max(std::sqrt(kl[0] * kl[0] + kl[1] * kl[1] + kl[2] * kl[2]), 1e-4f);
  u.sun_dir_elev[0] = kl[0] / klen;
  u.sun_dir_elev[1] = kl[1] / klen;
  u.sun_dir_elev[2] = kl[2] / klen;
  u.sun_dir_elev[3] = host.world_lit_ ? r_.post_settings().sun_elev_vis : 1.0f;

  const bool has_tod = host.frame_.sun_color[3] >= 0.0f;
  u.sun_color_night[0] = has_tod ? host.frame_.sun_color[0] : 0.9695f;
  u.sun_color_night[1] = has_tod ? host.frame_.sun_color[1] : 0.8358f;
  u.sun_color_night[2] = has_tod ? host.frame_.sun_color[2] : 0.5840f;
  u.sun_color_night[3] = has_tod ? host.frame_.sky_color[3] : 0.0f;

  u.sky_color_exp[0] = has_tod ? host.frame_.sky_color[0] : 0.1687f;
  u.sky_color_exp[1] = has_tod ? host.frame_.sky_color[1] : 0.2229f;
  u.sky_color_exp[2] = has_tod ? host.frame_.sky_color[2] : 0.2746f;
  u.sky_color_exp[3] = r_.post_settings().exposure;

  u.ground_color_revz[0] = has_tod ? host.frame_.ground_color[0] : 0.1788f;
  u.ground_color_revz[1] = has_tod ? host.frame_.ground_color[1] : 0.1729f;
  u.ground_color_revz[2] = has_tod ? host.frame_.ground_color[2] : 0.1024f;
  u.ground_color_revz[3] = r_.reverse_z() ? 1.0f : 0.0f;

  for (int k = 0; k < 4; ++k) {
    u.fog_color_start[k] = host.frame_.fog_color[k];
    u.env_basis_x[k] = host.frame_.env_basis_x[k];
    u.env_basis_y[k] = host.frame_.env_basis_y[k];
    u.env_basis_z[k] = host.frame_.env_basis_z[k];
    u.paint_two_tone[k] = host.frame_.paint_two_tone[k];
    u.paint_finish[k] = host.frame_.paint_finish[k];
  }
  u.fog_params[0] = host.frame_.fog_params[0];
  u.fog_params[1] = r_.cam_near_;
  u.fog_params[2] = r_.cam_far_;
  u.fog_params[3] = float(photo_accum_count_);

  u.env_basis_y[3] = float(int(mode));
  u.env_basis_z[3] = float(rt::clamp_rt_bounces(gfx.rt_bounces));
  u.rt_params[0] = float(rt::clamp_rt_spp(gfx.rt_spp));
  u.rt_params[1] = float(scene.light_count());
  u.rt_params[2] = float(width);
  u.rt_params[3] = float(height);

  std::memcpy(ubo_mapped_[slot], &u, sizeof(u));
}

void RtPipeline::update_frame_descriptors(const Showroom& host, const RtScene& scene, rt::RtMode mode,
                                          VkImageView hdr_view, VkImageView depth_view, VkImageView motion_view,
                                          uint32_t slot) {
  const uint32_t prev_hi = hist_idx_ ^ 1u;
  const uint32_t curr_hi = hist_idx_;
  VkAccelerationStructureKHR tlas_h = scene.tlas();
  VkWriteDescriptorSetAccelerationStructureKHR as_write{
      VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
  as_write.accelerationStructureCount = 1;
  as_write.pAccelerationStructures = &tlas_h;

  VkDescriptorBufferInfo b_inst{scene.instance_info_buffer(), 0, VK_WHOLE_SIZE};
  VkDescriptorBufferInfo b_geom{scene.geom_info_buffer(), 0, VK_WHOLE_SIZE};
  VkDescriptorBufferInfo b_light{scene.light_buffer(), 0, VK_WHOLE_SIZE};
  VkDescriptorBufferInfo b_ubo{ubo_buf_[slot].buffer, 0, sizeof(RtFrameUboGpu)};
  VkDescriptorBufferInfo b_res_prev{reservoirs_[prev_hi].buffer, 0, VK_WHOLE_SIZE};
  VkDescriptorBufferInfo b_res_curr{reservoirs_[curr_hi].buffer, 0, VK_WHOLE_SIZE};

  VkImageView env_view = host.dynamic_env_view() ? host.dynamic_env_view() : host.environment_.view;
  VkSampler env_samp = host.dynamic_env_sampler() ? host.dynamic_env_sampler() : linear_sampler_;
  VkDescriptorImageInfo i_env{env_samp, env_view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkDescriptorImageInfo i_depth{nearest_sampler_, depth_view, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
  VkDescriptorImageInfo i_motion{nearest_sampler_, motion_view ? motion_view : r_.vel_zero_.view,
                                 VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};

  const VkImageView refl_slot_view = (mode == rt::RtMode::kHybrid) ? refl_img_.view : gbuf_norm_[prev_hi].view;
  const VkImageView pt_slot_view = (mode == rt::RtMode::kHybrid) ? gbuf_norm_[prev_hi].view : pt_img_.view;
  VkDescriptorImageInfo imgs[12] = {
      {VK_NULL_HANDLE, hdr_view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, gbuf_norm_[curr_hi].view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, gbuf_albedo_.view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, refl_slot_view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, shad_ao_img_.view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, pt_slot_view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, hist_img_[prev_hi].view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, hist_img_[curr_hi].view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, svgf_tmp_.view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, moments_img_[prev_hi].view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, moments_img_[curr_hi].view, VK_IMAGE_LAYOUT_GENERAL},
      {VK_NULL_HANDLE, rt_denoised_.view, VK_IMAGE_LAYOUT_GENERAL},
  };

  const RtDescBindings rt_desc{
      &as_write,
      {&b_inst, &b_geom, &b_light, &b_ubo, &b_res_prev, &b_res_curr},
      {&i_env, &i_depth, &i_motion},
      imgs,
  };
  write_rt_descriptor_set(r_.device_, desc_sets_[slot], rt_desc, &imgs[7]);
  write_rt_descriptor_set(r_.device_, denoised_desc_sets_[slot], rt_desc, &imgs[11]);

  const auto& gbufs = scene.geom_buffers();
  std::vector<VkDescriptorBufferInfo> gb_infos;
  if (!gbufs.empty()) {
    const size_t n = std::min<size_t>(gbufs.size(), RtScene::kMaxRtGeomBuffers);
    gb_infos.resize(n);
    for (size_t i = 0; i < n; ++i) gb_infos[i] = {gbufs[i], 0, VK_WHOLE_SIZE};
  } else if (scene.fallback_geom_buffer()) {
    gb_infos.push_back({scene.fallback_geom_buffer(), 0, VK_WHOLE_SIZE});
  }
  if (!gb_infos.empty()) {
    VkWriteDescriptorSet gw{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    gw.dstSet = geom_buf_sets_[slot];
    gw.dstBinding = 0;
    gw.descriptorCount = uint32_t(gb_infos.size());
    gw.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    gw.pBufferInfo = gb_infos.data();
    vkUpdateDescriptorSets(r_.device_, 1, &gw, 0, nullptr);
  }
}

void RtPipeline::dispatch_svgf_denoise(VkCommandBuffer cmd, uint32_t slot, uint32_t gx, uint32_t gy) {
  dispatch_compute(cmd, pipe_layout_, svgf_temp_pipe_, gx, gy, 0);
  compute_barrier(cmd);
  dispatch_compute(cmd, pipe_layout_, svgf_atrous_pipe_, gx, gy, 1, 0);
  compute_barrier(cmd);
  vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_layout_, 0, 1, &denoised_desc_sets_[slot], 0,
                          nullptr);
  dispatch_compute(cmd, pipe_layout_, svgf_atrous_pipe_, gx, gy, 2, 1);
  compute_barrier(cmd);
  dispatch_compute(cmd, pipe_layout_, svgf_atrous_pipe_, gx, gy, 4, 0);
  compute_barrier(cmd);
  dispatch_compute(cmd, pipe_layout_, svgf_atrous_pipe_, gx, gy, 8, 1);
  compute_barrier(cmd);
  r_.mark(cmd, "rt_denoise");
}

void RtPipeline::record(VkCommandBuffer cmd, const Showroom& host, const RtScene& scene, VkImage /*hdr_img*/,
                        VkImageView hdr_view, VkImageView depth_view, VkImageView motion_view, uint32_t width,
                        uint32_t height) {
  if (!ready_ || !scene.ready() || !scene.tlas() || !hdr_view || !depth_view || width == 0 || height == 0) return;
  if (!ensure_targets(width, height, cmd)) return;

  const uint32_t slot = r_.frame_slot();
  const auto& gfx = r_.graphics_settings();
  rt::RtMode mode = r_.active_rt_mode();
  if (r_.photo_pt_accumulate() && mode != rt::RtMode::kOff) mode = rt::RtMode::kPhotoModePt;
  if (mode != prev_mode_) {
    history_valid_ = false;
    photo_accum_count_ = 0;
    have_last_vp_ = false;
    prev_mode_ = mode;
  }

  fill_frame_ubo(host, scene, mode, width, height, slot);
  update_frame_descriptors(host, scene, mode, hdr_view, depth_view, motion_view, slot);

  VkDescriptorSet set1 =
      (host.gpu_world_ && host.gpu_world_->bindless_set()) ? host.gpu_world_->bindless_set() : fallback_bindless_set_;
  const VkDescriptorSet bound[3] = {desc_sets_[slot], set1, geom_buf_sets_[slot]};
  vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_layout_, 0, 3, bound, 0, nullptr);

  const uint32_t gx = (width + 7u) / 8u;
  const uint32_t gy = (height + 7u) / 8u;
  if (mode == rt::RtMode::kHybrid) {
    dispatch_compute(cmd, pipe_layout_, refl_pipe_, gx, gy, 0, external_thin_gbuf_ ? 1 : 0);
    compute_barrier(cmd);
    r_.mark(cmd, "rt_refl");
    dispatch_compute(cmd, pipe_layout_, shad_pipe_, gx, gy, 0);
    compute_barrier(cmd);
    r_.mark(cmd, "rt_shad");
    dispatch_compute(cmd, pipe_layout_, ao_pipe_, gx, gy, 0);
    compute_barrier(cmd);
    r_.mark(cmd, "rt_ao");
    if (gfx.rt_denoise) dispatch_svgf_denoise(cmd, slot, gx, gy);
    dispatch_compute(cmd, pipe_layout_, comp_pipe_, gx, gy, gfx.rt_denoise ? 1 : 0);
    r_.mark(cmd, "rt_comp");
  } else if (mode == rt::RtMode::kPathTraced) {
    dispatch_compute(cmd, pipe_layout_, pt_pipe_, gx, gy, 0);
    compute_barrier(cmd);
    r_.mark(cmd, "rt_pt");
    if (gfx.rt_denoise) dispatch_svgf_denoise(cmd, slot, gx, gy);
    dispatch_compute(cmd, pipe_layout_, comp_pipe_, gx, gy, gfx.rt_denoise ? 1 : 0);
    r_.mark(cmd, "rt_comp");
  } else if (mode == rt::RtMode::kPhotoModePt) {
    dispatch_compute(cmd, pipe_layout_, pt_pipe_, gx, gy, 0);
    compute_barrier(cmd);
    r_.mark(cmd, "rt_photo_pt");
    dispatch_compute(cmd, pipe_layout_, comp_pipe_, gx, gy, 0);
    r_.mark(cmd, "rt_comp");
  }
  history_valid_ = true;
  hist_idx_ ^= 1u;
}

}  // namespace carview

#else  // !SHIFT_ENABLE_RAY_TRACING

namespace carview {
void RtPipeline::record(VkCommandBuffer, const Showroom&, const RtScene&, VkImage, VkImageView, VkImageView,
                        VkImageView, uint32_t, uint32_t) {}
}  // namespace carview

#endif
