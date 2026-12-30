#pragma once
#ifndef _BARRIER_BUILDER_HPP_
#define _BARRIER_BUILDER_HPP_
#include <type_traits>
#include <utility>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace engine {

namespace details {
template <typename T> struct is_barrier2 : std::false_type {};

template <> struct is_barrier2<VkImageMemoryBarrier2> : std::true_type {};

template <> struct is_barrier2<VkBufferMemoryBarrier2> : std::true_type {};

template <> struct is_barrier2<VkMemoryBarrier2> : std::true_type {};

template <typename T> constexpr bool is_barrier2_v = is_barrier2<T>::value;
} // namespace details

struct ImageUsageState {
  VkImageLayout layout;
  VkPipelineStageFlags2 stage;
  VkAccessFlags2 access;
};

namespace image_usage {
inline constexpr ImageUsageState undefined{
    VK_IMAGE_LAYOUT_UNDEFINED, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE};

inline constexpr ImageUsageState clear{VK_IMAGE_LAYOUT_GENERAL,
                                       VK_PIPELINE_STAGE_2_CLEAR_BIT,
                                       VK_ACCESS_2_TRANSFER_WRITE_BIT};

inline constexpr ImageUsageState computeWrite{
    VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
    VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT};

inline constexpr ImageUsageState colorAttachment{
    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT |
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT};

inline constexpr ImageUsageState depthAttachment{
    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
        VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT};

inline constexpr ImageUsageState transferDst{
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,
    VK_ACCESS_2_TRANSFER_WRITE_BIT};

inline constexpr ImageUsageState blitSrc{VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                         VK_PIPELINE_STAGE_2_BLIT_BIT,
                                         VK_ACCESS_2_TRANSFER_READ_BIT};

inline constexpr ImageUsageState blitDst{VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                         VK_PIPELINE_STAGE_2_BLIT_BIT,
                                         VK_ACCESS_2_TRANSFER_WRITE_BIT};

// Upload commands may run on a transfer-only queue.
inline constexpr ImageUsageState shaderReadOnly{
    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT};

inline constexpr ImageUsageState present{VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                                         VK_PIPELINE_STAGE_2_NONE,
                                         VK_ACCESS_2_NONE};
} // namespace image_usage

struct ImageBarrierBuilder {
  ImageBarrierBuilder(VkImage image,
                      VkFormat format = VK_FORMAT_B8G8R8A8_UNORM);

  ImageBarrierBuilder &from(VkImageLayout layout, VkPipelineStageFlags2 stage,
                            VkAccessFlags2 access);
  ImageBarrierBuilder &to(VkImageLayout layout, VkPipelineStageFlags2 stage,
                          VkAccessFlags2 access);

  ImageBarrierBuilder &from(ImageUsageState src) {
    return from(src.layout, src.stage, src.access);
  }

  ImageBarrierBuilder &to(ImageUsageState dst) {
    return to(dst.layout, dst.stage, dst.access);
  }

  ImageBarrierBuilder &
  aspect(VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);
  ImageBarrierBuilder &
  withRange(uint32_t baseMip = 0, uint32_t mipCount = VK_REMAINING_MIP_LEVELS,
            uint32_t baseLayer = 0,
            uint32_t layerCount = VK_REMAINING_ARRAY_LAYERS);

  ImageBarrierBuilder &
  queueIndex(uint32_t srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
             uint32_t dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED);

  [[nodiscard]] VkImageMemoryBarrier2 build() const;

private:
  VkImageMemoryBarrier2 barrier_{};
  bool hasFrom_{false};
  bool hasTo_{false};
};

struct BarrierBuilder {
  template <typename T>
  std::enable_if_t<details::is_barrier2_v<std::decay_t<T>>, BarrierBuilder &>
  add(T &&barrier) {
    addBarrier(std::forward<T>(barrier));
    return *this;
  }

  template <typename... Ts>
  std::enable_if_t<(details::is_barrier2_v<std::decay_t<Ts>> && ...),
                   BarrierBuilder &>
  addMany(Ts &&...xs) {
    (addBarrier(std::forward<Ts>(xs)), ...);
    return *this;
  }

  [[nodiscard]] VkDependencyInfo build();
  void createBarrier(VkCommandBuffer cmd);

protected:
  void clear();
  void addBarrier(const VkMemoryBarrier2 &b);
  void addBarrier(const VkBufferMemoryBarrier2 &b);
  void addBarrier(const VkImageMemoryBarrier2 &b);

private:
  std::vector<VkMemoryBarrier2> memBarriers_;
  std::vector<VkBufferMemoryBarrier2> bufBarriers_;
  std::vector<VkImageMemoryBarrier2> imgBarriers_;
};
} // namespace engine

#endif //_BARRIER_BUILDER_HPP_
