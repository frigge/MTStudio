#include "mip_generation.h"


void generate_mips(vk::CommandBuffer &cmdBuf,
                   Image &        image,
                   vk::Filter         filter,
                   uint32_t           referenceLevel,
                   uint32_t         numLevels)
{
	image.setLayout(cmdBuf, vk::ImageLayout::eTransferDstOptimal);
	VkImageMemoryBarrier barrier{};
	barrier.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.image               = image.image;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount     = 1;
	barrier.subresourceRange.levelCount     = 1;

	// Calculate initial size based on referenceLevel
	uint32_t mipWidth  = image.width >> referenceLevel;
	uint32_t mipHeight = image.height >> referenceLevel;
	uint32_t maxMipLevel = std::min(image.levels, referenceLevel + 1 + numLevels);

	// Common blit info
	vk::ImageBlit blit{};
	blit.srcOffsets[0]                 = vk::Offset3D{0, 0, 0};
	// TODO cover other cases... derive from format
	blit.srcSubresource.aspectMask     = vk::ImageAspectFlagBits::eColor;
	blit.dstSubresource.aspectMask     = vk::ImageAspectFlagBits::eColor;

	blit.srcSubresource.mipLevel       = 0;
	blit.srcSubresource.baseArrayLayer = 0;
	blit.srcSubresource.layerCount     = 1;
	blit.dstOffsets[0]                 = vk::Offset3D{0, 0, 0};
	blit.dstSubresource.baseArrayLayer = 0;
	blit.dstSubresource.layerCount     = 1;

	// Iterate from (ref+1) to whichever is the final level.
	for (uint32_t i = std::min(referenceLevel + 1, image.levels - 1);
	     i < maxMipLevel;
	     i++) {
		// Set barrier to next-lower mip level
		barrier.subresourceRange.baseMipLevel = i - 1;
		barrier.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		barrier.newLayout     = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
		barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;

		// Set up barrier to ensure prior mip level is finished.
		cmdBuf.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                       vk::PipelineStageFlagBits::eTransfer,
		                       (vk::DependencyFlags)0,
		                       {},
		                       {},
		                       {barrier});

		// Set blit source
		blit.srcSubresource.mipLevel = i - 1;
		blit.srcOffsets[1] =
		    vk::Offset3D{int32_t(mipWidth), int32_t(mipHeight), 1};

		// Set blit target
		blit.dstSubresource.mipLevel = i;
		blit.dstOffsets[1] =
		    vk::Offset3D{int32_t(mipWidth > 1 ? mipWidth / 2 : 1),
		                 int32_t(mipHeight > 1 ? mipHeight / 2 : 1),
		                 1};

		// Execute blit
		cmdBuf.blitImage(image.image,
		                 vk::ImageLayout::eTransferSrcOptimal,
		                 image.image,
		                 vk::ImageLayout::eTransferDstOptimal,
		                 {blit},
		                 filter);

		mipWidth = mipWidth >> 1;
		mipHeight = mipHeight >> 1;
	}
	image.setLayout(cmdBuf, vk::ImageLayout::eShaderReadOnlyOptimal);
}
