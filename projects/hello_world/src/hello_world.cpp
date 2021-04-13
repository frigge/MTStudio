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
    h += delta / 2;

    if(ImGui::Begin("Viewport")) {
        // Generate RGB values from HSV
        float r,g,b;
        ImGui::ColorConvertHSVtoRGB(h, 0.4f, 1.f, r,g,b);

        // Get the overlay drawList for the viewport
        auto drawList = ImGui::GetOverlayDrawList();
        // Append a command to render text at its center
        drawList->AddText(app.viewport_origin + app.viewport_size / 2, ImColor(r,g,b, 1.0f), "Hello, World!" );
    }
    ImGui::End();
}
}
