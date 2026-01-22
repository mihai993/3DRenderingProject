#version 410 core

in VS_OUT {
    vec3 FragPosWorld;
    vec3 Normal;
    vec2 TexCoords;
    vec4 FragPosLightSpace;
} fs_in;

out vec4 FragColor;

// Directional light (shadow casting)
uniform vec3 lightDir;
uniform vec3 lightColor;

// Point light (no shadows)
uniform vec3 pointLightPos;
uniform vec3 pointLightColor;

// Camera
uniform vec3 viewPos;

// Textures
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D shadowMap;

uniform int hasDiffuseTexture;
uniform int hasSpecularTexture;

// Fog
uniform vec3 fogColor;
uniform float fogDensity;

// ------------------------------------------------------------
// Shadow computation (depth compare, bias, + PCF smoothing)
// ------------------------------------------------------------
float computeShadow(vec4 fragPosLightSpace, vec3 normal, vec3 lightDirWorld)
{
    // Perspective divide -> NDC [-1,1]
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    // To [0,1]
    projCoords = projCoords * 0.5 + 0.5;


    if (projCoords.z > 1.0)
        return 0.0;



    vec3 N = normalize(normal);
    vec3 L = normalize(-lightDirWorld);
    float bias = max(0.05 * (1.0 - dot(N, L)), 0.005);

    // PCF (3x3)
    float shadow = 0.0;
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));

    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float closestDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (projCoords.z - bias > closestDepth) ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;

    return shadow;
}



void main()
{

    vec3 albedo = vec3(1.0);
    if (hasDiffuseTexture == 1)
        albedo = texture(diffuseTexture, fs_in.TexCoords).rgb;

    vec3 normal = normalize(fs_in.Normal);

 
    vec3 Ld = normalize(-lightDir);
    float diffD = max(dot(normal, Ld), 0.0);

    vec3 ambient = 0.08 * albedo;
    vec3 diffuseD = diffD * albedo * lightColor;

    vec3 V = normalize(viewPos - fs_in.FragPosWorld);
    vec3 R = reflect(-Ld, normal);
    float specPow = pow(max(dot(V, R), 0.0), 32.0);

    vec3 specularD = vec3(0.0);
    if (hasSpecularTexture == 1)
        specularD = specPow * texture(specularTexture, fs_in.TexCoords).rgb;

    float shadow = computeShadow(fs_in.FragPosLightSpace, normal, lightDir);

    vec3 lighting = ambient + (1.0 - shadow) * (diffuseD + specularD);


    vec3 toLight = pointLightPos - fs_in.FragPosWorld;
    float dist = length(toLight);
    vec3 Lp = normalize(toLight);

    float diffP = max(dot(normal, Lp), 0.0);


    float attenuation = 1.0 / (1.0 + 0.09 * dist + 0.032 * dist * dist);

    vec3 diffuseP = diffP * albedo * pointLightColor * attenuation;


    vec3 Rp = reflect(-Lp, normal);
    float specP = pow(max(dot(V, Rp), 0.0), 32.0);

    vec3 specularP = vec3(0.0);
    if (hasSpecularTexture == 1)
        specularP = specP * texture(specularTexture, fs_in.TexCoords).rgb * attenuation;

    lighting += diffuseP + specularP;



    float d = length(viewPos - fs_in.FragPosWorld);
    float fogFactor = exp(-fogDensity * d);
    fogFactor = clamp(fogFactor, 0.0, 1.0);

    vec3 finalColor = mix(fogColor, lighting, fogFactor);
    FragColor = vec4(finalColor, 1.0);
}
