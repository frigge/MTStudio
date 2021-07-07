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

// rip from Wikipedia...
float GetT( float t, float alpha, const glm::vec3& p0, const glm::vec3& p1 )
{
    auto d  = p1 - p0;
    float a = glm::dot(d,d); // Dot product
    float b = glm::pow( a, alpha*.5f );
    return (b + t);
}

glm::vec3 catmull_rom_segment(glm::vec3 const& p0, glm::vec3 const& p1, glm::vec3 const& p2, glm::vec3 const& p3, float t, float alpha=0.5f) {
    float t0 = 0.0f;
    float t1 = GetT( t0, alpha, p0, p1 );
    float t2 = GetT( t1, alpha, p1, p2 );
    float t3 = GetT( t2, alpha, p2, p3 );
    t = glm::mix(t1, t2, t);
    glm::vec3 A1 = ( t1-t )/( t1-t0 )*p0 + ( t-t0 )/( t1-t0 )*p1;
    glm::vec3 A2 = ( t2-t )/( t2-t1 )*p1 + ( t-t1 )/( t2-t1 )*p2;
    glm::vec3 A3 = ( t3-t )/( t3-t2 )*p2 + ( t-t2 )/( t3-t2 )*p3;
    glm::vec3 B1 = ( t2-t )/( t2-t0 )*A1 + ( t-t0 )/( t2-t0 )*A2;
    glm::vec3 B2 = ( t3-t )/( t3-t1 )*A2 + ( t-t1 )/( t3-t1 )*A3;
    glm::vec3 C  = ( t2-t )/( t2-t1 )*B1 + ( t-t1 )/( t2-t1 )*B2;
    return C;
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
                    glm::vec3 const &p0, glm::vec3 const &p1, glm::vec3 const &p2, glm::vec3 const &p3,
                    bool controlPoints,
                    float precision = 16) {
    glm::vec2 mousePos = ImGui::GetMousePos();
    auto *    drawList = ImGui::GetWindowDrawList();
    glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);
    glm::vec2 offset(rect.Min);

    float t = 0;
    float step = 1.f / precision;
    glm::vec4 ndc[2] = {
            vp * glm::vec4(p1, 1),
            glm::vec4(0)
    };
    glm::vec2 px[2] = {
            glm::vec2(rect.Min.x + size.x * (ndc[0].x / ndc[0].w + 1) * 0.5f, rect.Min.y + size.y * (1 - (ndc[0].y / ndc[0].w + 1) * 0.5f)),
            glm::vec2(0)
    };

    do {
        t = glm::min<>(t + step, 1.f);
        ndc[1] = vp * glm::vec4(catmull_rom_segment(p0, p1, p2, p3, t), 1); // so beautifully ugly
        px[1] = (ndc[1].xy() / ndc[1].w + glm::vec2(1)) * 0.5f;
        px[1].y = 1 - px[1].y;
        px[1] *= size;
        px[1] += offset;
        if (ndc[0].w >= 0 || ndc[1].w >= 0) {
            drawList->AddLine(px[0],px[1], IM_COL32(255,255,0,255));
        }
        ndc[0] = ndc[1];
        px[0] = px[1];
    } while(t < 1.f);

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
        if(ndc_to_px(vp * glm::vec4(p3,1), controlPx, offset, size)) {
            drawList->AddCircleFilled(controlPx, 5, IM_COL32(255, 255, 0, 255));
        }
    }
}


void catmull_rom(const Camera &cam,
                 ImRect rect,
                 glm::mat4 const &vp,
                 Array<glm::vec3> const& points) {
    for(uint32_t i = 0; i < points.size() - 3; ++i) {
        draw_3d_spline(cam, rect, vp, points[i], points[i+1], points[i+2], points[i+3], true);
    }
}

Array<glm::vec3> pts;
bool cameraAnimation = false;
float t = 0;

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
    pts = Array<glm::vec3>();
    pts.resize(12);
    for(uint32_t i = 0; i < 12; ++i) {
        pts[i] = glm::ballRand(20.f);
    }
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    Scene &        activeScene = app.scenes.list[app.active_scene];
    Array<Camera> &cameras     = app.cameras;

    glm::mat4 view(1);
    glm::mat4 proj(1);

    auto &cam    = app.cameras.last();
    auto &camobj = activeScene.objects[cam.objIdx];
    auto &model  = activeScene.transformations[camobj.transformationIdx];
    if(ImGui::Begin("Viewport")) {
        ImGui::SetItemDefaultFocus();

        view = glm::inverse(model);
        proj = glm::perspective(glm::radians(cam.fov),
                                float(cam.res.x) / float(cam.res.y),
                                cam.near,
                                cam.far);
        catmull_rom(cam, ImRect(app.viewport_origin, app.viewport_size + app.viewport_origin), proj * view, pts);
        if(cameraAnimation) {
            t += delta;
            while(t > pts.size()-3) t -= pts.size()-3;
            uint32_t i = t;
            model[3] = glm::vec4(catmull_rom_segment(pts[i], pts[i+1], pts[i+2], pts[i+3], t - i), 1);
        }
    }
    ImGui::End();
    if(ImGui::Begin("Properties")) {
        ImGui::Checkbox("Animate Camera!", &cameraAnimation);
    }
    ImGui::End();

}
}
