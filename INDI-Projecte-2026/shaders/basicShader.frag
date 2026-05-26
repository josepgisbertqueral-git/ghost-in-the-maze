#version 330 core

in vec3 fcolor;
in vec3 fambient;
in vec3 fdifusa;
in vec3 fespecular;
in float fbrillor;

out vec4 FragColor;

void main() {
    FragColor = vec4(fdifusa + fcolor, 1);
}

