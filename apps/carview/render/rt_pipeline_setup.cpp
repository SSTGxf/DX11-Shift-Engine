#include "rt_pipeline.h"

#ifdef SHIFT_ENABLE_RAY_TRACING

#include <vk_mem_alloc.h>

#include <functional>
#include <vector>

#include "rt_ao_comp_spv.h"
#include "rt_composite_comp_spv.h"
#include "rt_pathtrace_comp_spv.h"
#include "rt_reflections_comp_spv.h"
#include "rt_scene.h"
#include "rt_shadows_comp_spv.h"
#include "rt_svgf_atrous_comp_spv.h"
#include "rt_svgf_temporal_comp_spv.h"

namespace carview {

namespace {

void clear_storage_image(VkCommandBuffer cmd, VkImage img) {
  VkImageMemoryBarrier2 b1{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
  b1.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
  b1.srcAccessMask = VK_ACCESS_2_NONE;
  b1.dstStageMask = VK_PIPELINE_STAGE_2_CLEAR_BIT;
  b1.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
  b1.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  b1.newLayout = VK_IMAGE_LAYOUT_GENERAL;
  b1.srcQueueFamilyIndex = b1.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b1.image = img;
  b1.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  VkDependencyInfo d1{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
  d1.imageMemoryBarrierCount = 1;
  d1.pImageMemoryBarriers = &b1;
  vkCmdPipelineBarrier2(cmd, &d1);

  const VkClearColorValue zero{{0.0f, 0.0f, 0.0f, 0.0f}};
  const VkImageSubresourceRange rng{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vkCmdClearColorImage(cmd, img, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &rng);

  VkImageMemoryBarrier2 b2{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
  b2.srcStageMask = VK_PIPELINE_STAGE_2_CLEAR_BIT;
  b2.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
  b2.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
  b2.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
  b2.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
  b2.newLayout = VK_IMAGE_LAYOUT_GENERAL;
  b2.srcQueueFamilyIndex = b2.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b2.image = img;
  b2.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  VkDependencyInfo d2{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
  d2.imageMemoryBarrierCount = 1;
  d2.pImageMemoryBarriers = &b2;
  vkCmdPipelineBarrier2(cmd, &d2);
}

}  // namespace

RtPipeline::RtPipeline(Renderer& r) : r_(r) {}
RtPipeline::~RtPipeline() { shutdown(); }

bool RtPipeline::create_compute_pipeline(const uint32_t* spv, size_t spv_bytes, VkPipeline& out, std::string& error) {
  VkDevice d = r_.device_;
  VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  smi.codeSize = spv_bytes;
  smi.pCode = spv;
  VkShaderModule mod = VK_NULL_HANDLE;
  if (vkCreateShaderModule(d, &smi, nullptr, &mod) != VK_SUCCESS) {
    error = "RT shader module create failed";
    return false;
  }
  VkComputePipelineCreateInfo pci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
  pci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  pci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
  pci.stage.module = mod;
  pci.stage.pName = "main";
  pci.layout = pipe_layout_;
  const VkResult res = vkCreateComputePipelines(d, r_.pipeline_cache(), 1, &pci, nullptr, &out);
  vkDestroyShaderModule(d, mod, nullptr);
  if (res != VK_SUCCESS) {
    error = "RT compute pipeline create failed";
    return false;
  }
  return true;
}

bool RtPipeline::create_samplers_and_rt_layout(std::string& error) {
  VkDevice d = r_.device_;
  VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  sci.magFilter = sci.minFilter = VK_FILTER_LINEAR;
  sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  sci.addressModeU = sci.addressModeV = sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  sci.maxLod = VK_LOD_CLAMP_NONE;
  if (vkCreateSampler(d, &sci, nullptr, &linear_sampler_) != VK_SUCCESS) {
    error = "RT linear sampler";
    return false;
  }
  sci.magFilter = sci.minFilter = VK_FILTER_NEAREST;
  sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
  if (vkCreateSampler(d, &sci, nullptr, &nearest_sampler_) != VK_SUCCESS) {
    error = "RT nearest sampler";
    return false;
  }
  const VkDescriptorSetLayoutBinding bindings[21] = {
      {0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {4, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {5, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {6, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {7, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {8, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {9, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {10, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {11, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {12, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {13, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {14, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {15, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {16, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {17, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {18, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {19, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
      {20, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
  };
  VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  li.bindingCount = 21;
  li.pBindings = bindings;
  if (vkCreateDescriptorSetLayout(d, &li, nullptr, &rt_set_layout_) != VK_SUCCESS) {
    error = "RT descriptor set layout";
    return false;
  }
  return true;
}

bool RtPipeline::create_fallback_bindless(VkSampler world_sampler, VkImageView fallback_white, std::string& error) {
  VkDevice d = r_.device_;
  VkSampler use_samp = world_sampler ? world_sampler : linear_sampler_;
  const VkDescriptorSetLayoutBinding fb[2] = {
      {0, VK_DESCRIPTOR_TYPE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, &use_samp},
      {1, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
  };
  VkDescriptorSetLayoutCreateInfo fli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  fli.bindingCount = 2;
  fli.pBindings = fb;
  if (vkCreateDescriptorSetLayout(d, &fli, nullptr, &fallback_bindless_layout_) != VK_SUCCESS) {
    error = "RT fallback bindless layout";
    return false;
  }
  const VkDescriptorPoolSize fps[2] = {{VK_DESCRIPTOR_TYPE_SAMPLER, 1}, {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4}};
  VkDescriptorPoolCreateInfo fpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  fpi.maxSets = 1;
  fpi.poolSizeCount = 2;
  fpi.pPoolSizes = fps;
  if (vkCreateDescriptorPool(d, &fpi, nullptr, &fallback_bindless_pool_) != VK_SUCCESS) {
    error = "RT fallback bindless pool";
    return false;
  }
  VkDescriptorSetAllocateInfo fai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  fai.descriptorPool = fallback_bindless_pool_;
  fai.descriptorSetCount = 1;
  fai.pSetLayouts = &fallback_bindless_layout_;
  if (vkAllocateDescriptorSets(d, &fai, &fallback_bindless_set_) != VK_SUCCESS) {
    error = "RT fallback bindless set";
    return false;
  }
  if (fallback_white) {
    VkDescriptorImageInfo imgs[4];
    for (int i = 0; i < 4; ++i) imgs[i] = {VK_NULL_HANDLE, fallback_white, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = fallback_bindless_set_;
    w.dstBinding = 1;
    w.descriptorCount = 4;
    w.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    w.pImageInfo = imgs;
    vkUpdateDescriptorSets(d, 1, &w, 0, nullptr);
  }
  return true;
}

bool RtPipeline::create_geom_descriptors(std::string& error) {
  VkDevice d = r_.device_;
  const VkDescriptorSetLayoutBinding gb = {
      0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, RtScene::kMaxRtGeomBuffers, VK_SHADER_STAGE_COMPUTE_BIT, nullptr,
  };
  const VkDescriptorBindingFlags gbf = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
  VkDescriptorSetLayoutBindingFlagsCreateInfo bf{
      VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
  bf.bindingCount = 1;
  bf.pBindingFlags = &gbf;
  VkDescriptorSetLayoutCreateInfo gli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  gli.pNext = &bf;
  gli.bindingCount = 1;
  gli.pBindings = &gb;
  if (vkCreateDescriptorSetLayout(d, &gli, nullptr, &geom_buf_set_layout_) != VK_SUCCESS) {
    error = "RT bindless geometry buffer layout";
    return false;
  }
  const VkDescriptorPoolSize gps = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    Renderer::kFramesInFlight * RtScene::kMaxRtGeomBuffers};
  VkDescriptorPoolCreateInfo gpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  gpi.maxSets = Renderer::kFramesInFlight;
  gpi.poolSizeCount = 1;
  gpi.pPoolSizes = &gps;
  if (vkCreateDescriptorPool(d, &gpi, nullptr, &geom_buf_pool_) != VK_SUCCESS) {
    error = "RT bindless geometry buffer pool";
    return false;
  }
  VkDescriptorSetLayout glayouts[Renderer::kFramesInFlight];
  for (uint32_t i = 0; i < Renderer::kFramesInFlight; ++i) glayouts[i] = geom_buf_set_layout_;
  VkDescriptorSetAllocateInfo gai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  gai.descriptorPool = geom_buf_pool_;
  gai.descriptorSetCount = Renderer::kFramesInFlight;
  gai.pSetLayouts = glayouts;
  if (vkAllocateDescriptorSets(d, &gai, geom_buf_sets_) != VK_SUCCESS) {
    error = "RT bindless geometry buffer sets";
    return false;
  }
  return true;
}

bool RtPipeline::create_frame_descriptors_and_ubos(std::string& error) {
  VkDevice d = r_.device_;
  constexpr uint32_t kTotalRtSets = Renderer::kFramesInFlight * 2u;
  const VkDescriptorPoolSize psizes[5] = {
      {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, kTotalRtSets},
      {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, kTotalRtSets * 5u},
      {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, kTotalRtSets},
      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kTotalRtSets * 3u},
      {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, kTotalRtSets * 11u},
  };
  VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  dpi.maxSets = kTotalRtSets;
  dpi.poolSizeCount = 5;
  dpi.pPoolSizes = psizes;
  if (vkCreateDescriptorPool(d, &dpi, nullptr, &desc_pool_) != VK_SUCCESS) {
    error = "RT descriptor pool";
    return false;
  }
  VkDescriptorSetLayout set_layouts[Renderer::kFramesInFlight];
  for (uint32_t i = 0; i < Renderer::kFramesInFlight; ++i) set_layouts[i] = rt_set_layout_;
  VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dai.descriptorPool = desc_pool_;
  dai.descriptorSetCount = Renderer::kFramesInFlight;
  dai.pSetLayouts = set_layouts;
  if (vkAllocateDescriptorSets(d, &dai, desc_sets_) != VK_SUCCESS ||
      vkAllocateDescriptorSets(d, &dai, denoised_desc_sets_) != VK_SUCCESS) {
    error = "RT descriptor sets";
    return false;
  }
  for (uint32_t i = 0; i < Renderer::kFramesInFlight; ++i) {
    if (!r_.create_buffer(sizeof(RtFrameUboGpu), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, ubo_buf_[i]) ||
        vmaMapMemory(r_.allocator_, ubo_buf_[i].allocation, &ubo_mapped_[i]) != VK_SUCCESS) {
      error = "RT frame UBO";
      return false;
    }
  }
  return true;
}

bool RtPipeline::compile_compute_pipelines(std::string& error) {
  VkDevice d = r_.device_;
  std::vector<std::function<VkResult(VkPipelineCache)>> tasks;
  tasks.reserve(7);
  auto queue_comp = [&](const uint32_t* spv, size_t spv_bytes, VkPipeline& out) {
    VkPipeline* dst = &out;
    tasks.emplace_back([d, layout = pipe_layout_, spv, spv_bytes, dst](VkPipelineCache cache) -> VkResult {
      VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
      smi.codeSize = spv_bytes;
      smi.pCode = spv;
      VkShaderModule mod = VK_NULL_HANDLE;
      VkResult res = vkCreateShaderModule(d, &smi, nullptr, &mod);
      if (res != VK_SUCCESS) return res;
      VkComputePipelineCreateInfo pci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
      pci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
      pci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
      pci.stage.module = mod;
      pci.stage.pName = "main";
      pci.layout = layout;
      res = vkCreateComputePipelines(d, cache, 1, &pci, nullptr, dst);
      vkDestroyShaderModule(d, mod, nullptr);
      return res;
    });
  };
  queue_comp(kRt_reflections_comp_spv, sizeof(kRt_reflections_comp_spv), refl_pipe_);
  queue_comp(kRt_shadows_comp_spv, sizeof(kRt_shadows_comp_spv), shad_pipe_);
  queue_comp(kRt_ao_comp_spv, sizeof(kRt_ao_comp_spv), ao_pipe_);
  queue_comp(kRt_pathtrace_comp_spv, sizeof(kRt_pathtrace_comp_spv), pt_pipe_);
  queue_comp(kRt_svgf_temporal_comp_spv, sizeof(kRt_svgf_temporal_comp_spv), svgf_temp_pipe_);
  queue_comp(kRt_svgf_atrous_comp_spv, sizeof(kRt_svgf_atrous_comp_spv), svgf_atrous_pipe_);
  queue_comp(kRt_composite_comp_spv, sizeof(kRt_composite_comp_spv), comp_pipe_);
  return r_.compile_pipelines_parallel(tasks, error);
}

bool RtPipeline::init(VkDescriptorSetLayout world_bindless_layout, VkSampler world_sampler, VkImageView fallback_white,
                      std::string& error, RetireFn retire_fn) {
  if (!r_.rt_supported()) {
    error = "RT not supported";
    return false;
  }
  retire_fn_ = std::move(retire_fn);
  if (!create_samplers_and_rt_layout(error)) {
    shutdown();
    return false;
  }
  VkDescriptorSetLayout set1_layout = world_bindless_layout;
  if (!set1_layout) {
    if (!create_fallback_bindless(world_sampler, fallback_white, error)) {
      shutdown();
      return false;
    }
    set1_layout = fallback_bindless_layout_;
  }
  if (!create_geom_descriptors(error)) {
    shutdown();
    return false;
  }
  const VkDescriptorSetLayout layouts[3] = {rt_set_layout_, set1_layout, geom_buf_set_layout_};
  const VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, 16};
  VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.setLayoutCount = 3;
  pli.pSetLayouts = layouts;
  pli.pushConstantRangeCount = 1;
  pli.pPushConstantRanges = &pcr;
  if (vkCreatePipelineLayout(r_.device_, &pli, nullptr, &pipe_layout_) != VK_SUCCESS) {
    error = "RT pipeline layout";
    shutdown();
    return false;
  }
  if (!create_frame_descriptors_and_ubos(error) || !compile_compute_pipelines(error)) {
    shutdown();
    return false;
  }
  ready_ = true;
  return true;
}

void RtPipeline::destroy_targets() {
  r_.destroy_image(gbuf_norm_[0]);
  r_.destroy_image(gbuf_norm_[1]);
  r_.destroy_image(gbuf_albedo_);
  r_.destroy_image(refl_img_);
  r_.destroy_image(shad_ao_img_);
  r_.destroy_image(pt_img_);
  r_.destroy_image(hist_img_[0]);
  r_.destroy_image(hist_img_[1]);
  r_.destroy_image(svgf_tmp_);
  r_.destroy_image(rt_denoised_);
  r_.destroy_image(moments_img_[0]);
  r_.destroy_image(moments_img_[1]);
  r_.destroy_buffer(reservoirs_[0]);
  r_.destroy_buffer(reservoirs_[1]);
  width_ = height_ = 0;
  history_valid_ = false;
  photo_accum_count_ = 0;
}

void RtPipeline::shutdown() {
  if (!r_.device_) return;
  VkDevice d = r_.device_;
  r_.wait_idle();
  destroy_targets();
  for (VkPipeline p : {refl_pipe_, shad_pipe_, ao_pipe_, pt_pipe_, svgf_temp_pipe_, svgf_atrous_pipe_, comp_pipe_}) {
    if (p) vkDestroyPipeline(d, p, nullptr);
  }
  refl_pipe_ = shad_pipe_ = ao_pipe_ = pt_pipe_ = svgf_temp_pipe_ = svgf_atrous_pipe_ = comp_pipe_ = VK_NULL_HANDLE;
  for (uint32_t i = 0; i < Renderer::kFramesInFlight; ++i) {
    if (ubo_mapped_[i]) {
      vmaUnmapMemory(r_.allocator_, ubo_buf_[i].allocation);
      ubo_mapped_[i] = nullptr;
    }
    r_.destroy_buffer(ubo_buf_[i]);
  }
  if (pipe_layout_) vkDestroyPipelineLayout(d, pipe_layout_, nullptr);
  if (desc_pool_) vkDestroyDescriptorPool(d, desc_pool_, nullptr);
  if (rt_set_layout_) vkDestroyDescriptorSetLayout(d, rt_set_layout_, nullptr);
  if (geom_buf_pool_) vkDestroyDescriptorPool(d, geom_buf_pool_, nullptr);
  if (geom_buf_set_layout_) vkDestroyDescriptorSetLayout(d, geom_buf_set_layout_, nullptr);
  if (fallback_bindless_pool_) vkDestroyDescriptorPool(d, fallback_bindless_pool_, nullptr);
  if (fallback_bindless_layout_) vkDestroyDescriptorSetLayout(d, fallback_bindless_layout_, nullptr);
  if (linear_sampler_) vkDestroySampler(d, linear_sampler_, nullptr);
  if (nearest_sampler_) vkDestroySampler(d, nearest_sampler_, nullptr);
  pipe_layout_ = VK_NULL_HANDLE;
  desc_pool_ = VK_NULL_HANDLE;
  rt_set_layout_ = VK_NULL_HANDLE;
  geom_buf_pool_ = VK_NULL_HANDLE;
  geom_buf_set_layout_ = VK_NULL_HANDLE;
  for (uint32_t i = 0; i < Renderer::kFramesInFlight; ++i) {
    desc_sets_[i] = VK_NULL_HANDLE;
    denoised_desc_sets_[i] = VK_NULL_HANDLE;
    geom_buf_sets_[i] = VK_NULL_HANDLE;
  }
  fallback_bindless_pool_ = VK_NULL_HANDLE;
  fallback_bindless_layout_ = VK_NULL_HANDLE;
  fallback_bindless_set_ = VK_NULL_HANDLE;
  linear_sampler_ = nearest_sampler_ = VK_NULL_HANDLE;
  ready_ = false;
}

bool RtPipeline::prewarm_targets(uint32_t width, uint32_t height) {
  if (!ready_ || width == 0 || height == 0) return true;
  if (width_ == width && height_ == height && gbuf_norm_[0].image) return true;
  bool ok = false;
  const bool submitted = r_.submit_once([&](VkCommandBuffer cmd) { ok = ensure_targets(width, height, cmd); });
  return submitted && ok;
}

bool RtPipeline::ensure_targets(uint32_t width, uint32_t height, VkCommandBuffer cmd) {
  if (width_ == width && height_ == height && gbuf_norm_[0].image) return true;
  if (gbuf_norm_[0].image) {
    if (retire_fn_) {
      struct RetiredRtTargets {
        Renderer* r = nullptr;
        Renderer::Image images[12]{};
        Renderer::Buffer buffers[2]{};
        void operator()() {
          for (auto& img : images) r->destroy_image(img);
          for (auto& buf : buffers) r->destroy_buffer(buf);
        }
      };
      RetiredRtTargets old{&r_,
                           {gbuf_norm_[0], gbuf_norm_[1], gbuf_albedo_, refl_img_, shad_ao_img_, pt_img_, hist_img_[0],
                            hist_img_[1], svgf_tmp_, rt_denoised_, moments_img_[0], moments_img_[1]},
                           {reservoirs_[0], reservoirs_[1]}};
      gbuf_norm_[0] = gbuf_norm_[1] = gbuf_albedo_ = refl_img_ = shad_ao_img_ = pt_img_ = {};
      hist_img_[0] = hist_img_[1] = svgf_tmp_ = rt_denoised_ = moments_img_[0] = moments_img_[1] = {};
      reservoirs_[0] = reservoirs_[1] = {};
      width_ = height_ = 0;
      history_valid_ = false;
      photo_accum_count_ = 0;
      retire_fn_(std::move(old));
    } else {
      r_.wait_idle();
      destroy_targets();
    }
  }

  const VkImageUsageFlags storage_usage =
      VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  if (!r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, gbuf_norm_[0]) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, gbuf_norm_[1]) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, gbuf_albedo_) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, refl_img_) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, shad_ao_img_) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, pt_img_) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, hist_img_[0]) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, hist_img_[1]) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, svgf_tmp_) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, rt_denoised_) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, moments_img_[0]) ||
      !r_.create_image(width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT, VK_SAMPLE_COUNT_1_BIT, storage_usage,
                       VK_IMAGE_ASPECT_COLOR_BIT, moments_img_[1])) {
    destroy_targets();
    return false;
  }

  const VkDeviceSize res_bytes = VkDeviceSize(width) * VkDeviceSize(height) * sizeof(RtReservoirGpu);
  if (!r_.create_buffer(res_bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, reservoirs_[0]) ||
      !r_.create_buffer(res_bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, reservoirs_[1])) {
    destroy_targets();
    return false;
  }

  for (VkImage img : {gbuf_norm_[0].image, gbuf_norm_[1].image, gbuf_albedo_.image, refl_img_.image, shad_ao_img_.image,
                      pt_img_.image, hist_img_[0].image, hist_img_[1].image, svgf_tmp_.image, rt_denoised_.image,
                      moments_img_[0].image, moments_img_[1].image}) {
    clear_storage_image(cmd, img);
  }
  vkCmdFillBuffer(cmd, reservoirs_[0].buffer, 0, res_bytes, 0u);
  vkCmdFillBuffer(cmd, reservoirs_[1].buffer, 0, res_bytes, 0u);
  VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
  mb.srcStageMask = VK_PIPELINE_STAGE_2_CLEAR_BIT;
  mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
  mb.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
  mb.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
  VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
  dep.memoryBarrierCount = 1;
  dep.pMemoryBarriers = &mb;
  vkCmdPipelineBarrier2(cmd, &dep);

  width_ = width;
  height_ = height;
  history_valid_ = false;
  photo_accum_count_ = 0;
  return true;
}

}  // namespace carview

#else  // !SHIFT_ENABLE_RAY_TRACING

namespace carview {
RtPipeline::RtPipeline(Renderer& r) : r_(r) {}
RtPipeline::~RtPipeline() {}
bool RtPipeline::init(VkDescriptorSetLayout, VkSampler, VkImageView, std::string& error, RetireFn) {
  error = "RT disabled at compile time";
  return false;
}
bool RtPipeline::prewarm_targets(uint32_t, uint32_t) { return false; }
void RtPipeline::shutdown() {}
}  // namespace carview

#endif
