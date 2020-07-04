#include <vector>

#include "scene_config.h"

#include "glm/gtc/type_ptr.hpp"

#include "ImGuizmo.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_vkrenderer.h"
#include "img_io.h"

// #include "node_editor.h"
#include "gui.h"

//@EXERCISE_FN 04
bool draw_3d_pos(const char *label, glm::mat4 vp, ImRect rect, glm::vec4 pos, bool selected)
{
	//TODO implement this
	//@EXERCISE
	glm::vec2 mousePos = ImGui::GetMousePos();
	auto * drawList = ImGui::GetWindowDrawList();
	glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);

	glm::vec4 screen_pos = vp * pos;
	if (screen_pos.w < 0.f) return false;

	screen_pos /= screen_pos.w;
	glm::vec2 px =
	    (glm::vec2(screen_pos.x, screen_pos.y) + glm::vec2(1)) * 0.5f;
	px = glm::vec2(px.x, 1.f - px.y);
	px *= size;
	// <==

	//image pixel coordinate to screen pixel offset
	px += glm::vec2(rect.Min);

	//TODO check if pixel is inside image rect
	//@EXERCISE
	if (px.x < rect.Min.x || px.y < rect.Min.y || px.x >= rect.Max.x ||
	    px.y >= rect.Max.y)
		return false;
	// <==

	bool  hovered = false;
	auto  color   = IM_COL32(255, 255, 255, 255);
	float radius  = 4.f;

	//TODO draw the points using the imgui drawlist api
	//@EXERCISE
	if (selected) {
		color  = IM_COL32(150, 150, 150, 255);
		radius = 3.f;
		drawList->AddText(px + glm::vec2(0, -20), color, label);
	} else {
		float dist = glm::distance(px, mousePos);

		static const float click_radius = 8.f;
		hovered                         = dist < click_radius;
		if (hovered) {
			radius = click_radius;
			color  = IM_COL32(170, 170, 255, 255);
			drawList->AddText(px + glm::vec2(0, -20), color, label);
		}
	}
	drawList->AddCircleFilled(px, radius, color);
	// <==

	return ImGui::IsMouseClicked(0) && hovered;
}

//@EXERCISE_FN 04
bool transform_3d(App &            app,
                  const char *     label,
                  const glm::mat4 &view,
                  const glm::mat4 &proj,
                  const ImRect &   rect,
                  glm::mat4 *      mat,
                  bool             active)
{
	if (active) {
		int operation;
		switch(app.transMode) {
		case TransformationMode::Translation:
			operation = ImGuizmo::TRANSLATE;
			break;
		case TransformationMode::Rotation:
			operation = ImGuizmo::ROTATE;
			break;
		case TransformationMode::Scale:
			operation = ImGuizmo::SCALE;
			break;
		}

		ImGuizmo::Manipulate(glm::value_ptr(view),
		                     glm::value_ptr(proj),
							 (ImGuizmo::OPERATION)operation,
		                     ImGuizmo::LOCAL,
		                     (float*)mat);
		glm::vec4 pos = (*mat)[3];
		draw_3d_pos(label, proj * view, rect, pos, true);
	}
	else {
		glm::vec4 pos = (*mat)[3];
		return draw_3d_pos(label, proj * view, rect, pos, false);
	}
	return false;
}

void initDockLayout(App &app)
{
	ImGui::DockBuilderRemoveNode(app.dockspace_id);
	ImGui::DockBuilderAddNode(app.dockspace_id, ImGuiDockNodeFlags_DockSpace);
	ImGui::DockBuilderSetNodeSize(app.dockspace_id,
	                              ImGui::GetCurrentWindow()->Size);
	ImGuiID dock_main_id = app.dockspace_id;
	ImGuiID dock_id_prop = ImGui::DockBuilderSplitNode(
		dock_main_id, ImGuiDir_Right, 0.2f, NULL, &dock_main_id);
	ImGuiID dock_id_outliner = ImGui::DockBuilderSplitNode(
		dock_id_prop, ImGuiDir_Up, 0.2f, NULL, &dock_id_prop);
	// ImGui::DockBuilderDockWindow("RenderGraph", dock_main_id);
	ImGui::DockBuilderDockWindow("Viewport", dock_main_id);
	ImGui::DockBuilderDockWindow("Outliner", dock_id_outliner);
	ImGui::DockBuilderDockWindow("Properties", dock_id_prop);
}

bool drawMainWindow(App &app)
{
	auto viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(viewport->Pos);
	ImGui::SetNextWindowSize(viewport->Size);
	ImGui::SetNextWindowViewport(viewport->ID);

	bool open{true};
	ImGuiWindowFlags flags = 0;
	// flags |= ImGuiWindowFlags_NoResize;
	flags |= ImGuiWindowFlags_MenuBar;
	flags |= ImGuiWindowFlags_AlwaysAutoResize;
	flags |= ImGuiWindowFlags_NoMove;
	flags |= ImGuiWindowFlags_NoCollapse;
	flags |= ImGuiWindowFlags_NoNav;
	flags |= ImGuiWindowFlags_NoTitleBar;
	flags |= ImGuiWindowFlags_NoDocking;
	// flags |= ImGuiWindowFlags_ChildWindow;

	ImGui::Begin("Main Window", &open, flags);
	static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;

	app.dockspace_id = ImGui::GetID("MyDockSpace");
	ImGui::DockSpace(app.dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);

	if (!app.initialized) {
		app.initialized = true;
		initDockLayout(app);
	}
	ImGui::DockBuilderFinish(app.dockspace_id);

	if (ImGui::BeginMenuBar()) {
		if (ImGui::BeginMenu("File")) {
			if (ImGui::MenuItem("Exit", "E", false, true)) {
				return false;
			}
			ImGui::EndMenu();
		}
		ImGui::EndMenuBar();
	}

	ImGui::End();
	return true;
}

uint32_t imageComboBox(RenderGraph::Graph &graph, Renderer &renderer)
{
	Array<const char*> images;
	uint32_t i{0};
	int initialIdx = 0;
	for (const auto &desc : graph.descriptorSetNodes) {
		if (desc.name.contains("output")) {
			if (desc.name == "imgui/output") initialIdx = i;
			images.add(desc.name.begin());
			++i;
		}
	}

	static int descIdx = initialIdx;

	ImGui::Columns(3, nullptr, false);
	ImGui::Combo("Output Image", &descIdx, images.begin(), images.size());
	ImGui::NextColumn();
	static String filename;
	ImGui::InputText("Filename", filename.begin(), filename.capacity());
	filename.updateSize();
	ImGui::NextColumn();
	if (ImGui::Button("Save Image")) {
		auto &descNode  = graph.getDescriptorSetNode(images[descIdx]);
		auto &imageNode = graph.imageNodes[descNode.descriptors[0].idx];
		auto &img       = graph.imageStore[imageNode.idx[0]];
		if (img.info.format == vk::Format::eR32G32B32A32Sfloat) {
			// auto buffer = downloadImage<float>(renderer, img);
			// writeImage(filename.begin(), buffer, img.width, img.height);
		}
		if (img.info.format == vk::Format::eR8G8B8A8Unorm) {
			Array<uint32_t> buffer;
			buffer.resize(img.width * img.height * img.depth * 4);
			downloadImage(renderer,
			              img,
			              buffer.begin(),
			              glm::ivec2(0),
			              glm::ivec2(img.width, img.height));
			writeImage(filename.begin(), buffer.begin(), img.width, img.height);
		}
	}
	ImGui::Columns(1);

	return graph.descriptorSetNodeMap[images[descIdx]];
}

void pause_rendering(App &               app,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     bool                pause)
{
	if (pause == app.paused) return;
	static Array<bool> was_enabled;
	if (was_enabled.empty()) was_enabled.resize(renderer.passes.size());
	if (pause && !app.paused) {
		for (uint32_t i = 0; i < renderer.passes.size(); ++i) {
			was_enabled[i] = renderer.passes[i].enabled;
		}
	}

	for (uint32_t i = 0; i < renderer.passes.size(); ++i) {
		if (pause) {
			if (i != graph.renderPassNodeMap["imgui/imgui"]) {
				renderer.passes[i].enabled = false;
			}
		} else {
			if (i != graph.renderPassNodeMap["imgui/imgui"]) {
				renderer.passes[i].enabled = was_enabled[i];
			}
		}
	}
	app.paused = pause;
}

void common_properties_gui(App &               app,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           float               delta)
{
	static bool pause_at_powers_of_two{false};
	if (pause_at_powers_of_two && !app.paused) {
		uint32_t x = app.commonGPUState.s;
		pause_rendering(app, graph, renderer, !(x & (x - 1)));
	}

	if (ImGui::Button("Reset Rendering")) {
		app.reset = true;
	}

	ImGui::Checkbox("Pause at powers of two", &pause_at_powers_of_two);
	if (ImGui::Button(app.paused ? "Continue" : "Pause")) {
		pause_rendering(app, graph, renderer, !app.paused);
	}
	static float total_time = 0.f;
	if (app.commonGPUState.s == 0) total_time = 0;
	if (!app.paused) total_time += delta;
	ImGui::Text("Sample: %i (%f ms)\nTotal: %f ms\nAverage: %f",
	            app.commonGPUState.s,
	            delta * 1000.f,
	            total_time * 1000.f,
	            total_time * 1000.f / (app.commonGPUState.s + 1));
	if (graph.bufferNodeMap.contains("lights") && ImGui::CollapsingHeader("Lights")) {
		auto &lightBuffer = graph.getBufferNode("lights");
		BufferMapper mapper(renderer.ctx.dev, lightBuffer.buffers[0]);
		auto *lightData = (PointLight*) mapper.data;
		for (uint32_t i = 0; i < app.commonGPUState.numLights; ++i) {
			String lightName;
			lightName.format("Point Light %i", i);
			app.reset |= ImGui::ColorEdit3(lightName.begin(),
			                               (float *)&lightData[i].color,
			                               ImGuiColorEditFlags_Float);
		}
	}
}

//@EXERCISE_FN 03
void apply_transforms_to_leafs(App &      app,
                               uint32_t   objIdx,
                               glm::mat4 *gpuTransformations,
                               glm::mat4  trans)
{
	Scene &scene = app.scenes[app.active_scene];
	auto &object = scene.objects[objIdx];
	auto &objectTrans = scene.transformations[object.transformationIdx];

	//TODO update passed through transformation to gather all
	//transformations of the chain
	//@EXERCISE delete this ==>
	trans = trans * objectTrans;
	// until here <==

	//TODO if this is a leaf node, update the object.meshIdx'th gpu
	//transformation.
	//@EXERCISE delete this ==>
	if (object.meshIdx != ~0u) { gpuTransformations[object.meshIdx] = trans; }
	// until here <==

	//TODO recursively pass updated transformation to all children
	//@EXERCISE delete this ==>
	for (uint32_t childIdx : object.children) {
		apply_transforms_to_leafs(app, childIdx, gpuTransformations, trans);
	}
	// until here <==
}

bool picking(App &app, RenderGraph::Graph &graph, Renderer &renderer, float scale)
{
	glm::vec2 px = ImGui::GetMousePos();
	glm::vec2 viewport_origin = ImGui::GetItemRectMin();
	glm::vec2 cursor = px - viewport_origin;
	auto objectIdxImageNode = graph.getImageNode("gbuffer/objectidx");
	auto &objectIdxImg = graph.imageStore[objectIdxImageNode.idx[0]];
	cursor *= 1.f/scale;
	if (cursor.x < 0 || cursor.y < 0 || cursor.x >= objectIdxImg.width ||
	    cursor.y >= objectIdxImg.height) {
		app.commonGPUState.object_under_mouse = ~0u;
		return false;
	}
	Array<uint16_t> objectIdx;
	objectIdx.resize(1);
	downloadImage(renderer,
	              objectIdxImg,
	              objectIdx.begin(),
	              glm::ivec2(cursor),
	              glm::ivec2(1));

	ImGuiIO &io = ImGui::GetIO();
	if (io.KeyCtrl && objectIdx[0]) {
		objectIdx[0] -= 1;
		const auto &scene = app.scenes[app.active_scene];
		const auto &object = scene.objects[objectIdx[0]];
		const char *name = scene.names[object.nameIdx].begin();
		auto *      drawList = ImGui::GetWindowDrawList();
		auto        color    = IM_COL32(170, 170, 255, 255);
		drawList->AddText(px + glm::vec2(0, -20), color, name);
		app.commonGPUState.object_under_mouse = objectIdx[0];
		if (ImGui::IsItemClicked()) {
			app.commonGPUState.current_selection = objectIdx[0];
			return true;
		}
	} else {
		app.commonGPUState.object_under_mouse = ~0u;
	}
	return false;
}

//@EXERCISE_FN 04
bool common_viewport_gui(App &               app,
                         RenderGraph::Graph &graph,
                         Renderer &          renderer)
{
	uint32_t descriptorSetNodeIdx = imageComboBox(graph, renderer);
	auto &   descriptorSetNode = graph.descriptorSetNodes[descriptorSetNodeIdx];
	auto &   imageNode = graph.imageNodes[descriptorSetNode.descriptors[0].idx];

	uint32_t width      = imageNode.width;
	uint32_t height     = imageNode.height;

	uint32_t camIdx = app.scenes[app.active_scene].camIdx;
	const auto &cam = app.cameras[camIdx];

	if (descriptorSetNode.name == "imgui/output") {
		width  = cam.res.x;
		height = cam.res.y;
	}
	uint32_t original_width  = width;
	uint32_t original_height = height;

	ImVec2   windowSize = ImGui::GetWindowSize();

	windowSize.y -= 200;

	glm::vec2 scale(windowSize.x / width, windowSize.y / height);

	float final_scale = scale.x;
	if (scale.x < scale.y) {
		final_scale = scale.y;
	} 
	width  = imageNode.width  * final_scale;
	height = imageNode.height * final_scale;

	ImGui::Image((ImTextureID)intptr_t(descriptorSetNodeIdx),
	             ImVec2(width, height));
	ImRect rect(ImGui::GetItemRectMin(),
	            glm::vec2(ImGui::GetItemRectMin()) + glm::vec2(width, height));
	ImGuizmo::SetRect(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
	ImGuizmo::SetDrawlist();

	auto *drawList = ImGui::GetWindowDrawList();
	String str;
	str.format("%s, scaled: (%i, %i) orginal: (%i, %i)",
	           imageNode.name.begin(),
	           width,
	           height,
	           original_width,
	           original_height);
	drawList->AddText(rect.Min, IM_COL32_WHITE, str.begin()); 

	float aspect = cam.res.x / float(cam.res.y);
	glm::mat4   proj =
	    glm::perspective(glm::radians(cam.fov), aspect, 0.1f, 100.f);

	auto view = glm::inverse(cam.model);
	bool clicked_something{false};
	app.selection_idx = 0;

	if (!graph.imageNodeMap.contains("gbuffer/objectidx")) {
		return ImGui::IsItemClicked(0);
	}
	clicked_something = picking(app, graph, renderer, final_scale);
	auto &scene = app.scenes[app.active_scene];
	{
		String str;
		str.format("%s/transformations", scene.modulePath.begin());
		auto &       transNode = graph.getBufferNode(str.begin());

		//TODO use the BufferMapper struct to map transNode.buffers[0]
		//into host memory.
		//@EXERCISE
		BufferMapper mapper(renderer.ctx.dev, transNode.buffers[0]);
		// <==
		//Data now contains the gpu transformations
		auto *       data = (glm::mat4 *)mapper.data;

		for (uint32_t i = 0; i < scene.objects.size(); ++i) {
			auto &      object = scene.objects[i];
			auto        trans  = scene.transformations[object.transformationIdx];

			auto localToWorld = compute_local_to_world_space_trans(app, i);
			trans = localToWorld * trans;
			const char *name = scene.names[object.nameIdx].begin();

			glm::mat4 deltaTrans = trans;
			bool      show_handle = object.meshIdx == ~0u ||
			                   app.commonGPUState.current_selection == app.selection_idx;
			if (show_handle &&
			    transform_3d(app,
			                 name,
			                 view,
			                 proj,
			                 rect,
			                 &trans,
			                 app.commonGPUState.current_selection == app.selection_idx)) {
				app.commonGPUState.current_selection = app.selection_idx;
				clicked_something     = true;
			}
			if (ImGuizmo::IsUsing() && i == app.commonGPUState.current_selection) {
				deltaTrans = glm::inverse(deltaTrans) * trans;
				scene.transformations[object.transformationIdx] *= deltaTrans;
				apply_transforms_to_leafs(app, i, data, localToWorld);
			}

			++app.selection_idx;
		}
	}

	if (graph.bufferNodeMap.contains("lights")) {
		auto &lightBuffer = graph.getBufferNode("lights");
		BufferMapper mapper(renderer.ctx.dev, lightBuffer.buffers[0]);
		auto *lightData = (PointLight*) mapper.data;
		for (uint32_t i = 0; i < app.commonGPUState.numLights; ++i) {
			glm::mat4 light_trans(1);
			light_trans[3] = lightData[i].pos;
			String lightName;
			lightName.format("Point Light %i", i);
			bool light_selected = app.commonGPUState.current_selection == app.selection_idx;
			if (transform_3d(app,
							 lightName.begin(),
							 view,
							 proj,
							 rect,
							 &light_trans,
							 light_selected)) {
				app.commonGPUState.current_selection = app.selection_idx;
				clicked_something     = true;
			}
			++app.selection_idx;

			if (ImGuizmo::IsUsing() && light_selected)
				lightData[i].pos = light_trans[3];
		}
	}
	
	app.reset |= ImGuizmo::IsUsing();

	return ImGui::IsItemClicked(0) && !(clicked_something || ImGuizmo::IsUsing());
}

namespace
{
ImGuiTreeNodeFlags leafFlags = ImGuiTreeNodeFlags_Leaf |
                               ImGuiTreeNodeFlags_NoTreePushOnOpen |
                               ImGuiTreeNodeFlags_Bullet;
ImGuiTreeNodeFlags innerFlags =
    ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
}  // namespace

void draw_outliner_nodes(App &                  app,
                         RenderGraph::Graph &   graph,
                         const Array<uint32_t> &nodes,
                         const String &         filter)
{
	const auto &scene = app.scenes[app.active_scene];
	for (uint32_t i : nodes) {
		const auto &object = scene.objects[i];
		StringView  name   = scene.names[object.nameIdx];

		ImGuiTreeNodeFlags flags  = innerFlags;
		if (object.meshIdx < ~0u) {
			flags = leafFlags;
		}
		if (!filter.empty() && !name.contains(filter)) {
			continue;
		}
		if (i == app.commonGPUState.current_selection) {
			flags |= ImGuiTreeNodeFlags_Selected;
		}

		ImGui::PushID(i);
		bool node_open =
		    ImGui::TreeNodeEx(name.begin(), flags) && object.meshIdx == ~0u;

		if (ImGui::IsItemClicked()) { app.commonGPUState.current_selection = i; }
		ImGui::PopID();

		if (node_open) {
			draw_outliner_nodes(app, graph, object.children, filter);
			ImGui::TreePop();
		}
	}
}

void draw_outliner(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	const auto &scene = app.scenes[app.active_scene];
	String scene_path = (StringBuilder() + scene.modulePath + "/scene").build();
	if (!graph.assetNodeMap.contains(scene_path)) {
		return;
	}
	ImGui::Begin("Outliner");

	auto &sceneAssetNode = graph.getAssetNode(scene_path.begin());
	auto &meshData = sceneAssetNode.objects.meshData;

	ImGui::Text("Scene: %s", scene.modulePath.begin());
	if (ImGui::Button("Add Empty")) {
		add_object(app, "Empty");
	}

	ImGui::SameLine();
	if (ImGui::Button("Remove Empty")) {
		if (app.commonGPUState.current_selection > meshData.perObject.names.size())
			remove_object(app, scene.names[app.commonGPUState.current_selection]);
	}

	ImGuiIO &io = ImGui::GetIO();

	bool noValidItemSelected =
	    app.commonGPUState.current_selection == ~0u ||
	    scene.objects[app.commonGPUState.current_selection].meshIdx < ~0u;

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
	static uint32_t popup_hovered_item{~0u};
	if (ImGui::BeginPopup("add_child_list_popup")) {
		static String filter;
		ImGui::PushID(filter.begin());
		ImGui::InputText("Filter", filter.begin(), filter.capacity());
		ImGui::PopID();
		filter.updateSize();

		for (uint32_t i = 0; i < scene.objects.size(); ++i) {
			ImGuiTreeNodeFlags flags = leafFlags;
			const auto &object = scene.objects[i];
			StringView name = scene.names[object.nameIdx];
			if (popup_selection.contains(i)) flags |= ImGuiTreeNodeFlags_Selected;

			if ((!filter.empty() && !name.contains(filter))) { continue; }
			ImGui::TreeNodeEx(name.begin(), flags);
			if (!ImGui::IsMouseDown(0)) popup_hovered_item = ~0u;
			if (ImGui::IsMouseDown(0) && ImGui::IsItemHovered() &&
			    i != popup_hovered_item) {
				popup_hovered_item = i;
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
		auto &       transNode = graph.getBufferNode(str.begin());
		BufferMapper mapper(renderer.ctx.dev, transNode.buffers[0]);
		auto *       data = (glm::mat4 *)mapper.data;

		for (uint32_t item : popup_selection) {
			set_parent(app, item, app.commonGPUState.current_selection);
			apply_transforms_to_leafs(app, app.commonGPUState.current_selection, data);
		}
		popup_selection.clear();
	}

	static String filter;
	ImGui::InputText("Filter", filter.begin(), filter.capacity());
	filter.updateSize();

	ImGui::BeginChild("Outliner/List");
	static Array<uint32_t> objects;
	if (objects.capacity() != scene.objects.capacity()) {
		objects.reserve(scene.objects.capacity());
		objects.freeze_storage(true);
	}
	objects.clear();
	for (uint32_t i = 0; i < scene.objects.size(); ++i) {
		if (scene.objects[i].parentIdx == ~0u) { objects.add(i); }
	}
	draw_outliner_nodes(app, graph, objects, filter);
	ImGui::EndChild();
	ImGui::End();
}

void drawGUI(App &               app,
             RenderGraph::Graph &graph,
             Renderer &          renderer,
             GLFWwindow *        window,
             float               delta)
{
	newFrame();
	ImGui::NewFrame();
	drawMainWindow(app);
	ImGuizmo::BeginFrame();
	ImGuizmo::Enable(true);
	ImGui::Begin("Viewport");
	bool viewport_clicked = common_viewport_gui(app, graph, renderer);
	for (auto cb : app.gui_callbacks) {
		if (cb.type == GuiCallback::VIEWPORT)
			viewport_clicked = !cb.cb() && viewport_clicked;
	}

	if (viewport_clicked) {
		if (app.commonGPUState.current_selection < ~0u)
			app.commonGPUState.current_selection = ~0u;
		else
			captureMouse(app, window);
	}
	ImGui::End();
	// draw_node_graph(app, graph, renderer);

	draw_outliner(app, graph, renderer);

	ImGui::Begin("Properties");
	common_properties_gui(app, graph, renderer, delta);
	for (auto cb : app.gui_callbacks) {
		if(cb.type == GuiCallback::PROPERTIES) cb.cb();
	}
	ImGui::End();

	for (auto cb : app.gui_callbacks) {
		if (cb.type == GuiCallback::CUSTOM) cb.cb();
	}
	ImGui::EndFrame();
}

#ifdef WIN32
extern "C" {
#endif //WIN32
void gui_update(App &               app,
                GLFWwindow *        window,
                RenderGraph::Graph &graph,
                Renderer &          renderer,
                float               delta,
                uint32_t            idx)
{
	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		drawGUI(app, graph, renderer, window, delta);
		renderImGui(graph, renderer, idx);
	}
}

void gui_init(GLFWwindow *window, RenderGraph::Graph &graph, Renderer &renderer)
{
	initImGui(window, graph, renderer);
}

void captureMouse(App &app, GLFWwindow *window)
{
	app.state.mouse.pressed              = false;
	app.state.mouse.captured             = true;
	app.commonGPUState.current_selection = ~0;
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}
#ifdef WIN32
}
#endif //WIN32
