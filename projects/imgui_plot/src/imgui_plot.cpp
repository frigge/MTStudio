#include "scene_config.h"
#include "../imgui_plot.h"

#include "glm_include.h"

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
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}

void MT_DLL_EXPORT plot_curves(const Array<Plot> &plots);

void MT_DLL_EXPORT plot_graph(const Array<float> &values, const Array<float> &nominal_values);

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
}
