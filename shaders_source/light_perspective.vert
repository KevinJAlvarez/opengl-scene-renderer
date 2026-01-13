#version 330
// A vertex shader for rendering vertices with normal vectors and texture coordinates,
// which creates outputs needed for a Phong reflection fragment shader.
layout (location=0) in vec3 vPosition;
layout (location=1) in vec2 vTexCoord;
layout (location=2) in vec3 vNormal;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform mat3 normalMatrix;
uniform mat4 lightSpaceMatrix; // for shadows

out vec2 TexCoord;
out vec3 Normal;
out vec3 FragWorldPos;
out vec4 FragPosLightSpace; // for shadows

void main() {
    // Transform the vertex position from local space to clip space.
    gl_Position = projection * view * model * vec4(vPosition, 1.0);

    // Pass along the vertex texture coordinate.
    TexCoord = vTexCoord;

    // Transform the vertex normal from local space to world space, using the Normal matrix.
    Normal = normalize(normalMatrix * vNormal);
    
    // Transforms the vertex position into world space, and assign it to FragWorldPos.
    FragWorldPos = vec3(model * vec4(vPosition, 1.0));

    FragPosLightSpace = lightSpaceMatrix * vec4(FragWorldPos, 1.0);

}