#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "hmd_presenter.h"
#include "openvr_presenter.h"

OpenVRContext* g_openVRContext = nullptr;

#if defined(DEBUG)
#define DBG_PRINT(txt, ...) printf(txt,## __VA_ARGS__)
#else
#define DBG_PRINT() do {} while (0)
#endif

inline bool init_context()
{
	if (!g_openVRContext) g_openVRContext = new OpenVRContext();
	if (g_openVRContext && !g_openVRContext->isOpen()) {
		bool b = g_openVRContext->init();
		if (b) DBG_PRINT("OpenVR context successfully established\n");
		return b;
	}
	return g_openVRContext && g_openVRContext->isOpen();
}

void make_two_eyes(RenderGraph::Graph &graph,
                   Renderer &          renderer,
                   uint32_t            rpIdx,
                   uint32_t            i)
{
	RenderGraph::RenderPassNode &rpNode = graph.renderPassNodes[rpIdx];
	RenderPass &                 pass   = renderer.passes[rpIdx];

	size_t const viewportCount =
	    size_t((std::max)(vr::EVREye::Eye_Left, vr::EVREye::Eye_Right)) + 1;
	float const width  = float(g_openVRContext->renderWidth),
	            height = float(g_openVRContext->renderHeight);

	Array<vk::Viewport> viewports;
	Array<vk::Rect2D>   scissors;
	viewports.resize(viewportCount);
	scissors.resize(viewportCount);

	// left eye
	viewports[vr::Eye_Left] = vk::Viewport(0.0f,  // x
	                                       0.0f,  // y
	                                       width,
	                                       height,
	                                       0.0f,  // minDepth
	                                       1.0f   // maxDepth
	);
	scissors[vr::Eye_Left]  = vk::Rect2D(
        {0i32, 0i32},  // offset
        {g_openVRContext->renderWidth, g_openVRContext->renderHeight}  // extent
    );

	// right eye
	viewports[vr::Eye_Right] = vk::Viewport{
	    float(g_openVRContext->renderWidth),  // x
	    0.0f,                                 // y
	    width,
	    height,
	    0.0f,  // minDepth
	    1.0f   // maxDepth
	};
	scissors[vr::Eye_Right] = vk::Rect2D(
	    {int32_t(g_openVRContext->renderWidth), 0i32},                 // offset
	    {g_openVRContext->renderWidth, g_openVRContext->renderHeight}  // extent
	);

	// record draw on rpNode
	{
		vk::CommandBuffer cmd = pass.beginSubCommandBuffer(i);
		rpNode.preTransitions(&graph, &renderer, i);
		for (uint32_t pipelineIdx : rpNode.pipelines) {
			RenderGraph::PipelineNode &pipelineNode =
			    graph.pipelineNodes[pipelineIdx];
			// record once per viewport
			pipelineNode.bindDescriptorSets(&graph, &renderer, i, cmd);
			Pipeline *        pipeline = pipelineNode.getPipeline(&renderer);
			GraphicsPipeline &gPipeline =
			    renderer.graphicsPipelines[pipelineNode.idx];
			gPipeline.viewports = viewports;
			gPipeline.scissors  = scissors;
			gPipeline.viewportState.setPViewports(gPipeline.viewports.begin());
			gPipeline.viewportState.setPScissors(gPipeline.scissors.begin());
			gPipeline.viewportState.setViewportCount(viewportCount);
			gPipeline.viewportState.setScissorCount(viewportCount);

			{  // begin pipeline.bind
				cmd.bindPipeline(pipeline->bindPoint, pipeline->pipeline);
				cmd.setViewport(0, viewportCount, viewports.begin());
				cmd.setScissor(0, viewportCount, scissors.begin());
			}  // end pipeline.bind

			pipelineNode.executeGraphics(&graph, &renderer, i, cmd);

			for (uint32_t idx : pipelineNode.descriptorSets) {
				RenderGraph::DescriptorSetNode &descNode =
				    graph.descriptorSetNodes[idx];
				for (auto const &descriptor : descNode.descriptors) {
					if (descriptor.type == vk::DescriptorType::eStorageBuffer) {
						RenderGraph::BufferNode &bufferNode =
						    graph.bufferNodes[descriptor.idx];
						assert(!bufferNode.buffers.empty());
						cmd.pipelineBarrier(
						    vk::PipelineStageFlagBits::eBottomOfPipe,
						    vk::PipelineStageFlagBits::eTopOfPipe,
						    {},
						    {vk::MemoryBarrier(
						        vk::AccessFlagBits::eMemoryWrite,
						        vk::AccessFlagBits::eMemoryRead |
						            vk::AccessFlagBits::eMemoryWrite)},
						    {},
						    {});
					}
				}
			}
		}
		rpNode.postTransitions(&graph, &renderer, i);
		cmd.end();
	}
}


extern "C" {

bool get_instance_extensions(Array<String> &instanceExtensionsOut)
{
	if (!init_context()) return false;

	// get instance extensions into space separated char array
	uint32_t len =
	    vr::VRCompositor()->GetVulkanInstanceExtensionsRequired(nullptr, 0ui32);
	char *buf = new char[len];
	buf[0]    = '\0';
	vr::VRCompositor()->GetVulkanInstanceExtensionsRequired(buf, len);

	// explode at spaces and store in instanceExtensionsOut
	String curExtStr;
	for (uint32_t i = 0; i < len && buf[i] != '\0'; i++) {
		if (buf[i] == ' ') {
			instanceExtensionsOut.add(String());
			instanceExtensionsOut.last() = std::move(curExtStr);
			curExtStr.clear();
		} else {
			curExtStr.add(buf[i]);
		}
	}
	if (!curExtStr.empty()) {
		instanceExtensionsOut.add(String());
		instanceExtensionsOut.last() = std::move(curExtStr);
	}

	delete[] buf;

	return true;
}

bool get_device_extensions(VkPhysicalDevice physicalDevice, Array<String>& deviceExtensionsOut)
{
	if (!init_context()) return false;

	// get device extensions into space separated char array
	uint32_t len = vr::VRCompositor()->GetVulkanDeviceExtensionsRequired(
	    (VkPhysicalDevice_T *)physicalDevice, nullptr, 0ui32);
	char *buf = new char[len];
	buf[0]    = '\0';
	vr::VRCompositor()->GetVulkanDeviceExtensionsRequired(
	    (VkPhysicalDevice_T *)physicalDevice, buf, len);

	// explode at spaces and store in deviceExtensionsOutString curExtStr;
	String curExtStr;
	for (uint32_t i = 0; i < len && buf[i] != '\0'; i++) {
		if (buf[i] == ' ') {
			deviceExtensionsOut.add(curExtStr);
			curExtStr.clear();
		} else {
			curExtStr.add(buf[i]);
		}
	}
	if (!curExtStr.empty()) { deviceExtensionsOut.add(curExtStr); }

	delete[] buf;

	return true;
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	if (!init_context()) return;

	auto &gbufferPass =
	    graph.renderPassNodes[graph.renderPassNodeMap["gbuffer/gbuffer"]];
	gbufferPass.customDraw                   = true;
	gbufferPass.inherit_swapchain_resolution = false;
	// TODO: this resolution should also apply to the swapchain
	gbufferPass.width  = g_openVRContext->renderWidth * 2ui32;
	gbufferPass.height = g_openVRContext->renderHeight;
}


void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static bool initialized = false;
	if (!initialized && g_openVRContext->isOpen()) {
		initialized = true;
		for (uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size();
		     ++rpIdx) {
			if (graph.renderPassNodes[rpIdx].name.endsWith("gbuffer")) {
				for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
					make_two_eyes(graph, renderer, rpIdx, i);
				}
			}
		}
	}
}

void hmd_present(App &               app,
                 RenderGraph::Graph &graph,
                 Renderer &          renderer,
                 uint32_t            idx,
                 float               delta)
{
	if (!g_openVRContext || !g_openVRContext->isOpen())
		return;
	//else if (graph.queues.size() < 3)
	//	return;

	OpenVRPresenter::present(*g_openVRContext, graph, renderer, idx);
}

}
