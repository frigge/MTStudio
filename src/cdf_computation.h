#pragma once

inline void copy_image(vk::CommandBuffer cmd,
                       vk::Image &       src,
                       vk::Image &       dst,
                       uint32_t          width,
                       uint32_t          height,
                       vk::ImageLayout   oldLayout,
                       vk::ImageLayout newLayout = vk::ImageLayout::eUndefined)
{
	using StageFlags  = vk::PipelineStageFlagBits;
	using AccessFlags = vk::AccessFlagBits;

	if (newLayout == vk::ImageLayout::eUndefined) newLayout = oldLayout;

	auto srcBarrier = Image::getMemoryBarrier(src, 1);
	srcBarrier.setSrcAccessMask(AccessFlags::eMemoryWrite)
	    .setDstAccessMask(AccessFlags::eTransferRead)
	    .setOldLayout(oldLayout)
	    .setNewLayout(vk::ImageLayout::eTransferSrcOptimal);

	cmd.pipelineBarrier(StageFlags::eAllCommands,
	                    StageFlags::eTransfer,
	                    {},
	                    {},
	                    {},
	                    {srcBarrier});

	auto dstBarrier = Image::getMemoryBarrier(dst, 1);
	dstBarrier
	    .setSrcAccessMask(AccessFlags::eMemoryWrite | AccessFlags::eMemoryRead)
	    .setDstAccessMask(AccessFlags::eTransferWrite)
	    .setOldLayout(vk::ImageLayout::eUndefined)
	    .setNewLayout(vk::ImageLayout::eTransferDstOptimal);

	cmd.pipelineBarrier(StageFlags::eAllCommands,
	                    StageFlags::eTransfer,
	                    {},
	                    {},
	                    {},
	                    {dstBarrier});

	vk::ImageCopy region;
	region.setExtent({width, height, 1});
	region.srcSubresource.setLayerCount(1).setAspectMask(
	    vk::ImageAspectFlagBits::eColor);
	region.dstSubresource.setLayerCount(1).setAspectMask(
	    vk::ImageAspectFlagBits::eColor);
	cmd.copyImage(src,
	              vk::ImageLayout::eTransferSrcOptimal,
	              dst,
	              vk::ImageLayout::eTransferDstOptimal,
	              1,
	              &region);

	srcBarrier.setOldLayout(vk::ImageLayout::eTransferSrcOptimal)
	    .setNewLayout(oldLayout)
	    .setSrcAccessMask(AccessFlags::eTransferWrite)
	    .setDstAccessMask(AccessFlags::eShaderRead);

	cmd.pipelineBarrier(StageFlags::eTransfer,
	                    StageFlags::eAllCommands,
	                    {},
	                    {},
	                    {},
	                    {srcBarrier});

	dstBarrier.setSrcAccessMask(AccessFlags::eTransferWrite)
	    .setDstAccessMask(AccessFlags::eShaderRead)
	    .setOldLayout(vk::ImageLayout::eTransferDstOptimal)
	    .setNewLayout(newLayout);

	cmd.pipelineBarrier(StageFlags::eTransfer,
	                    StageFlags::eAllCommands,
	                    {},
	                    {},
	                    {},
	                    {dstBarrier});
}

inline void enable_cdf_computation(RenderGraph::Graph &graph,
                                   Renderer &          renderer,
                                   const char *        cdf_module_path,
                                   bool                enable)
{
	String rpname = String().format("%s/cdf_u/rp", cdf_module_path);
	renderer.passes[graph.renderPassNodeMap[rpname.begin()]].enabled = enable;
	rpname.format("%s/cdf_v/rp", cdf_module_path);
	renderer.passes[graph.renderPassNodeMap[rpname.begin()]].enabled = enable;
}
