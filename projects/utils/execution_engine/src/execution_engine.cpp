#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct Node;
struct Engine;

typedef void (*eval_fn_t)(Engine*, uint32_t);

struct NodeType
{
	void checkAndReload()
	{
		if (exp.checkAndReload()) {
			eval = exp.get_proc_addr<eval_fn_t>("eval");
			if (!eval) {
				fprintf(stderr,
				        "ERROR: execution engine nodes must have a function "
				        "named \"eval\"\n");
				assert(false);
				exit(EXIT_FAILURE);
			}
		}
	}

	Experiment      exp;
	eval_fn_t       eval;
};

struct Engine;
struct Node
{
	void eval();

	Array<uint32_t> dependencies;
	uint32_t        idx;
	uint32_t        nodeType;
	bool            dirty;
};

struct Engine
{
	void execute(uint32_t output)
	{
		Stack<uint32_t> stack;
		Array<uint32_t> executionList;
		
		if (nodes[output].dirty)
			stack.push(output);

		while (!stack.empty()) {
			auto idx = stack.pop();
			executionList.add(idx);
			for (auto cidx : nodes[idx].dependencies) {
				if (nodes[cidx].dirty) {
					stack.push(cidx);
				}
			}
		}

		for (int i = executionList.size() - 1; i >= 0; --i) {
			auto idx = executionList[i];
			nodes[idx].eval();
		}
	}

	Array<Node>     nodes;
	Array<NodeType> nodeTypes;
};

Engine *engine = nullptr;

void Node::eval()
{
	NodeType &type = engine->nodeTypes[nodeType];
	type.eval(engine, idx);
}
}  // namespace

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(App &               app,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void MT_DLL_EXPORT destruct();

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	app.experiments.get("execution_engine")
	    .settings.add(new Engine);
	app.windows.add("Execution Engine");
}

void destruct()
{
	if (engine) delete engine;
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (!engine) {
		engine =
		    cast<Engine *>(app.experiments.get("execution_engine").settings[0]);
	}
	for (auto &type : engine->nodeTypes) { type.checkAndReload(); }

	if (ImGui::Begin("Execution Engine")) {
	}
	ImGui::End();
}
}
