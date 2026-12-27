#pragma once
#ifndef _FRAME_DATA_HPP_
#define _FRAME_DATA_HPP_
#include <Descriptors.hpp>
#include <deque>
#include <functional>
#include <memory>
#include <unordered_map>

namespace engine {

class VulkanEngine;
struct AllocatedImage;
namespace v1 {
struct AllocatedBuffer;
}

struct DeletionQueue {
  void push_function(std::function<void()> &&function);
  void flush();

private:
  std::deque<std::function<void()>> deletors;
};

struct FrameData;
struct CommonFrameContext {
  struct CommandData {
    uint32_t family{};
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer buffer = VK_NULL_HANDLE;
  };

  CommonFrameContext(FrameData *eng);
  virtual ~CommonFrameContext();

  void init(const VkFenceCreateInfo &fenceCreateInfo, const uint32_t setCount,
            const std::vector<PoolSizeRatio> &poolSizeRatio);
  void destroy(bool needWaitIdle = true);

  VkFence _finishedFence;
  DescriptorPoolAllocator _frameDescriptor;
  DeletionQueue _deletionQueue;

  void reset_allocator_pools();
  void destroy_by_deferred(std::function<void()> &&function);
  void clean_last_frame();
  VkDescriptorSet allocate(VkDescriptorSetLayout layout,
                           void *pNext = VK_NULL_HANDLE);

  FrameData *parent_;

  const CommandData &get_command(uint32_t family);

protected:
  void init_fence(const VkFenceCreateInfo &fenceCreateInfo);
  void init_command(uint32_t family, CommandData &command);
  void init_allocator(const uint32_t setCount,
                      const std::vector<PoolSizeRatio> &poolSizeRatio);
  void destroy_fence();
  void destroy_command();
  void destroy_allocator();

  bool isinit_ = false;
  std::unordered_map<uint32_t, CommandData> commandCache_;
};

struct GraphicFrameContext : CommonFrameContext {
  GraphicFrameContext(FrameData *eng);
  virtual ~GraphicFrameContext();
};

struct ComputeFrameContext : CommonFrameContext {
  ComputeFrameContext(FrameData *eng);
  virtual ~ComputeFrameContext();
};

struct FrameData {

  friend struct CommonFrameContext;
  enum class ContextPass { COMPUTE, GRAPHIC, TRANSFER };

  FrameData(VulkanEngine *eng);
  virtual ~FrameData();

  void init(VkExtent3D extent, const VkFenceCreateInfo &fenceCreateInfo,
            const VkSemaphoreCreateInfo &binSemaphoreCreateInfo,
            const VkSemaphoreCreateInfo &timelineSemaphoreCreateInfo);
  void destroy();

  void reset_images(VkExtent3D newExtent);

  VkExtent2D getExtent2D() const;

  CommonFrameContext *get_context(ContextPass pass);

  VkDescriptorSet allocate(ContextPass pass, VkDescriptorSetLayout layout,
                           void *pNext = VK_NULL_HANDLE);

  void reset_allocator_pools(ContextPass pass);
  void destroy_by_deferred(ContextPass pass, std::function<void()> &&func);

  void clean_last_frame(ContextPass pass);

  bool fence_ready() const;

  // ======== Synchronization Handles ========
  VkSemaphore swapChainWait_; // Highest priority! It's for swapchainimage very
                              // important!
  VkSemaphore timelineSemaphore_; // Timeline Semaphore, sync all GPU queue
  VkFence finalSyncFence_ = VK_NULL_HANDLE; // graphic queue submit should set
                                            // this to indicate it's end!

  // ======== Timeline Synchronization Handles ========
  uint64_t timelineValue_{};

  uint64_t computeWaitValue_{};
  uint64_t computeSignalValue_{};

  uint64_t graphicsWaitValue_{};
  uint64_t graphicsSignalValue_{};

  uint64_t transferWaitValue_{};
  uint64_t transferSignalValue_{};

  // ======== Sub-contexts ========
  std::unordered_map<ContextPass,
                     std::unique_ptr<CommonFrameContext> // MUST NOT BE shared!
                     >
      ctx;

  // ======== Scene (set = 0, binding = 0) ========
  std::unique_ptr<v1::AllocatedBuffer> sceneDataBuffer_ = nullptr;
  VkDescriptorSet sceneDescriptorSet_ = VK_NULL_HANDLE;

  // ======== Frame Images ========
  std::unique_ptr<AllocatedImage> drawImage_ = nullptr;
  std::unique_ptr<AllocatedImage> depthImage_ = nullptr;

protected:
  void init_images(VkExtent3D extent);
  void init_sync(const VkFenceCreateInfo &fenceCreateInfo,
                 const VkSemaphoreCreateInfo &semaphoreCreateInfo);
  void init_timeline(const VkSemaphoreCreateInfo &semaphoreCreateInfo);

  void destroy_timeline();
  void destroy_sync();
  void destroy_images();

private:
  bool isinit_ = false;
  VulkanEngine *engine_;
  VkExtent3D oldExtent_{};
};
} // namespace engine

#endif //_FRAME_DATA_HPP_
