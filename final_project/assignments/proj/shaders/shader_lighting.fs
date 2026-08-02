#version 330 core
out vec4 FragColor;

struct Material {
    sampler2D diffuseSampler;
    sampler2D specularSampler;
    sampler2D normalSampler;
    float shininess;
}; 

struct Light {
    vec3 dir;
    vec3 color; // this is I_d (I_s = I_d, I_a = 0.3 * I_d)
};

uniform vec3 viewPos;
uniform Material material;
uniform Light light;

in vec2 TexCoord;
in vec3 FragPos;
in vec3 Normal;
in mat3 TBN;

uniform sampler2D depthMapSampler;

uniform float useNormalMap;
uniform float useSpecularMap;
uniform float useShadow;
uniform float useLighting;
uniform float usePCF;
uniform mat4 lightSpaceMatrix;


float ShadowCalculation(vec4 fragPosLightSpace) {
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    float closestDepth = texture(depthMapSampler, projCoords.xy).r;
    float currentDepth = projCoords.z;

    float bias = 0.005;  // Depth bias to prevent shadow acne
    return currentDepth > closestDepth + bias ? 1.0 : 0.0;
}


void main()
{
	vec3 color = texture(material.diffuseSampler, TexCoord).rgb;
    
    // on-off by key 3 (useLighting). 
    // if useLighting is 0, return diffuse value without considering any lighting.(DO NOT CHANGE)
	if (useLighting < 0.5f){
        FragColor = vec4(color, 1.0); 
        return; 
    }
    vec3 ambient = 0.3 * color * light.color;
    vec3 normal = normalize(Normal);
    vec3 lightDir = normalize(light.dir);
 
    // on-off by key 2 (useShadow).
    // calculate shadow
    // if useShadow is 0, do not consider shadow.
    // if useShadow is 1, consider shadow.
    float shadow = 0.0;
    if(useShadow > 0.5f)
    {
        vec4 fragPosLightSpace = lightSpaceMatrix * vec4(FragPos, 1.0);
        vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
        projCoords = projCoords * 0.5 + 0.5;
        float currentDepth = projCoords.z;
        
        float bias = max(0.005 * (1.0 - dot(normal, lightDir)), 0.0005);
        
        // poisson disk sampling pcf
        float shadowMapValue = 0.0;
        vec2 poissonDisk[16] = vec2[](
            vec2(-0.94201624, -0.39906216),
            vec2(0.94558609, -0.76890725),
            vec2(-0.094184101, -0.92938870),
            vec2(0.34495938, 0.29387760),
            vec2(-0.91588581, 0.45771432),
            vec2(-0.81544232, -0.87912464),
            vec2(-0.38277543, 0.27676845),
            vec2(0.97484398, 0.75648379),
            vec2(0.44323325, -0.97511554),
            vec2(0.53742981, -0.47373420),
            vec2(-0.26496911, -0.41893023),
            vec2(0.79197514, 0.19090188),
            vec2(-0.24188840, 0.99706507),
            vec2(-0.81409955, 0.91437590),
            vec2(0.19984126, 0.78641367),
            vec2(0.14383161, -0.14100790)
        );
        for(int i = 0; i < 16; ++i)
        {
            vec2 offset = poissonDisk[i];
            vec2 texelCoord = projCoords.xy + offset / 1024.0;
            float closestDepth = texture(depthMapSampler, texelCoord).r;
            shadowMapValue += currentDepth - bias > closestDepth ? 1.0 : 0.0;
        }
        
        if(usePCF > 0.5f)
            shadow = shadowMapValue / 16.0;
        else
            shadow = ShadowCalculation(fragPosLightSpace);
    }


    // on-off by key 1 (useNormalMap).
    // if model does not have a normal map, this should be always 0.
    // if useNormalMap is 0, we use a geometric normal as a surface normal.
    // if useNormalMap is 1, we use a geometric normal altered by normal map as a surface normal.

    if(useNormalMap > 0.5f)
	{

        normal = texture(material.normalSampler, TexCoord).rgb * 2.0 - 1.0; 
        normal = TBN * normal;
        normal = normalize(normal);
	}
	
    // if model does not have a specular map, this should be always 0.
    // if useSpecularMap is 0, ignore specular lighting.
    // if useSpecularMap is 1, calculate specular lighting.

    vec3 specular = vec3(0.0);
	if(useSpecularMap > 0.5f)
	{
        //use only red channel of specularSampler as a reflectance coefficient(k_s).
        specular = texture(material.specularSampler, TexCoord).rrr;

    }

    vec3 viewDir = normalize(viewPos - FragPos);
    float diff = max(dot(normal, -lightDir), 0.0);
    vec3 diffuse = diff * color * light.color;
    
    vec3 reflectDir = reflect(lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    specular *= spec * light.color;

    vec3 lighting = (ambient + (1.0 - shadow) * (diffuse + specular));
    FragColor = vec4(lighting, 1.0);

}
