#include <vector>

#include "scene_config.h"

#include "glm/gtc/type_ptr.hpp"

#include "ImGuizmo.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_vkrenderer.h"
#include "img_io.h"

#include "node_editor.h"
#include "gui.h"

//@EXERCISE_FN 04
bool draw_3d_pos(const char *  label,
                 const Camera &cam,
                 glm::mat4     vp,
                 ImRect        rect,
                 glm::vec4     pos,
                 bool          selected,
                 bool *        hovered)
{
	//TODO implement this
	//@EXERCISE
	glm::vec2 mousePos = ImGui::GetMousePos();
	auto * drawList = ImGui::GetWindowDrawList();
	glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);

	glm::vec4 screen_pos = vp * pos;
	if (screen_pos.w < cam.near) return false;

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

	*hovered = false;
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
		*hovered                         = dist < click_radius;
		if (*hovered) {
			radius = click_radius;
			color  = IM_COL32(170, 170, 255, 255);
			drawList->AddText(px + glm::vec2(0, -20), color, label);
		}
	}
	drawList->AddCircleFilled(px, radius, color);
	// <==

	return ImGui::IsMouseClicked(0) && *hovered;
}

//@EXERCISE_FN 04
bool transform_3d(App &            app,
                  const char *     label,
                  const Camera &   cam,
                  const glm::mat4 &view,
                  const glm::mat4 &proj,
                  const ImRect &   rect,
                  glm::mat4 *      mat,
                  bool             active,
                  bool *           hovered)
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
		draw_3d_pos(label, cam, proj * view, rect, pos, true, hovered);
	}
	else {
		glm::vec4 pos = (*mat)[3];
		return draw_3d_pos(label, cam, proj * view, rect, pos, false, hovered);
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

	for (auto &window : app.windows.list) {
		ImGui::DockBuilderDockWindow(window.begin(), dock_main_id);
	}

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

#pragma pack(push, 1)
struct alignas(64) HoloFileHeader
{
	const char magic[4]      = {'H', 'O', 'L', 'O'};
	uint16_t   versionNumber = 1u;
	uint16_t   bitsPerPixel  = 4 * sizeof(char);
	uint32_t   width         = 0;
	uint32_t   height        = 0;
	uint32_t   numImages     = 1;
	uint64_t   rawSize       = 0;
	uint8_t    endianness    = 0;  // 0 = little endian, 1 = big endian
};
#pragma pack(pop)

void exportHoloFile(const Renderer &renderer,
                    Image &         img,
                    const char *    out = NULL)
{
	HoloFileHeader header;
	header.width        = img.width;
	header.height       = img.height;
	header.bitsPerPixel = 8;
	size_t im_bytes_per_pixel = 0;
	switch ((VkFormat)img.format) {
	case VK_FORMAT_R8G8B8A8_SNORM:
		im_bytes_per_pixel = sizeof(char) * 4;
		break;
	case VK_FORMAT_R8G8B8A8_UNORM:
		im_bytes_per_pixel      = sizeof(char) * 4;
		break;
	case VK_FORMAT_R32G32B32A32_SFLOAT:
		im_bytes_per_pixel      = sizeof(float) * 4;
		break;
	case VK_FORMAT_R32_SFLOAT:
		im_bytes_per_pixel      = sizeof(float) * 1;
		break;
	case VK_FORMAT_R16_UINT:
		im_bytes_per_pixel      = sizeof(uint16_t) * 1;
		break;
	default:
		break;
	}

	header.rawSize = ((uint64_t)img.width) * img.height * img.depth *
	                 (header.bitsPerPixel / 8);
	header.numImages = 1;

	size_t total_px = size_t(img.width) * img.height;
	size_t bufSize  = im_bytes_per_pixel * total_px;
	void *rawData  = malloc(bufSize);

	downloadImage(renderer,
	              img,
	              rawData,
	              glm::ivec2(0),
	              glm::ivec2(img.width, img.height));

	
	auto outfile = fopen(out, "w");
	fwrite((void *)&header, 64, 1, outfile);
	switch ((VkFormat)img.format) {
	case VK_FORMAT_R32_SFLOAT: {
		float *pxData = (float*)rawData;
		uint8_t r;
		for (size_t px = 0; px < total_px; px++) {
			r = uint8_t(pxData[px] * float(256));
			fwrite(&r, sizeof(uint8_t), 1, outfile);
		}
	} break;
	default: printf("Currently, only R32_SFLOAT is supported.");
	}
	fwrite("{}", 1, 3, outfile);
	fclose(outfile);
	free(rawData);
}

uint32_t imageComboBox(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	Array<const char*> images;
	uint32_t i{0};
	int initialIdx = 0;
	//TODO extract module prefix and check if resulting name starts
	//with "output_" to make this work with modules, that have
	//"output" in their name.
	for (const auto &desc : graph.descriptorSetNodes) {
		if (desc.name.contains("output")) {
			if (desc.name == app.default_output) initialIdx = i;
			images.add(desc.name.begin());
			++i;
		}
	}

	static int descIdx   = initialIdx;
	auto &     descNode  = graph.getDescriptorSetNode(images[descIdx]);
	auto &     imgMeta   = descNode.imageViewMeta[descNode.descriptors[0].idx];
	auto &     imageNode = graph.imageNodes[imgMeta.imageIdx];

	app.selected_output = imageNode.name;

	ImGui::Columns(3, nullptr, false);
	int baselvl = imgMeta.baseMipLevel;
	if (ImGui::DragInt("Mip Level", &baselvl, 1, 0, imageNode.levels - 1)) {
		if (baselvl != imgMeta.baseMipLevel && baselvl < imageNode.levels) {
			imgMeta.baseMipLevel = baselvl;
			renderer.ctx.dev.waitIdle();
			auto &desc = renderer.descriptorSets[descNode.idx];
			for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
				auto &img = graph.imageStore[imageNode.idx[i]];
				vkDestroyImageView(renderer.ctx.dev, desc.images[i], nullptr);
				desc.images[i] = img.createView(imgMeta.baseMipLevel);
			}
			desc.updateDescriptorSets(renderer.ctx);
		}
	}
	ImGui::SameLine();
	ImGui::Combo("Output Image", &descIdx, images.begin(), images.size());
	ImGui::NextColumn();
	static String filename;
	ImGui::InputText("Filename", filename.begin(), filename.capacity());
	filename.updateSize();
	ImGui::NextColumn();
	if (ImGui::Button("Save Image")) {
		auto &img = graph.imageStore[imageNode.idx[0]];
		if (StringView(filename.begin() + filename.size() - 6)
		        .contains(".holo")) {
			exportHoloFile(renderer, img, filename.begin());
		} else {
			if (img.format == vk::Format::eR32G32B32A32Sfloat) {
                Array<float> buffer;
                buffer.resize(img.width * img.height * img.depth * 4);
				downloadImage(renderer, img, buffer.begin(), glm::ivec2(0), glm::ivec2(img.width, img.height));

				writeImage(filename.begin(), buffer.begin(), img.width, img.height);
			}
			else if(img.format == vk::Format::eR32Sfloat) {
                Array<float> buffer;
                buffer.resize(img.width * img.height * img.depth);
                downloadImage(renderer, img, buffer.begin(), glm::ivec2(0), glm::ivec2(img.width, img.height));
                writeImage(filename.begin(), buffer.begin(), img.width, img.height, 1);
			}
			else if (img.format == vk::Format::eR8G8B8A8Unorm) {
				Array<uint32_t> buffer;
				buffer.resize(img.width * img.height * img.depth * 4);
				downloadImage(renderer,
				              img,
				              buffer.begin(),
				              glm::ivec2(0),
				              glm::ivec2(img.width, img.height));
				writeImage(
				    filename.begin(), buffer.begin(), img.width, img.height);
			}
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
	static RenderQueueElement cachedQueue;
	if (cachedQueue.queue.empty())
		cachedQueue.queue.add(graph.queues[0].queue.last());

	if (app.paused != pause) {
		auto tmp = graph.queues[0];
		graph.queues[0] = cachedQueue;
		cachedQueue = tmp;
	}

	app.paused = pause;
}

void common_properties_gui(App &               app,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           float               delta)
{
	static bool pause_at_powers_of_two{false};
	auto &scene = app.scenes.sub(app.active_scene);
	if (pause_at_powers_of_two && !app.paused) {
		uint32_t x = app.commonGPUState.s;
		pause_rendering(app, graph, renderer, !(x & (x - 1)));
	}

	if (!ImGui::CollapsingHeader("Rendering")) return;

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

	if (ImGui::CollapsingHeader("Object")) {
		if (app.commonGPUState.current_selection < ~0u) {
			auto objIdx = app.commonGPUState.current_selection;
			auto &obj   = scene.objects[objIdx];
			const char *name = scene.names[obj.nameIdx].begin();

			PointLight *lights         = nullptr;
			glm::mat4 * meshTransforms = nullptr;
			if (graph.bufferNodeMap.contains("lights") &&
			    !graph.getBufferNode("lights").buffers.empty()) {
				lights = (PointLight *)graph.getBufferNode("lights")
				             .buffers[0]
				             .map();
			}
			String str = String().format("%s/transformations", scene.modulePath.begin());
			uint32_t transNodeIdx = ~0u;

			if (graph.bufferNodeMap.contains(str)) {
				transNodeIdx = graph.bufferNodeMap[str];
				auto &bufferNode = graph.bufferNodes[transNodeIdx];
				if (!bufferNode.buffers.empty()) {
					meshTransforms = (glm::mat4*)bufferNode.buffers[0].map();
				}
			}
			ImGui::Text("%s", name);
			bool  changed = false;
			auto &trans   = scene.transformations[obj.transformationIdx];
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
				apply_transforms_to_leafs(app,
				                          graph,
				                          renderer,
				                          objIdx,
				                          meshTransforms,
				                          lights,
				                          glm::mat4(1));
			}

			switch (obj.type) {
			case SceneObjectType::POINTLIGHT: {
				app.reset |= ImGui::ColorEdit3(
				    name,
				    (float *)&lights[obj.dataIdx].color,
				    ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR |
				        ImGuiColorEditFlags_InputHSV);
				break;
			}
			case SceneObjectType::CAMERA: {
				auto &cam = app.cameras[obj.dataIdx];
				app.reset |= ImGui::SliderFloat("FOV", &cam.fov, 1.f, 179.f);
				app.reset |= ImGui::DragFloat("Near Plane", &cam.near);
				app.reset |= ImGui::DragFloat("Far Plane", &cam.far);
				app.reset |= ImGui::DragFloat("Speed", &cam.speed);
				break;
			}
			default: break;
			}
			if (lights) {
				graph.getBufferNode("lights").buffers[0].unmap();
			}
			if (meshTransforms) {
				graph.bufferNodes[transNodeIdx].buffers[0].unmap();
			}
		}
	}
}

//@EXERCISE_FN 03
void apply_transforms_to_leafs(App &               app,
                               RenderGraph::Graph &graph,
                               Renderer &          renderer,
                               uint32_t            objIdx,
                               glm::mat4 *         meshTransformations,
                               PointLight *        pointLights,
                               glm::mat4           trans)
{
	Scene &scene = app.scenes.sub(app.active_scene);
	auto &object = scene.objects[objIdx];
	auto &objectTrans = scene.transformations[object.transformationIdx];

	//TODO update passed through transformation to gather all
	//transformations of the chain
	//@EXERCISE delete this ==>
	trans = trans * objectTrans;
	// until here <==

	//TODO if this is a leaf node, update the object.dataIdx'th gpu
	//transformation.
	//@EXERCISE delete this ==>
	if (object.dataIdx != ~0u) {
		switch(object.type) {
		case SceneObjectType::MESH:
		{
			meshTransformations[object.dataIdx] = trans;
			break;
		}
		case SceneObjectType::POINTLIGHT:
		{
			pointLights[object.dataIdx].pos = trans[3];
			break;
		}
		case SceneObjectType::CAMERA:
		{
			updateCameraBuffer(app,
			                   graph,
			                   renderer,
			                   app.cameras[object.dataIdx],
			                   renderer.currentFrame);
			break;
		}
		default:
			//not a leaf or simply has no geometry
			break;
		}
	}
	// until here <==

	//TODO recursively pass updated transformation to all children
	//@EXERCISE delete this ==>
	for (uint32_t childIdx : object.children) {
		apply_transforms_to_leafs(app,
		                          graph,
		                          renderer,
		                          childIdx,
		                          meshTransformations,
		                          pointLights,
		                          trans);
	}
	// until here <==
}

bool picking(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	Vec2f px                 = ImGui::GetMousePos();
	Vec2f cursor             = px - app.viewport_origin;
	auto  objectIdxImageNode = graph.getImageNode("gbuffer/objectidx");
	auto &objectIdxImg       = graph.imageStore[objectIdxImageNode.idx[0]];
	auto &scene              = app.scenes.sub(app.active_scene);

	cursor *= 1.f/app.viewport_image_scale;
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
	              glm::ivec2(cursor.x, cursor.y),
	              glm::ivec2(1));
	uint32_t idx = objectIdx[0] - 1;

	ImGuiIO &io = ImGui::GetIO();
	if (io.KeyCtrl && objectIdx[0]) {
		idx = scene.drawIdxMap[idx];
		const auto &object = scene.objects[idx];
		const char *name = scene.names[object.nameIdx].begin();
		auto *      drawList = ImGui::GetWindowDrawList();
		auto        color    = IM_COL32(170, 170, 255, 255);
		drawList->AddText(px + Vec2f(0, -20), color, name);
		app.commonGPUState.object_under_mouse = objectIdx[0];
		if (ImGui::IsItemClicked()) {
			app.commonGPUState.current_selection = idx;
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
	uint32_t descriptorSetNodeIdx = imageComboBox(app, graph, renderer);
	auto &   descriptorSetNode = graph.descriptorSetNodes[descriptorSetNodeIdx];
	auto &   imageviewMeta =
	    descriptorSetNode.imageViewMeta[descriptorSetNode.descriptors[0].idx];
	auto &   imageNode = graph.imageNodes[imageviewMeta.imageIdx];

	uint32_t width      = imageNode.width;
	uint32_t height     = imageNode.height;

	// if (descriptorSetNode.name == "imgui/output") {
	// 	width  = cam.res.x;
	// 	height = cam.res.y;
	// }
	uint32_t original_width  = width;
	uint32_t original_height = height;

	ImVec2   windowSize = ImGui::GetWindowSize();

	//approx. the combo box stuff above the viewport
	windowSize.y -= 64;

	glm::vec2 scale(windowSize.x / width, windowSize.y / height);

	app.viewport_image_scale = scale.x;
	if (scale.x > scale.y) {
		app.viewport_image_scale = scale.y;
	} 
	width  = original_width  * app.viewport_image_scale;
	height = original_height * app.viewport_image_scale;

	ImGui::Image((ImTextureID)intptr_t(descriptorSetNodeIdx),
	             ImVec2(width, height));

	if (!ImGui::IsItemVisible()) {
		// pause_rendering(app, graph, renderer, true);
		return false;
	}

	ImRect rect(ImGui::GetItemRectMin(),
	            glm::vec2(ImGui::GetItemRectMin()) + glm::vec2(width, height));
	ImGuizmo::SetRect(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
	ImGuizmo::SetDrawlist();

	auto *drawList = ImGui::GetWindowDrawList();
	String str;
	app.viewport_origin = ImGui::GetItemRectMin();
	auto cursor = ImGui::GetMousePos();
	auto scaled_cursor = cursor / app.viewport_image_scale;
	str.format(
	    "%s, scaled: (%i, %i) orginal: (%i, %i), mip lvl: %i image scale: %f, "
	    "cursor: (%f, %f), scaled cursor: (%f, %f)",
	    imageNode.name.begin(),
	    width, height,
	    original_width, original_height,
	    imageviewMeta.baseMipLevel,
	    app.viewport_image_scale,
	    cursor.x, cursor.y,
	    scaled_cursor.x, scaled_cursor.y);
	drawList->AddText(rect.Min, IM_COL32_WHITE, str.begin());

	bool clicked_something{false};
	app.selection_idx = 0;

	if (!graph.imageNodeMap.contains("gbuffer/objectidx") ||
	    app.scenes.list.empty()) {
		return ImGui::IsItemClicked(0);
	}
	auto &      scene  = app.scenes.sub(app.active_scene);
	uint32_t    camIdx = scene.camIdx;
	const auto &cam    = app.cameras[camIdx];

	float     aspect = cam.res.x / float(cam.res.y);
	glm::mat4 proj =
	    glm::perspective(glm::radians(cam.fov), aspect, cam.near, cam.far);

	auto view = glm::inverse(
	    scene.transformations[scene.objects[cam.objIdx].transformationIdx]);

	bool point_hovered = false;
	{
		String str;
		str.format("%s/transformations", scene.modulePath.begin());
		if(!graph.bufferNodeMap.contains(str)) {
			return false;
		}
		auto &transNode = graph.getBufferNode(str.begin());

		//TODO use the BufferMapper struct to map transNode.buffers[0]
		//into host memory.
		//@EXERCISE

		glm::mat4 * data        = nullptr;
		PointLight *pointLights = nullptr;

		if (!transNode.buffers.empty()) {
			data = (glm::mat4 *)transNode.buffers[0].map();
		}

		if (graph.bufferNodeMap.contains("lights") &&
			!graph.getBufferNode("lights").buffers.empty()) {
			auto &lightsBufferNode = graph.getBufferNode("lights");
			pointLights = (PointLight*) lightsBufferNode.buffers[0].map();
		}

		// <==
		//Data now contains the gpu transformations

		for (uint32_t i = 0; i < scene.objects.size(); ++i) {
			auto &      object = scene.objects[i];
			auto        trans  = scene.transformations[object.transformationIdx];

			auto localToWorld = compute_local_to_world_space_trans(app, i);
			trans = localToWorld * trans;
			const char *name = scene.names[object.nameIdx].begin();

			glm::mat4 deltaTrans = trans;
			bool      show_handle =
			    object.dataIdx == ~0u ||
			    app.commonGPUState.current_selection == app.selection_idx ||
			    object.type != SceneObjectType::MESH;
			if (show_handle &&
			    transform_3d(
			        app,
			        name,
					cam,
			        view,
			        proj,
			        rect,
			        &trans,
			        app.commonGPUState.current_selection == app.selection_idx,
			        &point_hovered)) {
				app.commonGPUState.current_selection = app.selection_idx;
				clicked_something     = true;
			}
			if (ImGuizmo::IsUsing() && i == app.commonGPUState.current_selection) {
				deltaTrans = glm::inverse(deltaTrans) * trans;
				scene.transformations[object.transformationIdx] *= deltaTrans;
				apply_transforms_to_leafs(
				    app, graph, renderer, i, data, pointLights, localToWorld);
			}

			++app.selection_idx;
		}

		if (data) {
			transNode.buffers[0].unmap();
		}

		if (pointLights) {
			auto &lightsBufferNode = graph.getBufferNode("lights");
			lightsBufferNode.buffers[0].unmap();
		}

	}
	if (!point_hovered) {
		clicked_something = picking(app, graph, renderer);
	}

	app.reset |= ImGuizmo::IsUsing();

	return ImGui::IsItemClicked(0) &&
	       !(clicked_something || ImGuizmo::IsUsing());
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
	auto &scene = app.scenes.sub(app.active_scene);
	for (uint32_t i : nodes) {
		const auto &object = scene.objects[i];
		StringView  name   = scene.names[object.nameIdx];

		ImGuiTreeNodeFlags flags  = innerFlags;
		if (object.dataIdx < ~0u) {
			flags = leafFlags;
		}
		if (!filter.empty() && !name.contains(filter)) {
			continue;
		}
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
	String scene_path = (app.scenes.sub(app.active_scene).modulePath + "/scene").build();
	static Array<const char *> scenes;
	if (scenes.empty()) {
		for (const Scene &scene : app.scenes.list) {
			scenes.add(scene.modulePath.begin());
		}
	}

	ImGui::Begin("Outliner");
	ImGui::Combo("Active Scene", (int*)&app.active_scene, scenes.begin(), scenes.size());

	auto &scene = app.scenes.sub(app.active_scene);
	if (ImGui::Button("Add Empty")) {
		add_object(scene, "Empty");
	}


	auto meshCnt = 0;
	if (graph.assetNodeMap.contains(scene_path)) {
		auto &sceneAssetNode = graph.getAssetNode(scene_path.begin());
		auto &meshData = sceneAssetNode.objects.meshData;
		meshCnt = meshData.perMesh.names.size();
	}

	ImGui::SameLine();
	if (ImGui::Button("Remove Empty")) {
		if (app.commonGPUState.current_selection >= meshCnt)
			remove_object(scene, scene.names[app.commonGPUState.current_selection]);
	}


	bool noValidItemSelected =
	    app.commonGPUState.current_selection == ~0u ||
	    scene.objects[app.commonGPUState.current_selection].dataIdx < ~0u;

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
		if (graph.bufferNodeMap.contains(str)) {
			auto &       transNode = graph.getBufferNode(str.begin());
			transformationData = (glm::mat4*)transNode.buffers[0].map();
		}
		BufferMapper pointLightMapper(graph.getBufferNode("lights").buffers[0]);

		for (uint32_t item : popup_selection) {
			set_parent(app, item, app.commonGPUState.current_selection);
			apply_transforms_to_leafs(
			    app,
			    graph,
			    renderer,
			    app.commonGPUState.current_selection,
			    transformationData,
			    (PointLight *)pointLightMapper.data);
		}
		popup_selection.clear();
		if (transformationData) {
			auto &       transNode = graph.getBufferNode(str.begin());
			transNode.buffers[0].unmap();
		}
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

struct Plot
{
	ArrayView<float> values;
	ImU32            color;
	const char *     name{nullptr};
};

void plot_curves(const Array<Plot> &plots)
{
	auto * drawList = ImGui::GetWindowDrawList();
	ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());

	glm::vec2 textPos = rect.Min;
	for (uint32_t i = 0; i < plots.size(); ++i) {
		float     last       = plots[i].values[0];
		glm::vec2 frame_size = glm::vec2(rect.Max) - glm::vec2(rect.Min);
		int       size       = plots[i].values.size();
		int       res_w      = ImMin((int)frame_size.x, size) - 1;
		int       item_count = size - 1;

		const float t_step   = 1.0f / (float)res_w;
		float       maxvalue = 0;
		{
			float t = 0.0f;
			for (int n = 0; n < res_w; n++) {
				const int   v_idx = (int)(t * item_count + 0.5f);
				const float v     = plots[i].values[v_idx];
				maxvalue          = std::max(maxvalue, v);
				t += t_step;
			}
		}

		const float inv_scale = 1.f / maxvalue;

		// Point in the normalized space
		// of our target rectangle
		if (plots[i].name) {
			drawList->AddText(textPos, plots[i].color, plots[i].name);
			textPos.y += ImGui::CalcTextSize(plots[i].name).y;
		}

		{
			float  v0  = plots[i].values[0];
			float  t0  = 0.0f;
			ImVec2 tp0 = ImVec2(t0, 1.0f - ImSaturate(v0 * inv_scale));
			for (int n = 0; n < res_w; n++) {
				const float  t1     = t0 + t_step;
				const int    v1_idx = (int)(t0 * item_count + 0.5f);
				const float  v1     = plots[i].values[v1_idx];
				const ImVec2 tp1 =
				    ImVec2(t1, 1.0f - ImSaturate(v1 * inv_scale));

				// NB: Draw calls are merged together by the DrawList system.
				// Still, we should render our batch are lower level to save a
				// bit of CPU.
				ImVec2 pos0 = ImLerp(rect.Min, rect.Max, tp0);
				ImVec2 pos1 = ImLerp(rect.Min, rect.Max, tp1);

				drawList->AddLine(pos0, pos1, plots[i].color, 2.f);

				t0  = t1;
				tp0 = tp1;
			}
		}
	}
}

void plot_graph(const Array<float> &values, const Array<float> &nominal_values)
{
	glm::vec2 plot_size = ImVec2(0, ImGui::GetContentRegionAvail().x);
	ImGui::Dummy({ImGui::CalcItemWidth(), ImGui::CalcItemWidth()});

	ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
	ImGui::RenderFrame(
	    rect.Min, rect.Max, IM_COL32(50, 50, 50, 255), true, false);

	Array<Plot>  plots;
	static float nominal_alpha{0.3f};
	static float actual_alpha{0.8f};
	plots.add(
	    Plot{nominal_values, IM_COL32(80, 80, 80, nominal_alpha * 255.f)});
	plots.add(Plot{values, IM_COL32(255, 0, 0, actual_alpha * 255.f)});
	plot_curves(plots);
	ImGui::SliderFloat("Nominal Alpha", &nominal_alpha, 0.f, 1.f);
	ImGui::SliderFloat("Actual Alpha", &actual_alpha, 0.f, 1.f);
}

void draw_viewport(App &               app,
                   RenderGraph::Graph &graph,
                   Renderer &          renderer,
                   GLFWwindow *        window,
                   float               delta)
{
	if (!app.windows.set.contains("Viewport")) return;
	ImGuizmo::Enable(true);
	ImGui::Begin("Viewport");
	bool viewport_clicked = common_viewport_gui(app, graph, renderer);

	auto &scene = app.scenes.sub(app.active_scene);
	if (viewport_clicked) {
		if (app.commonGPUState.current_selection < ~0u)
			app.commonGPUState.current_selection = ~0u;
		else
			captureMouse(app, window);
	}
	ImGui::End();
}

void drawGUI(App &               app,
             RenderGraph::Graph &graph,
             Renderer &          renderer,
             GLFWwindow *        window,
             float               delta)
{
	draw_node_graph(app, graph, renderer);
	draw_viewport(app, graph, renderer, window, delta);
	draw_outliner(app, graph, renderer);

	ImGui::Begin("Properties");
	common_properties_gui(app, graph, renderer, delta);
	for (auto cb : app.gui_callbacks) {
		if(cb.type == GuiCallbackType::PROPERTIES) cb.cb();
	}
	ImGui::End();
}

extern "C" {
void gui_begin(App &app)
{
	newFrame();
	ImGui::NewFrame();
	drawMainWindow(app);
	ImGuizmo::BeginFrame();
}

void gui_end(RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx)
{
	ImGui::EndFrame();
	renderImGui(graph, renderer, idx);
}

void gui_update(App &               app,
                GLFWwindow *        window,
                RenderGraph::Graph &graph,
                Renderer &          renderer,
                float               delta,
                uint32_t            idx)
{
	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		drawGUI(app, graph, renderer, window, delta);
	}
}

void gui_init(GLFWwindow *window, RenderGraph::Graph &graph, Renderer &renderer)
{
	initImGui(window, graph, renderer);

    ImGui::StyleColorsDark();

	ImGuiStyle &style     = ImGui::GetStyle();
	style.WindowRounding  = 0.0f;
	style.FrameRounding   = 4.f;
	style.FrameBorderSize = 1.0f;
	ImVec4 *colors        = style.Colors;

	ImGuiIO &io = ImGui::GetIO();
	io.FontGlobalScale = 0.5;

	colors[ImGuiCol_Border]             = ImVec4(0.14f, 0.14f, 0.14f, 0.50f);
	colors[ImGuiCol_ButtonActive]       = ImVec4(1.00f, 0.00f, 1.00f, 1.00f);
	colors[ImGuiCol_ButtonHovered]      = ImVec4(0.80f, 0.36f, 0.89f, 1.00f);
	colors[ImGuiCol_Button]             = ImVec4(0.47f, 0.47f, 0.47f, 0.40f);
	colors[ImGuiCol_CheckMark]          = ImVec4(0.98f, 0.26f, 0.79f, 1.00f);
	colors[ImGuiCol_FrameBgActive]      = ImVec4(0.68f, 0.70f, 0.59f, 0.67f);
	colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.61f, 0.61f, 0.61f, 0.40f);
	colors[ImGuiCol_FrameBg]            = ImVec4(0.38f, 0.38f, 0.38f, 0.54f);
	colors[ImGuiCol_HeaderActive]       = ImVec4(0.01f, 1.00f, 0.00f, 1.00f);
	colors[ImGuiCol_HeaderHovered]      = ImVec4(0.48f, 0.67f, 0.34f, 0.80f);
	colors[ImGuiCol_Header]             = ImVec4(0.19f, 0.20f, 0.17f, 0.86f);
	colors[ImGuiCol_MenuBarBg]          = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
	colors[ImGuiCol_ScrollbarBg]        = ImVec4(0.24f, 0.24f, 0.24f, 0.53f);
	colors[ImGuiCol_SeparatorActive]    = ImVec4(0.31f, 0.31f, 0.31f, 0.94f);
	colors[ImGuiCol_SeparatorHovered]   = ImVec4(0.22f, 0.22f, 0.22f, 0.78f);
	colors[ImGuiCol_Separator]          = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
	colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.98f, 0.88f, 0.26f, 1.00f);
	colors[ImGuiCol_SliderGrab]         = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
	colors[ImGuiCol_TabActive]          = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);
	colors[ImGuiCol_TabHovered]         = ImVec4(0.67f, 0.67f, 0.67f, 0.80f);
	colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
	colors[ImGuiCol_TabUnfocused]       = ImVec4(0.22f, 0.22f, 0.22f, 0.97f);
	colors[ImGuiCol_Tab]                = ImVec4(0.41f, 0.41f, 0.41f, 0.86f);
	colors[ImGuiCol_TitleBgActive]      = ImVec4(0.36f, 0.36f, 0.36f, 1.00f);
	colors[ImGuiCol_TitleBg]            = ImVec4(0.23f, 0.23f, 0.23f, 1.00f);
	colors[ImGuiCol_WindowBg]           = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
}

void captureMouse(App &app, GLFWwindow *window)
{
	app.state.mouse.pressed              = false;
	app.state.mouse.captured             = true;
	auto &scene = app.scenes.sub(app.active_scene);
	app.commonGPUState.current_selection = ~0;
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}
}
