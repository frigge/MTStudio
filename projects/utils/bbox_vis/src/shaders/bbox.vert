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

	vec3 corners[8] = {box.min,
	                   vec3(box.max.x, box.min.yz),
	                   vec3(box.max.xy, box.min.z),
	                   vec3(box.min.x, box.max.y, box.min.z),

	                   vec3(box.min.xy, box.max.z),
	                   vec3(box.max.x, box.min.y, box.max.z),
	                   vec3(box.max),
	                   vec3(box.min.x, box.max.yz)};

	box.min = vec3(1e100);
	box.max = vec3(-1e100);
	for (int i = 0; i < 8; ++i) {
		vec3 v = (model * vec4(corners[i], 1)).xyz;
		box.min = vec3(min(box.min.x, v.x),
		               min(box.min.y, v.y),
		               min(box.min.z, v.z));

		box.max = vec3(max(box.max.x, v.x),
		               max(box.max.y, v.y),
		               max(box.max.z, v.z));
	}

	//default bbox is in [-1 .. 1]
	vec3 scale = (box.max - box.min) * 0.5f;
	vec3 offset = box.min + scale;
	gl_Position = vp.proj * vp.view * vec4((offset + inPosition * scale), 1);
}
