#include "parser_base.h"
#include "scene_config_parser.h"

using namespace cfg;

namespace
{
enum NodeType
{
	NODETYPE_Scene
};

NodeType parse_node_type(const Node &node)
{
	if (node.type_string == "Scene") return NODETYPE_Scene;

	auto msg = fmt::format("Unknown Node Type: {}", node.type_string);
	throw std::runtime_error(report_parser_error(node.parser_state, msg));
}

void parse_scene(SceneConfig &config, std::vector<Node> &nodes)
{
	for (auto &node : nodes) {
		if (node.type != NODETYPE_Scene) continue;

		config.name = node.name;
		for (auto &kv : node.settings) {
			if (kv.key == "geometry") { config.geometry_file = kv.value; }
			if (kv.key == "rendergraph") { config.rendergraph_file = kv.value; }
		}
	}
}

void parse_config(SceneConfig &config, std::vector<Node> &nodes)
{
	for (auto &node : nodes) { node.type = parse_node_type(node); }
	parse_scene(config, nodes);
}
}

SceneConfig load_scene_config(std::string filename)
{
	std::vector<Node> nodes;
	Parser parser;
	parser.parse_file(filename, nodes);

	SceneConfig config;
	parse_config(config, nodes);
	return config;
}
