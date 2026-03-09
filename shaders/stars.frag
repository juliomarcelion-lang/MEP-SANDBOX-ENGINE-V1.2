#version 330 core

in float vBrightness;
out vec4 FragColor;

void main() {
    // Circular star shape via point sprite
    vec2 coord = gl_PointCoord - vec2(0.5);
    float dist = dot(coord, coord);
    if (dist > 0.25) discard;

    // Soft falloff from center
    float alpha = 1.0 - smoothstep(0.0, 0.25, dist);
    alpha = pow(alpha, 1.5);

    // Star color: mostly white, slight blue/yellow tint variation
    vec3 col = vec3(vBrightness);
    FragColor = vec4(col, alpha * vBrightness);
}
