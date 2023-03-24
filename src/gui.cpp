#include "scene_config.h"

#include "glm/gtc/type_ptr.hpp"

#include "ImGuizmo.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_vkrenderer.h"
#include "img_io.h"

#include "node_editor.h"
#include "gui.h"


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
	// flags |= ImGuiWindowFlags_MenuBar;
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

void exportRawFile(const Renderer &renderer, Image &img, const char *out)
{
	uint8_t channels;
	uint8_t element_size = 0;
	switch ((VkFormat)img.format) {
	case VK_FORMAT_R8G8B8A8_SNORM:
		channels = 4;
		element_size = sizeof(uint8_t);
		break; case VK_FORMAT_R8G8B8A8_UNORM:
		channels = 4;
		element_size = sizeof(char);
		break;
	case VK_FORMAT_R32G32B32A32_SFLOAT:
		channels = 4;
		element_size = sizeof(float);
		break;
	case VK_FORMAT_R32G32_SFLOAT:
		channels = 2;
		element_size = sizeof(float);
		break;
	case VK_FORMAT_R32_SFLOAT:
		channels = 1;
		element_size = sizeof(float);
		break;
	case VK_FORMAT_R16_UINT:
		channels = 1;
		element_size = sizeof(uint16_t);
		break;
	default:
		break;
	}

	Array<uint8_t> data;
	data.resize(element_size * img.width * img.height * channels);

	downloadImage(renderer,
	              img,
	              data.begin(),
	              glm::ivec2(0),
	              glm::ivec2(img.width, img.height));

	writeRaw(out, data.begin(), img.width, img.height, channels, element_size);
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
	static uint32_t array_idx = 0;

	ImGui::BeginChild("Output Settings", ImVec2(250, 0));

	bool imageChanged = false;
	if (ImGui::Combo("Output Image", &descIdx, images.begin(), images.size())) {
		auto &descNode  = graph.getDescriptorSetNode(images[descIdx]);
		auto &imgMeta   = descNode.imageViewMeta[descNode.descriptors[0].idx];
		auto &imageNode = graph.imageNodes[imgMeta.imageIdx];
		auto &desc = renderer.descriptorSets[descNode.idx];
		array_idx = std::min(array_idx, imageNode.array_size - 1);

		//is array image
		if (imageNode.array_size > 1 &&
		    desc.views.size() > Renderer::MAX_FRAMES_IN_FLIGHT) {
			desc.views.resize(Renderer::MAX_FRAMES_IN_FLIGHT);
			desc.descriptors[0].count = 1;
			desc.update(renderer.ctx);
		}
		imageChanged = true;
	}
	auto &     descNode  = graph.getDescriptorSetNode(images[descIdx]);
	auto &     imgMeta   = descNode.imageViewMeta[descNode.descriptors[0].idx];
	auto &     imageNode = graph.imageNodes[imgMeta.imageIdx];
	auto &desc = renderer.descriptorSets[descNode.idx];
	// if (desc.descriptors.size() > 1) {
	// 	fprintf(
	// 	    stderr,
	// 	    "ERROR: Output DescriptorSets must only have one descriptor.\n");
	// 	assert(false);
	// 	exit(EXIT_FAILURE);
	// }
	if (desc.descriptors[0].type != vk::DescriptorType::eCombinedImageSampler) {
		fprintf(stderr,
		        "ERROR: The image must be bound as a texture to the output "
		        "DescriptorSet.\n");
		assert(false);
		exit(EXIT_FAILURE);
	}

	app.selected_output = imageNode.name;

	int baselvl = imgMeta.baseMipLevel;
	int layer = imgMeta.layerRangeStart;
	if (ImGui::SliderInt("Mip Level", &baselvl, 0, imageNode.levels - 1)) {
		if (baselvl != imgMeta.baseMipLevel && baselvl < imageNode.levels) {
			imgMeta.baseMipLevel = baselvl;
			imageChanged = true;
		}
	}
	if (ImGui::SliderInt("Layer", &layer, 0, imageNode.layers - 1)) {
		if (layer != imgMeta.layerRangeStart && layer < imageNode.layers) {
			imgMeta.layerRangeStart = layer;
			imageChanged = true;
		}
	}
	if (ImGui::SliderInt(
	        "Array Index", (int *)&array_idx, 0, imageNode.array_size - 1)) {
		imageChanged = true;
	}

	if (imageChanged) {
		renderer.waitIdle();
		auto &desc = renderer.descriptorSets[descNode.idx];
		for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
			auto &img =
			    graph.imageStore
			        [imageNode.idx[i * imageNode.array_size + array_idx]];
			if (!descNode.uniqueViews.empty()) {
				// descNode.uniqueViews.clear();
			} else {
				vkDestroyImageView(renderer.ctx.dev, desc.views[i], nullptr);
			}
			desc.views[i] =
			    img.createView({.mipRangeStart   = imgMeta.baseMipLevel,
			                    .mipRangeEnd     = imgMeta.baseMipLevel + 1,
			                    .layerRangeStart = imgMeta.layerRangeStart,
			                    .layerRangeEnd = imgMeta.layerRangeStart + 1});
		}
		desc.update(renderer.ctx);
	}

	static String filename;
	ImGui::InputText("Filename", filename.begin(), filename.capacity());
	filename.updateSize();
	if (ImGui::Button("Save Image")) {
		auto &img = graph.imageStore[imageNode.idx[0]];
		int w = img.width >> baselvl;
		int h = img.height >> baselvl;
		if (filename.endsWith(".holo")) {
			exportHoloFile(renderer, img, filename.begin());
		} else if (filename.endsWith(".raw")) {
			exportRawFile(renderer, img, filename.begin());
		} else {
			switch (img.format) {
			case vk::Format::eR32G32B32A32Sfloat: {
				Array<float> buffer;
				buffer.resize(w * h * 4);
				downloadImage(renderer,
				              img,
				              buffer.begin(),
				              glm::ivec2(0),
				              glm::ivec2(w, h),
				              baselvl);
				writeImage(filename.begin(), buffer.begin(), w, h);
				break;
			}
			case vk::Format::eR32Sfloat: {
				Array<float> buffer;
				buffer.resize(w * h);
				downloadImage(renderer,
				              img,
				              buffer.begin(),
				              glm::ivec2(0),
				              glm::ivec2(w, h),
				              baselvl);
				writeImage(filename.begin(), buffer.begin(), w, h, 1);
				break;
			}
			case vk::Format::eR32G32Sfloat: {
				Array<float> buffer;
				buffer.resize(w * h * 2);
				downloadImage(renderer,
				              img,
				              buffer.begin(),
				              glm::ivec2(0),
				              glm::ivec2(w, h),
				              baselvl);

				Array<float> output_buffer;
				output_buffer.resize(w * h * 3);

				for (int i = 0; i < w * h * img.depth; ++i) {
					output_buffer[i * 3]     = buffer[i * 2];
					output_buffer[i * 3 + 1] = buffer[i * 2 + 1];
					output_buffer[i * 3 + 2] = 0;
				}
				writeImage(filename.begin(), output_buffer.begin(), w, h, 3);
				break;
			}
			case vk::Format::eR8G8B8A8Unorm: {
				Array<uint32_t> buffer;
				buffer.resize(w * h * 4);
				downloadImage(renderer,
				              img,
				              buffer.begin(),
				              glm::ivec2(0),
				              glm::ivec2(w, h),
				              baselvl);
				writeImage(filename.begin(), buffer.begin(), w, h);
				break;
			}
			default: {
				printf("Writing %s is not yet supported\n",
				       vk::to_string(img.format).c_str());
			}
			}
		}
	    }
	ImGui::EndChild();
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
}


void common_viewport_gui(App &               app,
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

	uint32_t original_width  = width;
	uint32_t original_height = height;

	ImGui::SameLine();
	ImGui::BeginChild(
	    "ViewportImage",
	    ImVec2(0, 0),
	    false,
	    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

	ImVec2 windowSize = ImGui::GetWindowSize();

	//approx. the combo box stuff above the viewport
	windowSize.y -= 64;

	glm::vec2 scale(windowSize.x / width, windowSize.y / height);

	app.viewport_image_scale = scale.x;
	if (scale.x > scale.y) {
		app.viewport_image_scale = scale.y;
	} 

	width  = original_width  * app.viewport_image_scale * app.viewport_image_zoom;
	height = original_height * app.viewport_image_scale * app.viewport_image_zoom;

	if (ImGui::IsWindowFocused()) {
		ImGuiIO io = ImGui::GetIO();
		app.viewport_image_zoom *= 1 + io.MouseWheel * 0.01;

		static bool  wasDragging = false;
		static float scrollX     = 0;
		static float scrollY     = 0;

		//zoom around center of mouse

		scrollX /= 1 + io.MouseWheel * 0.01;
		scrollY /= 1 + io.MouseWheel * 0.01;

		if (!wasDragging) {
			scrollX = ImGui::GetScrollX();
			scrollY = ImGui::GetScrollY();
		}
		if (ImGui::IsMouseDragging(0) && !ImGuizmo::IsUsing()) {
			auto delta = ImGui::GetMouseDragDelta() * -1;
			ImGui::SetScrollX(scrollX + delta.x);
			ImGui::SetScrollY(scrollY + delta.y);
			wasDragging = true;
		} else {
			wasDragging = false;
		}
	}

	ImGui::Image((ImTextureID)intptr_t(descriptorSetNodeIdx),
	             ImVec2(width, height));

	if (!ImGui::IsItemVisible()) {
		// pause_rendering(app, graph, renderer, true);
		ImGui::EndChild();
		return;
	}

	auto *drawList = ImGui::GetWindowDrawList();

	String str;
	// app.viewport_origin = ImVec2(0);
	app.viewport_origin = ImGui::GetItemRectMin();
	app.viewport_size   = Vec2i{int32_t(width), int32_t(height)};
	auto cursor = ImGui::GetMousePos();
	auto scaled_cursor = cursor / app.viewport_image_scale;

	ImGui::EndChild();
	str.format(
	    "%s, scaled: (%i, %i) orginal: (%i, %i), mip lvl: %i image scale: %f",
	    imageNode.name.begin(),
	    width, height,
	    original_width, original_height,
	    imageviewMeta.baseMipLevel,
	    app.viewport_image_scale);
	drawList->AddText(ImGui::GetItemRectMin(), IM_COL32_WHITE, str.begin());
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
                   float               delta)
{
	if (!app.windows.set.contains("Viewport")) return;
	ImGuizmo::Enable(true);

	if (ImGui::Begin("Viewport")) {
		common_viewport_gui(app, graph, renderer);

		ImGuiIO io = ImGui::GetIO();
		if (io.KeyAlt && ImGui::IsItemClicked()) {
			if (app.commonGPUState.current_selection < ~0u)
				app.commonGPUState.current_selection = ~0u;
			else
				captureMouse(app, app.pWindow);
		}
	}
	ImGui::End();
}

void draw_properties_gui(App                &app,
                         RenderGraph::Graph &graph,
                         Renderer           &renderer,
                         float               delta)
{
	if (ImGui::Begin("Properties")) {
		common_properties_gui(app, graph, renderer, delta);
	}
	ImGui::End();
}

void draw_gui(App                &app,
              RenderGraph::Graph &graph,
              Renderer           &renderer,
              float               delta)
{
	draw_node_graph(app, graph, renderer);
	draw_properties_gui(app, graph, renderer, delta);
}

extern "C" {
void gui_begin(App &               app,
               RenderGraph::Graph &graph,
               Renderer &          renderer,
               float               delta)
{
	newFrame();
	ImGui::NewFrame();
	drawMainWindow(app);

	draw_viewport(app, graph, renderer, delta);
}

void gui_end(RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx)
{
	ImGui::EndFrame();
	renderImGui(graph, renderer, idx);
}

void gui_update(App &               app,
                RenderGraph::Graph &graph,
                Renderer &          renderer,
                float               delta,
                uint32_t            idx)
{
	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		draw_gui(app, graph, renderer, delta);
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

void captureMouse(App &app, GLFWwindow* window)
{
	app.state.mouse.pressed              = false;
	app.state.mouse.captured             = true;
	auto &scene = app.scenes.sub(app.active_scene);
	app.commonGPUState.current_selection = ~0;
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}
}
