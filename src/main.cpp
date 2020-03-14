#include "rendergraph_parser.h"

#include <vector>

#include <chrono>
#include <thread>

#include <GLFW/glfw3.h>
#include <vulkan/vulkan.hpp>

#include "glm_include.h"
#include "glm/gtc/type_ptr.hpp"

#include <fmt/format.h>

#include "debug_helper.h"

#include "renderer.h"
#include "rendergraph_parser.h"
#include "scene_config.h"
#include "scene_config_parser.h"

#include "imgui_internal.h"
#include "imgui_vkrenderer.h"
#include "ImGuizmo.h"
#include "img_io.h"

//EXPERMIENTS
#include "eikonal_renderer.h"
#include "double_slit_test.h"

void captureMouse(GLFWwindow *window)
{
	app.state.mouse.pressed  = false;
	app.state.mouse.captured = true;
	app.guizmo_activated     = ~0;
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void update(RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	app.reset =
	    app.state.mouse.moved || (app.state.keyboard.pressed[GLFW_KEY_LAST] ||
	                              glm::dot(app.cam.vel, app.cam.vel) > 0.001f);
	for (auto fn : app.update_callbacks) { fn(graph, renderer, idx, delta); }
}

void initDockLayout()
{
	ImGui::DockBuilderRemoveNode(app.dockspace_id);
	ImGui::DockBuilderAddNode(app.dockspace_id, ImGuiDockNodeFlags_DockSpace);
	ImGui::DockBuilderSetNodeSize(app.dockspace_id,
	                              ImGui::GetCurrentWindow()->Size);
	ImGuiID dock_main_id = app.dockspace_id;
	ImGuiID dock_id_prob = ImGui::DockBuilderSplitNode(
		dock_main_id, ImGuiDir_Right, 0.2f, NULL, &dock_main_id);
	ImGui::DockBuilderDockWindow("Viewport", dock_main_id);
	ImGui::DockBuilderDockWindow("Properties", dock_id_prob);
}

bool drawMainWindow()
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

	ImGui::Begin("Hello World", &open, flags);
	static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;

	app.dockspace_id = ImGui::GetID("MyDockSpace");
	ImGui::DockSpace(app.dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);

	if (!app.initialized) {
		app.initialized = true;
		initDockLayout();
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
		if (StringView(desc.name.c_str()).contains("output")) {
			if (desc.name == "imgui/output") initialIdx = i;
			images.add(desc.name.c_str());
			++i;
		}
	}

	static int descIdx = initialIdx;

	ImGui::Combo("Output Image", &descIdx, images.begin(), images.size());
	if (ImGui::CollapsingHeader("Output")) {
		static String filename;
		ImGui::InputText("Filename", filename.begin(), filename.capacity());
		filename.updateSize();
		if (ImGui::Button("Save Image")) {
			auto &descNode  = graph.getDescriptorSetNode(images[descIdx]);
			auto &imageNode = graph.imageNodes[descNode.descriptors[0].idx];
			auto &img       = graph.imageStore[imageNode.idx[0]];
			if (img.info.format == vk::Format::eR32G32B32A32Sfloat) {
				// auto buffer = downloadImage<float>(renderer, img);
				// writeImage(filename.begin(), buffer, img.width, img.height);
			}
			if (img.info.format == vk::Format::eR8G8B8A8Unorm) {
				std::vector<uint32_t> buffer(img.width * img.height *
				                             img.depth * 4);
				downloadImage(renderer,
				              img,
				              buffer.data(),
				              buffer.size() * sizeof(uint32_t));
				writeImage(filename.begin(), buffer, img.width, img.height);
			}
		}
	}

	return graph.descriptorSetNodeMap[images[descIdx]];
}

void common_properties_gui()
{
	if (ImGui::CollapsingHeader("Light")) {
		app.reset |= ImGui::DragFloat("point_light_distance",
		                              &app.commonSettings.lightSettings.point_light_pos.z,
		                              0.01f,
		                              0.1f,
		                              100.f);
		app.reset |= ImGui::DragFloat("light intensity",
		                              &app.commonSettings.lightSettings.light_intensity,
		                              0.001f,
		                              .001f,
		                              100.f);
	}
}

bool draw_3d_pos(const char *label, glm::mat4 vp, ImRect rect, glm::vec4 pos, bool selected)
{
	glm::vec2 mousePos = ImGui::GetMousePos();
	auto * drawList = ImGui::GetWindowDrawList();
	glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);

	glm::vec4 screen_pos = vp * pos;
	screen_pos /= screen_pos.w;
	glm::vec2 px =
	    (glm::vec2(screen_pos.x, screen_pos.y) + glm::vec2(1)) * 0.5f;
	px = glm::vec2(px.x, 1.f - px.y);
	px *= size;

	px += glm::vec2(rect.Min);
	drawList->AddText(px + glm::vec2(0, -20), IM_COL32(255, 255, 255, 255), label);

	bool  hovered = false;
	auto  color   = IM_COL32(255, 255, 255, 255);
	float radius  = 4.f;
	if (selected) {
		color  = IM_COL32(150, 150, 150, 255);
		radius = 3.f;
	} else {
		float dist = glm::distance(px, mousePos);

		static const float click_radius = 8.f;
		hovered                         = dist < click_radius;
		if (hovered) {
			radius = click_radius;
			color  = IM_COL32(170, 170, 255, 255);
		}
	}
	drawList->AddCircleFilled(px, radius, color);

	return ImGui::IsMouseClicked(0) && hovered;
}

bool transform_3d_pos(const char *     label,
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
		                     ImGuizmo::WORLD,
		                     (float*)mat,
		                     NULL,
		                     NULL);
		glm::vec4 pos = (*mat)[3];
		draw_3d_pos(label, proj * view, rect, pos, true);
	}
	else {
		glm::vec4 pos = (*mat)[3];
		return draw_3d_pos(label, proj * view, rect, pos, false);
	}
	return false;
}

bool common_viewport_gui(RenderGraph::Graph &graph, Renderer &renderer)
{
	uint32_t descriptorSetNodeIdx = imageComboBox(graph, renderer);
	auto &   descriptorSetNode = graph.descriptorSetNodes[descriptorSetNodeIdx];
	auto &   imageNode = graph.imageNodes[descriptorSetNode.descriptors[0].idx];

	uint32_t width      = imageNode.width;
	uint32_t height     = imageNode.height;
	ImVec2   windowSize = ImGui::GetWindowSize();

	float aspect = float(height) / width;
	if (windowSize.x < width && aspect <= 1.f) {
		height = windowSize.y;
		width  = 1.f / aspect * height;
	} else {
		width  = windowSize.x;
		height = aspect * width;
	}

	auto w = renderer.ctx.swapchain.width;
	auto h = renderer.ctx.swapchain.height;
	aspect = w / float(height);

	ImGui::Image((ImTextureID)intptr_t(descriptorSetNodeIdx),
	             ImVec2(width, height));
	ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
	ImGuizmo::SetRect(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
	ImGuizmo::SetDrawlist();

	glm::mat4 proj =
	    glm::perspective(glm::radians(app.cam.fov), aspect, 0.1f, 100.f);

	auto view = glm::inverse(app.cam.model);
	bool clicked_something{false};
	app.selection_idx = 0;

	glm::mat4 light_trans(1);
	light_trans[3] = app.commonSettings.lightSettings.point_light_pos;

	if (transform_3d_pos("Point Light",
	                     view,
	                     proj,
	                     rect,
	                     &light_trans,
	                     app.guizmo_activated == app.selection_idx)) {
		app.guizmo_activated = app.selection_idx;
		clicked_something    = true;

		app.commonSettings.lightSettings.point_light_pos = light_trans[3];
	}

	{
		auto &sceneNode = graph.getAssetNode("scene_geometry/scene");
		auto &names     = sceneNode.objects.meshData.perObject.names;

		uint32_t begin_transform_guizmos = app.selection_idx;

		auto &   transNode =
			graph.getBufferNode("scene_geometry/transformations");
		BufferMapper mapper(*renderer.ctx.dev, transNode.buffers[0]);
		auto *       data = (glm::mat4 *)mapper.data;
		for (uint32_t i = 0; i < names.size(); ++i) {
			++app.selection_idx;
			auto *name = names[i].c_str();
			if (transform_3d_pos(name,
								view,
								proj,
								rect,
								&data[i],
								app.guizmo_activated == app.selection_idx)) {
				app.guizmo_activated  = app.selection_idx;
				clicked_something = true;
			}
		}
		uint32_t end_transform_guizmos = app.selection_idx + 1;
	}

	bool guizmo_was_activated = app.guizmo_activated != ~0u;
	if (!clicked_something && ImGui::IsMouseClicked(0) &&
	    !ImGuizmo::IsUsing()) {
		app.guizmo_activated = ~0u;
	}
	return ImGui::IsItemClicked() && !(guizmo_was_activated || ImGuizmo::IsUsing());
}

void drawGUI(RenderGraph::Graph &graph,
             Renderer &          renderer,
             GLFWwindow *        window)
{
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
	drawMainWindow();
	ImGuizmo::BeginFrame();
	ImGuizmo::Enable(true);
	ImGui::Begin("Viewport");
	bool viewport_clicked = common_viewport_gui(graph, renderer);
	for (auto cb : app.gui_callbacks) {
		if (cb.type == GuiCallback::VIEWPORT)
			viewport_clicked = cb.cb() && viewport_clicked;
	}

	if (viewport_clicked) {
		captureMouse(window);
	}
	ImGui::End();
	ImGui::Begin("Properties");
	common_properties_gui();
	for (auto cb : app.gui_callbacks) {
		if(cb.type == GuiCallback::PROPERTIES) cb.cb();
	}
	ImGui::End();

	for (auto cb : app.gui_callbacks) {
		if (cb.type == GuiCallback::CUSTOM) cb.cb();
	}
	ImGui::EndFrame();
}

void imgui_update(GLFWwindow *        window,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  uint32_t            idx)
{
	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		drawGUI(graph, renderer, window);
		renderImGui(graph, renderer, idx);
	}
}

namespace pbr {
	struct Material
	{
		glm::vec3 color{1};
		float     roughness{.2};
	};
}

void init_simple_deferred(GLFWwindow *        window,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          const SceneConfig & cfg)
{
	loadScene(graph,
	          renderer,
	          &graph.getPipelineNode("gbuffer/pipeline"),
	          cfg.geometry_file);

	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	uint32_t objectCnt =
	    assetNode.objects.meshData.perObject.firstVertex.size();
	auto &colorsBufferNode = graph.getBufferNode("colors");
	colorsBufferNode.size  = sizeof(pbr::Material) * objectCnt;
	colorsBufferNode.create(&renderer);

	app.cam.model = glm::inverse(
	    glm::lookAt(glm::vec3(0, 4, 10.0f), glm::vec3(0, 2, 0), glm::vec3(0, 1, 0)));

	{
		BufferMapper mapper(*renderer.ctx.dev,
							colorsBufferNode.buffers[0]);
		auto *materialData = (pbr::Material*)mapper.data;
		for (uint32_t i = 0; i < objectCnt; ++i) {
			uint32_t firstTriangle = assetNode.objects.meshData.perObject.firstIndex[i] / 3;
			uint32_t matIdx = assetNode.objects.meshData.perTriangle.materials[firstTriangle];
			materialData[i].color =
			    assetNode.objects.materials[matIdx].albedo.value;
			materialData[i].roughness =
			    assetNode.objects.materials[matIdx].roughness.value;
		}
	}

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, objectCnt]() {
		     auto &assetNode = graph.getAssetNode("scene_geometry/scene");
		     auto &colorsBufferNode = graph.getBufferNode("colors");
		     auto &names = assetNode.objects.meshData.perObject.names;
		     {
				 BufferMapper mapper(*renderer.ctx.dev,
									 colorsBufferNode.buffers[0]);

				 auto *materialData = (pbr::Material *)mapper.data;
				 for (uint32_t i = 0; i < objectCnt; ++i) {
					 String str;
					 snprintf(str.begin(), str.capacity(), "%s: Albedo", names[i].c_str());
				     ImGui::ColorEdit3(str.begin(),
				                       (float *)&materialData[i].color,
				                       ImGuiColorEditFlags_Float);

					 snprintf(str.begin(), str.capacity(), "%s: Roughness", names[i].c_str());
				     ImGui::SliderFloat(
				         str.begin(), &materialData[i].roughness, 0.f, 1.f);
			     }
		     }
		     return true;
	     },
	     GuiCallback::PROPERTIES});
}

namespace
{
bool sphere_computed{false};
}  // namespace

void init_simple_raymarcher(GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const SceneConfig & cfg)
{
	loadScene(
	    graph,
	    renderer,
	    &graph.getPipelineNode("volume_visualization"),
	    cfg.geometry_file);

	auto &volumeImageNode = graph.getImageNode("volume");
	auto &spherePipelineNode =
		graph.getPipelineNode("sphere_volume/pipe");
	spherePipelineNode.compute_threads =
	    volumeImageNode.width * volumeImageNode.height * volumeImageNode.depth;

	RenderQueueElement computeQueue;
	graph.createRenderQueue(computeQueue, "sphere_volume/rp");
	app.update_callbacks.push_back(
	    [computeQueue](RenderGraph::Graph &graph,
	                   Renderer &          renderer,
	                   uint32_t            idx,
	                   float) {
		    if (!sphere_computed) {
			    // create sphere volume

			    {
				    OneShotCommandBuffer cmd{*renderer.ctx.dev,
				                             *renderer.ctx.commandPool,
				                             renderer.ctx.graphicsQueue};

					renderer.executeQueue(cmd.cmd, computeQueue, idx);
			    }
			    sphere_computed = true;
		    }
	    });
}

void init_rt_gbuffer(GLFWwindow *        window,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     const SceneConfig & cfg)
{
	loadScene(graph,
	          renderer,
	          &graph.getPipelineNode("rt_gbuffer/rt_gbuffer"),
	          cfg.geometry_file);
}

namespace
{
struct RtShadowSettings
{
	glm::vec4 direction{-1, -1, 0, 0};
	glm::vec4 color{1};
} rt_shadow_settings;
}  // namespace

void init_rt_deferred_shadows(GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg)
{
	auto &settingsNode = graph.getBufferNode("waveoptic_settings");
	settingsNode.size += sizeof(rt_shadow_settings);

	app.gui_callbacks.push_back(
	    {[]() {
		     ImGui::DragFloat3("direction",
		                       (float *)&rt_shadow_settings.direction,
		                       0.01f,
		                       -1.f,
		                       1.f);
		     rt_shadow_settings.direction = glm::vec4(
		         glm::normalize(rt_shadow_settings.direction.xyz()), 0);
		     ImGui::ColorEdit3("color", (float *)&rt_shadow_settings.color);
			 return true;
	     },
	     GuiCallback::PROPERTIES});

	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    auto &       settingsNode = graph.getBufferNode("waveoptic_settings");
		    BufferMapper mapper(*renderer.ctx.dev, settingsNode.buffers[idx]);
		    std::memcpy(
		        mapper.data, &rt_shadow_settings, sizeof(rt_shadow_settings));
	    });

	loadScene(graph,
	          renderer,
	          &graph.getPipelineNode("gbuffer/pipeline"),
	          cfg.geometry_file);
}

void init_experiment(GLFWwindow *        window,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     const SceneConfig & cfg)
{
	if (graph.bufferNodeMap.contains("scene_geometry/mvp")) {
		auto &mvpBufferNode = graph.getBufferNode("scene_geometry/mvp");
		mvpBufferNode.size  = sizeof(glm::mat4) * 2;
	}

	if (cfg.name == "rt_deferred_shadows") {
		init_rt_deferred_shadows(window, graph, renderer, cfg);
	} else if (cfg.name == "rt_gbuffer") {
		init_rt_gbuffer(window, graph, renderer, cfg);
	} else if (cfg.name == "simple_deferred") {
		init_simple_deferred(window, graph, renderer, cfg);
	} else if (cfg.name == "simple_raymarcher") {
		init_simple_raymarcher(window, graph, renderer, cfg);
	} else if (cfg.name == "eikonal_renderer") {
		init_eikonal_renderer(window, graph, renderer, cfg);
	} else if (cfg.name == "double_slit_test") {
		init_double_slit_test(window, graph, renderer, cfg);
	}
}

void mousePressCallback(GLFWwindow *window, int button, int action, int mods)
{
	if (action == GLFW_PRESS) { app.state.mouse.pressed = true; }

	if (action == GLFW_RELEASE) { captureMouse(window); }
}

void keyboardCallback(
    GLFWwindow *window, int key, int scancode, int action, int mods)
{
	if (app.state.mouse.captured) {
		if (action == GLFW_PRESS) {
			app.state.keyboard.pressed[key]           = true;
			app.state.keyboard.pressed[GLFW_KEY_LAST] = true;
		} else if (action == GLFW_RELEASE) {
			app.state.keyboard.pressed[key]           = false;
			app.state.keyboard.pressed[GLFW_KEY_LAST] = false;

			if (key == GLFW_KEY_ESCAPE) {
				app.state.mouse.captured = false;
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
			}
		}
	}
	else {
		if (action == GLFW_RELEASE) {
			if (key == GLFW_KEY_W) {
				app.transMode = TransformationMode::Translation;
			}
			if (key == GLFW_KEY_E) {
				app.transMode = TransformationMode::Rotation;
			}
			if (key == GLFW_KEY_R) {
				app.transMode = TransformationMode::Scale;
			}
		}
	}
}

glm::mat3 yawCamera(float value)
{
	auto axis = glm::vec3(0, 1, 0);

	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -2.f, axis));

	return rotation;
}

glm::mat3 pitchCamera(float value)
{
	auto axis = app.cam.model[0].xyz();

	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -1.f, axis));

	return rotation;
}

void updateCamera(GLFWwindow *window, float delta, float sensitivity = 0.2f)
{
	glm::dvec2 pos;
	glfwGetCursorPos(window, &pos.x, &pos.y);
	glm::vec2 newpos(pos);

	glm::mat3 rotation(app.cam.model);
	glm::vec4 translation = app.cam.model[3];

	app.state.mouse.moved = false;
	if (app.state.mouse.captured) {
		glm::ivec2 size;
		glfwGetWindowSize(window, &size.x, &size.y);

		glm::vec2 dist = newpos - app.state.mouse.pos;
		app.state.mouse.moved = glm::dot(dist, dist) > 0.1f;

		dist /= glm::vec2(size);
		dist *= sensitivity;

		auto yaw      = yawCamera(dist.x);
		auto pitch    = pitchCamera(dist.y);
		app.cam.model = yaw * pitch * rotation;
	}

	glm::vec3 x = rotation[0];
	glm::vec3 y = rotation[1];
	glm::vec3 z = rotation[2];
	float     speed{40.f};
	x *= speed * delta;
	y *= speed * delta;
	z *= speed * delta;

	bool key_pressed = false;
	if (app.state.keyboard.pressed[GLFW_KEY_W]) {
		app.cam.vel -= z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_S]) {
		app.cam.vel += z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_A]) {
		app.cam.vel -= x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_D]) {
		app.cam.vel += x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_Q]) {
		app.cam.vel -= y;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_E]) {
		app.cam.vel += y;
		key_pressed = true;
	}

	if (!key_pressed)
		app.cam.vel += app.cam.vel * -1.f * std::min(0.999999999f, 1.0f);

	if (glm::length(app.cam.vel) > 10.f) app.cam.vel = glm::normalize(app.cam.vel) * 10.f;

	translation += glm::vec4(app.cam.vel * delta, 0);
	app.cam.model[3] = translation;

	app.state.mouse.pos = newpos;
}

void initKeyState()
{
	for (int i = 0; i < GLFW_KEY_LAST; ++i) {
		app.state.keyboard.pressed[i] = false;
	}
}

GLFWwindow* createWindow(Device &ctx, std::string name)
{
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow *window =
	    glfwCreateWindow(640, 480, name.c_str(), NULL, NULL);

	if (!window) {
		throw std::runtime_error("ERROR: Could not create GLFW Window");
	}

	VkResult err = glfwCreateWindowSurface(
	    *ctx.instance,
	    window,
	    nullptr,
	    reinterpret_cast<VkSurfaceKHR *>(&(ctx.surface)));

	if (err) {
		throw std::runtime_error("ERROR: Could not create Vulkan Surface on GLFW Window");
		return nullptr;
	}

	return window;
}

void mainLoop(GLFWwindow *window, RenderGraph::Graph &graph, Renderer &renderer)
{
	using namespace std::chrono_literals;
	using clock = std::chrono::high_resolution_clock;
	float delta{0};
	app.cam.vel = glm::vec3(0);
	auto start = clock::now();
	initKeyState();
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
		updateCamera(window, delta);

		auto idx = renderer.prepareDraw();
		updateCameraBuffer(graph, renderer, "scene_geometry/mvp", app.cam, idx);
		update(graph, renderer, idx, delta);
		imgui_update(window, graph, renderer, idx);
		renderer.draw(idx);

		auto end = clock::now();
		delta    = std::chrono::nanoseconds(end - start).count() /
		        float(std::nano::den);
		start = end;
	}
}

App app;

void init_common()
{
}

int main(int argc, char **argv)
{
	if (!glfwInit()) {
		throw std::runtime_error("ERROR: Could not initialize GLFW");
	}

	if (!glfwVulkanSupported()) {
		throw std::runtime_error("ERROR: GLFW does not support Vulkan");
	}

	if (argc < 2) {
		throw std::runtime_error("you have to specify a filename ... for now");
	}

	auto sceneConfig = load_scene_config(argv[1]);

	app.cam.model = glm::inverse(
	    glm::lookAt(glm::vec3(0, 0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0)));
	{
		Renderer renderer;
		auto *window = createWindow(renderer.ctx, sceneConfig.name);
		renderer.init();
		auto width  = renderer.ctx.swapchain.width;
		auto height = renderer.ctx.swapchain.height;

		{
			RenderGraph::Graph graph = load_graph(sceneConfig.rendergraph_file, width, height);
			graph.createRenderQueue(renderer.queue, "imgui/imgui");
			initImGui(window, graph, renderer);

			init_experiment(window, graph, renderer, sceneConfig);

			graph.configureRenderer(&renderer);
			glfwSetKeyCallback(window, keyboardCallback);
			mainLoop(window, graph, renderer);
		}
	}
	glfwTerminate();
	return 0;
}
