#pragma once
#include "rendergraph.h"

#if defined(linux) || defined(EXCLUSIVE_EXPERIMENT) || defined(__APPLE__)
#define MT_DLL_EXPORT /**/
#elif defined(WIN32)
#if defined(MT_CORE_LIB) or defined(MT_MODULE_LIB)
#define MT_DLL_EXPORT __declspec(dllexport)
#else
#define MT_DLL_EXPORT __declspec(dllimport)
#endif
#endif

#ifndef IMGUI_API
#define IMGUI_API MT_DLL_EXPORT
#endif

#include "experiment.h"
#include "vec.h"

#define IM_VEC2_CLASS_EXTRA                                \
	ImVec2(const glm::vec2 &f)                             \
	{                                                      \
		x = f.x;                                           \
		y = f.y;                                           \
	}                                                      \
                                                           \
	ImVec2(const Vec2f &f)                                 \
	{                                                      \
		x = f.x;                                           \
		y = f.y;                                           \
	}                                                      \
                                                           \
	operator glm::vec2() const { return glm::vec2(x, y); } \
	operator Vec2f() const { return Vec2f{x, y}; }

#include "imgui.h"
#include "imgui_internal.h"

#include <string>
#include <GLFW/glfw3.h>

#include "ordered_hashset.h"

#ifndef PI
#define PI 3.14159265358979323846f
#endif

struct MT_DLL_EXPORT MouseState {
	glm::vec2 pos;
	bool pressed{false};
	bool captured{false};
	bool moved;
};

struct MT_DLL_EXPORT KeyState {
	bool pressed[GLFW_KEY_LAST + 1];
};

struct MT_DLL_EXPORT InputState {
	MouseState mouse;
	KeyState keyboard;
};

enum class GuiCallbackType
{
	PROPERTIES
};

struct MT_DLL_EXPORT GuiCallback
{
	std::function<bool()> cb;
	GuiCallbackType type;
};

enum class MT_DLL_EXPORT TransformationMode {
	Translation,
	Rotation,
	Scale
};

struct MT_DLL_EXPORT CommonGPUState
{
	glm::ivec2 size;
	uint32_t   s{0};
	uint32_t   numLights{0};
	uint32_t   numAreaLights{0};
	uint32_t   current_selection{~0u};
	uint32_t   object_under_mouse{~0u};
};

#define MAX_LIGHTS 16

enum class SceneObjectType : uint8_t
{
	OBJECT,
	MESH,
	POINTLIGHT,
	RECTLIGHT,
	CAMERA
};

struct MT_DLL_EXPORT Camera
{
	glm::vec3  vel{0};
	glm::ivec2 res;
	float      fov{45.f};
	float      near{.1f};
	float      far{100.f};
	float      speed{40.f};
	uint32_t   objIdx;
};

struct MT_DLL_EXPORT PointLight
{
	glm::vec4 pos{0, 0, 0, 1};
	glm::vec4 color{1};
};

struct MT_DLL_EXPORT AreaLight
{
	alignas(16) glm::vec4 pos{0, 0, 0, 1};
	alignas(16) glm::vec4 u{1, 0, 0, 0};
	alignas(16) glm::vec4 v{0, 1, 0, 0};
	alignas(16) glm::vec4 color{1};
	alignas(4)  uint32_t  type{0};
};

//TODO: [MEMORY/PERFORMANCE] maybe join transformationIdx and nameIdx ?
struct SceObject
{
	Array<uint32_t> children;
	uint32_t        nameIdx;
	uint32_t        parentIdx;
	uint32_t        dataIdx;
	uint32_t        transformationIdx;
	SceneObjectType type;
};

struct Scene
{
	hashmap<String, uint32_t> objectMap;
	Array<SceObject>          objects;
	Array<String>             names;
	Array<glm::mat4>          transformations;
	Array<uint32_t>           drawIdxMap;  // TODO find a better place for this
	String                    modulePath;
	uint32_t                  camIdx;
};

struct App
{
	CommonGPUState            commonGPUState;
	Array<Experiment>         experiments;
	hashmap<String, uint32_t> experimentMap;

	ordered_hashset<String> windows;

	Vec2f viewport_origin{0, 0};
	float viewport_image_scale{1};

	std::vector<
	    std::function<void(RenderGraph::Graph &, Renderer &, uint32_t, float)>>
	    update_callbacks;

	std::vector<GuiCallback> gui_callbacks;

	String                   default_output{"imgui/output"};
	String                   selected_output{"imgui/output"};

	ImGuiID dockspace_id;

	InputState     state;

	bool initialized{false};
	bool reset{true};
	bool paused{false};
	bool finished{false};

	ordered_hashmap<String, Scene> scenes;
	Array<Camera>                  cameras;

	int active_scene{0};

	uint32_t selection_idx{0};

	TransformationMode transMode{TransformationMode::Translation};
};

MT_DLL_EXPORT void downloadImage(const Renderer &renderer,
                                 Image &         img,
                                 void *          dst,
                                 glm::ivec2      offset,
                                 glm::ivec2      size);

MT_DLL_EXPORT void updateCameraBuffer(App &               app,
                                      RenderGraph::Graph &graph,
                                      Renderer &          renderer,
                                      const Camera &      cam,
                                      uint32_t            idx);

MT_DLL_EXPORT void add_object(Scene &         scene,
                              const String &  name,
                              SceneObjectType type    = SceneObjectType::OBJECT,
                              uint32_t        dataIdx = ~0u,
                              glm::mat4       trans = glm::mat4(1));

MT_DLL_EXPORT void add_point_light(App &               app,
                                   Scene &             scene,
                                   RenderGraph::Graph &graph,
                                   Renderer &          renderer,
                                   PointLight          light);

MT_DLL_EXPORT void add_area_light(App &               app,
                                  Scene &             scene,
                                  RenderGraph::Graph &graph,
                                  Renderer &          renderer,
                                  AreaLight           light);

MT_DLL_EXPORT void add_camera(App &     app,
                             Scene &   scene,
                             Camera    cam,
                             glm::mat4 model);

MT_DLL_EXPORT void remove_object(Scene &scene, const String &name);
MT_DLL_EXPORT void set_parent(App &    app,
                              uint32_t childIdx,
                              uint32_t parentIdx = ~0u);

glm::mat4 MT_DLL_EXPORT compute_local_to_world_space_trans(App &    app,
                                                           uint32_t objIdx);
