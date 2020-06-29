#pragma once

#include "parser_base.h"
#include "scene_config.h"

struct SceneConfig
{
	String                 name;
	String                 geometry_file;
	String                 rendergraph_file;
	bool                   hot_reloadable;
	Array<String>          modules;
	std::vector<cfg::Node> nodes;
};

MT_DLL_EXPORT SceneConfig load_scene_config(std::string filename);
