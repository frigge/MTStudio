#include "rendergraph.h"
#include <string>

void uploadScene(RenderGraph::Graph &       graph,
                 Renderer &                 renderer,
                 RenderGraph::PipelineNode *pipelineNode,
                 const std::string &        scene);

struct SceneConfig
{
	std::string filename;
};
