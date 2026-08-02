#version 330 core
#define N 20
layout (lines_adjacency) in;
layout (line_strip, max_vertices = N) out;


out vec3 fColor;

uniform mat4 spline_matrix;

void main() {    
    // TODO: fill in

    fColor = vec3(1.0, 0.0, 1.0);

    for( int i = 0 ; i <= N-1 ; i++ ){
        float t = i * 1.0 / (N-1);
        vec4 tvec = vec4(t*t*t, t*t, t, 1.0);
        mat4 point_mat = mat4(gl_in[0].gl_Position, gl_in[1].gl_Position, gl_in[2].gl_Position, gl_in[3].gl_Position);
        gl_Position = point_mat * spline_matrix * tvec;
        
        fColor = vec3(1.0, t, 1.0-t);

        EmitVertex();        
    }
    
    EndPrimitive();
}