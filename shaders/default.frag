#version 330 core

in vec3 vNormal;
in vec3 vWorldPos;
in vec3 vColor;

out vec4 FragColor;

uniform vec3 u_Color;
uniform float u_UseVertexColor;
uniform vec3 u_ViewPos;
uniform vec3 u_LightDir;

void main() {
    vec3 lightDir = normalize(u_LightDir);
    vec3 normal = normalize(vNormal);
    vec3 viewDir = normalize(u_ViewPos - vWorldPos);

    // Hemisphere ambient
    vec3 skyAmbient = vec3(0.55, 0.65, 0.80);
    vec3 groundAmbient = vec3(0.25, 0.22, 0.18);
    float hemi = normal.y * 0.5 + 0.5;
    vec3 ambient = mix(groundAmbient, skyAmbient, hemi) * 0.25;

    // Diffuse
    float NdotL = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = vec3(NdotL * 0.65);

    // Specular (Blinn-Phong)
    vec3 halfDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfDir), 0.0), 64.0);
    vec3 specular = vec3(spec * 0.35);

    // Base color
    vec3 baseColor = mix(u_Color, vColor, u_UseVertexColor);

    vec3 finalColor = ambient * baseColor + diffuse * baseColor + specular;

    FragColor = vec4(finalColor, 1.0);
}
