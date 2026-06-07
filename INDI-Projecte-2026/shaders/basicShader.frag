#version 330 core

in vec3 fcolor;
in vec3 fambient;
in vec3 fdifusa;
in vec3 fespecular;
in float fbrillor;
in vec3 fvertexSCO;
in vec3 fnormalSCO;
in vec2 fUV;

// Llum 0: el sol (s'apaga en mode nocturn)
uniform vec3 posLlum;
uniform vec3 colLlum;
uniform vec3 llumAmbient;

// Llum 1: la llanterna de Morty (s'encén en mode nocturn)
uniform vec3 posLlanterna;
uniform vec3 colLlanterna;

// Llum 2: focus del fantasma (s'encén en mode nocturn)
uniform vec3 posFocusGhost;
uniform vec3 colFocusGhost;

uniform vec3 posMonedes[10];
uniform vec3 colMonedes[10];
uniform vec3 normMonedaSCO;

uniform sampler2D textura;
uniform int textActiva;   // 0 = no, 1 = sí

out vec4 FragColor;

// Calcula la contribució de Phong d'una sola llum
vec3 phong(vec3 posL, vec3 colL, vec3 N, vec3 V, vec3 vSCO,
           vec3 mat_dif, vec3 mat_spec, float shin)
{
    vec3 L = normalize(posL - vSCO);
    float NdotL = max(dot(N, L), 0.0);
    vec3 dif = mat_dif * colL * NdotL;
    vec3 spec = vec3(0.0);
    if (NdotL > 0.0) {
        vec3 R = reflect(-L, N);
        float RdotV = max(dot(R, V), 0.0);
        spec = mat_spec * colL * pow(RdotV, shin);
    }
    return dif + spec;
}

void main()
{
    vec3 difusaFinal = fdifusa;
    vec3 ambientFinal = fambient;
        if (textActiva == 1) {
            difusaFinal = texture(textura, fUV).xyz;
            ambientFinal = difusaFinal;   // l'ambient també agafa el color de la textura
        }

    vec3 N = normalize(fnormalSCO);
    vec3 V = normalize(-fvertexSCO);

    // Ambient (sempre present, no depèn de cap llum direccional)
    vec3 colorAmbient = ambientFinal * llumAmbient;

    // Sol + Llanterna (cadascuna pot estar apagada si col·LlumX és (0,0,0))
    vec3 colorSol      = phong(posLlum,      colLlum,      N, V, fvertexSCO, difusaFinal, fespecular, fbrillor);
    vec3 colorLlantern = phong(posLlanterna, colLlanterna, N, V, fvertexSCO, difusaFinal, fespecular, fbrillor);
    vec3 colorGhost = phong(posFocusGhost, colFocusGhost, N, V, fvertexSCO, difusaFinal, fespecular, fbrillor);

    // Focus de les monedes
        vec3 colorMonedes = vec3(0.0);
        for (int i = 0; i < 10; i++) {
            vec3 v = posMonedes[i] - fvertexSCO;
            float dist = length(v);
            if (dist < 4.0) {
                vec3 L = normalize(v);
                float NdotL = max(dot(N, L), 0.0);

                // Spotlight: producte escalar entre la direcció del focus i el raig L
                float spot = clamp(dot(normalize(normMonedaSCO), L), 0.0, 1.0);

                // Atenuació suau amb sigmoide: ~1 a prop, ~0 a dist=4
                float att = 1.0 / (1.0 + exp(2.0 * (dist - 2.0)));

                // Contribució (vec3(0) si està recollida, color groc si no)
                colorMonedes += colMonedes[i] * difusaFinal * NdotL * spot * att;
            }
        }

    vec3 colFinal = fcolor + colorAmbient + colorSol + colorLlantern + colorGhost + colorMonedes;
    FragColor = vec4(colFinal, 1.0);
}
