#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "ImGuizmo.h"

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

// @EXERCISE_FN 04
void updateCameraBuffer(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const Camera &      cam,
                        uint32_t            idx)
                        {
    if (app.scenes.list.empty()) return;
    auto &scene = app.scenes.sub(app.active_scene);
    auto  str   = String().format("%s/vp", scene.modulePath.begin());

    if (graph.bufferNodeMap.contains(str)) {
        auto &camobj = scene.objects[cam.objIdx];
        auto &model  = scene.transformations[camobj.transformationIdx];

        glm::mat4 view = glm::inverse(model);
        glm::mat4 proj = glm::perspective(glm::radians(cam.fov),
                                          cam.res.x / float(cam.res.y),
                                          cam.near,
                                          cam.far);

        proj[1][1] *= -1.f;

        auto &       bufferNode = graph.getBufferNode(str.begin());
        auto         device     = renderer.ctx.dev;
        BufferMapper mapper(bufferNode.buffers[idx]);
        std::memcpy(mapper.data, &view, sizeof(glm::mat4));
        std::memcpy((uint8_t *)mapper.data + sizeof(glm::mat4),
                    &proj,
                    sizeof(glm::mat4));
    }
}
glm::mat3 yawCamera(float value)
{
    auto axis = glm::vec3(0, 1, 0);

    glm::mat3 rotation =
            glm::mat3(glm::rotate(glm::mat4(1), value * PI * -2.f, axis));

    return rotation;
}

glm::mat3 pitchCamera(glm::mat4 const &camModel, float value)
{
    auto      axis = glm::vec3(camModel[0]);
    glm::mat3 rotation =
            glm::mat3(glm::rotate(glm::mat4(1), value * PI * -1.f, axis));

    return rotation;
}

void updateCamera(App &               app,
                  GLFWwindow *        window,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  float               delta,
                  float               sensitivity)
                  {
    glm::dvec2 pos;
    glfwGetCursorPos(window, &pos.x, &pos.y);
    glm::vec2 newpos(pos);

    auto &    scene  = app.scenes.sub(app.active_scene);
    auto &    cam    = app.cameras[scene.camIdx];
    auto &    camobj = scene.objects[cam.objIdx];
    auto &    model  = scene.transformations[camobj.transformationIdx];
    glm::mat3 rotation(model);
    glm::vec4 translation = model[3];

    app.state.mouse.moved = false;
    if (app.state.mouse.captured) {
        glm::ivec2 size;
        glfwGetWindowSize(window, &size.x, &size.y);

        glm::vec2 dist        = newpos - app.state.mouse.pos;
        app.state.mouse.moved = glm::dot(dist, dist) > 0.1f;

        dist /= glm::vec2(size);
        dist *= sensitivity;

        auto yaw   = yawCamera(dist.x);
        auto pitch = pitchCamera(model, dist.y);
        model      = yaw * pitch * rotation;
    }

    glm::vec3 x = rotation[0];
    glm::vec3 y = rotation[1];
    glm::vec3 z = rotation[2];
    x *= cam.speed * delta;
    y *= cam.speed * delta;
    z *= cam.speed * delta;

    bool key_pressed = false;
    if (app.state.keyboard.pressed[GLFW_KEY_W]) {
        cam.vel -= z;
        key_pressed = true;
    }
    if (app.state.keyboard.pressed[GLFW_KEY_S]) {
        cam.vel += z;
        key_pressed = true;
    }
    if (app.state.keyboard.pressed[GLFW_KEY_A]) {
        cam.vel -= x;
        key_pressed = true;
    }
    if (app.state.keyboard.pressed[GLFW_KEY_D]) {
        cam.vel += x;
        key_pressed = true;
    }
    if (app.state.keyboard.pressed[GLFW_KEY_Q]) {
        cam.vel -= y;
        key_pressed = true;
    }
    if (app.state.keyboard.pressed[GLFW_KEY_E]) {
        cam.vel += y;
        key_pressed = true;
    }

    if (!key_pressed) cam.vel += cam.vel * -1.f * std::min(0.999999999f, 1.0f);

    if (glm::length(cam.vel) > 10.f) cam.vel = glm::normalize(cam.vel) * 10.f;

    translation += glm::vec4(cam.vel * delta, 0);
    model[3] = translation;

    updateCameraBuffer(app, graph, renderer, cam, renderer.currentFrame);

    app.state.mouse.pos = newpos;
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
    if (!app.scenes.list.empty())
        updateCamera(app, app.pWindow, graph, renderer, delta, 0.2f);
}
}