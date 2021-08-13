#hack because we need the lights buffer ...
[DescriptorSet:bla]
	storagebuffers = lights:all;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;

[Image:imgui/output]
	format = rgba32;
	size   = 1024 1024;
