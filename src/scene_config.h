#pragma once
#include "rendergraph.h"

#if defined(linux) || defined(EXCLUSIVE_EXPERIMENT)
#define MT_DLL_EXPORT /**/
#elif defined(WIN32)
#if defined(MT_CORE_LIB) or defined(MT_MODULE_LIB)
#define MT_DLL_EXPORT __declspec(dllexport)
#else
#define MT_DLL_EXPORT __declspec(dllimport)
#endif
#endif

#ifdef WIN32
#ifndef NDEBUG
#define DEBUG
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

#ifndef PI
#define PI 3.14159265358979323846f
#endif

struct MT_DLL_EXPORT Camera
{
	glm::mat4  model{1};
	glm::vec3  vel{0};
	float      fov{45.f};
	glm::ivec2 res;
};

struct MT_DLL_EXPORT LightSettings
{
	glm::vec4 point_light_pos{0, 0, 1.0, 1.0};
	float     light_intensity{1.f};
};

struct MT_DLL_EXPORT PointLight
{
	glm::vec4 pos;
	glm::vec4 color;
};

struct MT_DLL_EXPORT CommonSettings
{
	LightSettings lightSettings;
};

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

struct MT_DLL_EXPORT GuiCallback
{
	std::function<bool()> cb;
	enum CallbackType {
		VIEWPORT,
		PROPERTIES,
		CUSTOM
	} type;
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
	uint32_t   numLights{1};
	uint32_t   current_selection{~0u};
	uint32_t   object_under_mouse{~0u};
};

#define MAX_LIGHTS 16;

struct SceObject
{
	Array<uint32_t> children;
	uint32_t        nameIdx;
	uint32_t        parentIdx;
	uint32_t        meshIdx;
	uint32_t        transformationIdx;
};

struct Scene
{
	String                    modulePath;
	Array<SceObject>          objects;
	Array<String>             names;
	Array<glm::mat4>          transformations;
	hashmap<String, uint32_t> objectMap;
	uint32_t                  camIdx;
};

struct App
{
	Array<Experiment> experiments;

	std::vector<
	    std::function<void(RenderGraph::Graph &, Renderer &, uint32_t, float)>>
	                         update_callbacks;
	std::vector<GuiCallback> gui_callbacks;

	ImGuiID dockspace_id;

	bool initialized{false};

	InputState     state;
	CommonSettings commonSettings;
	bool           reset{true};
	bool           paused{false};

	Array<Scene>  scenes;
	Array<Camera> cameras;

	uint32_t active_scene{0};

	uint32_t selection_idx{0};

	TransformationMode transMode{TransformationMode::Translation};
	CommonGPUState     commonGPUState;
};

MT_DLL_EXPORT void downloadImage(const Renderer &renderer,
                                 Image &         img,
                                 void *          dst,
                                 glm::ivec2      offset,
                                 glm::ivec2      size);

MT_DLL_EXPORT void loadScene(App &app,
							 RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             const char *        modulePath,
                             const char *        assetNodeName,
                             const String &      filename,
                             bool                renormalize_origins = false);

MT_DLL_EXPORT void updateCameraBuffer(RenderGraph::Graph &graph,
                                      Renderer &          renderer,
                                      const char *        vpBufferNodeName,
                                      const Camera &      cam,
                                      uint32_t            idx);

MT_DLL_EXPORT void add_object(App &         app,
                              const String &name,
                              uint32_t      meshIdx = ~0u,
                              glm::mat4     trans = glm::mat4(1));

MT_DLL_EXPORT void remove_object(App &app, const String &name);
MT_DLL_EXPORT void set_parent(App &app, uint32_t childIdx, uint32_t parentIdx=~0u);

glm::mat4 MT_DLL_EXPORT compute_local_to_world_space_trans(App &app, uint32_t objIdx);
