#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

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
    // Hue starts at zero and changes over time
    static float h = 0;
    if(!app.paused) h += delta / 8;

    if(ImGui::Begin("Viewport")) {
        ImGui::SetItemDefaultFocus();
        // Generate RGB values from HSV
        float r,g,b;
        ImGui::ColorConvertHSVtoRGB(h, 0.4f, 1.f, r,g,b);

        // Get the drawList for the viewport
        auto drawList = ImGui::GetWindowDrawList();
        // Calculate the size of the text to render to center it properly
        auto textSize = ImGui::GetFont()->CalcTextSizeA(64, FLT_MAX, FLT_MAX, "Hello, World!");

        // Append a command to render text near its center
        drawList->AddText(ImGui::GetFont(), 64,
                          app.viewport_origin + app.viewport_size / 2 - textSize / 2
                            + ImVec2(cos(h * 2 * PI), sin(h * 2 * PI)) * glm::max(textSize.x, textSize.y),
                          ImColor(r,g,b, 1.0f),
                          "Hello, World!" );
    }
    ImGui::End();
}
}
