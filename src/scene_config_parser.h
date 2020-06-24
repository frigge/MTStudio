#pragma once

#include "parser_base.h"
#include "scene_config.h"

struct SceneConfig
{
	std::string            name;
	std::string            geometry_file;
	std::string            rendergraph_file;
	std::vector<cfg::Node> nodes;
};

MT_DLL_EXPORT SceneConfig load_scene_config(std::string filename);
