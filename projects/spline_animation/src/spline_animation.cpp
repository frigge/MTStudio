#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
    glm::vec3 control_points[3];
} splineData;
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


float GetT( float t, float alpha, const glm::vec2& p0, const glm::vec2& p1 )
{
    auto d  = p1 - p0;
    float a = glm::dot(d,d); // Dot product
    float b = glm::pow( a, alpha*.5f );
    return (b + t);
}

glm::vec2 catmull_rom_segment(glm::vec2 const& p0, glm::vec2 const& p1, glm::vec2 const& p2, glm::vec2 const& p3, float t, float alpha=0.5f) {
    float t0 = 0.0f;
    float t1 = GetT( t0, alpha, p0, p1 );
    float t2 = GetT( t1, alpha, p1, p2 );
    float t3 = GetT( t2, alpha, p2, p3 );
    t = glm::mix(t1, t2, t);
    glm::vec2 A1 = ( t1-t )/( t1-t0 )*p0 + ( t-t0 )/( t1-t0 )*p1;
    glm::vec2 A2 = ( t2-t )/( t2-t1 )*p1 + ( t-t1 )/( t2-t1 )*p2;
    glm::vec2 A3 = ( t3-t )/( t3-t2 )*p2 + ( t-t2 )/( t3-t2 )*p3;
    glm::vec2 B1 = ( t2-t )/( t2-t0 )*A1 + ( t-t0 )/( t2-t0 )*A2;
    glm::vec2 B2 = ( t3-t )/( t3-t1 )*A2 + ( t-t1 )/( t3-t1 )*A3;
    glm::vec2 C  = ( t2-t )/( t2-t1 )*B1 + ( t-t1 )/( t2-t1 )*B2;
    return C;
}
/**
 * Computes a 2D transformation matrix which maps
 * from the space bounded by min and max into correct imgui coordinates
 * as defined by draw_size and draw_offset.
 */
glm::mat3 pixel_transformation(glm::vec2 draw_offset, glm::vec2 draw_size, glm::vec2 min, glm::vec2 max) {
    glm::mat3 t(1);
    t[2][0] =  draw_offset.x - (draw_size.x * min.x) / (max.x - min.x);
    t[2][1] = (draw_size.y * min.y) / (max.y - min.y) + draw_offset.y + draw_size.y;
    t[0][0] = draw_size.x / (max.x - min.x);
    t[1][1] = -draw_size.y / (max.y - min.y);
    return t;
}

/**
 * Draws a single spline segment using catmull_rom
 */
void draw_2d_segment(glm::mat3 & projection, ImDrawList* drawList,
                     glm::vec2 const& p0, glm::vec2 const& p1, glm::vec2 const& p2, glm::vec2 const& p3,
                     ImColor color = IM_COL32(255, 255, 255, 255), uint32_t segments = 16) {
    glm::vec2 a = projection * glm::vec3(p1,1);
    glm::vec2 b;
    float step = 1.f / float(segments);
    for(uint32_t i = 1; i <= segments; ++i) {
        b = projection * glm::vec3(catmull_rom_segment(p0, p1, p2, p3, float(i) * step), 1);
        drawList->AddLine(a,b, color);
        a = b;
    }
}

void plot_2d_spline(const char *label, std::vector<float> &x, std::vector<float> &y, uint32_t &selected_pt_idx, uint32_t segments = 16) {
    static auto white = IM_COL32(255, 255, 255, 255);
    static auto yellow = IM_COL32(255, 255, 0, 255);
    static auto grey = IM_COL32(255, 255, 255, 64);
    static auto padding = glm::vec2(15);

    if(ImGui::BeginChild("Data points", ImVec2(300, 0))) {
        for (uint32_t i = 0; i < x.size(); ++i) {
            ImGui::LabelText(String().format("%.1fs", x[i]).begin(), "%.1f", y[i]);
        }
        ImGui::Separator();
        ImGui::TextWrapped("Shortcuts:\nShift: Snap horizontally\nCtrl: Snap vertically\nM2: Delete control point\nDoubleclick M1: Create new control point before.");
    }
    ImGui::End();

    ImGui::SameLine(310);
    if (ImGui::BeginChild("Plot", ImVec2(0, 0), true)) {
        auto drawList = ImGui::GetWindowDrawList();
        auto mousePos = glm::vec2(ImGui::GetMousePos());

        glm::vec2 max = {x.back(), *std::max_element(y.begin(), y.end())};
        glm::vec2 min = {x[0], *std::min_element(y.begin(), y.end())};

        auto transformation = pixel_transformation(
                glm::vec2(ImGui::GetCurrentWindow()->Pos) + glm::vec2(ImGui::GetWindowContentRegionMin()) + padding,
                glm::vec2(ImGui::GetContentRegionAvail()) - 2.f*padding,
                min, max);

        drawList->AddLine((transformation * glm::vec3(min.x, 0, 1)).xy(), (transformation * glm::vec3(max.x, 0, 1)).xy(), grey);
        drawList->AddLine((transformation * glm::vec3(0, min.y, 1)).xy(), (transformation * glm::vec3( 0, max.y, 1)).xy(), grey);

        /// Labels along both axes
        for (int dim = 0; dim < 2; ++dim) {
            glm::vec2 t_val = min;
            t_val[dim] = glm::round(t_val[dim]);
            glm::vec2 t_px;
            do {
                t_px = (transformation * glm::vec3(t_val, 1)).xy();
                drawList->AddCircleFilled(t_px, 2, grey);
                t_px.y += 20.f * (dim - 1.f); // Offset y to ensure visibility of labels
                drawList->AddText(t_px, grey, String().format("%.1f", t_val[dim]).begin());
                ++t_val[dim];
            } while (t_val[dim] < max[dim]);
        }

        /// Control point editor
        glm::vec2 selected_pt_pos;
        for (uint32_t i = 0; i < x.size(); ++i) {
            glm::vec2 px = (transformation * glm::vec3(x[i], y[i], 1)).xy();
            if (selected_pt_idx == ~0u) {
                glm::vec2 delta = mousePos - px;
                if (glm::length(delta) < 10.f) {
                    drawList->AddCircle(px, 10, yellow);
                    drawList->AddText(px + glm::vec2(5,-20), yellow, String().format("(%.1f, %.1f)", x[i], y[i]).begin());
                    if (ImGui::IsMouseDoubleClicked(0)) {
                        x.insert(x.begin() + i, x[i]);
                        y.insert(y.begin() + i, y[i] + FLT_EPSILON);
                        selected_pt_idx = i;
                        selected_pt_pos = {x[i], y[i]};
                    } else if (ImGui::IsMouseClicked(0)) {
                        selected_pt_idx = i;
                        selected_pt_pos = {x[i], y[i]};
                    } else if (ImGui::IsMouseClicked(1)) {
                        x.erase(x.begin() + i);
                        y.erase(y.begin() + i);
                        --i;
                    }
                }
                drawList->AddCircleFilled(px, 5, white);
            } else if (selected_pt_idx == i) {
                if (!ImGui::IsKeyDown(GLFW_KEY_LEFT_SHIFT)) px.y = mousePos.y;
                if (!ImGui::IsKeyDown(GLFW_KEY_LEFT_CONTROL)) {
                    float next_x = (i < x.size() - 1) ? (transformation * glm::vec3(x[i + 1], 0, 1)).x : INFINITY;
                    float prv_x = (i > 0) ? (transformation * glm::vec3(x[i - 1], 0, 1)).x : -INFINITY;
                    px.x = glm::clamp(mousePos.x, prv_x, next_x);
                }
                selected_pt_pos = (glm::inverse(transformation) * glm::vec3(px, 1));
                drawList->AddCircleFilled(px, 5, yellow);
                if (ImGui::IsMouseReleased(0)) {
                    selected_pt_idx = ~0u;
                    x[i] = selected_pt_pos.x;
                    y[i] = selected_pt_pos.y;
                }
            } else {
                drawList->AddCircleFilled(px, 5, grey);
            }
        }

        /// Drawing the spline itself

        if(x.size() > 3) {
            glm::vec2 segment_data[4];
            for (uint32_t i = 0; i < x.size(); ++i) {
                segment_data[0] = segment_data[1];
                segment_data[1] = segment_data[2];
                segment_data[2] = segment_data[3];
                if(i == selected_pt_idx) {
                    segment_data[3] = selected_pt_pos;
                } else {
                    segment_data[3] = {x[i], y[i]};
                }
                if(i > 2) {
                    draw_2d_segment(transformation, drawList, segment_data[0], segment_data[1], segment_data[2], segment_data[3], white, segments);
                }
            }
        }
    }
    ImGui::End();
}

/// Evaluates a 2d spline at the given time
float evaluate_2d_spline(float t, std::vector<float> const& keys, std::vector<float> const& values) {
    if(keys.size() < 3) return 0;
    auto next = std::upper_bound(keys.begin(), keys.end(), t);

    size_t next_idx = next - keys.begin();
    if(next_idx < 2) return 0;

    float local_t = (keys[next_idx] - t) / (keys[next_idx] - keys[next_idx - 1]);

    return catmull_rom_segment(
            {keys[next_idx - 2], values[next_idx - 2]},
            {keys[next_idx - 1], values[next_idx - 1]},
            {keys[next_idx], values[next_idx]},
            {keys[next_idx + 1], values[next_idx + 1]},
            local_t
    ).y;
}


void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
    app.windows.add("Animation");
}

struct Spline {
    std::vector<float> key_times;
    std::vector<float> key_values;
};

typedef struct {
    std::vector<String> names;
    std::vector<Spline> data;
} SplineTracks;

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    auto &experiment = app.experiments.get("spline_animation");
    if (experiment.settings.empty()) {
        experiment.settings.add(SplineTracks{});
    }

    auto &tracks = cast<SplineTracks>(experiment.settings[0]);
    if (tracks.data.empty()) {
        std::vector<float> time, value;
        time.resize(32);
        value = time;
        for(int i = 0; i < time.size(); ++i) {
            time[i] = float(i) / 5.f;
            value[i] = glm::sin(time[i]);
        }
        tracks.data = {{time, value}, {time, value}, {time, value}};
        tracks.names = {"Translate X", "Translate Y", "Translate Z"};
    }

    static uint32_t selected_spline = 0;
    static uint32_t selected_pt = ~0u;
    if(ImGui::Begin("Animation")) {
        ImGui::PushItemWidth(300);
        ImGui::PushID("TrackSelector");
        if(ImGui::BeginCombo("", tracks.names[selected_spline].begin())) {
            for(uint32_t i = 0; i < tracks.names.size(); ++i) {

                if(ImGui::Selectable(tracks.names[i].begin(), selected_spline == i)) {
                    selected_spline = i;
                }
            }
            ImGui::EndCombo();
        }
        ImGui::PopID();
        ImGui::PopItemWidth();

        auto & spline = tracks.data[selected_spline];
        plot_2d_spline("Test Data", spline.key_times, spline.key_values, selected_pt);
    }
    ImGui::End();

}
}
