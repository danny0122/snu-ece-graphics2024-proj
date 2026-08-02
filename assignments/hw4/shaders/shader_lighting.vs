#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;
layout (location = 3) in vec3 aTangent;

out vec3 FragPos;
out vec3 Normal;

out vec2 TexCoord;

out mat3 TBN;

out vec4 FragPosLightSpace;

uniform mat4 world;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix;

uniform float useNormalMap;

void main()
{
	TexCoord = aTexCoord;

	// on-off by key 1 (useNormalMap).
    // if model does not have a normal map, this should be always 0.
    // if useNormalMap is 0, we use a geometric normal as a surface normal.
    // if useNormalMap is 1, we use a geometric normal altered by normal map as a surface normal.

	mat3 normalMatrix = transpose(inverse(mat3(world)));

	TBN = mat3(1.0);
	if (useNormalMap > 0.5){
		vec3 T = normalize(normalMatrix * aTangent);
		vec3 N = normalize(normalMatrix * aNormal);
		vec3 B = cross(N, T);
		//TBN = transpose(mat3(T, B, N));
		TBN = mat3(T, B, N);
	}

	FragPos = vec3(world * vec4(aPos, 1.0));
	Normal = normalMatrix * aNormal;  

	FragPosLightSpace = lightSpaceMatrix * vec4(FragPos, 1.0);

	gl_Position = projection * view * world * vec4(aPos, 1.0f);
}
