#version 330 core

in vec3 vertex;
in vec3 color;
in vec3 normal;
in vec3 ambient;
in vec3 difusa;
in vec3 especular;
in float brillor;
in vec2 texUV;

uniform mat4 TG;
uniform mat4 PM;
uniform mat4 VM;

// Passem TOTA la informació al fragment shader, perquè ell faci el càlcul
out vec3 fcolor;
out vec3 fambient;
out vec3 fdifusa;
out vec3 fespecular;
out float fbrillor;
out vec3 fvertexSCO;  // posició del vèrtex en SCO (interpolada)
out vec3 fnormalSCO;  // normal del vèrtex en SCO (interpolada)
out vec2 fUV;

void main()
{
    // Transformacions
    vec4 vertexSCO = VM * TG * vec4(vertex, 1.0);
    mat3 NormalMatrix = transpose(inverse(mat3(VM * TG)));

    // Sortides cap al fragment shader (es rasteritzaran/interpolaran)
    fcolor      = color;
    fambient    = ambient;
    fdifusa     = difusa;
    fespecular  = especular;
    fbrillor    = brillor;
    fvertexSCO  = vertexSCO.xyz;
    fnormalSCO  = NormalMatrix * normal;   // no cal normalitzar aquí; ho farem al frag
    fUV = texUV;

    gl_Position = PM * vertexSCO;
}
