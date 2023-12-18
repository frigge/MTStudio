#version 460

layout(location = 0) in vec3 inPoints;

#include "modules/common_inputs.glsl"

void main()
{
	gl_Position = vp.proj * vp.view * vec4(inPoints, 1);
    gl_PointSize = 4;
}
