[Include:scene_geometry] path = ../rendergraphs/modules/geometry.rg;

[Include:rt_gbuffer] path = modules/raytraced_gbuffer.rg;
    asset = scene_geometry/scene;
    transformations = scene_geometry/transformations;
    vp = scene_geometry/vp;

	[DescriptorSet:rt_gbuffer/desc]
		storagebuffers = scene_geometry/position:closesthit
		                 scene_geometry/normal:closesthit
		                 scene_geometry/indices:closesthit;

	[Pipeline:rt_gbuffer/rt_gbuffer]
		assets = scene_geometry/scene;

# [Include:deferred_compute] path = modules/compute.rg;
# 	shaderpath = shaders/basic_deferred.comp.spv;
# 	dependency = rt_gbuffer/rt_gbuffer;
#
# 	[DescriptorSet:deferred_compute/desc]
# 		ubos          = scene_geometry/vp:compute;
# 		textures      = rt_gbuffer/normal:compute;
# 		storageimages = imgui/output:compute;

[Include:imgui] path = ../rendergraphs/modules/imgui.rg;
	final_pass = rt_gbuffer/rt_gbuffer;