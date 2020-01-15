#define GLM_SWIZZLE
#include "renderer.h"
#include "rendergraph_parser.h"
#include "scene_config.h"

#define IM_VEC2_CLASS_EXTRA    \
	ImVec2(const glm::vec2 &f) \
	{                          \
		x = f.x;               \
		y = f.y;               \
	}                          \
	operator glm::vec2() const { return glm::vec2(x, y); }

#include "imgui.h"
#include "imgui_internal.h"
#include "img_io.h"

#include "double_slit_test.h"

namespace
{
enum ApertureType : int
{
	APERTURE_TYPE_RECTANGLE = 0, APERTURE_TYPE_ELIPSE = 1
};

enum Method : int
{
	METHOD_MONTECARLO = 0, METHOD_FRAUENHOFER = 1
};

struct ShaderSettings
{
	float distance{0.007};  // 7mm
	float slit_width{1.5};
	float slit_height{1.5};
	int   n_slits{1};
	float screen_distance{0.4};
	float point_light_distance{1.0};
	float phase_range{0.f};
	int   phase_bins{1};
	int   phase_samples{0};
	float wavelength_mean{.65};  // red
	float wavelength_deviation{0};
	float light_intensity{1.f};
	int   s{0};
	int   wavelength_magnitude{6};
	int   aperture_type{APERTURE_TYPE_RECTANGLE};
};

struct Settings : ShaderSettings
{
	bool symmetric_aperture{true};
	int current_method{METHOD_MONTECARLO};
} double_slit_settings;

void downloadData(const Renderer &renderer, Image &img, int row, float *data)
{
	size_t size =  img.width * 1 * img.depth * 4;
	Buffer stagingBuffer(VmaVulkanAllocator{renderer.ctx.vma_allocator},
	                     size * sizeof(float),
	                     vk::BufferUsageFlagBits::eTransferDst,
	                     Buffer::host_visible_flags);

	{
		OneShotCommandBuffer cmd{*renderer.ctx.dev,
								 *renderer.ctx.commandPool,
								 renderer.ctx.graphicsQueue};
		auto prev_layout = img.layout;
		img.setLayout(cmd.cmd, vk::ImageLayout::eTransferSrcOptimal);

		vk::BufferImageCopy copyRegion;
		copyRegion.setBufferOffset(0)
			.setImageOffset({0, row, 0})
		    .setImageExtent({img.width, 1, 1})
		    .imageSubresource.setAspectMask(vk::ImageAspectFlagBits::eColor)
		    .setLayerCount(1);

		cmd.cmd.copyImageToBuffer(
		    img.image, img.layout, stagingBuffer.ref.vkbuffer, {copyRegion});

		img.setLayout(cmd.cmd, prev_layout);
	}
	{
		BufferMapper mapper(*renderer.ctx.dev, stagingBuffer);
		for (uint32_t i = 0; i < img.width;  ++i) {
			glm::vec4 px = ((glm::vec4*)mapper.data)[i];
			data[i] = (px.x + px.y + px.z) / 3.f;
		}
	}
}

float sinc(float x)
{
	if (x == 0.f) return 1.f;
	return sin(x) / x;
}

struct Ray
{
	glm::vec3 o, dir;
};

Ray createCameraRay(glm::vec2 pixelCenter,
                    glm::vec2 res,
                    glm::mat4 mvInverse,
                    glm::mat4 projInverse)
{
	const glm::vec2 inUV = pixelCenter / res;
	glm::vec2       d    = inUV * 2.0f - 1.0f;

	glm::vec4 target = projInverse * glm::vec4(d.x, d.y, 1, 1);
	Ray       r;

	target /= target.w;
	r.dir = (mvInverse * glm::vec4(glm::normalize(glm::vec3(target)), 0));
	r.o   = glm::vec3(mvInverse * glm::vec4(0, 0, 0, 1));

	return r;
}

bool intersect_plane(Ray r, glm::vec3 p, glm::vec3 n, glm::vec3 &hitp)
{
	float d = (glm::dot(p, n) - glm::dot(r.o, n)) / glm::dot(r.dir, n);
	hitp = r.o + d * r.dir;
	return glm::dot(-r.dir, n) > 0.0001f;
}

// http://scienceworld.wolfram.com/physics/FraunhoferDiffractionRectangularAperture.html
void compute_rectangular_aperture_interference(
    Array<float> &values, uint32_t w, uint32_t h, uint32_t y, float range)
{
	float lambda = double_slit_settings.wavelength_mean /
	               pow(10, double_slit_settings.wavelength_magnitude - 1);
	glm::mat4 invMv = cam.model;
	glm::mat4 proj =
	    glm::perspective(glm::radians(cam.fov),
	                     w / float(h),
	                     0.1f,
	                     100.f);
	proj[1][1] *= -1.f;
	glm::mat4 invProj = glm::inverse(proj);

	glm::vec3 n(0, 0, -1);
	glm::vec3 p(0);

	float slit_width = double_slit_settings.slit_width /
	                   pow(10, double_slit_settings.wavelength_magnitude - 1);
	float slit_height = double_slit_settings.slit_width /
	                   pow(10, double_slit_settings.wavelength_magnitude - 1);

	for (uint32_t i = 0; i < values.size(); ++i) {
		float a = slit_width * 0.5f;
		float b = slit_height * 0.5f;
		float k = 2.f * PI / lambda;
		float theta = ((i / float(values.size())) * 2.f - 1.f) * PI * range;
		float phi = 0;
		auto sinc_value1 = sinc(theta * k * a);
		auto sinc_value2 = sinc(phi * k * b);
		values[i]         = 16 * (a * a) * (b * b) * sinc_value1 * sinc_value1 *
		            sinc_value2 * sinc_value2;
	}
}

void compute_eliptic_aperture_interference(Array<float> &values)
{
	for (uint32_t i = 0; i < values.size(); ++i) {
		float x =  float(i) / values.size();
		x *= 2.f;
		x -= 1.f;
		x *= 10.f;
		auto sinc_value = sinc(x);
		values[i] = sinc_value * sinc_value;
	}
}

struct Plot
{
	ArrayView<float> values;
	ImU32            color;
	const char *     name{nullptr};
};

void plot_curves(const Array<Plot> &plots)
{
	auto drawList = ImGui::GetWindowDrawList();
	ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());

	glm::vec2 textPos = rect.Min;
	for (uint32_t i = 0; i < plots.size(); ++i) {
		float     last       = plots[i].values[0];
		glm::vec2 frame_size = glm::vec2(rect.Max) - glm::vec2(rect.Min);
		int       size       = plots[i].values.size();
		int       res_w      = ImMin((int)frame_size.x, size) - 1;
		int       item_count = size - 1;

		const float t_step = 1.0f / (float)res_w;
		float maxvalue = 0;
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
			float v0 = plots[i].values[0];
			float t0 = 0.0f;
			ImVec2 tp0 = ImVec2(t0, 1.0f - ImSaturate(v0 * inv_scale));
			for (int n = 0; n < res_w; n++) {
				const float  t1     = t0 + t_step;
				const int    v1_idx = (int)(t0 * item_count + 0.5f);
				const float  v1     = plots[i].values[v1_idx];
				const ImVec2 tp1    = ImVec2(t1, 1.0f - ImSaturate(v1 * inv_scale));

				// NB: Draw calls are merged together by the DrawList system. Still,
				// we should render our batch are lower level to save a bit of CPU.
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
	ImGui::RenderFrame(rect.Min, rect.Max, IM_COL32(50, 50, 50, 255), true, false);

	Array<Plot> plots;
	static float nominal_alpha{0.3f};
	static float actual_alpha{0.8f};
	plots.add(Plot{nominal_values, IM_COL32(80, 80, 80, nominal_alpha * 255.f)});
	plots.add(Plot{values, IM_COL32(255, 0, 0, actual_alpha * 255.f)});
	plot_curves(plots);
	ImGui::SliderFloat("Nominal Alpha", &nominal_alpha, 0.f, 1.f);
	ImGui::SliderFloat("Actual Alpha", &actual_alpha, 0.f, 1.f);
}

}  // namespace

void init_double_slit_test(
    GLFWwindow *        window,
    RenderGraph::Graph &graph,
    Renderer &          renderer,
    std::vector<
        std::function<void(RenderGraph::Graph &, Renderer &, uint32_t, float)>>
        &                               update_callbacks,
    std::vector<std::function<void()>> &gui_callbacks,
    const SceneConfig &                 cfg)
{
	auto &settingsNode = graph.getBufferNode("imgui/settings");
	settingsNode.size += sizeof(ShaderSettings);
	double_slit_settings.s = 0;

	cam.model = glm::inverse(glm::lookAt(glm::vec3(0, 0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0)));

	loadScene(graph,
	          renderer,
	          &graph.getPipelineNode("gbuffer/pipeline"),
	          cfg.geometry_file);

	gui_callbacks.push_back([&renderer, &graph]() {
		bool reset =
		    state.mouse.moved || (state.keyboard.pressed[GLFW_KEY_LAST] ||
		                          glm::dot(cam.vel, cam.vel) > 0.001f);
		ImGui::Text("Sample: %i", double_slit_settings.s);
		if (ImGui::CollapsingHeader("Camera")) {
			reset |= ImGui::DragFloat3("camera_position",
			                           (float *)&cam.model[3],
			                           0.01f,
			                           -100.0,
			                           100.f);
			if (ImGui::Button("Reset Camera")) {
				cam.model = glm::inverse(glm::lookAt(
				    glm::vec3(0, 0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0)));
				reset = true;
			}
		}
		if (ImGui::CollapsingHeader("Slit/Aperture")) {
			reset |= ImGui::DragFloat("distance",
			                          &double_slit_settings.distance,
			                          0.0001f,
			                          0.0f,
			                          10000.f,
			                          "%.4f");
			reset |= ImGui::Checkbox("symmetric_aperture",
			                         &double_slit_settings.symmetric_aperture);
			reset |= ImGui::DragFloat(double_slit_settings.symmetric_aperture
			                              ? "slit_size"
			                              : "slit_width",
			                          &double_slit_settings.slit_width,
			                          0.01f,
			                          0.0f,
			                          100.f);
			if (!double_slit_settings.symmetric_aperture) {
				reset |= ImGui::DragFloat("slit_height",
				                          &double_slit_settings.slit_height,
				                          0.01f,
				                          0.0f,
				                          100.f);
			} else {
				double_slit_settings.slit_height =
				    double_slit_settings.slit_width;
			}
			reset |= ImGui::SliderInt(
			    "n_slits", &double_slit_settings.n_slits, 1, 10);

			static const char *aperture_types[] = {"Rectangle", "Elipse"};
			reset |=
			    ImGui::Combo("aperture type",
			                 &double_slit_settings.aperture_type,
			                 aperture_types,
			                 sizeof(aperture_types) / sizeof(const char *));

		}

		if (ImGui::CollapsingHeader("Scene")) {
			reset |= ImGui::DragFloat("screen_distance",
			                          &double_slit_settings.screen_distance,
			                          0.01f,
			                          0.1f,
			                          100.f);
			reset |=
			    ImGui::DragFloat("point_light_distance",
			                     &double_slit_settings.point_light_distance,
			                     0.01f,
			                     0.1f,
			                     100.f);
		}
		if (ImGui::CollapsingHeader("Method")) {
			static const char *methods[] = {"Monte-Carlo Huygens", "Frauenhofer"};
			reset |= ImGui::Combo("Rendering Method",
			                      &double_slit_settings.current_method,
			                      methods,
			                      sizeof(methods) / sizeof(const char *));
		}
		if (ImGui::CollapsingHeader("Light")) {
			reset |= ImGui::DragFloat("phase_range",
			                          &double_slit_settings.phase_range,
			                          0.1f,
			                          0.0f,
			                          2.f * PI);
			reset |= ImGui::SliderInt(
			    "phase_bins", &double_slit_settings.phase_bins, 1, 32);
			reset |= ImGui::DragInt(
			    "phase_samples", &double_slit_settings.phase_samples, 1.f, 0, 1 << 15);
			reset |= ImGui::SliderFloat("wavelength_mean",
			                            &double_slit_settings.wavelength_mean,
			                            0.4f,
			                            0.7f);
			reset |=
			    ImGui::SliderFloat("wavelength_deviation",
			                       &double_slit_settings.wavelength_deviation,
			                       0.0f,
			                       0.3f);
			reset |=
			    ImGui::SliderInt("wavelength_magnitude",
			                     &double_slit_settings.wavelength_magnitude,
			                     1,
			                     6);
			reset |= ImGui::DragFloat("light intensity",
			                          &double_slit_settings.light_intensity,
			                          0.001f,
			                          .001f,
			                          100.f);
		}
		if (ImGui::CollapsingHeader("Output")) {
			static String filename;
			ImGui::InputText("Filename", filename.begin(), filename.capacity());
			filename.updateSize();
			if (ImGui::Button("Save Image")) {
				auto &imageNode = graph.getImageNode("imgui/output");
				auto &img       = graph.imageStore[imageNode.idx[0]];
				auto  buffer    = downloadImage<uint32_t>(renderer, img);
				writeImage(filename.begin(), buffer, img.width, img.height);
			}
		}
		if (ImGui::CollapsingHeader("Plot")) {
			static Array<float> values;
			auto &              imageNode = graph.getImageNode("accumbuffer");
			auto &              img       = graph.imageStore[imageNode.idx[0]];
			if (values.size() < img.width) values.resize(img.width);

			static int row{img.height / 2};
			static float range{1.f};
			ImGui::SliderInt("row", &row, 0, img.height - 1);
			bool range_changed = ImGui::SliderFloat("range", &range, 0, 1.f);
			downloadData(renderer, img, row, values.begin());
			static Array<float> nominal_values;
			if (nominal_values.empty() || reset || range_changed) {
				nominal_values.resize(values.size());
				switch (double_slit_settings.aperture_type) {
				case APERTURE_TYPE_RECTANGLE:
					compute_rectangular_aperture_interference(
					    nominal_values, img.width, img.height, row, range);
					break;
				case APERTURE_TYPE_ELIPSE:
					compute_eliptic_aperture_interference(nominal_values);
					break;
				}
			}
			plot_graph(values, nominal_values);
		}
		if (reset) double_slit_settings.s = 0;
	});

	update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    auto &       settingsNode = graph.getBufferNode("imgui/settings");
		    BufferMapper mapper(*renderer.ctx.dev, settingsNode.buffers[idx]);
		    std::memcpy(
		        mapper.data, &double_slit_settings, sizeof(ShaderSettings));
			++double_slit_settings.s;

			switch(double_slit_settings.current_method) {
			case METHOD_MONTECARLO:
				renderer.passes[graph.renderPassNodeMap["mc_nslit/rp"]].enabled = true;
				renderer.passes[graph.renderPassNodeMap["frauenhofer_nslit/rp"]].enabled = false;
				break;
			case METHOD_FRAUENHOFER:
				renderer.passes[graph.renderPassNodeMap["mc_nslit/rp"]].enabled = false;
				renderer.passes[graph.renderPassNodeMap["frauenhofer_nslit/rp"]].enabled = true;
				break;
			}
	    });
}
