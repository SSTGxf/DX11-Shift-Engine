// WebGPU (emdawnwebgpu) drop-in replacement for vk_mem_alloc.h under Emscripten.
#pragma once

#include <cstdint>
#include <vulkan/vulkan.h>

#ifdef __cplusplus
extern "C" {
#endif

VK_DEFINE_HANDLE(VmaAllocator)
VK_DEFINE_HANDLE(VmaAllocation)

typedef enum VmaMemoryUsage {
  VMA_MEMORY_USAGE_UNKNOWN = 0,
  VMA_MEMORY_USAGE_GPU_ONLY = 1,
  VMA_MEMORY_USAGE_CPU_ONLY = 2,
  VMA_MEMORY_USAGE_CPU_TO_GPU = 3,
  VMA_MEMORY_USAGE_GPU_TO_CPU = 4,
  VMA_MEMORY_USAGE_AUTO = 7,
  VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE = 8,
  VMA_MEMORY_USAGE_AUTO_PREFER_HOST = 9,
} VmaMemoryUsage;

typedef enum VmaAllocationCreateFlagBits {
  VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT = 0x00000001,
  VMA_ALLOCATION_CREATE_MAPPED_BIT = 0x00000004,
  VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT = 0x00000400,
  VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT = 0x00000800,
  VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT = 0x00001000,
} VmaAllocationCreateFlagBits;
typedef VkFlags VmaAllocationCreateFlags;

typedef enum VmaAllocatorCreateFlagBits {
  VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT = 0x00000020,
} VmaAllocatorCreateFlagBits;
typedef VkFlags VmaAllocatorCreateFlags;

typedef struct VmaVulkanFunctions {
  PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
  PFN_vkGetDeviceProcAddr vkGetDeviceProcAddr;
  PFN_vkGetPhysicalDeviceProperties vkGetPhysicalDeviceProperties;
  PFN_vkGetPhysicalDeviceMemoryProperties vkGetPhysicalDeviceMemoryProperties;
  PFN_vkAllocateMemory vkAllocateMemory;
  PFN_vkFreeMemory vkFreeMemory;
  PFN_vkMapMemory vkMapMemory;
  PFN_vkUnmapMemory vkUnmapMemory;
  PFN_vkFlushMappedMemoryRanges vkFlushMappedMemoryRanges;
  PFN_vkInvalidateMappedMemoryRanges vkInvalidateMappedMemoryRanges;
  PFN_vkBindBufferMemory vkBindBufferMemory;
  PFN_vkBindImageMemory vkBindImageMemory;
  PFN_vkGetBufferMemoryRequirements vkGetBufferMemoryRequirements;
  PFN_vkGetImageMemoryRequirements vkGetImageMemoryRequirements;
  PFN_vkCreateBuffer vkCreateBuffer;
  PFN_vkDestroyBuffer vkDestroyBuffer;
  PFN_vkCreateImage vkCreateImage;
  PFN_vkDestroyImage vkDestroyImage;
  PFN_vkCmdCopyBuffer vkCmdCopyBuffer;
  PFN_vkGetBufferMemoryRequirements2KHR vkGetBufferMemoryRequirements2KHR;
  PFN_vkGetImageMemoryRequirements2KHR vkGetImageMemoryRequirements2KHR;
  PFN_vkBindBufferMemory2KHR vkBindBufferMemory2KHR;
  PFN_vkBindImageMemory2KHR vkBindImageMemory2KHR;
  PFN_vkGetPhysicalDeviceMemoryProperties2KHR vkGetPhysicalDeviceMemoryProperties2KHR;
  PFN_vkGetDeviceBufferMemoryRequirements vkGetDeviceBufferMemoryRequirements;
  PFN_vkGetDeviceImageMemoryRequirements vkGetDeviceImageMemoryRequirements;
} VmaVulkanFunctions;

typedef struct VmaAllocatorCreateInfo {
  VmaAllocatorCreateFlags flags;
  VkPhysicalDevice physicalDevice;
  VkDevice device;
  VkDeviceSize preferredLargeHeapBlockSize;
  const VkAllocationCallbacks* pAllocationCallbacks;
  const void* pDeviceMemoryCallbacks;
  const VkDeviceSize* pHeapSizeLimit;
  const VmaVulkanFunctions* pVulkanFunctions;
  VkInstance instance;
  uint32_t vulkanApiVersion;
  const void* pTypeExternalMemoryHandleTypes;
} VmaAllocatorCreateInfo;

typedef struct VmaAllocationCreateInfo {
  VmaAllocationCreateFlags flags;
  VmaMemoryUsage usage;
  VkMemoryPropertyFlags requiredFlags;
  VkMemoryPropertyFlags preferredFlags;
  uint32_t memoryTypeBits;
  void* pool;
  void* pUserData;
  float priority;
} VmaAllocationCreateInfo;

typedef struct VmaAllocationInfo {
  uint32_t memoryType;
  VkDeviceMemory deviceMemory;
  VkDeviceSize offset;
  VkDeviceSize size;
  void* pMappedData;
  void* pUserData;
  const char* pName;
} VmaAllocationInfo;

typedef struct VmaStatistics {
  uint32_t blockCount;
  uint32_t allocationCount;
  VkDeviceSize blockBytes;
  VkDeviceSize allocationBytes;
} VmaStatistics;

typedef struct VmaDetailedStatistics {
  VmaStatistics statistics;
  uint32_t unusedRangeCount;
  VkDeviceSize allocationSizeMin;
  VkDeviceSize allocationSizeMax;
  VkDeviceSize unusedRangeSizeMin;
  VkDeviceSize unusedRangeSizeMax;
} VmaDetailedStatistics;

typedef struct VmaTotalStatistics {
  VmaDetailedStatistics memoryType[VK_MAX_MEMORY_TYPES];
  VmaDetailedStatistics memoryHeap[VK_MAX_MEMORY_HEAPS];
  VmaDetailedStatistics total;
} VmaTotalStatistics;

typedef struct VmaBudget {
  VmaStatistics statistics;
  VkDeviceSize usage;
  VkDeviceSize budget;
} VmaBudget;

VkResult vmaCreateAllocator(const VmaAllocatorCreateInfo* pCreateInfo, VmaAllocator* pAllocator);
void vmaDestroyAllocator(VmaAllocator allocator);
VkResult vmaCreateBuffer(VmaAllocator allocator, const VkBufferCreateInfo* pBufferCreateInfo,
                         const VmaAllocationCreateInfo* pAllocationCreateInfo, VkBuffer* pBuffer,
                         VmaAllocation* pAllocation, VmaAllocationInfo* pAllocationInfo);
void vmaDestroyBuffer(VmaAllocator allocator, VkBuffer buffer, VmaAllocation allocation);
VkResult vmaCreateImage(VmaAllocator allocator, const VkImageCreateInfo* pImageCreateInfo,
                        const VmaAllocationCreateInfo* pAllocationCreateInfo, VkImage* pImage,
                        VmaAllocation* pAllocation, VmaAllocationInfo* pAllocationInfo);
void vmaDestroyImage(VmaAllocator allocator, VkImage image, VmaAllocation allocation);
VkResult vmaMapMemory(VmaAllocator allocator, VmaAllocation allocation, void** ppData);
void vmaUnmapMemory(VmaAllocator allocator, VmaAllocation allocation);
void vmaCalculateStatistics(VmaAllocator allocator, VmaTotalStatistics* pStats);
void vmaGetHeapBudgets(VmaAllocator allocator, VmaBudget* pBudgets);

#ifdef __cplusplus
}
#endif
