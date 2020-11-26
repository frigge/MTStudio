#pragma once

#include "parser_base.h"
#include "scene_config.h"

struct SceneConfig
{
	String           name;
	String           geometry_file;
	String           rendergraph_file;
	Array<String>    experiment_files;
	Array<String>    modules;
	Array<cfg::Node> nodes;
};

MT_DLL_EXPORT SceneConfig load_scene_config(String filename);
