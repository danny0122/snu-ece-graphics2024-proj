#version 330 core
layout (location = 0) in vec3 aPos;
//layout (location = 1) in vec3 aColor;

uniform float scale;
uniform vec3 move;

void main()
{
	// TODO : fill in

	//gl_Position = projection * view * model * vec4(aPos, 1.0);
	
	gl_Position = vec4(scale * aPos + move, 1.0);

}
