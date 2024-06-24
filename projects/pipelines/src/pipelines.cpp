#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#define EXECUTION_ENGINE_INTERFACE_IMPL
#include "../../utils/execution_engine/src/execution_engine.h"

void update_from_scene_graph(App &app,
							 RenderGraph::AssetNode  &assetNode,
                             Scene                   &scene,
                             RenderGraph::BufferNode &bufferNode)
{
	for (auto &buffer : bufferNode.buffers) {
		BufferMapper mapper(buffer);
		std::memset(mapper.data, 0, buffer.ref.size);

		if (assetNode.indexBufferIdx < ~0u) {
			auto *data = (VkDrawIndexedIndirectCommand *)mapper.data;
			for (auto &obj : scene.objects.list) {
				if (obj.type != SceneObjectType::MESH) continue;
				MeshDesc &mesh = app.meshes[obj.dataIdx];
				data[obj.dataIdx].indexCount = mesh.indexCount;
				data[obj.dataIdx].firstIndex = mesh.firstIndex;
				data[obj.dataIdx].instanceCount = 1;
				data[obj.dataIdx].vertexOffset  = 0;
				data[obj.dataIdx].firstInstance = 0;
			}
		} else {
			auto *data = (VkDrawIndirectCommand *)mapper.data;
			for (auto &obj : scene.objects.list) {
				if (obj.type != SceneObjectType::MESH) continue;
				data[obj.dataIdx].vertexCount =
				    assetNode.objects.meshData.perMesh
				        .triangleCnt[obj.dataIdx] *
				    3;
				data[obj.dataIdx].firstVertex =
				    assetNode.objects.meshData.perMesh.firstVertex[obj.dataIdx];

				data[obj.dataIdx].instanceCount = 1;
				data[obj.dataIdx].firstInstance = 0;
			}
		}
	}
}

void update_indirect_buffer(App                     &app,
                            RenderGraph::AssetNode  &assetNode,
                            RenderGraph::BufferNode &bufferNode)
{
	auto &scene = app.scenes.sub(app.active_scene);
	if (assetNode.name.startsWith(scene.modulePath)) {
		update_from_scene_graph(app, assetNode, scene, bufferNode);
	} else {
		for (auto &buffer : bufferNode.buffers) {
			BufferMapper mapper(buffer);
			//i am reasonably sure, this is never hit if i have an
			// assetNode with host objects, i will very likely have a
			// scene graph as well.
			if (assetNode.indexBufferIdx < ~0u) {
				auto *data = (VkDrawIndexedIndirectCommand *)mapper.data;
				for (int i = 0; i < assetNode.instanceCount; ++i) {
					data[i].indexCount =
					    assetNode.objects.meshData.perMesh.triangleCnt[i] * 3;
					data[i].firstIndex =
					    assetNode.objects.meshData.perMesh.firstIndex[i];

					data[i].instanceCount = 1;
					data[i].vertexOffset  = 0;
					data[i].firstInstance = 0;
				}
			} else {
				auto *data = (VkDrawIndirectCommand *)mapper.data;
				for (int i = 0; i < assetNode.instanceCount; ++i) {
					data[i].vertexCount =
					    assetNode.objects.meshData.perMesh.triangleCnt[i] * 3;
					data[i].firstVertex =
					    assetNode.objects.meshData.perMesh.firstVertex[i];

					data[i].instanceCount = 1;
					data[i].firstInstance = 0;
				}
			}
		}
	}
}

void init_indirect_buffer(App &app,
						  RenderGraph::Graph &    graph,
                          Renderer &              renderer,
                          RenderGraph::AssetNode &assetNode)
{
	if (assetNode.indirectBufferIdx == ~0u) return;

	auto &bufferNode = graph.bufferNodes[assetNode.indirectBufferIdx];

	if (!bufferNode.usage) return;

	if (bufferNode.buffers.empty()) {
		size_t needed_size =
		    assetNode.maxObjectCount * sizeof(VkDrawIndexedIndirectCommand);
		if (assetNode.indexBufferIdx == ~0u) {
			needed_size =
			    assetNode.instanceCount * sizeof(VkDrawIndirectCommand);
		}

		if (needed_size > bufferNode.size) { bufferNode.size = needed_size; }
		bufferNode.create(&graph, &renderer);
	}

	update_indirect_buffer(app, assetNode, bufferNode);
}

void executeGraphicsPipeline(RenderGraph::PipelineNode &pipeline,
                             RenderGraph::Graph        *graph,
                             Renderer                  *renderer,
                             vk::CommandBuffer          cmd,
                             uint32_t                   width,
                             uint32_t                   height)
{
	auto &graphicsPipeline = renderer->graphicsPipelines[pipeline.idx];
	graphicsPipeline.bind(cmd);

    pipeline.bindDescriptorSets(graph, renderer, cmd);

    for (auto assetIdx : pipeline.assets) {
        auto &assetNode = graph->assetNodes[assetIdx];
		assetNode.bindAttributes(graph, renderer, cmd);

		uint32_t pointCount = 0;
		VkBuffer indexBuffer = nullptr;
		if (assetNode.indexBufferIdx < ~0u) {
			auto &indexBufferNode =
			    graph->bufferNodes[assetNode.indexBufferIdx];
			//TODO there could be one index buffer per frame in flight
			auto idxBufRef = indexBufferNode.getBuffer().ref;
			indexBuffer    = idxBufRef.vkbuffer;

			uint32_t indexSize = sizeof(uint32_t);
			if (assetNode.indexType == vk::IndexType::eUint16) {
				indexSize = sizeof(uint16_t);
			}
			pointCount = idxBufRef.size / indexSize;
		} else {
			pointCount = assetNode.instanceCount;
		}

		if (assetNode.indirectBufferIdx != ~0u) {
			auto &indirectBuffer =
			    graph->bufferNodes[assetNode.indirectBufferIdx];
			if (indexBuffer) {
#ifdef __APPLE__
				BufferMapper indirectMapper(indirectBuffer.getBuffer());
				auto        *indirectData =
				    (VkDrawIndexedIndirectCommand *)indirectMapper.data;
				//TODO iterate over the scene graph directly
				for (uint32_t objIdx = 0; objIdx < assetNode.instanceCount;
				     ++objIdx) {
					cmd.pushConstants(graphicsPipeline.pipelineLayout,
					                  vk::ShaderStageFlagBits::eVertex,
					                  0,
					                  sizeof(uint32_t),
					                  &objIdx);
				}
#else
				size_t command_size = sizeof(VkDrawIndexedIndirectCommand);
				size_t num_objects =
				    indirectBuffer.getBuffer().ref.size / command_size;
				cmd.drawIndexedIndirect(indirectBuffer.getBuffer().ref.vkbuffer,
				                        0,
				                        num_objects,
				                        command_size);
#endif
			} else {
				cmd.drawIndirect(indirectBuffer.getBuffer().ref.vkbuffer,
				                 0,
				                 assetNode.instanceCount,
				                 sizeof(VkDrawIndirectCommand));
			}
		} else if (indexBuffer) {
			cmd.drawIndexed(pointCount, assetNode.instanceCount, 0, 0, 0);
		} else {
			cmd.draw(pointCount, 1, assetNode.vertexOffset, 0);
		}
	}
}

void executeComputePipeline(RenderGraph::PipelineNode &pipeline,
                            RenderGraph::Graph *       graph,
                            Renderer *                 renderer,
                            vk::CommandBuffer          cmd)
{
	auto &computePipeline = renderer->computePipelines[pipeline.idx];
	computePipeline.bind(cmd);

    pipeline.bindDescriptorSets(graph, renderer, cmd);

    if (pipeline.compute_threads > 0)
		cmd.dispatch(pipeline.compute_threads / 64, 1, 1);
}

void executeRaytracingPipeline(RenderGraph::PipelineNode &pipeline,
                               RenderGraph::Graph        *graph,
                               Renderer                  *renderer,
                               vk::CommandBuffer          cmd,
                               uint32_t                   width,
                               uint32_t                   height)
{
	auto &rtPipeline = renderer->raytracingPipelines[pipeline.idx];
	rtPipeline.bind(cmd);

    if (!renderer->ctx.supportedDeviceExtensions.contains("VK_NV_ray_tracing"))
        return;
    pipeline.bindDescriptorSets(graph, renderer, cmd);

    size_t stride = pipeline.shaderBindingTable.ref.size / pipeline.shaders.size();
    vk::Buffer missShader;
    vk::Buffer hitShader;

    if (pipeline.missShaderOffset) {
        missShader = pipeline.shaderBindingTable.ref.vkbuffer;
    }
    if (pipeline.hitShaderOffset) {
        hitShader = pipeline.shaderBindingTable.ref.vkbuffer;
    }

    cmd.traceRaysNV(pipeline.shaderBindingTable.ref.vkbuffer,
                    pipeline.raygenShaderOffset,
                    missShader,
                    pipeline.missShaderOffset,
                    stride,
                    hitShader,
                    pipeline.hitShaderOffset,
                    stride,
                    nullptr,
                    0,
                    0,
                    width,
                    height,
                    1,
                    renderer->ctx.dldi);
}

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

void MT_DLL_EXPORT eval(App &                    app,
                        RenderGraph::Graph &     graph,
                        Renderer &               renderer,
                        ExecutionEngine::Engine *engine,
                        uint32_t                 nIdx);

void executePipeline(RenderGraph::PipelineNode &pNode,
                     RenderGraph::Graph *       graph,
                     Renderer *                 renderer,
                     vk::CommandBuffer          cmd,
                     uint32_t                   width,
                     uint32_t                   height)
{
	if (!pNode.enabled) return;
	switch (pNode.type) {
	case RenderGraph::PipelineType::Graphics: {
		executeGraphicsPipeline(pNode, graph, renderer, cmd, width, height);
		break;
	}
	case RenderGraph::PipelineType::Compute: {
		executeComputePipeline(pNode, graph, renderer, cmd);
		break;
	}
	case RenderGraph::PipelineType::Raytracing: {
		if (!renderer->ctx.supportedDeviceExtensions.contains(
		        "VK_NV_ray_tracing"))
			return;
		executeRaytracingPipeline(
		    pNode, graph, renderer, cmd, width, height);
		break;
	}
	default: break;
	}

	// for (uint32_t idx : pNode.descriptorSets) {
	// 	auto &descNode = graph->descriptorSetNodes[idx];
	// 	for (const auto &descriptor : descNode.descriptors) {
	// 		if (descriptor.type == vk::DescriptorType::eStorageBuffer) {
	// 			auto &bufferNode = graph->bufferNodes[descriptor.idx];
	// 			assert(!bufferNode.buffers.empty());
	// 			cmd.pipelineBarrier(
	// 			    vk::PipelineStageFlagBits::eBottomOfPipe,
	// 			    vk::PipelineStageFlagBits::eTopOfPipe,
	// 			    {},
	// 			    {vk::MemoryBarrier(vk::AccessFlagBits::eMemoryWrite,
	// 			                       vk::AccessFlagBits::eMemoryRead |
	// 			                           vk::AccessFlagBits::eMemoryWrite)},
	// 			    {},
	// 			    {});
	// 		}
	// 	}
	// }
}

void recordCommandBuffer(RenderGraph::RenderPassNode & rpNode,
                         RenderGraph::Graph* graph,
                         Renderer* renderer)
{
    uint32_t renderPassIdx = graph->renderPassNodeMap[rpNode.name];
    auto &pass = renderer->passes[renderPassIdx];

    if(pass.getCommandBuffer().initialized) return;

    auto cmd = pass.beginSubCommandBuffer();
	if (!pass.isGraphicsPass)
		rpNode.preTransitions();

	for (uint32_t pipelineIdx : rpNode.pipelines) {
		auto &pipelineNode = graph->pipelineNodes[pipelineIdx];
		executePipeline(
		    pipelineNode, graph, renderer, cmd, rpNode.width, rpNode.height);
	}

	if (!pass.isGraphicsPass)
		rpNode.postTransitions();

    CHECK_VK_ERROR(cmd.end());
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	EXECUTION_ENGINE_INIT_INTERFACE(app);

    auto expIdx = app.experiments.map["pipelines"];
    if (expIdx != app.experiments.size() - 1) {
		// Sanity check - we want to be last to ensure that if a commandbuffer
		// is to be replaced, it happens before the next frame.
		fprintf(
		    stderr,
		    "WARNING: The 'pipelines' module is not the final one of this "
		    "project! If this warning confuses you, that's probably wrong.\n");
	}

	for (auto &pNode : graph.pipelineNodes) {
		if (pNode.renderPassIdx == ~0u) continue;
		switch (pNode.type) {
		case RenderGraph::PipelineType::Compute: {
			// Since compute shaders are often used for per pixel post
			// processing effect, we assume, by default, that we want to
			// execute it once for each pixel of the output image.  Change
			// "compute_threads" to something >0 on the PipelineNode to
			// override this.
			auto &rpNode = graph.renderPassNodes[pNode.renderPassIdx];
			int width;
			int height;
			if (rpNode.inherit_swapchain_resolution) {
				width  = renderer.ctx.swapchains[0].width; // TODO: figgure out which swapchain to use KARL
				height = renderer.ctx.swapchains[0].height; // defaults to main swapchain
			} else {
				width  = rpNode.width;
				height = rpNode.height;
			}
			if (pNode.compute_threads == 0) {
				pNode.compute_threads = width * height + 64;
			}
			
		} break;

		case RenderGraph::PipelineType::Graphics: {
#ifdef __APPLE__
			pNode.pushConstants.add({4, vk::ShaderStageFlagBits::eVertex});
#endif
			for (auto assetNodeIdx : pNode.assets) {
				auto &assetNode = graph.assetNodes[assetNodeIdx];
				init_indirect_buffer(app, graph, renderer, assetNode);
			}
		}
		default: continue;
		}
	}
}

void eval(App                     &app,
          RenderGraph::Graph      &graph,
          Renderer                &renderer,
          ExecutionEngine::Engine *engine,
          uint32_t                 nIdx)
{
	// modules can have multiple nodes associated with it
    const auto &name = engine->nodes.sub(nIdx).name;
    if (name == "pipelines") {
		for (uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size();
		     ++rpIdx) {
			auto &rpNode = graph.renderPassNodes[rpIdx];
			// TODO since this is called before the imgui update/rendering
			// stuff, we have to hardcode this here for now.
			if (rpNode.name != "imgui/imgui") {
				recordCommandBuffer(rpNode, &graph, &renderer);
			}
		}
	} else if (graph.renderPassNodeMap.contains(name)) {
		recordCommandBuffer(
		    graph.renderPassNodes[graph.renderPassNodeMap[name]],
		    &graph,
		    &renderer);
	}
    ExecutionEngine::mark_finished(nIdx);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	for (uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size(); ++rpIdx) {
		auto &rpNode = graph.renderPassNodes[rpIdx];
		// TODO since this is called before the imgui update/rendering
		// stuff, we have to hardcode this here for now.
		if (rpNode.name != "imgui/imgui") {
			recordCommandBuffer(rpNode, &graph, &renderer);
		}
	}
}
}
