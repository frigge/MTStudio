#include "rendergraph.h"

#define IM_VEC2_CLASS_EXTRA    \
	ImVec2(const glm::vec2 &f) \
	{                          \
		x = f.x;               \
		y = f.y;               \
	}                          \
	operator glm::vec2() const { return glm::vec2(x, y); }

#include "imgui.h"
#include "imgui_internal.h"

#include <string>
#include <GLFW/glfw3.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

struct Camera
{
	glm::mat4  model{1};
	glm::vec3  vel{0};
	float      fov{45.f};
	glm::ivec2 res;
};

struct LightSettings
{
	glm::vec4 point_light_pos{0, 0, 1.0, 1.0};
	float     light_intensity{1.f};
};

struct PointLight
{
	glm::vec4 pos;
	glm::vec4 color;
};

struct CommonSettings
{
	LightSettings lightSettings;
};

struct MouseState {
	glm::vec2 pos;
	bool pressed{false};
	bool captured{false};
	bool moved;
};

struct KeyState {
	bool pressed[GLFW_KEY_LAST + 1];
};

struct InputState {
	MouseState mouse;
	KeyState keyboard;
};

struct GuiCallback
{
	std::function<bool()> cb;
	enum CallbackType {
		VIEWPORT,
		PROPERTIES,
		CUSTOM
	} type;
};

enum class TransformationMode {
	Translation,
	Rotation,
	Scale
};

struct CommonGPUState
{
	glm::ivec2 size;
	int s{0};
	int numLights{1};
};

#define MAX_LIGHTS 16;

struct Scene
{
	String   sceneModulePath;
	uint32_t camIdx;
};

struct App
{
	std::vector<
	    std::function<void(RenderGraph::Graph &, Renderer &, uint32_t, float)>>
	                         update_callbacks;
	std::vector<GuiCallback> gui_callbacks;

	ImGuiID dockspace_id;

	bool initialized{false};

	InputState     state;
	CommonSettings commonSettings;
	bool reset{true};
	bool paused{false};

	Array<Scene> scenes;
	Array<Camera> cameras;
	uint32_t      active_scene{0};

	int      current_selection{-1};
	uint32_t selection_idx{0};

	TransformationMode transMode{TransformationMode::Translation};
	CommonGPUState commonGPUState;
};

bool transform_3d(App &            app,
                  const char *     label,
                  const glm::mat4 &view,
                  const glm::mat4 &proj,
                  const ImRect &   rect,
                  glm::mat4 *      mat,
                  bool             active);

void downloadImage(const Renderer &renderer,
                   Image &         img,
                   void *          dst,
                   size_t          size);

void loadScene(RenderGraph::Graph &    graph,
               Renderer &              renderer,
               const char *            modulePath,
               const char *            assetNodeName,
               const std::string &     filename);

void updateCameraBuffer(RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const char *        vpBufferNodeName,
                        const Camera &      cam,
                        uint32_t            idx);
