#pragma once

#include "parser_base.h"

struct SceneConfig
{
	std::string            name;
	std::string            geometry_file;
	std::string            rendergraph_file;
	std::vector<cfg::Node> nodes;
};

SceneConfig load_scene_config(std::string filename);
