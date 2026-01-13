#version 330
// A fragment shader for rendering fragments in the Phong reflection model.
layout (location=0) out vec4 FragColor;

// Inputs: the texture coordinates, world-space normal, and world-space position
// of this fragment, interpolated between its vertices.
in vec2 TexCoord;
in vec3 Normal;
in vec3 FragWorldPos;
in vec4 FragPosLightSpace; // fragment's position in light space

// Uniforms: MUST BE PROVIDED BY THE APPLICATION.

// The mesh's base (diffuse) texture.
uniform sampler2D baseTexture;

// Emissive textures
uniform sampler2D emissiveTexture;
uniform float emissiveStrength;

// Material parameters for the whole mesh: k_a, k_d, k_s, shininess.
uniform vec4 material;

// Ambient light color.
uniform vec3 ambientColor;

// Direction and color of a single directional light.
uniform vec3 directionalLight; // this is the "I" vector, not the "L" vector.
uniform vec3 directionalColor;

// Adds point lights
uniform vec3 pointLightPos;
uniform vec3 pointLightColor;
uniform float pointLightRadius;

// Location of the camera.
uniform vec3 cameraPos;

// Shadow Depth Map
uniform sampler2D shadowMap;
uniform mat4 lightSpaceMatrix;

float ShadowCalculation(vec4 fragPosLightSpace)
{
    // Perform perspective divide
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    // Transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;

    // Current fragment depth in light space
    float currentDepth = projCoords.z;

    // Bias to prevent shadow acne
    float bias = 0.005;

    // PCF for softer edges
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -1; x <= 1; ++x)
        for(int y = -1; y <= 1; ++y)
            shadow += currentDepth - bias > texture(shadowMap, projCoords.xy + vec2(x,y)*texelSize).r ? 1.0 : 0.0;
    shadow /= 9.0;

    if(projCoords.z > 1.0)
        shadow = 0.0;

    return shadow;
}

void main() {
      vec3 norm = normalize(Normal);
      vec3 lightDir = normalize(-directionalLight); // from light to fragment
      vec3 viewDir = normalize(cameraPos - FragWorldPos);

      // Ambient
      vec3 ambient = material.x * ambientColor;

      // Directional
      float diff = max(dot(norm, lightDir), 0.0);

      // Cel Shading Directional
      if (diff > 0.66)
        diff = 1.0;
      else if (diff > 0.33)
        diff = 0.6;
      else
        diff = 0.3;

      vec3 diffuse = material.y * diff * directionalColor;

      // uses base texture as a specular map
      float specularMap = texture(baseTexture, TexCoord).r;

      vec3 reflectDir = reflect(-lightDir, norm);
      float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.w);
      spec = (spec > 0.5) ? 1.0 : 0.0;

      vec3 specular = material.z * spec * directionalColor * specularMap;

      vec3 dirLight = diffuse + specular;

      // Point Light
      vec3 toLight = pointLightPos - FragWorldPos;
      float distance = length(toLight);
      vec3 pointDir = normalize(toLight);
      float attenuation = clamp(1.0 - (distance / pointLightRadius), 0.0, 1.0);

      float diffPoint = max(dot(norm, pointDir), 0.0);

      // Cel Shading Point Light
      if (diffPoint > 0.66)
        diffPoint = 1.0;
      else if (diffPoint > 0.33)
        diffPoint = 0.6;
      else
        diffPoint = 0.3;

      vec3 diffusePoint = material.y * diffPoint * pointLightColor;

      vec3 reflectPoint = reflect(-pointDir, norm);

      float specPoint = pow(max(dot(viewDir, reflectPoint), 0.0), material.w);
      specPoint = (specPoint > 0.5) ? 1.0 : 0.0;
      specPoint *= specularMap;
      vec3 specularPoint = material.z * specPoint * pointLightColor;

      vec3 pointResult = (diffusePoint + specularPoint) * attenuation;

      // Adds rim highlights
      float rim = 1.0 - max(dot(norm, viewDir), 0.0);
      rim = pow(rim, 2.5);
      vec3 rimColor = vec3(0.5, 0.6, 1.0) * rim;

      // Shadows
      float shadow = ShadowCalculation(FragPosLightSpace);
      dirLight *= (1.0 - shadow);

      // Combine lighting
      vec3 finalColor = ambient + dirLight + pointResult + rimColor;

      // Adds emissive lighting
      vec3 emissive = texture(emissiveTexture, TexCoord).rgb;
      finalColor += emissive * emissiveStrength;

      vec4 texColor = texture(baseTexture, TexCoord);

      // Removes low alpha channel in order to render leaves correctly
      if (texColor.a < 0.9)
        discard;

      FragColor = vec4(finalColor, 1.0) * texColor;
}