#version 330 core
layout (location = 0) in vec3 aPos;

uniform float scale;
uniform vec3 move;

void main()
{
	//TODO: fill in

	gl_Position = vec4(scale * aPos + move, 1.0);

	

}

