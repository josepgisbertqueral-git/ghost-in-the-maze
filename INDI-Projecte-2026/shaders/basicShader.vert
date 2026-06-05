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

// Increment 5: paràmetres de la llum (en coordenades d'observador)
uniform vec3 posLlum;     // posició del focus en SCO (Sistema de Coord. d'Observador)
uniform vec3 colLlum;     // color/intensitat del focus
uniform vec3 llumAmbient; // llum ambient global

out vec3 fcolor;

void main()  {
    // 1) Posicions i normals en SCO (Sistema de Coord. d'Observador)
    vec4 vertexSCO = VM * TG * vec4(vertex, 1.0);
    mat3 NormalMatrix = transpose(inverse(mat3(VM * TG)));
    vec3 N = normalize(NormalMatrix * normal);

    // 2) Vectors L (cap a la llum) i V (cap a l'observador) en SCO
    vec3 L = normalize(posLlum - vertexSCO.xyz);
    vec3 V = normalize(-vertexSCO.xyz);  // l'observador és a l'origen en SCO

    // 3) Component AMBIENT (sempre present)
    vec3 colorAmbient = ambient * llumAmbient;

    // 4) Component DIFUSA (depèn de l'angle entre N i L)
    float NdotL = max(dot(N, L), 0.0);
    vec3 colorDifus = difusa * colLlum * NdotL;

    // 5) Component ESPECULAR (només si la cara mira la llum)
    vec3 colorSpec = vec3(0.0);
    if (NdotL > 0.0) {
        vec3 R = reflect(-L, N);
        float RdotV = max(dot(R, V), 0.0);
        colorSpec = especular * colLlum * pow(RdotV, brillor);
    }

    // 6) Color final = suma de les tres components + color base del vertex
    fcolor = color + colorAmbient + colorDifus + colorSpec;

    gl_Position = PM * vertexSCO;
}
