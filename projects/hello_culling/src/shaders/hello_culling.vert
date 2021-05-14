#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;

layout (binding = 0) uniform UBO1 {
	mat4 view;
	mat4 proj;
} mainCamera;

layout (binding = 1) uniform UBO2 {
	mat4 view;
	mat4 proj;
} ndcCamera;

layout (binding = 2) buffer Transformations {
	mat4 trans[];
};

void main()
{
	mat4 viewproj = mainCamera.proj * mainCamera.view;
	mat4 secondaryViewProj = ndcCamera.proj * ndcCamera.view;

	mat4 model_matrix = trans[gl_DrawIDARB];
	vec4 pos = model_matrix * vec4(inPosition, 1);
	// The process here is similar to the hello_projections task,
	// except we're not really applying two projections on top of another.
	// Instead, we're applying two different transformations.
	// This means we won't see the distorted NDC geometry, but we can still shade
	// based on NDC properties.
	outPosition   = secondaryViewProj * pos;
	outPosition  /= outPosition.w;
	outNormal     = viewproj * vec4(inNormal, 0);

	gl_Position   = viewproj * pos;
}
