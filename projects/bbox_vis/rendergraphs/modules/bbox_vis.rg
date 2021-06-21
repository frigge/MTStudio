[Buffer:bbox_position] transfer_destination = true;
[Buffer:bbox_indices]  transfer_destination = true;
[VertexAttribute:bbox_position]
	buffer = bbox_position;
	format = rgb32;

[Asset:bbox_geometry]
	index_buffer    = bbox_indices;
	attributes      = bbox_position;
	transformations = $scene_geometry/transformations;

[DescriptorSet:desc]
	ubos           = $scene_geometry/vp:allgraphics;
	storagebuffers = $scene_geometry/transformations:allgraphics
	                 $bounding_boxes:allgraphics;

[Shader:vert] path = shaders/bbox.vert.spv;
[Shader:frag] path = shaders/constant.frag.spv;

[Pipeline:pipeline]
	assets         = bbox_geometry;
	# assets         = scene_geometry/scene;
	descriptorsets = desc;
	topology       = line_list;
	linewidth      = 2;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[Image:bbox] format = rgba8;

[DescriptorSet:output_bbox] textures = bbox:allgraphics;

[Image:depth] format = d32;

[RenderPass:rp]
	dependencies = $dependency;
	pipelines    = pipeline;
	depthimage   = depth;
	clearcolor   = 0 0 0 0;
	cleardepth   = 1;
	outputs      = bbox;
