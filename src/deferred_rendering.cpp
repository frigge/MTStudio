#include "glm_include.h"
#include "rendergraph.h"
#include "scene_config.h"
#include "deferred_rendering.h"

void create_and_init_materials(RenderGraph::Graph &graph,
                               Renderer &          renderer,
                               const char *        asset_module_path,
                               const char *        material_module_path)
{
	String str;
	str.format("%s/scene", asset_module_path);
	auto &assetNode = graph.getAssetNode(str.begin());
	str.zero();
	str.format("%s/albedo", material_module_path);
	auto &albedoBufferNode = graph.getBufferNode(str.begin());
	str.zero();
	str.format("%s/roughness", material_module_path);
	auto &roughnessBufferNode = graph.getBufferNode(str.begin());

	uint32_t objectCnt =
	    assetNode.objects.meshData.perObject.firstVertex.size();
	albedoBufferNode.size  = sizeof(glm::vec4) * objectCnt;
	roughnessBufferNode.size  = sizeof(float) * objectCnt;
	albedoBufferNode.create(&renderer);
	roughnessBufferNode.create(&renderer);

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

void material_gui(App &               app,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  const char *        asset_module_path,
                  const char *        material_module_path)
{
	auto idx = app.current_selection - 1;

	if (idx >= 0) {
		String str;
		str.format("%s/scene", asset_module_path);
		auto &assetNode = graph.getAssetNode(str.begin());
		str.zero();
		str.format("%s/albedo", material_module_path);
		auto &albedoBufferNode = graph.getBufferNode(str.begin());
		str.zero();
		str.format("%s/roughness", material_module_path);
		auto &roughnessBufferNode = graph.getBufferNode(str.begin());

		BufferMapper albedoMapper(*renderer.ctx.dev,
							albedoBufferNode.buffers[0]);
		BufferMapper roughnessMapper(*renderer.ctx.dev,
							roughnessBufferNode.buffers[0]);
		auto &names = assetNode.objects.meshData.perObject.names;

		auto *albedoData = (glm::vec4 *)albedoMapper.data;
		auto *roughnessData = (float *)roughnessMapper.data;

		ImGui::Text(names[idx].c_str());
		app.reset |= ImGui::ColorEdit3(
			"Albedo", (float *)&albedoData[idx], ImGuiColorEditFlags_Float);

		app.reset |= ImGui::SliderFloat("Roughness", &roughnessData[idx], 0.f, 1.f);
	}
}

namespace
{
}  // namespace

void init_deferred_rendering(App &               app,
                             GLFWwindow *        window,
                             RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             const SceneConfig & cfg)
{
	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);
	uint32_t camIdx           = app.scenes[app.active_scene].camIdx;
	app.cameras[camIdx].model = glm::inverse(glm::lookAt(
	    glm::vec3(0, 4, 10.0f), glm::vec3(0, 2, 0), glm::vec3(0, 1, 0)));

	create_and_init_materials(
	    graph, renderer, "scene_geometry", "pbr_materials");

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
		     material_gui(
		         app, graph, renderer, "scene_geometry", "pbr_materials");
		     return true;
	     },
	     GuiCallback::PROPERTIES});
}
