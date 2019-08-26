[UniformBuffer:mvp]
	size = 192;

#Gbuffer Pass
[Asset:scene]
	attributes = position:rgb32 normal:rgb32 uvs:rg32;

[Shader:gbuffer]
	vertex   = shaders/gbuffer.vert.spv;
	fragment = shaders/gbuffer.frag.spv;

[Image:normal]
	format = rgba16;

[Image:albedo]
	format = rgba16;

[Image:specular]
	format = rgba16;

[RenderPass:gbuffer]
	asset      = scene;
	ubo        = mvp;
	depth      = true;
	clearcolor = 1 1 1 1;
	cleardepth = 1;
	shader     = gbuffer;
	outputs    = normal albedo specular;

#deferred Pass
[Shader:deferred]
	vertex   = shaders/deferred.vert.spv;
	fragment = shaders/deferred.frag.spv;

[Asset:imageplane]
	attributes = position:rgb32 uvs:rg32;
	imageplane = true;

[Image:output]
	format = rgba8;

[RenderPass:deferred]
	asset   = imageplane;
	inputs  = normal albedo specular;
	# outputs = output;
	outputs = swapchain;
	shader  = deferred;
	ubo     = mvp;
	depth   = false;

#imgui Pass
[Shader:imgui]
	vertex   = shaders/imgui.vert.spv;
	fragment = shaders/imgui.frag.spv;

[Asset:imgui]
	attributes = position:rg32 uv:rg32 color:rgba8;

[Image:imguifonts]
	format = rgba8;

# [RenderPass:imgui]
# 	asset         = imgui;
# 	shader        = imgui;
# 	inputs        = imguifonts;
# 	outputs       = swapchain;
# 	pushconstants = 16; #(vec2, vec2) => 4 * sizeof(float) = 4 * 4
# 	depth         = false;