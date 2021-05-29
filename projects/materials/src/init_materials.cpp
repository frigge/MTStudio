#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

void create_and_init_materials(RenderGraph::Graph &graph,
                               Renderer &          renderer,
                               const char *        asset_module_path,
                               const char *        material_module_path)
{
	String str = String().format("%s/scene", asset_module_path);
	if (!graph.assetNodeMap.contains(str.begin())) return;
	auto &assetNode = graph.getAssetNode(str.begin());
	str.format("%s/mat_type", material_module_path);
	if (!graph.bufferNodeMap.contains(str.begin())) return;
	auto &matTypeBufferNode = graph.getBufferNode(str.begin());
	str.format("%s/albedo", material_module_path);
	auto &albedoBufferNode = graph.getBufferNode(str.begin());
	str.format("%s/specular", material_module_path);
	auto &specularBufferNode = graph.getBufferNode(str.begin());
	str.format("%s/roughness", material_module_path);
	auto &roughnessBufferNode = graph.getBufferNode(str.begin());
	str.format("%s/metalness", material_module_path);
	auto &metalnessBufferNode = graph.getBufferNode(str.begin());
	str.format("%s/occlusion", material_module_path);
	auto &occlusionBufferNode = graph.getBufferNode(str.begin());
	
	uint32_t objectCnt = assetNode.objects.meshData.perMesh.firstVertex.size();
	matTypeBufferNode.size   = sizeof(uint32_t) * objectCnt;
	albedoBufferNode.size    = sizeof(glm::vec4) * objectCnt;
	specularBufferNode.size  = sizeof(float) * objectCnt;
	roughnessBufferNode.size = sizeof(float) * objectCnt;
	metalnessBufferNode.size = sizeof(float) * objectCnt;
	occlusionBufferNode.size = sizeof(float) * objectCnt;
	
	matTypeBufferNode.create(&graph, &renderer);
	albedoBufferNode.create(&graph, &renderer);
	specularBufferNode.create(&graph, &renderer);
	roughnessBufferNode.create(&graph, &renderer);
	metalnessBufferNode.create(&graph, &renderer);
	occlusionBufferNode.create(&graph, &renderer);
	
	BufferMapper matTypeMapper(matTypeBufferNode.buffers[0]);
	BufferMapper albedoMapper(albedoBufferNode.buffers[0]);
	BufferMapper specularMapper(specularBufferNode.buffers[0]);
	BufferMapper roughnessMapper(roughnessBufferNode.buffers[0]);
	BufferMapper metalnessMapper(metalnessBufferNode.buffers[0]);
	BufferMapper occlusionMapper(occlusionBufferNode.buffers[0]);
	
	auto *matTypeData   = (uint32_t *)matTypeMapper.data;
	auto *albedoData    = (glm::vec4 *)albedoMapper.data;
	auto *specularData  = (float *)specularMapper.data;
	auto *roughnessData = (float *)roughnessMapper.data;
	auto *metalnessData = (float *)metalnessMapper.data;
	auto *occlusionData = (float *)occlusionMapper.data;
	
	for (uint32_t i = 0; i < objectCnt; ++i) {
		matTypeData[i] = 0;
		uint32_t firstTriangle =
			assetNode.objects.meshData.perMesh.firstIndex[i] / 3;
		uint32_t matIdx =
			assetNode.objects.meshData.perTriangle.materials[firstTriangle];
		albedoData[i] =
			glm::vec4(assetNode.objects.materials[matIdx].albedo.value, 1);
		specularData[i] =
			pow(0.4, 2.2); //assetNode.objects.materials[matIdx].specular.value.r;
		roughnessData[i] =
			assetNode.objects.materials[matIdx].roughness.value;
		metalnessData[i] =
			0.0f;
		occlusionData[i] =
			0.0f;
	}
}

void material_gui(App &               app,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  const char *        material_module_path)
{
	auto &scene = app.scenes.sub(app.active_scene);
	auto  idx   = app.commonGPUState.current_selection;
	if (idx == ~0u) return;
	
	String str;
	str.format("%s/scene", scene.modulePath.begin());
	auto &assetNode = graph.getAssetNode(str.begin());
	auto &object    = scene.objects[idx];
	if (object.dataIdx != ~0u) {
		str.format("%s/mat_type", material_module_path);
		auto &matTypeBufferNode = graph.getBufferNode(str.begin());
		str.format("%s/albedo", material_module_path);
		auto &albedoBufferNode = graph.getBufferNode(str.begin());
		str.format("%s/specular", material_module_path);
		auto &specularBufferNode = graph.getBufferNode(str.begin());
		str.format("%s/roughness", material_module_path);
		auto &roughnessBufferNode = graph.getBufferNode(str.begin());
		str.format("%s/metalness", material_module_path);
		auto &metalnessBufferNode = graph.getBufferNode(str.begin());
		str.format("%s/occlusion", material_module_path);
		auto &occlusionBufferNode = graph.getBufferNode(str.begin());
		
		BufferMapper matTypeMapper(matTypeBufferNode.buffers[0]);
		BufferMapper albedoMapper(albedoBufferNode.buffers[0]);
		BufferMapper specularMapper(specularBufferNode.buffers[0]);
		BufferMapper roughnessMapper(roughnessBufferNode.buffers[0]);
		BufferMapper metalnessMapper(metalnessBufferNode.buffers[0]);
		BufferMapper occlusionMapper(occlusionBufferNode.buffers[0]);
		
		auto *matTypeData   = (uint32_t *)matTypeMapper.data;
		auto *albedoData    = (glm::vec4 *)albedoMapper.data;
		auto *specularData  = (float *)specularMapper.data;
		auto *roughnessData = (float *)roughnessMapper.data;
		auto *metalnessData = (float *)metalnessMapper.data;
		auto *occlusionData = (float *)occlusionMapper.data;
		
		ImGui::Text("%s", scene.names[object.nameIdx].begin());
		app.reset |= ImGui::InputInt("Material", (int *)&matTypeData[idx]);
		app.reset |= ImGui::ColorEdit3("Albedo", (float *)&albedoData[idx], ImGuiColorEditFlags_Float);
		app.reset |= ImGui::SliderFloat("Specular", &specularData[idx], 0.f, 1.f);
		app.reset |= ImGui::SliderFloat("Roughness", &roughnessData[idx], 0.f, 1.f);
		app.reset |= ImGui::SliderFloat("Metalness", &metalnessData[idx], 0.f, 1.f);
		app.reset |= ImGui::SliderFloat("Occlusion", &occlusionData[idx], 0.f, 1.f);
	}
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

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	create_and_init_materials(
		graph, renderer, "scene_geometry", "pbr_materials");
}


void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	if (graph.bufferNodeMap.contains("pbr_materials/albedo")) {
		if (ImGui::CollapsingHeader("Material")) {
			material_gui(app, graph, renderer, "pbr_materials");
		}
	}
	ImGui::End();
}
}
