#include "scene_config.h"
#include "scene_config_parser.h"
#include "debug_helper.h"

using namespace cfg;

namespace
{
enum NodeType
{
	NODETYPE_Ignore,
	NODETYPE_Scene
};

NodeType parse_node_type(const Node &node)
{
	if (node.type_string == "Scene") return NODETYPE_Scene;
	return NODETYPE_Ignore;
}

void parse_scene(SceneConfig &config, Array<Node> &nodes)
{
	for (auto &node : nodes) {
		if (node.type != NODETYPE_Scene) continue;

		config.name = node.name;
		for (auto &kv : node.settings) {
			if (kv.key == "modules") {
				for (kv.value_parser.str = kv.value;
				     kv.value_parser.i < kv.value.size();) {
					config.experiment_files.add(
					    String(parse_next_token(kv.value_parser).str));
				}
			}
			if (kv.key == "geometry") {
				config.geometry_file = kv.value;
			}
			if (kv.key == "rendergraph") {
				config.rendergraph_file = kv.value;
			}
		}
	}
}

void parse_config(SceneConfig &config, Array<Node> &nodes)
{
	for (auto &node : nodes) { node.type = parse_node_type(node); }
	parse_scene(config, nodes);
}
}

SceneConfig load_scene_config(String filename)
{
	Parser parser;
	SceneConfig config;
	parser.parse_file(filename);

	config.nodes = parser.nodes;
	parse_config(config, config.nodes);
	return config;
}
