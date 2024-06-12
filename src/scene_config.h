#pragma once
#include "rendergraph.h"
#include <vulkan/vulkan_core.h>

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
#include "window.h"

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
	float      fov{90.f};
	float      near{.1f};
	float      far{100.f};
	float      speed{40.f};
	float      focal_plane{10.f};
	float      aperture_size{1.f};
	uint32_t   objIdx;
};

struct MT_DLL_EXPORT PointLight
{
	glm::vec4 pos{0, 0, 0, 1};
	glm::vec4 color{1};
};

struct MT_DLL_EXPORT AreaLight
{
	glm::mat4 trans;
	glm::vec4 color{1};
};

struct MeshDesc
{
	uint32_t firstVertex;
	uint32_t vertexCount;
	uint32_t firstIndex;
	uint32_t indexCount;
};

struct SceObject
{
	Array<uint32_t> children;
	SceneObjectType type;
	uint32_t        idx;
	uint32_t        parentIdx{~0u};
	uint32_t        dataIdx{~0u};
};

struct Scene
{
	ordered_hashmap<String, SceObject> objects;
	Array<glm::mat4>                   transformations;
	String          modulePath;
	uint32_t        camIdx;
};

struct App
{
	CommonGPUState                      commonGPUState;
	ordered_hashmap<String, Experiment> experiments;

	ordered_hashset<String> imgui_windows;

	Vec2f viewport_origin{0, 0};
	Vec2i viewport_size{0, 0};
	float viewport_image_scale{1};
	float viewport_image_zoom{1};

	String filename;
	String default_output{"imgui/output"};
	String selected_output{"imgui/output"};

	ImGuiID dockspace_id;

	InputState state;

	bool initialized{false};
	bool reset{true};
	bool paused{false};
	bool finished{false};

	ordered_hashmap<String, Scene> scenes;
	Array<Camera>                  cameras;
	Array<MeshDesc>                meshes;
	Array<PointLight>              pointLights;
	Array<AreaLight>               areaLights;

	int active_scene{0};

	uint32_t selection_idx{0};

	TransformationMode transMode{TransformationMode::Translation};

	int argc;
	char **argv;

    ordered_hashmap<String, Window> windows;
};

MT_DLL_EXPORT void downloadImage(const Renderer &renderer,
                                 Image &         img,
                                 void *          dst,
                                 glm::ivec2      offset,
                                 glm::ivec2      size,
                                 int             level = 0,
                                 int             layer = 0);


MT_DLL_EXPORT void add_object(Scene &         scene,
                              const String &  name,
                              SceneObjectType type    = SceneObjectType::OBJECT,
                              uint32_t        dataIdx = ~0u,
                              glm::mat4       trans = glm::mat4(1));

MT_DLL_EXPORT void add_mesh(App                &app,
                            Scene              &scene,
                            MeshDesc            mesh,
                            const String        name,
                            glm::mat4           trans = glm::mat4(1));

MT_DLL_EXPORT void add_point_light(App                &app,
                                   Scene              &scene,
                                   RenderGraph::Graph &graph,
                                   Renderer           &renderer,
                                   PointLight          light,
                                   const String       &name = "PointLight");

MT_DLL_EXPORT void add_area_light(App &               app,
                                  Scene &             scene,
                                  RenderGraph::Graph &graph,
                                  Renderer &          renderer,
                                  AreaLight           light,
                                  const String &      name = "AreaLight");

MT_DLL_EXPORT void add_camera(App &         app,
                              Scene &       scene,
                              Camera        cam,
                              glm::mat4     model,
                              const String &name = "Camera");

MT_DLL_EXPORT void remove_object(Scene &scene, const String &name);
MT_DLL_EXPORT void remove_light(App &app, RenderGraph::Graph &graph, Scene &scene, uint32_t lightIdx);

MT_DLL_EXPORT void set_parent(App &    app,
                              uint32_t childIdx,
                              uint32_t parentIdx = ~0u);

glm::mat4 MT_DLL_EXPORT compute_local_to_world_space_trans(App &    app,
                                                           uint32_t objIdx);
