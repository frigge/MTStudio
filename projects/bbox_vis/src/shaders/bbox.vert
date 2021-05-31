#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;

layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 1) buffer Transformation {
	mat4 trans[];
};

layout(binding = 2) buffer BoundingBoxes
{
	uint numObjects;
	float[] values;
};

struct BBox
{
	vec3 min;
	vec3 max;
};

BBox get_bbox(int i)
{
	return BBox(vec3(values[i * 6 + 0], values[i * 6 + 1], values[i * 6 + 2]),
	            vec3(values[i * 6 + 3], values[i * 6 + 4], values[i * 6 + 5]));
}

void main()
{
	BBox box = get_bbox(gl_InstanceIndex);
	mat4 model = trans[gl_InstanceIndex];

	//default bbox is in [-1 .. 1]
	vec3 scale = (box.max - box.min) * 0.5f;
	gl_Position = vp.proj * vp.view * model * vec4(box.min + (inPosition * scale), 1);
}
