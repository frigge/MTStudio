#include "scene_config.h"
#include "scene_config_parser.h"
#include "debug_helper.h"

using namespace cfg;

namespace
{
void parse_config(SceneConfig &config, Array<Node> &nodes)
{
	for (auto &node : nodes) {
		if (node.type_string != "Project") continue;

		for (auto &kv : node.settings.list) {
			kv.value_parser.str = kv.value;
			if (kv.key == "modules") {
				while (kv.value_parser.i < kv.value.size()) {
					config.experiment_files.add(
					    String(parse_next_token(kv.value_parser).str));
				}
			}
			if (kv.key == "rendergraph") {
				while (kv.value_parser.i < kv.value.size()) {
					config.rendergraph_files.add(
					    String(parse_next_token(kv.value_parser).str));
				}
			}
			if (kv.key == "default_output") {
				config.default_output = kv.value;
			}
		}
	}
}
}

SceneConfig load_scene_config(String filename)
{
	Parser parser;
	SceneConfig config;
	parser.parse_file(filename);

	config.name = filename;
	config.nodes = parser.nodes;
	parse_config(config, config.nodes);
	return config;
}
