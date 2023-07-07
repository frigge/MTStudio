#include <chrono>
#include <thread>

#include "glm_include.h"
#include <glm/gtx/matrix_interpolation.hpp>
#include <glm/gtx/string_cast.hpp>
#include <glm/gtx/transform.hpp>

#include "mpi.h"

typedef void (*apply_transforms_to_leaves_fn)(App &,
                                              RenderGraph::Graph &,
                                              Renderer &,
                                              uint32_t,
                                              glm::mat4 *,
                                              PointLight *,
                                              AreaLight *,
                                              glm::mat4);

using namespace std::chrono_literals;

#define MPI_CHECK(v)                                                       \
	{                                                                      \
		int r = v;                                                         \
		if (r != MPI_SUCCESS) {                                            \
			fprintf(stderr, "MPI call '%s' failed with code %d\n", #v, r); \
			fflush(stderr);                                                \
			assert(false);                                                 \
			exit(EXIT_FAILURE);                                            \
		}                                                                  \
	}

namespace mpi
{
std::string last_mpi_function_trace;  // TODO

inline void sync_modules(App &app, int hostrank, int masterrank)
{
	static bool first_execution = true;
	void       *data;
	size_t      size;

	for (auto &e : app.experiments.list) {
		// first any syncing for plain-old-data
		for (size_t i = 0; i < e.settings.size(); i++) {
			data = e.settings[i].data();
			if (data) {
				MPI_Bcast(data,
				          e.settings[i].size(),
				          MPI_BYTE,
				          masterrank,
				          MPI_COMM_WORLD);
			} else if (first_execution) {
				fprintf(stderr,
				        "DOME WARNING: Encountered nullptr at %d-Any for "
				        "experiment '%s'. Might not be plain-old-data!\n",
				        i,
				        e.name.begin());
			}
		}
		// syncing for non-flat data types that need custom behavior
		auto sync = e.get_proc_addr<sync_fn>("sync");
		if (sync) {
			data        = nullptr;
			size_t size = 0;

			if (hostrank == masterrank) { sync(&size, &data, true); }
			MPI_Bcast(
			    &size, sizeof(size_t), MPI_BYTE, masterrank, MPI_COMM_WORLD);
			if (size > 0) {
				// if we have sth we allocate on slave nodes to receive the data
				if (hostrank != masterrank) { data = malloc(size); }
				MPI_Bcast(data,
				          static_cast<int>(size),
				          MPI_BYTE,
				          masterrank,
				          MPI_COMM_WORLD);
				if (hostrank != masterrank) {
					sync(&size, &data, false);
					free(data);
				}
			}
		}
	}

	first_execution = false;
}

inline void sync_misc(App const &app, int masterrank) {}

inline glm::mat4 combine_view_matrices(glm::mat4 const &cluster,
                                       glm::mat4 const &camera)
{
	glm::mat4 cluster_rot = glm::extractMatrixRotation(cluster);
	glm::mat4 cluster_pos =
	    glm::translate((glm::transpose(cluster_rot) * cluster[3]).xyz());
	glm::mat4 res = cluster_rot * camera * cluster_pos;

	// printf("RESULT: %s\n", glm::to_string(res).c_str());
	// printf("CLUSTER: %s\n", glm::to_string(cluster).c_str());
	// printf("CAMERA: %s\n\n\n", glm::to_string(camera).c_str());
	// fflush(stdout);

	return res;
}

inline void sync_transforms(App                &app,
                            RenderGraph::Graph &graph,
                            Renderer           &renderer,
                            int                 hostrank,
                            int                 masterrank,
                            glm::mat4 const    &f_view,
                            MPI_Comm            comm = MPI_COMM_WORLD)
{
	bool  is_master = hostrank == masterrank;
	auto &scene     = app.scenes.sub(app.active_scene);

	MPI_broadcast_array(scene.transformations, masterrank, comm);

	// override special case of camera transform afterwards
	Camera    &cam     = app.cameras[scene.camIdx];
	SceObject &cam_obj = scene.objects.sub(cam.objIdx);
	glm::mat4  cam_matrix;

	if (is_master) { cam_matrix = scene.transformations[cam_obj.idx]; }
	MPI_CHECK(MPI_Bcast(&cam_matrix, 16, MPI_FLOAT, masterrank, comm));
	if (!is_master) {
		// scene.transformations[cam_obj.transformationIdx] =
		//     cam_matrix * glm::inverse(f_view);
		//  scene.transformations[cam_obj.transformationIdx] =
		//  glm::inverse(f_view);
		scene.transformations[cam_obj.idx] = glm::inverse(
		    combine_view_matrices(f_view, glm::inverse(cam_matrix)));
	}

	auto &exp = app.experiments.get("scene_outliner");
	auto  apply_transform_to_leaves =
	    exp.get_proc_addr<apply_transforms_to_leaves_fn>(
	        "apply_transforms_to_leaves");

	glm::mat4  *transformationData = nullptr;
	PointLight *pointLightData     = nullptr;
	AreaLight  *areaLightData      = nullptr;

	String str =
	    String().format("%s/transformations", scene.modulePath.begin());
	if (graph.bufferNodeMap.contains(str)) {
		auto &transNode = graph.getBufferNode(str.begin());
		if (!transNode.buffers.empty()) {
			transformationData = (glm::mat4 *)transNode.buffers[0].map();
		}
	}

	if (graph.bufferNodeMap.contains("lights") &&
	    !graph.getBufferNode("lights").buffers.empty()) {
		pointLightData =
		    (PointLight *)graph.getBufferNode("lights").buffers[0].map();
	}
	if (graph.bufferNodeMap.contains("area_lights") &&
	    !graph.getBufferNode("area_lights").buffers.empty()) {
		areaLightData =
		    (AreaLight *)graph.getBufferNode("area_lights").buffers[0].map();
	}

	for (int i = 0; i < scene.objects.size(); ++i) {
		apply_transform_to_leaves(app,
			graph,
			renderer,
			i,
			transformationData,
			pointLightData,
			areaLightData,
			glm::mat4(1));
	}

	if (pointLightData) { graph.getBufferNode("lights").buffers[0].unmap(); }
	if (areaLightData) {
		graph.getBufferNode("area_lights").buffers[0].unmap();
	}
	if (transformationData) {
		auto& transNode = graph.getBufferNode(str.begin());
		transNode.buffers[0].unmap();
	}
}

MPI_Errhandler set_error_handler(MPI_Comm                      comm,
                                 MPI_Comm_errhandler_function *func)
{
	MPI_Errhandler new_handler;
	MPI_Comm_create_errhandler(func, &new_handler);
	MPI_Comm_set_errhandler(comm, new_handler);
	return new_handler;
}

void default_error_handler(MPI_Comm *comm, int *err_code, ...)

{
	char err_buf[MPI_MAX_ERROR_STRING + 1];
	int  len;
	MPI_Error_string(*err_code, err_buf, &len);
	err_buf[len] = '\0';
	fprintf(stderr,
	        "\n\n---- SYNCHRONIZATION ERROR ----\n\t%s\nMPI error details: "
	        "%s\n",
	        last_mpi_function_trace.c_str(),
	        err_buf);
	fflush(stderr);
	MPI_Abort(*comm, *err_code);
}

void init(MPIContext &mpi, int argc, char **argv)
{
	for (int i = 0; i < argc; i++) { printf("%d: %s\n", i, argv[i]); }
	fflush(stdout);
	MPI_CHECK(MPI_Init(&argc, &argv));
	MPI_CHECK(MPI_Comm_rank(MPI_COMM_WORLD, &mpi.hostrank));
	printf("DOME DEBUG: MPI initialized and aquired hostrank %d\n",
	       mpi.hostrank);

	int len;
	MPI_CHECK(MPI_Get_processor_name(mpi.hostname, &len));
	printf("DOME DEBUG: %d <-> %s\n", mpi.hostrank, mpi.hostname);
	fflush(stdout);

	MPI_CHECK(MPI_Comm_split(MPI_COMM_WORLD,
	                         (mpi.hostrank == mpi.masterrank) ? 1 : 0,
	                         mpi.hostrank,
	                         &mpi.separate_master_comm));
	set_error_handler(MPI_COMM_WORLD, default_error_handler);

	// TODO does this speed things up????
	MPI_Comm_dup(MPI_COMM_WORLD, &mpi.cluster_comm);
	set_error_handler(mpi.cluster_comm, default_error_handler);
}

void sync(App                &app,
          RenderGraph::Graph &graph,
          Renderer           &renderer,
          int                 hostrank,
          int                 masterrank,
          glm::mat4 const    &f_view,
          MPI_Comm            private_comm)
{
	MPI_Bcast(&app.active_scene,
	          sizeof(app.active_scene),
	          MPI_BYTE,
	          masterrank,
	          MPI_COMM_WORLD);

	// int val;
	// if (hostrank == masterrank) { val = app.commonGPUState.s; }
	// MPI_Bcast(&val, 1, MPI_INT, masterrank, MPI_COMM_WORLD);
	// printf("LATENCY %d: %d vs %d\n", hostrank, app.commonGPUState.s,
	// val); fflush(stdout);

	sync_transforms(
	    app, graph, renderer, hostrank, masterrank, f_view, private_comm);
	MPI_Barrier(private_comm);

	sync_modules(app, hostrank, masterrank);
	MPI_Barrier(MPI_COMM_WORLD);
}

void finalize() { MPI_CHECK(MPI_Finalize()); }

}  // namespace mpi
