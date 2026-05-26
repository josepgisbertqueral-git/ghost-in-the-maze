#version 330 core

in vec3 vertex;
in vec3 color;
in vec3 normal;
in vec3 ambient;
in vec3 difusa;
in vec3 especular;
in float brillor;

uniform mat4 TG;
uniform mat4 PM;
uniform mat4 VM;

out vec3 fcolor;
out vec3 fambient;
out vec3 fdifusa;
out vec3 fespecular;
out float fbrillor;

void main()  {
    fcolor = color;
    fambient = ambient;
    fdifusa = difusa;
    fespecular = especular;
    fbrillor = brillor;
    gl_Position = PM * VM * TG * vec4 (vertex, 1.0);
}
