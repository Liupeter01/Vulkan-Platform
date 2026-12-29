#include <builder/BarrierBuilder.hpp>
#include <stdexcept>

namespace engine {
ImageBarrierBuilder::ImageBarrierBuilder(VkImage image, VkFormat format) {
  barrier_.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
  barrier_.image = image;
  barrier_.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier_.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier_.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
  barrier_.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;

  switch (format) {
  case VK_FORMAT_D32_SFLOAT_S8_UINT:
  case VK_FORMAT_D24_UNORM_S8_UINT:
  case VK_FORMAT_D16_UNORM_S8_UINT:
    aspect(VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT);
    break;
  case VK_FORMAT_D32_SFLOAT:
  case VK_FORMAT_D16_UNORM:
  case VK_FORMAT_X8_D24_UNORM_PACK32:
    aspect(VK_IMAGE_ASPECT_DEPTH_BIT);
    break;
  case VK_FORMAT_S8_UINT:
    aspect(VK_IMAGE_ASPECT_STENCIL_BIT);
    break;
  default:
    aspect(VK_IMAGE_ASPECT_COLOR_BIT);
    break;
  }
}

ImageBarrierBuilder &ImageBarrierBuilder::from(VkImageLayout layout,
                                               VkPipelineStageFlags2 stage,
                                               VkAccessFlags2 access) {

  barrier_.oldLayout = layout;
  barrier_.srcStageMask = stage;
  barrier_.srcAccessMask = access;
  hasFrom_ = true;
  return *this;
}

ImageBarrierBuilder &ImageBarrierBuilder::to(VkImageLayout layout,
                                             VkPipelineStageFlags2 stage,
                                             VkAccessFlags2 access) {

  barrier_.newLayout = layout;
  barrier_.dstStageMask = stage;
  barrier_.dstAccessMask = access;
  hasTo_ = true;
  return *this;
}

ImageBarrierBuilder &ImageBarrierBuilder::aspect(VkImageAspectFlags aspect) {
  barrier_.subresourceRange.aspectMask = aspect;
  return *this;
}

ImageBarrierBuilder &ImageBarrierBuilder::withRange(uint32_t baseMip,
                                                    uint32_t mipCount,
                                                    uint32_t baseLayer,
                                                    uint32_t layerCount) {

  auto &range = barrier_.subresourceRange;
  range.baseMipLevel = baseMip;
  range.levelCount = mipCount;
  range.baseArrayLayer = baseLayer;
  range.layerCount = layerCount;
  return *this;
}

ImageBarrierBuilder &
ImageBarrierBuilder::queueIndex(uint32_t srcQueueFamilyIndex,
                                uint32_t dstQueueFamilyIndex) {

  barrier_.srcQueueFamilyIndex = srcQueueFamilyIndex;
  barrier_.dstQueueFamilyIndex = dstQueueFamilyIndex;
  return *this;
}

VkImageMemoryBarrier2 ImageBarrierBuilder::build() const {
  if (!hasFrom_ || !hasTo_)
    throw std::logic_error("Image barrier requires both from() and to()");

  if (barrier_.newLayout == VK_IMAGE_LAYOUT_UNDEFINED ||
      barrier_.newLayout == VK_IMAGE_LAYOUT_PREINITIALIZED)
    throw std::invalid_argument("Invalid destination image layout");

  return barrier_;
}

void BarrierBuilder::addBarrier(const VkMemoryBarrier2 &b) {
  memBarriers_.push_back(b);
}
void BarrierBuilder::addBarrier(const VkBufferMemoryBarrier2 &b) {
  bufBarriers_.push_back(b);
}
void BarrierBuilder::addBarrier(const VkImageMemoryBarrier2 &b) {
  imgBarriers_.push_back(b);
}

VkDependencyInfo BarrierBuilder::build() {
  VkDependencyInfo info{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
  info.dependencyFlags = 0;
  info.memoryBarrierCount = static_cast<uint32_t>(memBarriers_.size());
  info.pMemoryBarriers = memBarriers_.data();
  info.bufferMemoryBarrierCount = static_cast<uint32_t>(bufBarriers_.size());
  info.pBufferMemoryBarriers = bufBarriers_.data();
  info.imageMemoryBarrierCount = static_cast<uint32_t>(imgBarriers_.size());
  info.pImageMemoryBarriers = imgBarriers_.data();
  return info;
}

void BarrierBuilder::clear() {
  memBarriers_.clear();
  bufBarriers_.clear();
  imgBarriers_.clear();
}

void BarrierBuilder::createBarrier(VkCommandBuffer cmd) {
  auto dependency = build();
  vkCmdPipelineBarrier2(cmd, &dependency);
  clear();
}
} // namespace engine
