[Asset:scene]
	attributes = position:rgb32 normal:rgb32 uvs:rg32;

[Asset:imageplane]
	attributes = position:rgb32 uvs:rg32;
	imageplane = true;

[UniformBuffer:mvp]
	size = 192;

[Shader:gbuffer]
	vertex   = shaders/gbuffer.vert.spv;
	fragment = shaders/gbuffer.frag.spv;

[Shader:deferred]
	vertex   = shaders/deferred.vert.spv;
	fragment = shaders/deferred.frag.spv;

[RenderPass:gbuffer]
	asset      = scene;
	ubo        = mvp;
	depth      = true;
	clearcolor = 1 1 1 1;
	cleardepth = 1;
	shader     = gbuffer;
	outputs    = normal:rgba16
	             albedo:rgba8
	             specular:rgba8;

[RenderPass:deferred]
	asset   = imageplane;
	inputs  = gbuffer:normal
	          gbuffer:albedo
	          gbuffer:specular;
	outputs = output:rgba8;
	# outputs = output:present;
	shader  = deferred;
	ubo     = mvp;
	depth   = false;

[Shader:imgui]
	vertex   = shaders/imgui.vert.spv;
	fragment = shaders/imgui.frag.spv;

[Asset:imgui]
	attributes = position:rg32 uv:rg32 color:rgba8;

[RenderPass:imgui]
	asset   = imgui;
	shader  = imgui;
	outputs = output:present;
	depth   = false;