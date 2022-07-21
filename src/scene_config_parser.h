#pragma once

#include "parser_base.h"
#include "scene_config.h"
#include "ordered_hashset.h"

struct SceneConfig
{
	Array<cfg::Node>        nodes;
	Array<String>           rendergraph_files;
	ordered_hashset<String> experiment_files;
	Array<String>           modules;
	String                  name;
	String                  default_output;
};

MT_DLL_EXPORT SceneConfig load_scene_config(String filename);
