#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 output_color;

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec2 inUV;

layout (binding = 0) uniform ViewProjection
{
    mat4 view;
    mat4 proj;
} vp;

layout (binding = 1) buffer CommonState
{
    ivec2 size;
    uint  s;
    uint  numLights;
    uint  current_selection;
    uint  object_under_mouse;
}
commonState;

struct PointLight
{
    vec4 pos;
    vec4 color;
};
layout(binding = 3) buffer LightBuffer {
    PointLight lights[];
};

layout (binding = 4) uniform sampler2D diffuseTexture;
layout (binding = 5) uniform sampler2D specularTexture;

void main()
{
    vec3 viewDir = normalize(inPosition - inverse(vp.view)[3].xyz);
    output_color = vec4(0,0,0,1);

    // EXERCISE_TODO: Get the diffuse- and specular color of this fragment!
    //                Sample the provided textures for this.
    // delete this ==>
    vec4 diffuseColor = texture(diffuseTexture, inUV);
    vec4 specularColor = texture(specularTexture, inUV);
    // <==

    // EXERCISE_TODO: Implement blinn-phong shading!
    //                Consider all the lights in the lights buffer and
    //                use the material properties you derived previously.
    //                If you're having trouble using glsl built-ins, check out
    //                https://www.shaderific.com/glsl-functions


    for (int i = 0; i < commonState.numLights; ++i) {
        // delete this ==>
        vec3 lightDir = lights[i].pos.xyz - inPosition;
        float sqrDistance = dot(lightDir, lightDir);
        lightDir = lightDir / sqrt(sqrDistance);

        float lambertian =  max(dot(normalize(inNormal), lightDir), 0.0);
        float specular = 0.0;
        if(lambertian > 0) {
            vec3 halfDir = normalize(lightDir - viewDir);
            float specAngle = max(dot(halfDir, inNormal), 0.0);
            specular = pow(specAngle, 32);
        }
        output_color += diffuseColor * lambertian * lights[i].color / sqrDistance;
        output_color += specularColor * specular * lights[i].color / sqrDistance;
        // <==
    }
}
