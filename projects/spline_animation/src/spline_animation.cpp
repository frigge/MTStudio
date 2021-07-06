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

glm::vec3 de_casteljau(glm::vec3 const& p0, glm::vec3 const& p1, glm::vec3 const& p2, float t) {
    return (1 - t) * ((1 - t) * p0 + t * p1) + t * ((1 - t) * p1 + t * p2);
}

bool ndc_to_px(glm::vec4 const& ndc, glm::vec2 & px, glm::vec2 offset, glm::vec2 scale) {
    px = (ndc.xy() / ndc.w + glm::vec2(1)) * 0.5f;
    px.y = 1 - px.y;
    px *= scale;
    px += offset;
    return ndc.w >= 0;
}

void draw_3d_spline(const Camera &cam,
                    ImRect rect,
                    glm::mat4 const &vp,
                    glm::vec3 const &p0, glm::vec3 const &p1, glm::vec3 const &p2,
                    bool controlPoints,
                    float precision = 16) {
    glm::vec2 mousePos = ImGui::GetMousePos();
    auto *    drawList = ImGui::GetWindowDrawList();
    glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);
    glm::vec2 offset(rect.Min);

    float t = 0;
    float step = 1.f / precision;
    glm::vec4 ndc[2] = {
            vp * glm::vec4(p0, 1),
            glm::vec4(0)
    };
    glm::vec2 px[2] = {
            glm::vec2(rect.Min.x + size.x * (ndc[0].x / ndc[0].w + 1) * 0.5f, rect.Min.y + size.y * (1 - (ndc[0].y / ndc[0].w + 1) * 0.5f)),
            glm::vec2(0)
    };

    do {
        t = glm::min<>(t + step, 1.f);
        ndc[1] = vp * glm::vec4(de_casteljau(p0, p1, p2, t), 1);
        px[1] = (ndc[1].xy() / ndc[1].w + glm::vec2(1)) * 0.5f;
        px[1].y = 1 - px[1].y;
        px[1] *= size;
        px[1] += offset;
        if (ndc[0].w >= 0 || ndc[1].w >= 0) {
            drawList->AddLine(px[0],px[1], IM_COL32(255,255,0,255));
        }
        ndc[0] = ndc[1];
        px[0] = px[1];
    } while(t < 1);

    if(controlPoints) {
        glm::vec2 controlPx(0);
        if(ndc_to_px(vp * glm::vec4(p0,1), controlPx, offset, size)) {
            drawList->AddCircleFilled(controlPx, 5, IM_COL32(255, 255, 0, 255));
        }
        if(ndc_to_px(vp * glm::vec4(p1,1), controlPx, offset, size)) {
            drawList->AddCircleFilled(controlPx, 5, IM_COL32(255, 255, 0, 255));
        }
        if(ndc_to_px(vp * glm::vec4(p2,1), controlPx, offset, size)) {
            drawList->AddCircleFilled(controlPx, 5, IM_COL32(255, 255, 0, 255));
        }
    }
}

void catmull_rom(const Camera &cam,
                 ImRect rect,
                 glm::mat4 const &vp,
                 Array<glm::vec3> const& points) {

}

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

    if(ImGui::Begin("Viewport")) {
        ImGui::SetItemDefaultFocus();
        Scene &        activeScene = app.scenes.list[app.active_scene];
        Array<Camera> &cameras     = app.cameras;

        glm::mat4 view(1);
        glm::mat4 proj(1);

        auto &cam    = app.cameras.last();
        auto &camobj = activeScene.objects[cam.objIdx];
        auto &model  = activeScene.transformations[camobj.transformationIdx];
        view = glm::inverse(model);
        proj = glm::perspective(glm::radians(cam.fov),
                                float(cam.res.x) / float(cam.res.y),
                                cam.near,
                                cam.far);
        draw_3d_spline(cam, ImRect(app.viewport_origin, app.viewport_size + app.viewport_origin), proj * view, {0,0,1}, {0.5,10,1},{1,0,1}, true);
    }
    ImGui::End();
}
}
