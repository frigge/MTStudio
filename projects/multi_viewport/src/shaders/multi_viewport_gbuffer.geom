#version 450

#extension GL_ARB_viewport_array : enable

layout (triangles, invocations = 16) in;
layout (triangle_strip, max_vertices = 3) out;

layout(location = 1) in vec3 inNormal[];
layout(location = 2) in vec3 inTangent[];
layout(location = 3) in vec2 inUV[];

layout(location = 0) out vec3 outPosition;
layout(location = 1) out vec3 outNormal;
layout(location = 2) out vec3 outTangent;
layout(location = 3) out vec2 outUVs;

void main(void)
{
	for(int i = 0; i < gl_in.length(); i++)
	{
		gl_Position = gl_in[i].gl_Position;

		outPosition = vec3(gl_in[i].gl_Position);
		outNormal 	= inNormal[i];
		outTangent 	= inTangent[i];
		outUVs 		= inUV[i];

		// Set the viewport index that the vertex will be emitted to
		gl_ViewportIndex = gl_InvocationID;
		gl_PrimitiveID = gl_PrimitiveIDIn;
		EmitVertex();
	}
	EndPrimitive();
}