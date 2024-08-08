#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "ImGuizmo.h"

#define EXECUTION_ENGINE_INTERFACE_IMPL
#include "../../utils/execution_engine/src/execution_engine.h"

namespace
{
struct CamSettings
{
	uint32_t mvpBuffer = ~0u;
	bool     ortho     = false;
};

struct GPUCamera
{
	glm::mat4 view;
	glm::mat4 proj;
	float near;
	float far;
    float focal_plane;
    float aperture_size;
};

struct CameraInterface
{
	ordered_hashmap<String, CamSettings> camSettings;
};

CameraInterface *interface_ = nullptr;


glm::mat4 perspective(float fovy, float aspect, float zNear, float zFar)
{
    const float tanHalfFovy = tan(fovy * 0.5f);

    //set the mid distance as a baseline scaling factor
    float mid = (zNear + zFar) * 0.5;
    //scale factor at 45degrees at distance mid
    const float midScale = mid * tan(PI * 0.25f);


    glm::mat4 result = glm::mat4(0);
    result[0][0] = 1.f / aspect;
    result[1][1] = -1.f;
    result[2][2] = zFar / (zNear - zFar) * tanHalfFovy;
    result[2][3] = - tanHalfFovy;
    result[3][2] = -(zFar * zNear) / (zFar - zNear) * tanHalfFovy;
    result[3][3] = midScale * (1.f - tanHalfFovy);
    return result;
}
}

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
void updateCameraBuffer(App                &app,
                        RenderGraph::Graph &graph,
                        Renderer           &renderer,
                        const String       &camName,
                        const CamSettings  &camSettings,
                        uint32_t            idx)
{
	if (app.scenes.list.empty()) return;
	auto &scene = app.scenes.sub(app.active_scene);
	auto &obj   = scene.objects.get(camName);
	auto &cam   = app.cameras[obj.dataIdx];

	auto &bufferNode = graph.bufferNodes[camSettings.mvpBuffer];
	{
		auto     &camobj = scene.objects.sub(cam.objIdx);
		GPUCamera cam_struct;
		cam_struct.near          = cam.near;
		cam_struct.far           = cam.far;
		cam_struct.focal_plane   = cam.focal_plane;
		cam_struct.aperture_size = cam.aperture_size;
		cam_struct.view =
		    glm::inverse(compute_local_to_world_space_trans(app, cam.objIdx) *
		                 scene.transformations[camobj.idx]);
		float aspect = cam.res.x / float(cam.res.y);
		cam_struct.proj =
		    glm::perspective(glm::radians(cam.fov), aspect, cam.near, cam.far);
		cam_struct.proj[1][1] *= -1;
		if (camSettings.ortho || cam.fov == 0) {
			cam_struct.proj = glm::ortho(
			    -1.f * aspect, 1.f * aspect, 1.f, -1.f, cam.near, cam.far);
		}

		auto         device = renderer.ctx.dev;
		BufferMapper mapper(bufferNode.buffers[std::min(
		    size_t(idx), bufferNode.buffers.size() - 1)]);
		auto        *data = (GPUCamera *)mapper.data;
		*data             = cam_struct;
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

bool updateCamera(App &               app,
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
    auto &    camobj = scene.objects.sub(cam.objIdx);
    auto &    model  = scene.transformations[camobj.idx];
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
    } else {
        return false;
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
    app.state.mouse.pos = newpos;
    return key_pressed || app.state.mouse.moved;
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	EXECUTION_ENGINE_INIT_INTERFACE(app);

	auto &experiment = app.experiments.get("camera");
	experiment.settings.add(CameraInterface{});

	auto &settings = cast<CameraInterface>(experiment.settings[0]);
	if (app.scenes.list.empty()) return;

	for (const auto &node : cfg.nodes) {
		if (node.type_string != "Camera") continue;
		String camName = node.name;
		if (camName.empty()) { camName = "Camera"; }

		String bufferName;
		CamSettings cam;
		if (settings.camSettings.contains(camName)) {
			cam = settings.camSettings.get(camName);
		}

		for (auto kv : node.settings.list) {
			if (kv.key == "buffer") {
				bufferName = kv.value;
			} else if (kv.key == "ortho") {
				cam.ortho = cfg::parse_bool(kv.value);
			}
		}

		auto &scene = app.scenes.sub(app.active_scene);
		if (scene.objects.keys[app.cameras[scene.camIdx].objIdx] == camName) {
			bufferName = String().format("%s/vp", scene.modulePath.begin());
		}

		if (graph.bufferNodeMap.contains(bufferName)) {
			cam.mvpBuffer = graph.bufferNodeMap[bufferName];
		}
		else {
			if (!bufferName.empty()) {
				fprintf(stderr,
				        "ERROR: bufferNode with name: \"%s\" does not exist\n",
				        bufferName.begin());
				assert(false);
				exit(EXIT_FAILURE);
			}
		}
		settings.camSettings.insert(camName, cam);
	}

	for (auto &cam : settings.camSettings.list) {
		// we might occasionally want to put something else in there, too
		if (cam.mvpBuffer < ~0u) {
			auto &bufferNode = graph.bufferNodes[cam.mvpBuffer];
			bufferNode.size  = std::max(bufferNode.size, sizeof(GPUCamera));
		}
	}
}

void update(App &               app,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          uint32_t            idx,
          float               delta)
{
	auto &experiment = app.experiments.get("camera");
	auto &settings = cast<CameraInterface>(experiment.settings[0]);

	if (!app.scenes.list.empty()) {
		bool camera_changed = updateCamera(app, app.windows.sub(0).glfwWindow, graph, renderer, delta, 0.2f);
		for (int i = 0; i < settings.camSettings.size(); ++i) {
			auto &camSettings = settings.camSettings.list[i];
			auto &camName     = settings.camSettings.keys[i];
			if (camSettings.mvpBuffer < ~0u) {
				updateCameraBuffer(app,
				                   graph,
				                   renderer,
				                   camName,
				                   camSettings,
				                   renderer.currentFrame);

				// TODO i am introducing a regression here. Secondary cameras
				// are not properly updated anymore. Need to check for that or
				// get rid of handling secondary cameras at all
				if (camera_changed && app.experiments.contains("execution_engine")) {
					auto *engine = ExecutionEngine::get_engine();
					// if (engine->nodes.contains("Scene")) {
					// 	ExecutionEngine::mark_dirty("Scene");
					// }
					if (engine->nodes.contains("Camera")) {
						ExecutionEngine::mark_dirty("Camera");
					}
					if (engine->nodes.contains(camName)) {
						ExecutionEngine::mark_dirty(camName);
					}
				}
			}
		}
	}

	uint32_t camIdx = app.scenes.sub(app.active_scene).camIdx;
	app.reset |=
	    app.state.mouse.moved ||
	    (app.state.keyboard.pressed[GLFW_KEY_LAST] ||
	     glm::dot(app.cameras[camIdx].vel, app.cameras[camIdx].vel) > 0.001f);

}
}
