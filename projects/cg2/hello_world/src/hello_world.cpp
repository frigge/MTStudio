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
/// Each cpp module can define a fixed set of default functions.
/// These are made available to mtstudio as follows:

/// init(...) is called once during initialization and can be used
/// to reconfigure portions of the rendergraph, load data, etc.
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

/// update(...) is called once per frame and can be used to modify
/// properties at runtime, for instance to communicate with the GPU.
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
    // We don't need to perform any extra initialization.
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
