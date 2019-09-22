#include "rendergraph.h"
#include <string>

void uploadScene(RenderGraph::Graph &graph,
                 Renderer &          renderer,
                 const std::string & scene);

struct SceneConfig
{
	std::string filename;
};
