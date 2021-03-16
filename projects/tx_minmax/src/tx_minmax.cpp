#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
} settings;
}  // namespace

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(App &               app,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void repeatForLevels(RenderGraph::Graph *       graph,
                     Renderer *                 renderer,
                     vk::CommandBuffer &        cmdBuf,
                     Image &                    image,
                     RenderGraph::PipelineNode &pNode,
                     int                        operation,
                     uint32_t                   i)
{
	Pipeline* pipe = pNode.getPipeline(renderer);

	vk::ImageMemoryBarrier barrier{};
	barrier.image               = image.image;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount     = 1;
	barrier.subresourceRange.levelCount     = 1;

	uint32_t w = image.width, h = image.height;
	// Iterate from (ref+1) to whichever is the final level.
	for (uint32_t level = 1; level <= image.levels; level++) {
		// Set barrier to next-lower mip level
		barrier.subresourceRange.baseMipLevel = std::min(level - 1, image.levels-1);
		barrier.oldLayout                     = vk::ImageLayout::eGeneral;
		barrier.newLayout                     = vk::ImageLayout::eGeneral;
		barrier.srcAccessMask = vk::AccessFlagBits::eShaderWrite;
		barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

		// Set up barrier to ensure prior mip level is finished.
		cmdBuf.pipelineBarrier(vk::PipelineStageFlagBits::eComputeShader,
		                       vk::PipelineStageFlagBits::eComputeShader,
		                       (vk::DependencyFlags)0,
		                       {},
		                       {},
		                       {barrier});

		pipe->bind(cmdBuf);
		cmdBuf.pushConstants(pipe->pipelineLayout.get(),
		                  vk::ShaderStageFlagBits::eCompute,
		                  0,
		                  sizeof(uint32_t),
		                  &level);
		cmdBuf.pushConstants(pipe->pipelineLayout.get(),
		                  vk::ShaderStageFlagBits::eCompute,
		                  sizeof(uint32_t),
		                  sizeof(uint32_t),
		                     &operation);
		pNode.bindDescriptorSets(graph, renderer, i, cmdBuf);
		
		cmdBuf.dispatch((w*h+64) / 64, 1, 1);
		w >> 1;
		h >> 1;
	}
	image.setLayout(cmdBuf, vk::ImageLayout::eShaderReadOnlyOptimal);
}


void init_operation_rp(RenderGraph::RenderPassNode& rpNode,
                       App &               app,
                       RenderGraph::Graph &graph,
                       Renderer &          renderer,
                       uint32_t            operation) {
  rpNode.customDraw   = true;

	uint32_t rpIdx = graph.renderPassNodeMap[rpNode.name];
	auto &   pass  = renderer.passes[rpIdx];
	for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
		auto cmd = pass.beginSubCommandBuffer(i);

		rpNode.preTransitions(&graph, &renderer, i);

		for (auto const &pIdx : rpNode.pipelines) {
			auto &pNode    = graph.pipelineNodes[pIdx];
			auto &pipeline = renderer.graphicsPipelines[pNode.idx];

			const auto &descNode =
			    graph.descriptorSetNodes[pNode.descriptorSets[0]];
			const auto &imgNode =
			    graph.imageNodes[descNode
			                         .imageViewMeta[descNode.descriptors[0].idx]
			                         .imageIdx];
			repeatForLevels(&graph,
			                &renderer,
			                cmd,
			                graph.imageStore[imgNode.idx[i]],
			                pNode,
			                operation,
				i);
		}
		rpNode.postTransitions(&graph, &renderer, i);
		cmd.end();
	}
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		auto &rpNode = graph.renderPassNodes[i];
		if (rpNode.name.endsWith("normalize/rp")) {
			for (auto pipelineIdx : rpNode.pipelines) {
				auto &pipeline = graph.pipelineNodes[pipelineIdx];
				auto &descriptorSet =
				    graph.descriptorSetNodes[pipeline.descriptorSets[0]];
				for (uint32_t descriptorIdx = 0;
				     descriptorIdx < descriptorSet.descriptors.size();
				     descriptorIdx++) {
					auto &descriptor = descriptorSet.descriptors[descriptorIdx];
					if (descriptor.type == vk::DescriptorType::eStorageImage) {
						auto &img =
						    graph.imageNodes[descriptorSet
						                         .imageViewMeta[descriptor.idx]
						                         .imageIdx];
						pipeline.compute_threads =
						    img.width * img.height * img.depth + 64;
					}
				}
			}
		}
	}
}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static bool initialized = false;
	if (!initialized) {
		initialized = true;
		for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
			auto &rpNode = graph.renderPassNodes[i];
			if (rpNode.name.endsWith("texture_sum/rp")) {
				init_operation_rp(rpNode, app, graph, renderer, 0);
			}
			if (rpNode.name.endsWith("texture_min/rp")) {
				init_operation_rp(rpNode, app, graph, renderer, 1);
			}
			if (rpNode.name.endsWith("texture_max/rp")) {
				init_operation_rp(rpNode, app, graph, renderer, 2);
			}
		if (graph.imageNodeMap.contains("random_tex")) {
			// Noise debug texture
			auto &imageNode = graph.getImageNode("random_tex");
			for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
				auto tmpTex = Texture{
				    imageNode.width, imageNode.height, VK_FORMAT_R32_SFLOAT};
				auto *data = (float *)tmpTex.data();
				for (size_t i = 0; i < imageNode.width * imageNode.height;
				     i++) {
					data[i] = float(rand()) / INT_MAX;
				}
				RenderGraph::uploadTexture(&renderer,
				                           tmpTex,
				                           graph.imageStore[imageNode.idx[i]],
				                           false);
			}
		}
	}
}
}
