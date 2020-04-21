#include "rendergraph_parser.h"

#include <vector>

#include <chrono>
#include <thread>

#include <GLFW/glfw3.h>
#include <vulkan/vulkan.hpp>

#include "glm_include.h"
#include "glm/gtc/type_ptr.hpp"

#include <experimental/filesystem>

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
#include "deferred_rendering.h"

void captureMouse(App &app, GLFWwindow *window)
{
	app.state.mouse.pressed  = false;
	app.state.mouse.captured = true;
	app.current_selection    = ~0;
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	uint32_t camIdx = app.scenes[app.active_scene].camIdx;
	app.reset |=
	    app.state.mouse.moved ||
	    (app.state.keyboard.pressed[GLFW_KEY_LAST] ||
	     glm::dot(app.cameras[camIdx].vel, app.cameras[camIdx].vel) > 0.001f);

	if (app.reset) {
		app.commonGPUState.s = 0;
		app.reset            = false;
	}
	if (graph.bufferNodeMap.contains("common_state")) {
		auto &stateBufferNode = graph.getBufferNode("common_state");
		BufferMapper mapper(*renderer.ctx.dev, stateBufferNode.buffers[idx]);
		std::memcpy(mapper.data, &app.commonGPUState, sizeof(CommonGPUState));
	}

	if (graph.bufferNodeMap.contains("lights")) {
		auto &       lightBufferNode = graph.getBufferNode("lights");
		BufferMapper mapper(*renderer.ctx.dev, lightBufferNode.buffers[0]);

		auto *data = (PointLight*) mapper.data;
		data->pos   = app.commonSettings.lightSettings.point_light_pos;
		data->color = glm::vec4(glm::vec3(app.commonSettings.lightSettings.light_intensity), 1);
	}

	for (auto fn : app.update_callbacks) {
		fn(graph, renderer, idx, delta); }
}

void initDockLayout(App &app)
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

	ImGui::Begin("Hello World", &open, flags);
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
			std::vector<uint32_t> buffer(img.width * img.height * img.depth *
			                             4);
			downloadImage(
			    renderer, img, buffer.data(), buffer.size() * sizeof(uint32_t));
			writeImage(filename.begin(), buffer, img.width, img.height);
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
	if (ImGui::CollapsingHeader("Light")) {
		app.reset |= ImGui::DragFloat3(
		    "point_light_pos",
		    (float *)&app.commonSettings.lightSettings.point_light_pos,
		    0.01f);
		app.reset |=
		    ImGui::DragFloat("light intensity",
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

	if (px.x < rect.Min.x || px.y < rect.Min.y || px.x >= rect.Max.x ||
	    px.y >= rect.Max.y)
		return false;

	drawList->AddText(
		px + glm::vec2(0, -20), IM_COL32(255, 255, 255, 255), label);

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
	            glm::vec2(ImGui::GetItemRectMin()) + glm::vec2(cam.res) * final_scale);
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

	glm::mat4 light_trans(1);
	light_trans[3] = app.commonSettings.lightSettings.point_light_pos;

	if (transform_3d(app,
	                 "Point Light",
	                 view,
	                 proj,
	                 rect,
	                 &light_trans,
	                 app.current_selection == app.selection_idx)) {
		app.current_selection = app.selection_idx;
		clicked_something     = true;
	}
	app.commonSettings.lightSettings.point_light_pos = light_trans[3];

	{
		String str;
		str.format("%s/scene",
		           app.scenes[app.active_scene].sceneModulePath.begin());
		auto &assetNode = graph.getAssetNode(str.begin());
		auto &names     = assetNode.objects.meshData.perObject.names;

		str.zero();
		str.format("%s/transformations",
		           app.scenes[app.active_scene].sceneModulePath.begin());
		auto &       transNode = graph.getBufferNode(str.begin());
		BufferMapper mapper(*renderer.ctx.dev, transNode.buffers[0]);
		auto *       data = (glm::mat4 *)mapper.data;
		for (uint32_t i = 0; i < names.size(); ++i) {
			++app.selection_idx;
			auto *name = names[i].c_str();
			if (transform_3d(app,
			                 name,
			                 view,
			                 proj,
			                 rect,
			                 &data[i],
			                 app.current_selection == app.selection_idx)) {
				app.current_selection = app.selection_idx;
				clicked_something     = true;
			}
		}
	}

	app.reset |= ImGuizmo::IsUsing();

	return ImGui::IsItemClicked(0) && !(clicked_something || ImGuizmo::IsUsing());
}

void drawGUI(App &               app,
             RenderGraph::Graph &graph,
             Renderer &          renderer,
             GLFWwindow *        window,
             float               delta)
{
	ImGui_ImplGlfw_NewFrame();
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
		if (app.current_selection < ~0u)
			app.current_selection = ~0u;
		else
			captureMouse(app, window);
	}
	ImGui::End();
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

void imgui_update(App &               app,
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

namespace
{
bool sphere_computed{false};
}  // namespace

void init_simple_raymarcher(App &               app,
                            GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const SceneConfig & cfg)
{
	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);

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

void init_rt_gbuffer(App &               app,
                     GLFWwindow *        window,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     const SceneConfig & cfg)
{
	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);
}

namespace
{
struct RtShadowSettings
{
	glm::vec4 direction{-1, -1, 0, 0};
	glm::vec4 color{1};
} rt_shadow_settings;
}  // namespace

void init_rt_deferred_shadows(App &               app,
                              GLFWwindow *        window,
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

	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);
}

typedef void (*init_fn_t)(App &               app,
                          GLFWwindow *        window,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          const SceneConfig & cfg);

void load_and_init_experiment(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg,
                              const String &      experiment)
{
	if (!experiment.contains("experiment")) return;
	static Array<void*> lib_handles;
#ifdef linux
	void *lib = dlopen(experiment.begin(), RTLD_LAZY);
	lib_handles.add(lib);
	char *err = dlerror();
	if (err) {
		printf("ERROR: %s\n", err);
		exit(0);
	}

	init_fn_t init_fn = (init_fn_t)dlsym(lib, "init");
	init_fn(app, window, graph, renderer, cfg);
#elif defined(WIN32)
#endif
}

void init_experiment(App                 app,
                     GLFWwindow *        window,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     const SceneConfig & cfg)
{
	if (graph.bufferNodeMap.contains("scene_geometry/vp")) {
		auto &vpBufferNode = graph.getBufferNode("scene_geometry/vp");
		vpBufferNode.size  = sizeof(glm::mat4) * 2;
	}

	static int    exp_filename_idx{-1};
	Array<String> exp_filenames;
	namespace fs = std::experimental::filesystem;
	for (auto &f : fs::directory_iterator(".")) {
		std::string filename = f.path().string();
		if (StringView(filename.c_str()).contains(".so")) {
			exp_filenames.add(String(filename.c_str()));
		}
	}

	for (const String &exp : exp_filenames) {
		load_and_init_experiment(app, window, graph, renderer, cfg, exp);
	}

	if (cfg.name == "rt_deferred_shadows") {
		init_rt_deferred_shadows(app, window, graph, renderer, cfg);
	} else if (cfg.name == "rt_gbuffer") {
		init_rt_gbuffer(app, window, graph, renderer, cfg);
	} else if (cfg.name == "simple_deferred") {
		init_deferred_rendering(app, window, graph, renderer, cfg);
	} else if (cfg.name == "simple_raymarcher") {
		init_simple_raymarcher(app, window, graph, renderer, cfg);
	} else if (cfg.name == "eikonal_renderer") {
		init_eikonal_renderer(app, window, graph, renderer, cfg);
		// } else if (cfg.name == "double_slit_test") {
		// 	init_double_slit_test(window, graph, renderer, cfg);
	}
	// } else if (cfg.name == "surface_diffraction") {
	// 	init_surface_diffraction(app, window, graph, renderer, cfg);
	// }
}

App app;

void mousePressCallback(GLFWwindow *window, int button, int action, int mods)
{
	if (action == GLFW_PRESS) { app.state.mouse.pressed = true; }

	if (action == GLFW_RELEASE) { captureMouse(app, window); }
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
	} else {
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
	uint32_t camIdx = app.scenes[app.active_scene].camIdx;
	auto     axis   = app.cameras[camIdx].model[0].xyz();

	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -1.f, axis));

	return rotation;
}

void updateCamera(GLFWwindow *window, float delta, float sensitivity = 0.2f)
{
	glm::dvec2 pos;
	glfwGetCursorPos(window, &pos.x, &pos.y);
	glm::vec2 newpos(pos);

	uint32_t  camIdx = app.scenes[app.active_scene].camIdx;
	glm::mat3 rotation(app.cameras[camIdx].model);
	glm::vec4 translation = app.cameras[camIdx].model[3];

	app.state.mouse.moved = false;
	if (app.state.mouse.captured) {
		glm::ivec2 size;
		glfwGetWindowSize(window, &size.x, &size.y);

		glm::vec2 dist        = newpos - app.state.mouse.pos;
		app.state.mouse.moved = glm::dot(dist, dist) > 0.1f;

		dist /= glm::vec2(size);
		dist *= sensitivity;

		auto yaw                  = yawCamera(dist.x);
		auto pitch                = pitchCamera(dist.y);
		app.cameras[camIdx].model = yaw * pitch * rotation;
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
		app.cameras[camIdx].vel -= z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_S]) {
		app.cameras[camIdx].vel += z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_A]) {
		app.cameras[camIdx].vel -= x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_D]) {
		app.cameras[camIdx].vel += x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_Q]) {
		app.cameras[camIdx].vel -= y;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_E]) {
		app.cameras[camIdx].vel += y;
		key_pressed = true;
	}

	if (!key_pressed)
		app.cameras[camIdx].vel +=
		    app.cameras[camIdx].vel * -1.f * std::min(0.999999999f, 1.0f);

	if (glm::length(app.cameras[camIdx].vel) > 10.f)
		app.cameras[camIdx].vel =
		    glm::normalize(app.cameras[camIdx].vel) * 10.f;

	translation += glm::vec4(app.cameras[camIdx].vel * delta, 0);
	app.cameras[camIdx].model[3] = translation;

	app.state.mouse.pos = newpos;
}

void initKeyState()
{
	for (int i = 0; i < GLFW_KEY_LAST; ++i) {
		app.state.keyboard.pressed[i] = false;
	}
}

GLFWwindow *createWindow(Device &ctx, std::string name)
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

void mainLoop(App &               app,
              GLFWwindow *        window,
              RenderGraph::Graph &graph,
              Renderer &          renderer)
{
	using namespace std::chrono_literals;
	using clock = std::chrono::high_resolution_clock;
	float delta{0};
	for (auto &cam : app.cameras) { cam.vel = glm::vec3(0); }
	auto start = clock::now();
	initKeyState();
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
		updateCamera(window, delta);

		auto idx = renderer.prepareDraw();
		String str;
		const auto &scene = app.scenes[app.active_scene];
		str.format("%s/vp", scene.sceneModulePath.begin());
		updateCameraBuffer(
		    graph, renderer, str.begin(), app.cameras[scene.camIdx], idx);
		update(app, graph, renderer, idx, delta);
		imgui_update(app, window, graph, renderer, delta, idx);
		renderer.draw(idx);
		if (!app.paused)
			++app.commonGPUState.s;
		auto end = clock::now();
		delta    = std::chrono::nanoseconds(end - start).count() /
		        float(std::nano::den);
		start = end;
	}
}

void init_common(RenderGraph::Graph &graph, Renderer &renderer)
{
	app.commonGPUState.s    = 0;
	auto width              = renderer.ctx.swapchain.width;
	auto height             = renderer.ctx.swapchain.height;
	app.commonGPUState.size = glm::ivec2(width, height);
	if (graph.bufferNodeMap.contains("common_state")) {
		auto &stateBufferNode = graph.getBufferNode("common_state");
		stateBufferNode.size  = sizeof(CommonGPUState);
	}
	if (graph.bufferNodeMap.contains("lights")) {
		auto &lightBufferNode = graph.getBufferNode("lights");
		lightBufferNode.size  = sizeof(PointLight) * MAX_LIGHTS;
	}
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

	app.scenes.add(Scene());
	app.scenes[0].sceneModulePath = "scene_geometry";
	app.scenes[0].camIdx          = 0;
	app.cameras.add(Camera());
	app.cameras[0].model = glm::inverse(
	    glm::lookAt(glm::vec3(0, 0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0)));

	{
		Renderer renderer;
		auto *   window = createWindow(renderer.ctx, sceneConfig.name);
		renderer.init();
		auto width         = renderer.ctx.swapchain.width;
		auto height        = renderer.ctx.swapchain.height;
		app.cameras[0].res = glm::ivec2(width, height);

		{
			RenderGraph::Graph graph =
			    load_graph(sceneConfig.rendergraph_file, width, height);
			graph.createRenderQueue(renderer.queue, "imgui/imgui");
			initImGui(window, graph, renderer);

			init_common(graph, renderer);
			init_experiment(app, window, graph, renderer, sceneConfig);

			graph.configureRenderer(&renderer);
			glfwSetKeyCallback(window, keyboardCallback);
			mainLoop(app, window, graph, renderer);
		}
	}
	glfwTerminate();
	return 0;
}
