#version 330 core

in vec3 vNormal;
in vec3 vColor;

out vec4 FragColor;

void main() {
    // Simple lighting for gizmos
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.3));
    vec3 normal = normalize(vNormal);
    
    float ambient = 0.5;
    float diffuse = max(dot(normal, lightDir), 0.0) * 0.5;
    float lighting = ambient + diffuse;
    
    vec3 finalColor = vColor * lighting;
    
    FragColor = vec4(finalColor, 0.9);
}
