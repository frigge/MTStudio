#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "../../imgui_plot/imgui_plot.h"
#include "../../wave_optics/src/wave_optics.h"

namespace
{
struct
{
} settings;
}  // namespace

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

SpectralSettings spectral;

Array<float> real;
Array<float> imaginary;
Array<float> radiance;
Array<float> xAxis;

float wavelength = 0.03;
float distance_plane = 0.2;
float distance_samples = 0.2;
int steps = 100;
float amplitude = 1;

glm::vec2 cx_exp(float x)
{
    return glm::vec2(cos(x), sin(x));
}
glm::vec2 compute_complex_intensity(float lambda, float phase_shift, float len)
{
    float phase = len / lambda;
    phase *= 2. * PI;
    phase += phase_shift;

    return cx_exp(phase);
}

void recalc() {
    float step = distance_samples / float(steps);
    real.resize(steps);
    imaginary.resize(steps);
    radiance.resize(steps);
	xAxis.resize(steps);
	float lower_bound = 0;
    for(int i = 0; i < steps; i++) {
        float distance_left = glm::length(glm::vec2(distance_plane, i * step));
        float distance_right = glm::length(glm::vec2(distance_plane, (steps - i) * step));
        float phase_a = glm::mod(distance_left, wavelength);
        float phase_b = glm::mod(distance_right, wavelength);
        glm::vec2 rad1 = compute_complex_intensity(wavelength, 0, phase_a);
        glm::vec2 rad2 = compute_complex_intensity(wavelength, 0, phase_b);
        real[i] = phase_a;
        imaginary[i] = phase_b;
        radiance[i] = glm::dot(rad1, rad2);
		xAxis[i] = 0;
        lower_bound = glm::min(glm::min(lower_bound, glm::min(phase_b, phase_a)), radiance[i]);
    }
    lower_bound = 1 - lower_bound/2;
    for(int i = 0; i < steps; i++) {
        real[i] += lower_bound;
        imaginary[i] += lower_bound;
        radiance[i] += lower_bound;
	}
}


void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	auto &experiment = app.experiments[app.experimentMap["imgui_plot"]];
    auto plotCurves = experiment.get_proc_addr<plot_curves_fn>("plot_curves");
    recalc();
	app.gui_callbacks.push_back({
	    [&app, plotCurves](){
          ImGui::SetNextWindowDockID(app.dockspace_id );
          if (ImGui::Begin("Diffraction Plot"))
          {
              glm::vec2 plot_size = ImVec2(0, ImGui::GetContentRegionAvail().x);
              ImGui::Dummy({ImGui::CalcItemWidth(), ImGui::CalcItemWidth()});

              ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
              ImGui::RenderFrame(
                  rect.Min, rect.Max, IM_COL32(50, 50, 50, 255), true, false);
              Array<Plot> plots;
              plots.add({ArrayView<float>(real), IM_COL32(255, 50, 50, 255)});
              plots.add({ArrayView<float>(imaginary), IM_COL32(50, 255, 50, 255)});
              plots.add({ArrayView<float>(radiance), IM_COL32(255, 255, 255, 255)});
			  plots.add({ArrayView<float>(xAxis), IM_COL32(255,255,255,200)});
			  plotCurves(plots);
          }
          ImGui::End();
		  return true;
	    },
	    GuiCallbackType::CUSTOM
	});
	app.gui_callbacks.push_back({
        []() {
        bool changed = false;
          changed |= ImGui::SliderFloat("Wavelength", &wavelength, 0.0001, 1);
          changed |= ImGui::SliderFloat("Plane Distance", &distance_plane, 0.0001, 1);
          changed |= ImGui::SliderFloat("Sample Distance", &distance_samples, 0.0001, 1);
          changed |= ImGui::SliderInt("Resolution", &steps,32, 512);
          changed |= ImGui::SliderFloat("Amplitude", &amplitude, 0.0001, 1);
		  if(changed) recalc();
		  return changed;
	    },
	   GuiCallbackType::PROPERTIES
	});

}


void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{

}
}
