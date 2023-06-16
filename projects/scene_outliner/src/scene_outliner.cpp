#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "transform_hierarchy.h"

#define EXECUTION_ENGINE_INTERFACE_IMPL
#include "../../utils/execution_engine/src/execution_engine.h"

namespace
{
    ImGuiTreeNodeFlags leafFlags = ImGuiTreeNodeFlags_Leaf |
            ImGuiTreeNodeFlags_NoTreePushOnOpen |
            ImGuiTreeNodeFlags_Bullet;
    ImGuiTreeNodeFlags innerFlags =
            ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;

	struct {
		uint32_t transformNodeIdx = ~0u;
		uint32_t pointLightsNodeIdx = ~0u;
		uint32_t areaLightsNodeIdx = ~0u;
		uint32_t cameraNodeIdx = ~0u;
	} settings;
}  // namespace

extern "C" {
//implemented in transformation_hierarchy.cpp
void MT_DLL_EXPORT apply_transforms_to_leaves(App                &app,
                                              RenderGraph::Graph &graph,
                                              Renderer           &renderer,
                                              uint32_t            objIdx,
                                              glm::mat4  *meshTransformations,
                                              PointLight *pointLights,
                                              AreaLight  *areaLights,
                                              glm::mat4   trans);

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

void draw_object_gui(App &               app,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     Scene &             scene)
{
    if (ImGui::CollapsingHeader("Object")) {
        if (app.commonGPUState.current_selection < ~0u) {
            auto        objIdx = app.commonGPUState.current_selection;
            auto &      obj    = scene.objects.sub(objIdx);
            const char *name   = scene.objects.keys[obj.idx].begin();

            PointLight *pointLights    = nullptr;
            AreaLight * areaLights     = nullptr;
            glm::mat4 * meshTransforms = nullptr;
            if (graph.bufferNodeMap.contains("lights") &&
            !graph.getBufferNode("lights").buffers.empty()) {
                pointLights = (PointLight *)graph.getBufferNode("lights")
                        .buffers[0]
                        .map();
            }
            if (graph.bufferNodeMap.contains("area_lights") &&
            !graph.getBufferNode("area_lights").buffers.empty()) {
                areaLights = (AreaLight *)graph.getBufferNode("area_lights")
                        .buffers[0]
                        .map();
            }
            String str =
                    String().format("%s/transformations", scene.modulePath.begin());
            uint32_t transNodeIdx = ~0u;

            if (graph.bufferNodeMap.contains(str)) {
                transNodeIdx     = graph.bufferNodeMap[str];
                auto &bufferNode = graph.bufferNodes[transNodeIdx];
                if (!bufferNode.buffers.empty()) {
                    meshTransforms = (glm::mat4 *)bufferNode.buffers[0].map();
                }
            }
            ImGui::Text("%s", name);
			ImGui::Text("Data Idx: %i", obj.dataIdx);
            bool  changed = false;
            auto &trans   = scene.transformations[obj.idx];
            changed |= ImGui::DragFloat3("Translation", (float *)&trans[3]);
            glm::vec3 scale(glm::length(trans[0]),
                            glm::length(trans[1]),
                            glm::length(trans[2]));
            if (ImGui::DragFloat3("Scale", (float *)&scale)) {
                trans[0] =
                        scale.x > 0 ? glm::normalize(trans[0]) * scale.x : trans[0];
                trans[1] =
                        scale.y > 0 ? glm::normalize(trans[1]) * scale.y : trans[1];
                trans[2] =
                        scale.z > 0 ? glm::normalize(trans[2]) * scale.z : trans[2];
                changed = true;
            }
            if (changed) {
                // TODO: Look at better ways to have this available in viewport_ui as well.
				apply_transforms_to_leaves(app,
				                           graph,
				                           renderer,
				                           objIdx,
				                           meshTransforms,
				                           pointLights,
				                           areaLights,
				                           glm::mat4(1));
			}

			switch (obj.type) {
                case SceneObjectType::POINTLIGHT: {
                    app.reset |= ImGui::ColorEdit3(
                            name,
                            (float *)&pointLights[obj.dataIdx].color,
                            ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
                    app.reset |= ImGui::DragFloat(
                            "Angle", &pointLights[obj.dataIdx].pos.w, .1f, 0.f, 1.f);
                    break;
                }
                case SceneObjectType::RECTLIGHT: {
                    app.reset |= ImGui::ColorEdit3(
                            name,
                            (float *)&areaLights[obj.dataIdx].color,
                            ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
                    break;
                }
                case SceneObjectType::CAMERA: {
                    auto &cam = app.cameras[obj.dataIdx];
                    app.reset |= ImGui::SliderFloat("FOV", &cam.fov, 1.f, 179.f);
                    app.reset |= ImGui::DragFloat("Near Plane", &cam.near);
                    app.reset |= ImGui::DragFloat("Far Plane", &cam.far);
                    app.reset |= ImGui::DragFloat("Speed", &cam.speed);
                    ImGui::Text("Resolution: (%i, %i)", cam.res.x, cam.res.y);
                    break;
                }
                case SceneObjectType::MESH: {
                    str.format("%s/scene", scene.modulePath.begin());
                    auto &assetNode = graph.getAssetNode(str.begin());
                    auto &boundingBoxes = assetNode.objects.meshData.perMesh.boundingBoxes;
					auto &mesh = app.meshes[obj.dataIdx];
                    auto &bbox = boundingBoxes[obj.dataIdx];
                    auto dim = bbox.bbmax - bbox.bbmin;
                    ImGui::Text("Dimensions: (%.2f, %.2f, %.2f)", dim.x, dim.y, dim.z);
				    ImGui::Text("Vertices: {%i, %i}",
				                mesh.firstVertex,
				                mesh.vertexCount);
			    }
			    default: break;
            }
            if (pointLights) { graph.getBufferNode("lights").buffers[0].unmap(); }
            if (areaLights) { graph.getBufferNode("area_lights").buffers[0].unmap(); }
            if (meshTransforms) {
                graph.bufferNodes[transNodeIdx].buffers[0].unmap();
            }
        }
    }
}

void draw_outliner_nodes(App & app,
                         RenderGraph::Graph & graph,
                         const Array <uint32_t> &nodes,
                         const String &filter )
{
    auto &scene = app.scenes.sub(app.active_scene);
    for (uint32_t i : nodes) {
        const auto &object = scene.objects.sub(i);
        StringView  name   = scene.objects.keys[object.idx];

        ImGuiTreeNodeFlags flags = innerFlags;
        if (object.dataIdx < ~0u) { flags = leafFlags; }
        if (!filter.empty() && !name.contains(filter)) { continue; }
        if (i == app.commonGPUState.current_selection) {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        ImGui::PushID(i);
        if (object.type == SceneObjectType::POINTLIGHT) {
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 0, 255));
        }
        bool node_open =
                ImGui::TreeNodeEx(name.begin(), flags) && object.dataIdx == ~0u;

        if (object.type == SceneObjectType::POINTLIGHT) {
            ImGui::PopStyleColor();
        }

        if (ImGui::IsItemClicked()) {
            app.commonGPUState.current_selection = i;
        }
        ImGui::PopID();

        if (node_open) {
            draw_outliner_nodes(app, graph, object.children, filter);
            ImGui::TreePop();
        }
    }
}

void draw_outliner(App &app, RenderGraph::Graph &graph, Renderer &renderer) {
    String scene_path =
            (app.scenes.sub(app.active_scene).modulePath + "/scene").build();
    static Array<const char *> scenes;
    if (scenes.empty()) {
        for (const Scene &scene : app.scenes.list) {
            scenes.add(scene.modulePath.begin());
        }
    }

    ImGui::Begin("Outliner");
    ImGui::Combo("Active Scene",
                 (int *)&app.active_scene,
                 scenes.begin(),
                 scenes.size());

    auto &scene = app.scenes.sub(app.active_scene);
    if (ImGui::Button("Add Empty")) { add_object(scene, "Empty"); }

    auto meshCnt = 0;
    if (graph.assetNodeMap.contains(scene_path)) {
        auto &sceneAssetNode = graph.getAssetNode(scene_path.begin());
        auto &meshData       = sceneAssetNode.objects.meshData;
        meshCnt              = meshData.perMesh.names.size();
    }

    ImGui::SameLine();
    if (ImGui::Button("Remove Object")) {
        if (app.commonGPUState.current_selection >= meshCnt) {
			if (scene.objects.sub(app.commonGPUState.current_selection).type ==
			    SceneObjectType::POINTLIGHT) {
				remove_light(
				    app,
				    graph,
				    scene,
				    scene.objects.sub(app.commonGPUState.current_selection)
				        .dataIdx);
			}

			remove_object(
			    scene,
			    scene.objects.keys[app.commonGPUState.current_selection]);
		}
	}

	bool noValidItemSelected =
	    app.commonGPUState.current_selection == ~0u ||
	    scene.objects.sub(app.commonGPUState.current_selection).dataIdx < ~0u;

	if (noValidItemSelected) {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha,
                            ImGui::GetStyle().Alpha * 0.5f);
    }

    ImGui::SameLine();
    if (ImGui::Button("Add Child(ren)")) {
        ImGui::OpenPopup("add_child_list_popup");
    }
    if (noValidItemSelected) {
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
    }

    static hashset<uint32_t> popup_selection;
    static uint32_t          popup_hovered_item{~0u};
    if (ImGui::BeginPopup("add_child_list_popup")) {
        static String filter;
        ImGui::PushID(filter.begin());
        ImGui::InputText("Filter", filter.begin(), filter.capacity());
        ImGui::PopID();
        filter.updateSize();

        for (uint32_t i = 0; i < scene.objects.size(); ++i) {
            ImGuiTreeNodeFlags flags  = leafFlags;
            const auto &       object = scene.objects.sub(i);
            StringView         name   = scene.objects.keys[object.idx];
            if (popup_selection.contains(i))
                flags |= ImGuiTreeNodeFlags_Selected;

            if ((!filter.empty() && !name.contains(filter))) { continue; }
            ImGui::TreeNodeEx(name.begin(), flags);
            if (!ImGui::IsMouseDown(0)) popup_hovered_item = ~0u;
            if (ImGui::IsMouseDown(0) && ImGui::IsItemHovered() &&
            i != popup_hovered_item) {
                popup_hovered_item = i;

                ImGuiIO &io = ImGui::GetIO();
                if (io.KeyCtrl) {
                    if (popup_selection.contains(i))
                        popup_selection.remove(i);
                    else
                        popup_selection.insert(i);
                }
            } else if (ImGui::IsKeyReleased(GLFW_KEY_ENTER)) {
                filter.zero();
                ImGui::CloseCurrentPopup();
                break;
            } else if (ImGui::IsKeyReleased(GLFW_KEY_ESCAPE)) {
                popup_selection.clear();
                filter.zero();
                ImGui::CloseCurrentPopup();
                break;
            }
        }
        ImGui::EndPopup();
    }
    if (popup_selection.size() > 0 && ImGui::IsKeyReleased(GLFW_KEY_ENTER)) {
        String str;
        str.format("%s/transformations", scene.modulePath.begin());
        glm::mat4 * transformationData = nullptr;
        PointLight *pointLightData     = nullptr;
        AreaLight * areaLightData      = nullptr;
        if (graph.bufferNodeMap.contains(str)) {
            auto &transNode    = graph.getBufferNode(str.begin());
            transformationData = (glm::mat4 *)transNode.buffers[0].map();
        }

        if (graph.bufferNodeMap.contains("lights") &&
        !graph.getBufferNode("lights").buffers.empty()) {
            pointLightData =
                    (PointLight *)graph.getBufferNode("lights").buffers[0].map();
        }
        if (graph.bufferNodeMap.contains("area_lights") &&
        !graph.getBufferNode("area_lights").buffers.empty()) {
            areaLightData =
                    (AreaLight *)graph.getBufferNode("area_lights").buffers[0].map();
        }

        for (uint32_t item : popup_selection) {
            set_parent(app, item, app.commonGPUState.current_selection);
			apply_transforms_to_leaves(app,
			                           graph,
			                           renderer,
			                           app.commonGPUState.current_selection,
			                           transformationData,
			                           pointLightData,
			                           areaLightData,
			                           glm::mat4(1));
		}
		popup_selection.clear();
        if (transformationData) {
            auto &transNode = graph.getBufferNode(str.begin());
            transNode.buffers[0].unmap();
        }

        if (pointLightData)
            graph.getBufferNode("lights").buffers[0].unmap();
        if (areaLightData)
            graph.getBufferNode("area_lights").buffers[0].unmap();
    }

    static String filter;
    ImGui::InputText("Filter", filter.begin(), filter.capacity());
    filter.updateSize();

    ImGui::BeginChild("Outliner/List");
	static Array<uint32_t> objects;
	if (objects.capacity() != scene.objects.list.capacity()) {
		objects.reserve(scene.objects.list.capacity());
		objects.freeze_storage(true);
	}
	objects.clear();
	for (uint32_t i = 0; i < scene.objects.size(); ++i) {
        if (scene.objects.sub(i).parentIdx == ~0u) { objects.add(i); }
    }
    draw_outliner_nodes(app, graph, objects, filter);
    ImGui::EndChild();
    ImGui::End();
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	EXECUTION_ENGINE_INIT_INTERFACE(app);

	using namespace ExecutionEngine;
	auto *engine = get_engine();
	auto &scene = app.scenes.sub(app.active_scene);
	uint32_t nodeTypeIdx = engine->nodeTypes.map["scene_outliner"];

	for (uint32_t i = 0; i < scene.objects.list.size(); ++i) {
		engine->addNode(scene.objects.keys[i], nodeTypeIdx);
	}

	String str =
	    String().format("%s/transformations", scene.modulePath.begin());
	if (graph.bufferNodeMap.contains(str)) {
		settings.transformNodeIdx = graph.bufferNodeMap[str];
	}

	if (graph.bufferNodeMap.contains("lights") &&
	    !graph.getBufferNode("lights").buffers.empty()) {
		settings.pointLightsNodeIdx = graph.bufferNodeMap["lights"];
	}

	if (graph.bufferNodeMap.contains("area_lights") &&
	    !graph.getBufferNode("area_lights").buffers.empty()) {
		settings.areaLightsNodeIdx = graph.bufferNodeMap["area_lights"];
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
		auto &scene = app.scenes.sub(app.active_scene);

        glm::mat4 * transformationData = nullptr;
        PointLight *pointLightData     = nullptr;
        AreaLight * areaLightData      = nullptr;

		if (settings.transformNodeIdx < ~0u) {
			auto &transNode   = graph.bufferNodes[settings.transformNodeIdx];
			transformationData = (glm::mat4 *)transNode.getBuffer().map();
		}
		if (settings.pointLightsNodeIdx < ~0u) {
			auto &lightNode = graph.bufferNodes[settings.pointLightsNodeIdx];
			pointLightData  = (PointLight *)lightNode.getBuffer().map();
		}
		if (settings.areaLightsNodeIdx < ~0u) {
			auto &lightNode = graph.bufferNodes[settings.areaLightsNodeIdx];
			areaLightData   = (AreaLight *)lightNode.getBuffer().map();
		}

		for (int i = 0; i < scene.objects.size(); ++i) {
			apply_transforms_to_leaves(app,
			                           graph,
			                           renderer,
			                           i,
			                           transformationData,
			                           pointLightData,
			                           areaLightData,
			                           glm::mat4(1));
		}
		if (pointLightData) {
			graph.bufferNodes[settings.pointLightsNodeIdx].getBuffer().unmap();
		}
		if (areaLightData) {
			graph.bufferNodes[settings.areaLightsNodeIdx].getBuffer().unmap();
		}
		if (transformationData) {
			graph.bufferNodes[settings.transformNodeIdx].getBuffer().unmap();
		}
	}
	draw_outliner(app, graph, renderer);
    // extends common_properties_gui functionality
    if (ImGui::Begin("Properties")) {
        auto &scene = app.scenes.sub(app.active_scene);
        draw_object_gui(app, graph, renderer, scene);
    }
    ImGui::End();
}

void eval(App                     &app,
          RenderGraph::Graph      &graph,
          Renderer                &renderer,
          ExecutionEngine::Engine *engine,
          uint32_t                 nIdx)
{
	auto &node = engine->nodes.sub(nIdx);
	glm::mat4  *transformationData = nullptr;
	PointLight *pointLightData     = nullptr;
	AreaLight  *areaLightData      = nullptr;

	auto &scene = app.scenes.sub(app.active_scene);

	if (settings.transformNodeIdx < ~0u) {
		auto &transNode   = graph.bufferNodes[settings.transformNodeIdx];
		transformationData = (glm::mat4 *)transNode.getBuffer().map();
	}
	if (settings.pointLightsNodeIdx < ~0u) {
		auto &lightNode = graph.bufferNodes[settings.pointLightsNodeIdx];
		pointLightData  = (PointLight *)lightNode.getBuffer().map();
	}
	if (settings.areaLightsNodeIdx < ~0u) {
		auto &lightNode = graph.bufferNodes[settings.areaLightsNodeIdx];
		areaLightData   = (AreaLight *)lightNode.getBuffer().map();
	}

	if (engine->nodeTypes.map["scene_outliner"] == node.nodeType) {
		apply_transforms_to_leaves(app,
		                           graph,
		                           renderer,
		                           scene.objects.map[node.name],
		                           transformationData,
		                           pointLightData,
		                           areaLightData,
		                           glm::mat4(1));
		ExecutionEngine::mark_finished(nIdx);
	}
	if (pointLightData) {
		graph.bufferNodes[settings.pointLightsNodeIdx].getBuffer().unmap();
	}
	if (areaLightData) {
		graph.bufferNodes[settings.areaLightsNodeIdx].getBuffer().unmap();
	}
	if (transformationData) {
		graph.bufferNodes[settings.transformNodeIdx].getBuffer().unmap();
	}
}
}
