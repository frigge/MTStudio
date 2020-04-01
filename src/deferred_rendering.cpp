#include "glm_include.h"
#include "rendergraph.h"
#include "scene_config.h"
#include "deferred_rendering.h"

void material_gui(RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  const char *        name,
                  glm::vec4 *         albedo,
                  float *             roughness)
{
	ImGui::Text(name);
	app.reset |= ImGui::ColorEdit3(
	    "Albedo", (float *)albedo, ImGuiColorEditFlags_Float);

	app.reset |= ImGui::SliderFloat("Roughness", roughness, 0.f, 1.f);
}

namespace
{
}  // namespace

void init_deferred_rendering(GLFWwindow *        window,
                             RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             const SceneConfig & cfg)
{
	loadScene(graph,
	          renderer,
	          graph.getAssetNode("scene_geometry/scene"),
	          cfg.geometry_file);

	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	auto &albedoBufferNode = graph.getBufferNode("pbr_materials/albedo");
	auto &roughnessBufferNode = graph.getBufferNode("pbr_materials/roughness");
	uint32_t objectCnt =
	    assetNode.objects.meshData.perObject.firstVertex.size();
	albedoBufferNode.size  = sizeof(glm::vec4) * objectCnt;
	roughnessBufferNode.size  = sizeof(float) * objectCnt;
	albedoBufferNode.create(&renderer);
	roughnessBufferNode.create(&renderer);

	app.cam.model = glm::inverse(glm::lookAt(
	    glm::vec3(0, 4, 10.0f), glm::vec3(0, 2, 0), glm::vec3(0, 1, 0)));

	{
		BufferMapper albedoMapper(*renderer.ctx.dev,
							albedoBufferNode.buffers[0]);
		BufferMapper roughnessMapper(*renderer.ctx.dev,
							roughnessBufferNode.buffers[0]);
		auto *albedoData = (glm::vec4 *)albedoMapper.data;
		auto *roughnessData = (float *)roughnessMapper.data;
		for (uint32_t i = 0; i < assetNode.objectCount; ++i) {
			uint32_t firstTriangle = assetNode.objects.meshData.perObject.firstIndex[i] / 3;
			uint32_t matIdx = assetNode.objects.meshData.perTriangle.materials[firstTriangle];
			albedoData[i] =
			    glm::vec4(assetNode.objects.materials[matIdx].albedo.value, 1);
			roughnessData[i] =
			    assetNode.objects.materials[matIdx].roughness.value;
		}
	}

	app.gui_callbacks.push_back(
	    {[&renderer, &graph]() {
		     auto idx = app.current_selection - 1;
		     if (idx >= 0) {
			     auto &assetNode = graph.getAssetNode("scene_geometry/scene");
			     auto &albedoBufferNode = graph.getBufferNode("pbr_materials/albedo");
			     auto &roughnessBufferNode = graph.getBufferNode("pbr_materials/roughness");
			     auto &names = assetNode.objects.meshData.perObject.names;
			     BufferMapper albedoMapper(*renderer.ctx.dev,
			                         albedoBufferNode.buffers[0]);
			     BufferMapper roughnessMapper(*renderer.ctx.dev,
			                         roughnessBufferNode.buffers[0]);

			     auto *albedoData = (glm::vec4 *)albedoMapper.data;
			     auto *roughnessData = (float *)roughnessMapper.data;
			     material_gui(graph,
			                  renderer,
			                  names[idx].c_str(),
			                  &albedoData[idx],
			                  &roughnessData[idx]);
		     }
		     return true;
	     },
	     GuiCallback::PROPERTIES});
}
