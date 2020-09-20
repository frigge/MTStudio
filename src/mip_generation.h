#pragma once

#include "vulkan_include.h"
#include "image.h"

/*
 * Generates mipmaps for the given image by performing VkCmdBlitImage from the
 * reference level to each level beyond it, until numLevels or the image's last
 * mip level are reached.
 * 
 * Necessary steps are queued into cmdBuf.
*/
void generate_mips(vk::CommandBuffer &cmdBuf,
                   Image &            image,
                   vk::Filter         filter         = vk::Filter::eNearest,
                   uint32_t           referenceLevel = 0,
                   uint32_t           numLevels      = 256);