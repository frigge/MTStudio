#version 460

layout(location = 0) in vec3 inPoints;

#include "modules/common_inputs.glsl"
layout(set=1, binding=0) buffer XForm
{
    mat4 xforms[];
};

layout(set=1, binding=1) buffer ObjectIDs
{
    uint objectId[];
};

void main()
{
	gl_Position = vp.proj * vp.view * xforms[objectId[gl_VertexIndex]] * vec4(inPoints, 1);
    gl_PointSize = 4;
}
